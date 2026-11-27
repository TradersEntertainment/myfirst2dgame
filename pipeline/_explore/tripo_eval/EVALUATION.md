# Tripo evaluation: 14 test files, measured, placed in our scene, ingested

## Sahip için özet (Türkçe)

1. Tripo'nun 14 deneme modelinin hepsini ölçtüm, sahnemizde gerçek boyutlarında gösterdim ve oyunun dosya kurallarına uyan sürümlere çevirdim. Çevrilen 8 küçük dosyanın hepsi kit denetiminden geçti.
2. Bu deneme seti eski "oyuncak / masal" görünümü için istendi. O yön artık kapandı. Aşağıdaki "uyuyor mu" kararları o eski yöne göredir; yeni yön için her modele ayrı bir satır yazdım.
3. Teknik olarak Tripo HD iyi iş çıkarıyor: tek parça, delik yok, temiz kaplama, gerçek ışığı bizim modellerimiz gibi alıyor. Gece fenerin sıcak ışığı da onlara bizimkiler gibi vuruyor.
4. Görünüş olarak ise hepsi "sevimli oyuncak": iri gözler, büyük kafalar, hamur gibi yüzeyler. Yeni, yetişkin yön için bu modellerin hiçbiri olduğu gibi kullanılamaz. Bunu temizlik adımı düzeltemez; düzeltmesi gereken, istemin (prompt) kendisi.
5. En iyisi çeşme oldu (eskimiş mermer, pirinç musluk). En kötüsü peri bacası evi: hamur gibi duruyor ve 9 metrelik bir yapıya tek bir doku az geliyor.
6. "Düşük poligon" (Smart Mesh) seçeneği işe yaramıyor. HD modeli kendimiz inceltince daha temiz sonuç alıyoruz: 48 bin üçgenden 4 bine inince bile siluet %98-99 aynı kalıyor.
7. Bizim kendi resmimizden yapılan model (görüntüden 3B), resimdeki her şeyi kopyaladı: bulanıklığı, ışığı, hatta öndeki ağacı ve çerçeve izlerini bile. Girdi resmi temiz olursa en çok söz dinleyen yöntem bu.
8. Kaplamalar küçük hayvanlarda 1024 piksel yeterli; 2048 ile farkı yakından bile göremedim. Büyük yapılara ise 2048 bile az geliyor.
9. Tripo'nun "ortam gölgesi" (AO) kanalı boş geliyor. Hazırladığım içe alma betiği bu gölgeyi kendisi pişiriyor ve modeli kitin kurallarına uygun hale getiriyor.
10. Ben çalışırken yeni yön için 10 modellik ikinci set de geldi. Onları da ölçtüm ve aynı sahnede gösterdim (bölüm 8b). Gerçekçi, yetişkin ve yıpranmış görünüyorlar; set 1'den çok daha iyiler. Cam (kapı camı, fener camı) ise boyanmış beyaz geliyor ve ayrıca yapılması gerekiyor. Kullanım için önerim: hayvanlar, küçük eşyalar ve kapı, çeşme gibi yapı parçaları evet; bütün bina, ağaç ve arazi hayır; kadın karakter yalnızca temel model olarak.

---

**Read this first.** The 14 files were generated for the *old* toy / storybook direction (style B). That
direction has been retired (`docs/design/DIRECTION_V2.md`, "a hushed world where the light does the talking").
Every "fits style B" verdict below is a verdict against a retired target and is kept to one line per model.
The measurements, the ingest and the cost of each clean-up step are direction-independent. So is the
"how far from the new direction" judgement, and those are the useful parts.

Everything here is reproducible with the scripts in this folder (section 10). Pictures:
`previews/_explore/tripo_eval/`. Scratch (decoded files, renders, the 14 cinematic files):
`/tmp/sunturn-tripo-eval2/`.

## 1. What was looked at

| asset | variants | true size used |
|---|---|---|
| tortoise | HD text, Smart Mesh (low-poly) text, HD image-to-3D (from a blurry crop of our render) | 0.38 m long |
| rooster | HD text, Smart Mesh | 0.45 m tall |
| cat (loaf) | HD text, Smart Mesh | 0.45 m long |
| donkey | HD text, Smart Mesh | 1.10 m at the shoulder (measured on the back, see 2.3) |
| fairy-chimney house | HD text, Smart Mesh, HD image-to-3D (crop of our dawn render) | 9 m tall, close layer |
| wall fountain | HD text, Smart Mesh | 2 m tall |

HD = `family hd`, `v3.1-20260211`, face limit 50,000, texture + PBR, standard (2K) texture, delight on.
Smart Mesh = `smart_mesh`, `Nexus-v2.0-20260801`, face limits 4,000-20,000, triangles. All prompts asked for
"stylized, hand-painted, storybook diorama miniature, chunky rounded forms" (manifest.json).

## 2. Measurements

### 2.1 Table (all 14 files)

Decoded with `unpack_meshopt.mjs`, measured with `measure.py`. px/m is texel density at true size for a
1024 px base colour (halve it for 512, double it for 2048). Rough and metal come from the ORM map (G and B),
measured over the used UV area. "AO mean" is the ORM red channel.

| file | family / face limit | tris | verts (welded) | KB | shells (largest) | holes | non-manifold | UV islands (<4 tris) | UV used | px/m at 1024 (p10-p90) | rough mean | metal area | AO mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tortoise text | hd 50000 | 49,224 | 28,748 (24,562) | 3,875 | 2 (49,126) | 0 | 0 | 173 (11) | 65 % | 1318 (1031-1798) | 0.411 | 5.4 % | 0.998 |
| tortoise lowpoly | smart_mesh 8000 | 8,553 | 5,429 (4,382) | 3,066 | 13 (6,056) | 22 | 0 | 100 (30) | 59 % | 1459 (1135-1909) | 0.369 | 7.5 % | 0.998 |
| tortoise image | hd 50000 | 47,826 | 27,351 (23,905) | 1,997 | 1 (47,826) | 0 | 0 | 97 (9) | 63 % | 1466 (1093-2037) | 0.594 | 0.0 % | 0.999 |
| rooster text | hd 50000 | 48,052 | 27,452 (24,024) | 2,720 | 1 (48,052) | 0 | 0 | 109 (8) | 65 % | 1110 (858-1300) | 0.346 | 0.0 % | 0.999 |
| rooster lowpoly | smart_mesh 4000 | 4,478 | 3,132 (2,241) | 1,759 | 1 (4,478) | 0 | 0 | 74 (11) | 62 % | 1035 (704-1447) | 0.273 | 0.0 % | 0.999 |
| cat_loaf text | hd 50000 | 48,422 | 27,195 (24,213) | 2,555 | 1 (48,422) | 0 | 0 | 88 (8) | 66 % | 1172 (1017-1402) | 0.591 | 0.0 % | 0.999 |
| cat_loaf lowpoly | smart_mesh 4000 | 4,230 | 4,556 (2,121) | 2,581 | 1 (4,230) | 3 | 4 | 432 (214) | 75 % | 1253 (1187-1291) | 0.947 | 0.0 % | 0.999 |
| donkey text | hd 50000 | 48,126 | 27,194 (24,059) | 3,795 | 1 (48,126) | 0 | 0 | 106 (12) | 64 % | 361 (255-523) | 0.713 | 0.0 % | 0.998 |
| donkey lowpoly | smart_mesh 6000 | 6,174 | 4,029 (3,109) | 2,044 | 7 (5,126) | 2 | 0 | 63 (7) | 63 % | 390 (324-481) | 0.668 | 1.3 % | 0.999 |
| chimney_house text | hd 50000 | 47,782 | 26,945 (23,875) | 2,856 | 1 (47,782) | 0 | 0 | 80 (1) | 65 % | 59 (48-73) | 0.769 | 0.0 % | 0.998 |
| chimney_house lowpoly | smart_mesh 20000 | 21,017 | 21,005 (10,781) | 2,893 | 44 (4,330) | 35 | 2 | 1825 (816) | 72 % | 41 (40-43) | 0.774 | 1.3 % | 0.998 |
| chimney_house image | hd 50000 | 46,874 | 27,385 (23,425) | 2,245 | 8 (40,750) | 0 | 0 | 160 (4) | 64 % | 57 (49-97) | 0.894 | 0.0 % | 0.998 |
| fountain text | hd 50000 | 47,200 | 27,172 (23,594) | 3,318 | 2 (44,918) | 0 | 0 | 120 (9) | 63 % | 304 (244-365) | 0.505 | 7.8 % | 0.999 |
| fountain lowpoly | smart_mesh 8000 | 8,688 | 5,586 (4,357) | 3,130 | 7 (7,554) | 1 | 0 | 99 (29) | 56 % | 276 (229-432) | 0.531 | 2.6 % | 0.999 |

Common to all 14 files: one mesh, one primitive, one material (`tripo_material_<uuid>`). Textures are base colour
2048² JPEG, ORM 2048² JPEG and normal (OpenGL) 2048² PNG. The geometry is packed with `EXT_meshopt_compression` +
`KHR_mesh_quantization` (decode first; our bpy cannot read it). There are no vertex colours, no skins, no animation,
and UV overlap is none (overlap ratio 0.97-0.99).

### 2.2 What the numbers say

- **HD is clean geometry.** Each file is one watertight shell with no holes and no non-manifold edges. The HD tortoise
  has a separate 98-triangle shell (the lantern's handle ring); the fountain's second shell is the brass cup and
  chain. Every UV seam is split in the file, which is normal for glTF: welding positions removes 12-15 % of the vertices.
- **Smart Mesh is part-based and leaky.** The tortoise is 13 shells with 22 open holes, where the legs, head and lantern
  are separate and the shell is open underneath. The chimney is 44 shells with 35 holes and 1,825 UV islands, 816
  of them under 4 triangles. The cat's UVs are cut into 432 islands, so it has more vertices (4,556) than triangles.
  Fragmented UVs bleed at mip levels and are useless for any hand repaint.
- **Texel density.** Small animals at 1024 px have 1,000-1,500 px/m. The game camera at 1080p resolves about
  **154 px/m on the path** (2160p: about 310 px/m), so 512 px is already more than enough at the game camera.
  The donkey (about 360 px/m at 1024) and the fountain (about 300) are about right at 1024 for 4K.
  **The 9 m chimney has 59 px/m at 1024 and 118 at 2048**, while the camera resolves about 105 px/m at 1080p on
  the close layer (y = 7.5 m) and about 210 at 4K. One texture is not enough for a building of that size (2.4).
- **ORM.** The **occlusion channel is empty in every file** (mean 0.998-0.999): `delight` strips the AO along
  with the light, and Tripo does not bake it back. Roughness varies: the Smart Mesh rooster is 0.27 (plastic),
  the tortoises 0.37-0.41, and the Smart Mesh cat 0.95. Metal is present only where brass is (tortoise lantern 5 %,
  fountain spout and cup 8 %).
- **Facing is not consistent.** The claim that "Tripo models are normalised with the front toward +X" holds for
  9 of 14 files. Both tortoise low-poly and rooster low-poly face +Y after import. The rooster HD faces -Y. The
  tortoise image variant faces the diagonal +X+Y. Picture: `facing_as_delivered.jpg`. The ingest needs a per-file yaw,
  read off a preview. The kit's intent has one. Mine is in `intent.json`.
- **Size and proportion.** Measured on the back, the donkeys at a 1.10 m shoulder come out at **2.05 m tall (HD)
  and 2.62 m tall (Smart Mesh)** because of their oversized heads. At that scale they tower over Lale (1.25 m)
  in `overview_game_camera.jpg`. The chimneys are 6.7-8.9 m wide for 9 m of height, against our 2.5 m-wide
  spire.

### 2.3 Baked light, normal map, ORM (pictures: `maps_lookdev_a.jpg`, `maps_lookdev_b.jpg`)

Each strip shows five renders: as generated | without the normal map | ORM replaced by its mean factors | flat base
colour (emission only) | 512 px base colour with factors.
- **Baked lighting: none in the light sense.** The flat-emission renders show no painted highlights and no cast
  shadows (`delight` works). There are no near-white or near-black texels. What the base colour does carry is
  **painted occlusion-like darkening** in crevices, shell seams and around holes, plus the pattern (stripes,
  spots, scutes). The exception is the **image variants**: the tortoise made from our dawn-lit crop has a warm,
  darker-underneath cast, and the chimney image variant carries the crop's dusk light. Image-to-3D copies the
  lighting of its input.
- **Normal map: almost nothing visible.** At the HD triangle count the forms are in the geometry. Without the map,
  the HD donkey's skin bumps and the chimney's clay smears lose a little crispness in a close shot. At the game
  camera there is no difference. The map does matter once a model is decimated hard. But a map baked for the 48k
  surface is not correct on a 4k surface, so the right step is to rebake it from the HD mesh (section 5.3).
- **ORM to factors: only the brass changes.** With one roughness factor the lanterns and the fountain's spout turn
  from metal to beige plastic. Splitting the metal faces into an `opaque_metal` slot recovers them
  (`ingested_overview.jpg`, fountain pair).
- **Texture size: 1024 is enough for small and medium things.** In `hd_neutral_stage.jpg` (last panel), the tortoise
  and donkey at 2048 px and at 1024 px cannot be told apart at 2.2 m, seven times closer than the game camera.

## 3. In our world (style-B diorama, dawn and night)

Sheets: `tortoise_sheet.jpg`, `rooster_sheet.jpg`, `cat_loaf_sheet.jpg`, `donkey_sheet.jpg`,
`chimney_house_sheet.jpg`. Each sheet shows the game camera (16 m, TECH_SPEC 8) and a closer shot. Every
variant appears as generated and with a "matte toy" pass (roughness 0.85, normal map at 0.3, metal 0), next to
our Lokum, our cat and our fairy chimney where we have an equivalent. All models together:
`overview_game_camera.jpg`. Night with lantern, window and candle lit: `night_practicals.jpg`.

What I see:
- **At 16 m, every model reads at true size and takes our dawn light the way our own assets do.** The warm key,
  the lavender shade and the contact shadows all land convincingly. At night the donkeys under the lantern and
  window take the warm practical light exactly like the cottage. The fountains stay cool in moonlight. None of the
  models looks "pasted in", because the light is real.
- **As generated vs matte pass.** At the game camera the difference is barely visible. It matters only for the
  glossy files (Smart Mesh rooster at 0.27 and the tortoises at 0.37-0.41), whose highlights read as plastic in the
  close shots. For style B, matte sits better on those files and makes no difference on the others.
- **Saturation.** The chimneys' bright orange is the loudest thing in the frame, louder than the cottage roof.
- **Tortoise.** The image-to-3D tortoise is visibly the closest to our Lokum: low dome, peach and olive, a white
  lantern. It was made from a blurry crop, so the input image steers the result much more than the text prompt
  does. The HD text tortoise stands on a long upright neck with a frog-like head. The Smart Mesh tortoise is flatter
  and darker.

## 4. Verdicts

### 4.1 Against style B (retired direction; one line each)

| asset / variant | style B verdict |
|---|---|
| tortoise HD text | needs a reshape: upright neck and big frog head, nothing like Lokum |
| tortoise Smart Mesh | fits after a material pass at the game camera; open shell and 13 parts |
| tortoise image | **fits after a material pass**; the closest to Lokum |
| rooster HD | fits after a material pass |
| rooster Smart Mesh | fits after a material pass (it is glossy at 0.27) |
| cat HD / Smart Mesh | fit as is; both sit next to our cat on the crate without a seam |
| donkey HD / Smart Mesh | wrong: head and ears out of scale (2.05 / 2.62 m tall at a 1.1 m shoulder) |
| chimney HD / Smart Mesh | needs a repaint: too wide and too saturated, plasticine surface |
| chimney image | wrong: it reproduced the blur, the dusk light, the tree in front and the crop's corner marks as geometry |
| fountain HD | fits after a material pass |

### 4.2 Against the new direction (`hd_neutral_stage.jpg`: HD, full maps, neutral stage, quiet light, no toy assets)

Shown as generated, with no matte pass. The question is how far each model is from a believable, adult,
naturalistic-stylised asset.

| asset | distance from the new direction | what would move it |
|---|---|---|
| tortoise (all) | **far**: cartoon eyes, a head too large, smooth clay skin. The text variant stands like a person | a new prompt in real-animal vocabulary (8.1); image-to-3D from a real tortoise photograph or a naturalistic painting; HD only |
| rooster | **far**: chibi body, a crest like a toy, glossy | a new prompt; or do not use (not in the new street list) |
| cat | **medium-far**: the loaf silhouette is believable, but the face is a cartoon (closed-eye arcs, a pink nose button) | a new prompt ("real domestic tabby, natural proportions"); `texture_quality detailed` for the fur pattern |
| donkey | **far**: big head, cartoon muzzle, plasticine bumps | a new prompt; image-to-3D from a photograph |
| chimney house | **wrong**: plasticine cone with a cartoon door. Also too big for one texture (2.4) | do not generate whole landforms or buildings; build the tuff forms in code with tiling materials and use Tripo only for the door, the window frame and the steps |
| fountain | **closest**: the form is a believable Ottoman-style wall fountain (pointed arch, basin, brass spout, cup on a chain) and the brass and marble respond well. The surface is lumpy like icing, and it has no back wall to stand against | a new prompt with "carved marble, sharp chisel edges, weathered, lime-washed wall behind"; `texture_quality detailed` |

In plain words: **nothing in this set is usable for the new direction as is, and the ingest cannot fix it**,
because the distance is in proportion and surface design, not in triangles or maps. Only the prompt or the input
image can change it. The technical quality of HD output is good enough to build on.

### 4.3 HD vs Smart Mesh

- **At the game camera** they are equally readable, and none of the differences between them shows.
- **Smart Mesh is not a reduction of the HD model.** It is a separate generation with its own design: the rooster
  low-poly has a dark sickle tail, while the HD one has an orange fan. It costs the same kind of call.
- Smart Mesh files arrive as **open, multi-shell meshes with fragmented UVs** and higher gloss (2.2).
- **HD plus our own decimation is as good or better at the same budget.** The HD rooster and HD cat decimated by the
  ingest to 3,920 triangles keep a silhouette IoU of 0.98-0.99 (mean deviation 0.5-1.1 mm at true size),
  stay watertight, and keep usable UVs. The Smart Mesh versions at the same budget gain nothing visible.
- **In a close shot, Smart Mesh loses** the shell's height and scute relief on the tortoise, the smeared detail on
  the chimney (which turns blobby), and the carved relief on the fountain.
- **Recommendation: always HD.** With the new budgets (creature 40k, building 200k) decimation is light or not
  needed at all.

## 5. The ingest

### 5.1 What exists

The kit team has written the production ingest, `pipeline/cozykit/ingest.py`. It covers decode, flatten, yaw,
decimate, size, pivot, vocabulary slots, texture re-encode, export, sidecar and validation, with `storybook`
and `cinematic` profiles. My `ingest.py` here is a **research prototype**. It does the same chain and adds the
measurements and the steps the kit does not have yet. Both reuse the kit's pure modules (`glb`, `sidecar`,
`validate`) and `materials.slot_material`. I did not modify the kit.

Steps in `ingest.py`, with the jobs in `ingest_jobs.json`:
1. Decode with Node (`unpack_meshopt.mjs`).
2. Import.
3. Turn the front to -Y with a per-file yaw from `intent.json`.
4. **Weld seam-split vertices**.
5. Scale to true size by height, by length, or by **shoulder height** (median top of the rear torso, for animals).
6. Measure, then decimate (collapse) to the budget.
7. Put the origin on the ground at the footprint centre (the V15 rule).
8. **Bake AO with Cycles** (Tripo's AO is empty).
9. Write the textures:
   - Factor-only files (`maps: factors`) get the base colour multiplied by the AO (strength 0.6), plus roughness
     and metallic **factors from the ORM's area-weighted means**. Faces whose ORM metal is above 0.5 split off into
     an **`opaque_metal` slot**.
   - Full-map files (`maps: full`) keep base colour, normal and ORM, with **the baked AO written into ORM red**.
     `texture_px` can be a list, which writes one file per size.
10. Export with the kit's settings, normalise, write the sidecar, run `cozykit.validate`.

### 5.2 Results (`ingested_overview.jpg`)

**Committed files** (`pipeline/_explore/tripo_eval/ingested/`, storybook profile): eight files, 169-528 KB, with
sidecars. **All pass `python -m cozykit.validate`**: 0 errors, 18 warnings. The warnings are the id prefix `tpo`
against the folder name, the preview path, and the size reasons on the two scenery pieces.
**Scratch files** (`/tmp/sunturn-tripo-eval2/ingested/`, cinematic profile, full maps at 2048 and 1024): fourteen
files, all valid.

| ingested id | source | tris in -> out | silhouette IoU front/side/top | deviation mm mean / p99 / max | UV islands in -> out | texel spread p90/p10 in -> out | slots and factors | base px | KB |
|---|---|---|---|---|---|---|---|---|---|
| tpo_tortoise_a | tortoise image | 47,826 -> 3,920 | 0.991/0.987/0.992 | 0.31/0.94/1.43 | 97 -> 125 | 1.86 -> 2.10 | opaque r0.594 | 512 | 168.5 |
| tpo_rooster_a | rooster Smart Mesh | 4,478 -> 3,920 | 0.999/0.998/0.999 | 0.1/0.55/0.8 | 74 -> 74 | 2.06 -> 2.07 | opaque r0.273 | 512 | 169.2 |
| tpo_rooster_b | rooster HD | 48,052 -> 3,920 | 0.980/0.985/0.982 | 1.12/2.89/4.18 | 109 -> 136 | 1.52 -> 1.82 | opaque r0.353 | 512 | 182.7 |
| tpo_cat_a | cat Smart Mesh | 4,230 -> 3,920 | 1.000/1.000/0.999 | 0.03/0.28/0.73 | 432 -> 422 | 1.09 -> 1.09 | opaque r0.948 | 512 | 219.4 |
| tpo_cat_b | cat HD | 48,422 -> 3,920 | 0.994/0.992/0.993 | 0.5/1.65/3.1 | 88 -> 119 | 1.38 -> 1.84 | opaque r0.593 | 512 | 172.2 |
| tpo_donkey_a | donkey HD | 48,126 -> 3,920 | 0.987/0.986/0.987 | 2.14/7.58/17.68 | 106 -> 125 | 2.05 -> 2.22 | opaque r0.703 | 512 | 171.0 |
| tpo_chimney_a | chimney HD | 47,782 -> 13,720 | 0.996/0.995/0.995 | 4.36/13.59/23.46 | 80 -> 96 | 1.52 -> 1.76 | opaque r0.777 | 1024 | 528.3 |
| tpo_fountain_a | fountain HD | 47,200 -> 10,780 | 0.997/0.993/0.996 | 0.66/2.43/7.49 | 120 -> 147 | 1.49 -> 1.84 | opaque r0.504 + opaque_metal r0.524 m1 | 1024 | 515.8 |
| tpc_* (7 HD files) | HD, cinematic | about 48k -> 39,200 (chimney kept at 47,782) | 0.994-1.000 | mean 0.01-0.24 | +1 to +5 | +0.01 to +0.06 | base + ORM (AO in R) + normal | 2048 / 1024 | 1,957-2,861 / 1,257-1,572 |

Time per file: 5-17 s for the storybook files, of which the AO bake at 512-1024 px is 3-13 s. For the cinematic
files it is 56-71 s, almost all of it the AO bake at 2048 px with 24 samples on 2 threads.

### 5.3 What the ingest costs in quality, and what it could not do

- **Decimation, 48k to 4k:** the silhouette is kept (IoU 0.98-0.99; worst is the HD rooster's tail plumes, mean
  1.1 mm at true size). The UVs get worse: 20-30 % more islands, because collapse tears some seams, and the
  texel-density spread rises from about 1.5 to about 1.8. The base colour stays mapped correctly (no swimming
  in the renders). The normal map is not valid on the decimated surface. Rebaking it from the HD mesh
  (selected-to-active bake) would be the correct step; **the ingest does not do this yet.**
- **Decimation, 48k to 39k** (cinematic budgets): free (IoU above 0.997, deviation under 0.25 mm).
- **Dropping the normal and ORM maps** (factor-only): this loses the brass (recovered by the metal slot), the fine
  relief on the donkey's skin and the fountain's carving in a close shot, and any variation of gloss inside a
  material. At the game camera, nothing visible.
- **AO bake:** it replaces what `delight` removed. It is visible as grounding in the close shots (tortoise,
  fountain basin). One problem: at 24 samples the baked AO is grainy, which makes the ORM JPEG the largest map
  (700-950 KB at 2048). A denoise or a blur after the bake, or more samples, would shrink it.
- **Could not do (no ingest can):** change proportions (the donkey's head, the tortoise's neck), remove things an
  image-to-3D model copied from its input (the tree and the crop marks on the chimney image variant), cut a
  model into parts, or bring the colour into a chapter palette. Re-colouring with a LUT or hue mapping in the
  ingest would be possible but was not tried. The two 1024 px scenery files stay above the storybook 400 KB
  guide, with a size reason.
- **Pitfalls found:**
  - Blender's glTF importer leaves objects in QUATERNION rotation mode, so setting `rotation_euler` silently
    does nothing. This cost me one round of renders.
  - The importer leaves the Principled roughness at **0.5** when an ORM map is linked.

### 5.4 Proposals for `cozykit/ingest.py`, measured here (the kit is not changed)

1. When the ORM map is dropped, take roughness and metallic from the ORM's means. Today the kit uses the BSDF
   default value, which is 0.5 for every Tripo file. The real means range from 0.27 to 0.95.
2. Do not export `occlusionTexture` from a Tripo ORM as it comes: its red channel is empty. Either bake AO into
   it (this prototype), or set `occlusion: false` for Tripo sources.
3. Weld before decimating. Tripo splits every seam, and on the Smart Mesh files welding halves the vertex count
   (cat 4,556 to 2,121, chimney 21,005 to 10,781).
4. Add `size.axis: "shoulder"` for quadrupeds.
5. Split metal faces into an `opaque_metal` slot in factor-only profiles.
6. Report silhouette IoU and deviation after decimation, so that a bad decimation fails loudly.
7. Optional: rebake the normal map from the source mesh when the decimation ratio is below about 0.5.

## 6. Image-to-3D: what the two image variants teach

- From a blurry 190 px crop, the tortoise came out **closest to our own design**, closer than a precise text
  prompt got. Image-to-3D follows the picture's proportions, colours and accessories almost literally.
- The same literalness is the danger. The chimney image variant **reproduced everything in the crop**: depth-of-field
  blur as soft geometry, dusk light baked into the colour, the tree that stood in front of the spire, small
  mushrooms, a fence post, and even the white corner brackets of the crop as geometry. That is 8 shells, one of
  them the tree.
- **Recipe that follows:**
  - Give image-to-3D a **clean, sharp, single object**: plain mid-grey background, even neutral light, no depth
    of field, a three-quarter view, about 1024 px or more, and nothing in front of the object.
  - For the new direction the reference must itself be naturalistic. We have no text-to-image tool in Tripo, and
    our code-built assets are stylised. So the inputs have to be concept paintings made for us, the owner's own
    photographs, or public-domain photographs. Never another game's art.
  - For important objects use `tripo_multiview_to_model` with front, side and back views of the same design. Or
    let `tripo_generate_multiview_images` make the side views from our single front image, check them, and then
    generate. That fixes the "what is behind" guesses.
  - Keep `delight: true` and still expect the input's light to leak into the colour.
  - The old step 5 (reference renders of our toy fairy chimney and cat) was dropped by the director, because those
    designs are retired.

## 7. Recipe per asset class (new direction, cinematic profile)

| class | use? | how | why |
|---|---|---|---|
| animals and creatures (not heroes) | **use with care** | HD v3.1, face limit 50k, standard texture (detailed only for animals seen close); prompt in real-animal vocabulary; image-to-3D from a photograph where proportions matter; ingest full maps at 1024 (2048 only if seen at under 3 m); then try `tripo_rig_model` (quadruped) since characters are now skinned | geometry and UVs are clean; the design drifts cartoonish unless the input is naturalistic |
| small props and clutter (pots, cups, tools, lanterns, astrolabe) | **use** | HD, face limit 20-30k, standard texture; ingest to 1024 full maps (512 for scatter); keep the metal split if ever factor-only | the best ratio of result to effort; brass and terracotta come out believable; texel density is plentiful |
| rocks and landforms | **do not use** for landforms and big rock faces; use for single boulders and stones up to about 2 m | landforms built in code with tiling materials and decals | one 2048 texture on 9 m gives 118 px/m, half of what 4K needs on the close layer; no tiling, no layer blending, no control of the cut |
| buildings | **do not use whole; use for pieces** (a door, a bay window, a bracket, a lantern, a carved fountain) | HD per piece, prompted as a single object in front of nothing; the building massing comes from code | texel density; modularity; lit windows need `emit_*` slots that Tripo does not give; whole buildings come out as one sculpted lump (the chimney) |
| hero characters (the woman, the tortoise as companion) | **base mesh only** | multiview-to-model from our own concept turnarounds in A-pose, HD, detailed texture; then retopology, a rig and a hand pass; try `tripo_rig_model` (biped) as a first rig | faces and hands need control that a generator does not give; the result must survive close shots |

## 8. Second test set: prompt plan for the new direction

> **Overtaken while I worked.** The PC helper generated set 2 from the director's brief for the same ten
> assets: 10 HD calls, 1 rig, 2 retargets and 2 exports (`pipeline/_explore/tripo_test2/`). Section 8b evaluates
> it. The plan below is kept for the *next* round. Its prompts differ from set 2 in the points where set 2 missed:
> - the tortoise's strap and candle lantern;
> - the four-pane lantern with real glass;
> - a facade only;
> - an old massive trunk with no leaves;
> - empty sign panels;
> - an A-pose with 30 degrees of arm.
>
> It also asks for `texture_quality: detailed` only on assets seen close.

A pre-dawn Anatolian town street and its people. All calls use `tripo_text_to_model`, `family: hd`,
`model_version: v3.1-20260211`, `texture: true`, `pbr: true`, `delight: true`, `quad: false`. Prompts are
generic, with no names. They describe one object, the real material and its wear. Every prompt ends with the same
suffix, and every call uses the same negative prompt:

- **Suffix S:** "Naturalistic proportions, real materials with honest wear and age, subtle painterly
  simplification of surfaces, muted earthy colours, a single object, no ground plane, neutral even lighting."
- **Negative N:** "cartoon, chibi, cute, toy, plastic, clay, plasticine, glossy, big eyes, oversized head,
  stylized proportions, miniature, diorama, saturated colours, baked shadows, harsh lighting, ground plane, base
  plate, multiple objects, text, logo."

Why this vocabulary: every word of the first set's suffix ("stylized, hand-painted, storybook diorama
miniature, chunky rounded forms, thick proportions") shows in the results. Tripo follows style words strongly,
so these are replaced with material and age words, and the cartoon traits we got are named in the negative
prompt.

| # | asset | prompt (then S) | face limit | texture quality | why |
|---|---|---|---|---|---|
| 1 | old tortoise | "An old Greek spur-thighed tortoise, about 30 cm long, a real animal: high domed carapace with worn, faded growth rings on each scute, scratched and chipped edges, dry scaly grey-olive legs with blunt claws, small wrinkled head with heavy eyelids, slightly lifted as it walks. A narrow old leather strap around the shell holds a small brass candle lantern with a glass chimney on top of the shell." | 60,000 | detailed | companion seen close; real-animal anatomy is what the first set lacked |
| 2 | woman, about 30 | "A woman of about thirty in practical travelling clothes: long dark wool coat, knee length, worn at the cuffs; a plain knitted scarf; a woollen skirt over sturdy leather boots; a canvas satchel on a long strap across the body; dark hair tied back. Realistic adult proportions, about seven and a half heads tall, standing in a relaxed A-pose with arms 30 degrees from the body, palms in, facing forward, for rigging." | 80,000 | detailed | a base mesh for a skinned character; the A-pose is required by `tripo_rig_model`; the face will be redone |
| 3 | stone house front | "The front of an old two-storey Aegean town house: lime-washed rubble stone ground floor with a heavy wooden door in a stone arch; a projecting upper-floor bay window of grey weathered timber with small-paned windows and carved brackets underneath; terracotta tile roof edge; worn plaster patches, rain streaks and a mended crack. Facade only, about 7 m tall." | 150,000 | detailed | the test of whether Tripo can make a usable facade piece; expected to need a split into pieces |
| 4 | street lantern on a bracket | "A cast-iron street lantern on a curled wrought-iron wall bracket: a four-sided lantern with a real clear glass chimney inside, a small oil burner, a pointed iron cap with a ring, rust at the joints, old black paint worn to brown on the edges. About 60 cm tall plus the bracket." | 30,000 | standard | a light source needs an `emit_lamp` / `glass` split afterwards; this tests how Tripo models glass |
| 5 | workshop door with sign | "An old wooden workshop door, double leaf, grey weathered planks with iron strap hinges and a big iron lock plate; above it a hand-painted wooden shop sign with a simple clock face and an empty panel for lettering, the paint cracked and faded. About 2.4 m tall with the sign." | 40,000 | detailed | the sign's lettering must stay empty (we paint the Turkish text); tests flat painted detail |
| 6 | street cat | "A real lean street cat, grey-brown tabby, sitting upright with the tail around its feet, alert ears, natural proportions, short slightly rough fur, a nick in one ear." | 50,000 | detailed | a direct comparison with test set 1's cat |
| 7 | brass astrolabe | "An antique brass astrolabe about 15 cm across: an engraved plate with a fine pierced star map rete, a sighting rule on the back, a suspension ring, worn brass with darker patina in the engraved lines and bright wear on the edges." | 40,000 | detailed | fine pierced metal tests the limit of geometry versus texture; a hero prop seen in the hand |
| 8 | plane tree trunk | "The lower trunk of a very old oriental plane tree, about 4 m tall and 1.6 m across at the base: patchy peeling bark in grey, olive and cream, a wide buttressed base with roots entering the ground, cut off cleanly above the first big fork." | 80,000 | standard | trunks are hard in code; the canopy stays code-built (cards); checks scale and texel density |
| 9 | stone fountain | "An old Ottoman street wall fountain of weathered marble, about 2.2 m tall, set into a short section of lime-washed stone wall: a pointed arch niche with simple carved border, a brass spout, a deep stone basin worn smooth at the rim, a brass cup on a chain, water stains and a little moss at the base." | 60,000 | detailed | the first set's best result, re-prompted for the new direction and with its wall included |
| 10 | terracotta pots with flowers | "A group of three old terracotta pots of different sizes, chipped rims, white lime deposits and dark damp stains, planted with four-o'clock flowers (Mirabilis jalapa): bushy plants with small trumpet flowers in magenta and yellow, closed for the night." | 40,000 | standard | foliage is the generator's weak point; this checks whether the plants can be used or must be replaced by our cards |

**Calls:** 10 text-to-model calls. On top of those, as a second step after looking at the results:
- up to 3 `tripo_image_to_model` calls (tortoise, cat, fountain) if the owner supplies his own photographs or
  public-domain references;
- 2 `tripo_rig_model` tests (the woman as biped, the tortoise as quadruped);
- possibly 1 `tripo_multiview_to_model` for the woman from a concept turnaround, if one exists.

**About 13-16 calls in total.** The `detailed` texture quality costs more credits per call, and the MCP cannot report
credits. Count calls, and read the real figure in the Tripo account's credit history.

## 8b. Set 2 (new direction), measured and seen

Picture: `previews/_explore/tripo_eval/set2_neutral_stage.jpg`. Every model is as generated (full maps, no
ingest) at true size on a neutral stage, with a lime-washed stand-in wall, quiet pre-dawn light, the game camera
and closer shots, and night with one warm light in the wall lantern. Facing: all ten face +X
(`set2_facing_as_delivered.jpg`). All are HD v3.1, standard 2K textures.

| file | tris | verts (welded) | shells | holes | UV islands (<4) | UV used | true size m (w x d x h) | px/m at 2048 (p10-p90) | rough mean | metal area | AO mean |
|---|---|---|---|---|---|---|---|---|---|---|---|
| v2_astrolabe | 47,916 | 30,088 (23,870) | 1 | 0 | 340 (24) | 59 % | 0.07 x 0.18 x 0.22 | 5188 (3688-6301) | 0.751 | 5.2 % | 0.997 |
| v2_flower_pots | 38,646 | 28,800 (19,049) | 5 | 0 | 1027 (77) | 52 % | 0.34 x 0.69 x 0.70 | 916 (650-1321) | 0.909 | 0.0 % | 0.998 |
| v2_fountain | 58,452 | 33,544 (29,226) | 1 | 0 | 144 (17) | 63 % | 0.53 x 0.88 x 2.00 | 682 (584-796) | 0.815 | 2.1 % | 0.998 |
| v2_house_front | 88,954 | 54,833 (44,425) | 1 | 0 | 730 (83) | 50 % | 5.46 x 6.35 x 7.00 | 93 (76-115) | 0.823 | 0.0 % | 0.997 |
| v2_plane_tree | 93,616 | 65,120 (46,682) | 2 | 0 | 1583 (27) | 48 % | 7.00 x 6.13 x 9.00 | 127 (95-187) | 0.577 | 0.0 % | 0.997 |
| v2_street_cat | 49,704 | 27,774 (24,850) | 1 | 0 | 102 (11) | 67 % | 0.18 x 0.23 x 0.32 | 3762 (2799-4545) | 0.829 | 0.0 % | 0.998 |
| v2_tortoise | 57,180 | 33,602 (28,522) | 1 | 0 | 226 (14) | 64 % | 0.30 x 0.20 x 0.25 | 3482 (2763-4311) | 0.592 | 4.0 % | 0.998 |
| v2_wall_lantern | 38,666 | 24,146 (19,247) | 2 | 0 | 239 (5) | 59 % | 0.65 x 0.60 x 0.90 | 1661 (1140-1977) | 0.564 | 3.5 % | 0.998 |
| v2_woman | 77,334 | 43,427 (38,659) | 1 | 0 | 131 (11) | 63 % | 0.42 x 1.26 x 1.68 | 901 (703-1240) | 0.902 | 0.0 % | 0.998 |
| v2_workshop_door | 56,250 | 32,490 (28,125) | 1 | 0 | 161 (19) | 62 % | 0.64 x 1.51 x 2.60 | 446 (331-564) | 0.876 | 0.1 % | 0.999 |

What I see and measure:
- **The prompt vocabulary did what section 4.2 predicted.** All ten read as real, adult, used things under our
  light. The woman at 1.68 m beside a 2.6 m door and a 7 m house reads as a person in a street, not a toy. At
  night the single warm lantern carries the scene. Roughness is now matte and believable (0.75-0.91 on most).
- **The same technical traits as set 1:**
  - Watertight single shells. The pots have 5 shells; the lantern and the tree have 2.
  - The AO channel is empty (0.997-0.999), so the AO bake of the ingest is still needed.
  - Facing is consistent this time (+X).
- **Glass is not glass.** The door's glazing is painted as opaque off-white panels with stray dark streaks, and
  the hurricane lamp's globe is a crumpled opaque white mesh. Every glazed object needs a `glass` slot made in the
  ingest (a face selection or UV region), or a separate glass part built in code.
- **Organic and thin things are weak.** Set 2's flower pots and plane tree have 1,027 and 1,583 UV islands; the tree
  is thin, with solid leaf clumps. The cat has shard-like fur (the helper's note) and geometric whiskers. Trees,
  foliage and fur stay with code: cards, grooming, our shaders.
- **Big things lack texels.** The house is 93 px/m at 2048, against about 235 px/m needed at 4K for the close
  layer (y = 5 m). The tree is 127 px/m. That confirms 2.2 and section 7: build massing in code with tiling
  materials, and use Tripo for the pieces.
- **The woman** is single-shell, 77k triangles, with a realistic face and clothes. Her arms are near horizontal (a
  T-pose rather than the A-pose asked for). The helper's rig (`rigged.glb`) uses the UE5 mannequin naming:
  promising as a base. I did not ingest or render the rigged file.
- **Usable as they are, after ingest** (scale, pivot, AO, glass split): the fountain, the workshop door (but its
  sign carries a clock with Roman numerals and needs a repaint if the sign must be ours), the tortoise (with the
  wrong lamp and no strap), and the flower pots as background. **Not usable:** the plane tree. **Base only:** the
  woman, and the house front once it is cut down to a facade.

## 9. What must be checked in the real engine

- Normal maps: Tripo's are OpenGL (+Y). Check that Epic's importer flips them for Unreal (DirectX) or that the
  material handles it. Also check the visual cost of JPEG normal maps (q92, 4:4:4) against PNG.
- `occlusionTexture` sharing the ORM image: does the stock imported material use it alongside Lumen's own AO, or
  does it darken twice?
- Nanite on these meshes (40-50k triangles, split seams): enable it and compare memory and draw time. With Nanite,
  decimating the HD files may be unnecessary.
- Scale and facing after import: one known asset per class with a measured bounding box (the calibration chapter).
- Texel density on the close layer at 4K: the 9 m chimney at 2048 px, 118 px/m against about 210 needed.
- Texture streaming and memory with 2048 base + ORM + normal on every prop (about 1.3-2.9 MB per asset on disk).
- Glass and emissive: Tripo gives no `glass` or `emit_*` slots. The lanterns' glass chimneys need a split in the
  ingest (by UV region or a face selection) before they can glow.
- Unchecked: skinning via `tripo_rig_model`. No rigged file has been generated yet.

## 10. Files

Scripts (all in `pipeline/_explore/tripo_eval/`; Python with `/opt/sunturn/venv/bin/python -I`):
- `unpack_meshopt.mjs`: decodes meshopt and quantization. It is batch-capable, loads its packages from
  `/tmp/sunturn-tripo-tools` by absolute path (so it can stay in the repository), and prints the facts per file.
- `measure.py`: the table of 2.1, plus UV-over-base-colour and map strips.
- `tcommon.py`: import, facing, true size (including shoulder height), material looks.
- `intent.json`: per-file facing and true size.
- `orient.py`, `facing_check.py`: facing sheets.
- `lookdev.py`: map-contribution strips.
- `scene_eval.py`: the style-B diorama jobs; `sheets.py`: per-asset sheets.
- `stage_eval.py`: the neutral stage for the new direction (set 1, re-imported contract files).
- `stage2_eval.py`: set 2 on the same stage, with a wall.
- `ingest.py` + `ingest_jobs.json`: the prototype ingest.
- `make_previews.py`: the composites.
- `side_by_side.py`: the director's first script; superseded by `scene_eval.py` and `tcommon.py`.

Pictures (`previews/_explore/tripo_eval/`): `set2_neutral_stage.jpg`, `set2_facing_as_delivered.jpg`, `hd_neutral_stage.jpg`, `overview_game_camera.jpg`,
`ingested_overview.jpg`, `night_practicals.jpg`, `<asset>_sheet.jpg` (5), `maps_lookdev_a.jpg`,
`maps_lookdev_b.jpg`, `facing_as_delivered.jpg`, plus the director's earlier `tortoise_*.jpg`.

Data: `ingested/*.glb` + `*.asset.json` (8 files, 1.9 MB in total). In scratch: `/tmp/sunturn-tripo-eval2/meas/*.json`
(every measurement), `ingest_report.json` (every ingest), and `ingested/tpc_*.glb` (14 cinematic files).
