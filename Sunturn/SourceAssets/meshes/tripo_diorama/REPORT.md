**Sahibine:** Beş ülkenin "yaşayan diorama" hero binası Tripo ile üretildi, tam ortadan (X = 0) ikiye bölündü ve
oyundaki `pk_dio_{ege,kap,jpn,prg,kzy}_L / _R` yuvalarına Tripo'nun kendi 2K PBR malzemeleriyle yerleştirildi. İlk
teslimi bağımsız bir denetim inceledi (5 inceleyici, her bulguyu ikinci bir okuyucu yeniden doğruladı; 77 bulgu). Bulunan
kusurlar aynı öğleden sonra **yeni ücretli çağrı yapmadan** düzeltildi ve her bina Unreal'da (Lumen) altı hâlde,
ekran dışı yeniden çekildi; her kareye tek tek bakıldı: `verify/overview.jpg`.

- **Düzeltilenler:** açık hâlde odanın yanlarından arka plan görünüyordu (Ege, Kapadokya, Kyoto): kesik yüzlerin koyu
  paneli artık odanın yan duvarı. Kuzey kulübesinin sağ yarısının altında temel yoktu: temel artık binanın bastığı her
  yerin altında ve zeminin altında bitiyor (üstte görünmüyor). Ege'nin saati ovaldi: bina orantısı korunarak küçültüldü
  (Ege, Kyoto, Kuzey). Kapadokya'da kesik kapının ortasına alındı. Prag'ın arka çıkıntısı açılınca odanın dişlilerine
  giriyordu: kesildi. Üreticinin kendi yüzey gölgelemesi (normaller) artık korunuyor.
- **Doğrulama:** 30 kare (bina başına: kapalı, aralık, içeri, aralık + kamera 4,5 m batıda, aralık + kamera 4,5 m
  doğuda, bölümdeki **ikinci yerleşim** kapalı) ve sayısal denetim (`_tools/check_halves.py`): kapalıyken hiçbir
  oyun kamerası kesik paneli görmüyor; açıkken odanın içinden arka plan görünmüyor.
- **Ücretli çağrı: 6 / 10** (hepsi tek tek). Tripo Studio geçmişinde **30 Kasım 2026, 12:54–13:07 (Türkiye saati)**
  arasındaki **3 "metinden model"** işleminin kredisine bakın: Prag ve Kapadokya başarılı; Kyoto Tripo'nun faturalama
  adımında takıldı, model gelmedi, 30 dakika sonra kendiliğinden düştü. Kyoto, Kuzey ve Ege sizin API anahtarınızla
  **13:51–13:59** arasında üretildi: **3 × 20 = 60 kredi**.
- **Para:** API cüzdanı 13:48'de **8.885**, son çağrımdan sonra 13:59'da **7.700** kullanılabilir (+200 bloke)
  gösteriyordu. Bu 12 dakikada çıkan 1.185 kredinin **60'ı bu turun**; kalan **~1.125 krediyi aynı anda başka biri
  harcadı** (o sırada hesapta 41 görev vardı, 22'si metinden model, 2'si rig, 2'si retarget). Kim olduğunu
  doğrulayamadım; sizin başka bir aracınız değilse anahtarı hemen Tripo panelinden yenileyin. Studio aracı kredi
  göstermiyor.
- **Sizin kararınız (zevk ve para):**
  1. **Ölçek:** Kapadokya'nın kapısı 1,08 m, Prag'ın kapı kanadı 0,93 m, Kyoto'nunki 1,45 m: kahramandan alçak, bir
     "pop-up diorama" minyatürü gibi. Ege (1,85 m) ve Kuzey (2,1 m) insan ölçeğinde. İnsan ölçeğinde kapı ancak yeni
     üretimle olur (ücretli).
  2. **Kapadokya oransız:** koni yuvaya sığsın diye yüksekliği ×0,83, derinliği ×0,64; kapı ve pencere kemerleri %17
     basık. Düzeltmek yeni üretim ister (ücretli).
  3. **Dokular 2K:** yakın kamerada hafif yumuşak olabilir (hesapla tahmin; 900 satırlık karelerde görünmüyor). 4K
     geçişi ek ücretli çağrı demek (4 hak kaldı).
  4. **Pencereler ışık vermiyor:** eski kod-yapımı binalarda pencereler yanıyordu; yenilerinde yok (en çok IV ve V'te
     fark edilir). İstenirse ücretsiz eklenebilir.
  5. **Altın dikiş şeridi** Ege'nin saatinin ve kapıların ortasından geçiyor; isterseniz cephede inceltilir.
- **Ölçü sapmaları:** zemin eteği emirdeki −2,2 m yerine **−3,2 m** (kamera yürüyüş yolunun 2,5–3 m altını görüyor;
  −2,2 m'de binalar kanalın ve fiyordun üstünde havada kalırdı). Yükseklik 5,6 m yerine **5,6–6,0 m**; genişlik
  saçak ve çiçeklerle **5,3–5,8 m**.
- **Sahne yerleşimi (bu turun dosyası değil, bölümleri dizen yapmalı):** her bina bölümde **iki yerde** duruyor.
  Bölüm I'in ikinci yerinde bir selvi evin sağ duvarından ve çatısından çıkıyor; III'te eski kırmızı kapı (torii) ve
  akçaağaç binanın önünde, sedir ve bambu açılınca içinde; V'te çam açılan sol yarının içinde. Ayrıntı aşağıda.
- **Dikkat (editör):** Unreal editörünü normal yoldan **her** açışınızda projenin kendi kurulumu yuvaları eski
  binalara çevirir (ve odaları, öteki sahne parçalarını yalın içe aktarmaya). Unreal kapalıyken bu klasörde:
  `python -I _tools\use_hero_buildings.py` (klasör: `C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_diorama`). Geri
  almak isterseniz: `python -I _tools\restore_standins.py`. **Her `Paketle.bat` öncesi** `--check` ile bakın.
- **Masaüstündeki oyun (`GUNDONDU.bat`) yeni binalarla yeniden paketlendi** (30 Kasım 20:29, sürüm
  `0.1.0+71d44e8.dirty`, `C:\Sunturn\Oyun`). Paketteki oyun manifesti projeninkiyle birebir aynı ve paket on yarının
  hepsini içeriyor; paketlenmiş oyunu ben açmadım. Paketleme sonundaki "bazı dosyalar pişirilmemiş olabilir" uyarısı
  sahte: aynı uyarı 11:45'teki pakette de vardı (kontrol betiği motorun yeni pişirme deposunu göremiyor). (İlk
  teslimin çekimleri editörden açılan oyunun kayıt dosyasını bölüm IV'e getirdi; orada başlık ekranı "DEVAM ET
  (Prag)" diyorsa `Saved\SunturnProgress.json` dosyasını silin.)
- **Yapılmadı:** `pk_dio_*_in` iç odaları hâlâ kod-yapımı; parça ayırma (segmentation); git'e hiçbir şey
  işlenmedi ve klasörün ikinci kopyası yok; `HANDOFF.md` girdisi (yönetmenin işi). `r3_e` karakterine ve iskeletine
  dokunulmadı.
- **API anahtarı:** 27 dakika boyunca depo dışında geçici bir dosyada tutuldu ve silindi; bu klasörde, kayıtlarda ve
  betiklerde yok. Sohbet kaydında düz metin olarak duruyor: **yenilemenizi öneririm.** (Bilginize: kullanıcı
  klasörünüzde bu turdan önce yazılmış bir Tripo anahtar dosyası da var, `.tripo\config.json`; açılmadı.)
- **Kalıcı notlar:** bu oturum kullanıcı profilinizin altına (proje dışında) iki kısa not yazdı (Türkçe yanıt, Tripo
  kredisinin nerede okunduğu); isterseniz silebilirsiniz.

*(English: five generated hero buildings, each cut at X = 0 into `pk_dio_<cc>_L / _R` and imported with the
generator's own 2K PBR materials. An independent review of the first delivery (77 findings, each re-checked) led to a
second split the same afternoon with corrected tools and no new paid call: the cut panels now wall the room's open
sides, the foundation stands under everything and ends below ground, too-tall buildings shrink as a whole, the
generator's normals are kept. Verified in Unreal (Lumen), off-screen, in six states per building (30 stills,
`verify/overview.jpg`) and by `_tools/check_halves.py`. Six of ten paid calls; 60 credits through the API; ~1,125
credits left the same API wallet during the round through someone else, not identified. A normal editor start points
the slots back at the stand-ins; `_tools/use_hero_buildings.py` undoes that. The owner's copy of the game
(`C:\Sunturn\Oyun`) was packaged again with the new buildings (20:29). Not done: the interior rooms, any git commit.
The `r3_e` character was not touched.)*

# Living-diorama hero buildings (PC report, 2026-11-30)

- **Order:** the owner's pasted order "4. TRIPO STUDIO MCP EMRİ (YAŞAYAN DİORAMA HERO BİNALARI)", 2026-11-30.
- **Every call, parameter, prompt, measurement, file hash and correction:** `manifest.json` (this folder).
- **Ledger:** `docs/legal/GENERATIONS.md` §7.

## What is in this folder

| Path | What |
|---|---|
| `pk_dio_<cc>_L.glb`, `pk_dio_<cc>_R.glb` | the ten halves the game uses (5.4–6.8 MB each; three material slots: the generator's PBR, the foundation, the cut panel and strip) |
| `_raw/pk_dio_<cc>/.pk_dio_<cc>_tripo_raw.glb` | the five downloads exactly as the generator delivered them (3.7–7.3 MB); the leading dot keeps the project's editor setup from importing them |
| `_cfg/` | the request texts (`prompts.json`, `prompts_final.json`, `prompts_api.json`) and one fit file per building (`pk_dio_<cc>.json`) |
| `_tools/` | the scripts (see `manifest.json` `tools`) |
| `_work/` | split reports, the cut-panel, foundation and footprint pictures, `halves_check.json`, `ue_import_result.json`, the backup of the ten slot entries the import replaced (`gen_manifest_before_tripo_diorama.json`), a full copy of the game manifest before the round (`gen_manifest_full_backup_20261130_125453.json`) and an older patch of the call log (`patch_calls_all.json`, superseded by `manifest.json`) |
| `verify/` | thirty in-engine stills and `overview.jpg` |

The whole folder is 106 MB in 111 files; no file is over 8 MB (the largest is 7.3 MB).

## The six paid calls

| # | via | building | task id | submitted (UTC) | result | credits |
|---|---|---|---|---|---|---|
| 1 | Studio MCP `tripo_text_to_model` | `pk_dio_prg` | `01a22be0-d0aa-7d90-ba15-791a729f2e4c` | 09:54:43 | model | not reported (reference rule 30) |
| 2 | Studio MCP `tripo_text_to_model` | `pk_dio_kap` | `01a22be8-c737-7296-8638-6daac12b768c` | 10:03:25 | model | not reported (reference rule 30) |
| 3 | Studio MCP `tripo_text_to_model` | `pk_dio_jpn` | `01a22beb-fb32-7d76-8a03-6e27b3b6717b` | 10:06:55 | **no model**: the submit answered "submission unknown" (billing service error), the task stayed in "admitting" and expired at 10:36:57 without running | unknown (the task never ran) |
| 4 | OpenAPI v3 `text-to-model` | `pk_dio_jpn` | `29cd22b0-7749-4c15-aa7c-091d1c5caa5a` | 10:51:21 | model | 20 |
| 5 | OpenAPI v3 `text-to-model` | `pk_dio_kzy` | `b6aa2aa4-110d-4817-8918-a7efb12bde6f` | 10:54:45 | model | 20 |
| 6 | OpenAPI v3 `text-to-model` | `pk_dio_ege` | `00ebe301-78a3-4356-b575-da3fe32195a8` | 10:57:09 | model | 20 |

Calls 1–3 (Studio): model `v3.1-20260211`, family `hd`, texture and PBR on, texture quality standard (2048 px),
de-lighting on, triangles, face limit 120,000, texts of `_cfg/prompts_final.json` (call 3's request is kept in
`manifest.json` `paid_calls[2].request`). Calls 4–6 (OpenAPI): the platform's standard text-to-model request with the
same model, texture, PBR and face limit, no family; the OpenAPI takes at most 1,024 characters of prompt and 255 of
negative prompt, so the texts were shortened (`_cfg/prompts_api.json`): the negative texts lost "numerals, signage
lettering, calligraphy, name plaque, watermark, flag" (they keep "text, letters, numbers, logo") and the prompts lost
"plain finished side and back walls". No seed was sent. No request names the game, its owner, the town, a character
or a studio, and none asks for lettering. Call 3 was not repeated through the MCP: its outcome was unknown and a second
submit could have been charged twice; the owner was asked and answered with an API key. Reads (list, status,
download) are free and not counted.

The OpenAPI wallet, read nine times (`manifest.json` `preflight.api_wallet_readings`): 8,885 available at 10:48:06
UTC, 7,700 (+200 frozen) at 10:59:46. 60 credits of that drop are this round's; 1,125 were spent at the same time by
someone else using the same wallet (a usage listing at 10:49 showed 41 tasks since 10:16, 22 of them text-to-model,
all older than this round's first API call). Who it was is not established.

`sat_bakery_corner.glb` and `sat_house_neighbour.glb` were looked at first, as the order asked: both are code-built,
single-sided facade shells, not usable as a free-standing building that opens in the middle, so the Aegean house was
generated too. Before the paid calls the whole pipeline was tried for free on an older generated house (the "pilot";
`manifest.json` `pilot`); calls 2 and 3 went out before the first new building had been cut or imported.

## The five buildings

| id | chapter | what | call | width (m): wall block / overall | height (m) | scale x / y / z | door (m) | triangles L / R |
|---|---|---|---|---|---|---|---|---|
| `pk_dio_ege` | I · Saatli | Aegean watchmaker and bakery house: whitewash, blue shutters, tile roof, bougainvillea, a brass clock | 6 | 4.96 / 5.84 | 5.90 | 5.90 / 7.97 / 5.90 | 1.85 | 72,535 / 49,689 |
| `pk_dio_kap` | II · Kapadokya | fairy-chimney rock house: rose stone, arched door, dark cap | 2 | — / 5.30 | 6.00 | 7.45 / 4.78 / 6.18 | 1.08 | 57,291 / 50,695 |
| `pk_dio_jpn` | III · Kyoto | temple gatehouse: curved dark tile roof, weathered red posts, white screens | 4 (3 gave nothing) | 3.43 / 5.53 | 5.90 | 5.98 / 6.58 / 5.98 | 1.45 | 55,229 / 55,245 |
| `pk_dio_prg` | IV · Prag | canal palazzo: rose stucco, pointed arch windows, a flower balcony | 1 | 5.30 / 5.60 | 5.62 | 5.62 / 6.97 / 5.62 | 0.93 (portal 1.78) | 58,096 / 56,994 |
| `pk_dio_kzy` | V · Kuzey | fjord boathouse: red boards, steep snowy roof, white frames | 5 | 4.66 / 5.68 | 5.90 | 5.90 / 7.97 / 5.90 | 2.1 | 60,119 / 61,187 |

"Scale" is metres per unit of the generator's model along width / depth / height: equal width and height means the
facade keeps its proportions (four buildings); depth is stretched toward the slot's 2.95 m wall block and does not
show from the play camera. `pk_dio_kap` is not to scale: at the slot width the cone would be 7.2 m tall and 5.0 m
deep, so it is pressed to 6.00 m (×0.83) and 3.2 m (×0.64); its arches are 17 % squat. The order's numbers (about
5.3 m wide, about 5.6 m high, a ground skirt to −2.2 m) are recorded in `manifest.json` `order.ordered_numbers`. The
skirt goes to −3.2 m: from the play camera (2.30 m above the walkway, 25°, 18.9 m to the facade) the frame ends
2.30 − 18.9 × tan 12.5° ≈ 2.5 m below a level slot and about 3.1 m below the higher second slot. Heights stay inside
the frame, which ends 5.9–6.1 m above the walkway at the facade. Door heights are measured on the halves.

## From the generator to the slot

1. `_tools/split_tripo_diorama.py --config _cfg/pk_dio_<cc>.json` (Blender as a Python module, no window): turns the
   facade to the camera; scales the building to the slot (a building too tall for the frame is made smaller as a whole,
   so its facade keeps its proportions) and places it on the slot's pivot (seam X = 0, mid depth, ground Z = 0); adds a
   foundation under everything it stands on, from 1 cm below the ground down to −3.2 m; cuts at X = 0; covers each cut
   with a dark panel in a brass frame (rectangles laid over the true cross-section: a cover, the half is not
   watertight) and carries the panel back to the room's depth wherever the closed building hides it, so that in the
   open pose the two panels are the side walls of the room `pk_dio_<cc>_in` (which has none); leaves hollows of open
   air (Prague's balcony) open; lays a thin gilded strip along the outer seam; writes the generator's own vertex
   normals back onto its surface; writes the halves. The generator's three textures pass through byte for byte. The
   foundation, the panel and the strip are code-built stand-ins around the generated building.
2. `_tools/collect_building.py pk_dio_<cc>` writes the building's facts into `manifest.json`;
   `_tools/check_halves.py` checks all ten halves (`_work/halves_check.json`).
3. `_tools/ue_silent.ps1 -Mode import`: Unreal's glTF import into `/Game/Sunturn/Gen/TripoDiorama/<slot>_<side>/`,
   checked as a whole first and done as one transaction per building: no collision, Nanite off, normal and ORM pictures
   set as data, the right half sharing the left half's materials, the triangle count checked against the GLB (1 %),
   and the ten entries `meshes.pk_dio_<cc>_L / _R` of `Content/Sunturn/Data/gen_manifest.json` pointed at the new
   meshes (the old entries are kept in `_work/gen_manifest_before_tripo_diorama.json`).
4. `_tools/ue_silent.ps1 -Mode shot ...` for each still, `_tools/make_verify_sheet.py`, `_tools/collect_ue.py`.

Both Unreal steps follow the project's silent path (hidden, off-screen, no sound, a watchdog that ends the process if
a window shows): no window appeared in any run. Engine logs: `Saved/TripoDiorama/logs/`; the engine's earlier logs,
which a run would rotate away, are kept in `Saved/TripoDiorama/engine_logs_before/`; `Saved/SunturnProgress.json` is
put back after every still. The editor's own start-up self-test prints 17 "LogAutomationTest: Error: Condition
failed" lines in every editor run of the day, before anything of this round loads; no warning or error names these
meshes.

## What I saw in the engine (30 stills, 1600 × 900, Lumen)

- **Closed (first and second placement):** all five read as the building the order describes, in the hand-painted
  look, standing on the walkway on their foundation; the round clock, the door, the balcony, the snowy gable are
  where they belong. Nothing of the cut panel shows.
- **Parted and entered, also with the camera 4.5 m to either side:** the halves slide and swing as before; the dark
  panels close the room's sides, no backdrop shows beside the room; the fjord boathouse's right half stands on its
  foundation.
- **Scene dressing** (probe data written by other helpers, `Content/Sunturn/Data/probe_*.json` and
  `.render-scratch/generate_all_chapters.py`; not changed here; for whoever dresses the chapters):
  - chapter I, second placement (X 94.0): `pk_ege_cypress` [96.2, 0.14, 4.0] comes out through the house's right wall
    and above its roof (`verify/ege_ch1_closed_b.jpg`); the larger stand-in block used to hide it;
  - chapter III: `pk_jpn_torii_gate` [42.6, −0.46, 1.48] stands in front of the gatehouse, `pk_jpn_maple_tree`
    [46.2, −0.80, 4.2] over its right roof, `pk_jpn_cedar_tree` [39.0, −1.0, 4.4] inside the opened left half, a bamboo
    stalk of the grove [47.8, −2.2, 5.8] inside the room; at the second placement the maple [94.2, −0.20, 4.2];
  - chapter V: `pk_kzy_pine_tree` [39.2, −0.70, 4.8] in front of and inside the opened left half; at the second
    placement a pine [95.0, −0.25, 5.2] against the right eave.
- **The game's own seam glow** (`SunturnProbeDemo.cpp`, about lines 4270–4282) is a quad at a fixed 1.62 m in front of
  the slot's pivot, where the stand-ins' facade was. The new facades stand 0.3–1.1 m further back, so the pale pulsing
  streak floats in front of them and slides against the gilded strip as the camera moves. It is game code: the
  director's.
- The two verification switches open and enter the first placement only, so the second placement was checked closed.

## Open points

1. **The project's own editor setup undoes the slots.** `Content/Python/sunturn_setup` runs at every normal editor
   start (not when `SUNTURN_SETUP_DISABLE=1` is set, as these tools do, and not in `-game`). It builds
   `gen_manifest.json` from the files under `SourceAssets/meshes`, one id per file name, first file wins:
   `kit_scenery/pk_dio_<cc>_L.glb` (the stand-in) comes before this folder, so every such start points the ten slots
   back at (new copies of) the stand-ins and reports the ten halves as duplicate ids. Its import state (last written
   2026-11-29 21:27) does not know `kit_organic`, `kit_scenery`, `kit_world` or this folder either, so the same start
   re-points 57 other scenery ids (the five rooms `pk_dio_<cc>_in` among them) to plain imports; `use_hero_buildings.py` puts
   the ten slots right (and clears their duplicate-id lines), the rest needs the other helper's import scripts
   (`.render-scratch/import_scenery_plus.py` and its siblings). `Paketle.bat` packages whatever the manifest names
   and its check passes for stand-ins too: run `use_hero_buildings.py --check` before it. A lasting answer is the
   director's: retire the stand-in halves in `kit_scenery`, or teach the setup about this folder.
2. **`.render-scratch/import_scenery_plus.py`** (another helper's local script) would re-import the stand-ins over the
   slots; it now skips a slot whose path is under `/Game/Sunturn/Gen/TripoDiorama/` and whose asset exists, and logs
   it. Its text before that change is kept beside it as `import_scenery_plus.py.before_guard_fix_20261130`.
3. **The packaged game** (`Oyun/`, what `GUNDONDU.bat` starts) was packaged again with `Paketle.bat oyna` at
   2026-11-30 20:27–20:29 (Win64 Shipping, version `0.1.0+71d44e8.dirty`, the project's editor setup disabled for the
   run). Its `gen_manifest.json` is byte-identical to the project's (SHA-1 `65458755…`, the ten slots on
   `/Game/Sunturn/Gen/TripoDiorama/`), and the container index `Sunturn-Windows.utoc` lists all ten halves with
   their materials and textures; nothing of the pilot. The script's closing cook check reports all 493 string-loaded
   paths as "not cooked", the engine's own basic shapes included, exactly as it did for the 11:45 package: it looks
   for loose files under `Saved/Cooked/Windows`, while this engine's cook writes to its project store
   (`ue.projectstore`). The check needs updating (its owner's file, `tools/version.py`). The packaged game was not
   started after packaging.
4. **The interior rooms** `pk_dio_<cc>_in` (another helper's) are still the procedural ones: no side walls (the new
   panels stand in for them), the ceiling slab stands about 0.2 m above Prague's roofline, the base ends at −2.4 m
   above the foundations' −3.2 m, the room is drawn at full size from the first moment of the opening (it shows beside
   the cone and the gable for a fraction of a second), and their materials log "missing usage flag Nanite" in every
   open still.
5. **For the director:** an entry in `HANDOFF.md` (the slots now rest on git-ignored state, `gen_manifest.json` and
   `Content/Sunturn/Gen/TripoDiorama`; the editor hazard and its fix) and a second copy of this folder (it is on this
   PC only). `Sunturn/Build/Windows/FileOpenOrder/EditorOpenOrder.log`, written by another session's packaging run,
   holds user-profile paths and is untracked and not ignored: keep it out of a blanket `git add`.
6. **`Saved/SunturnProgress.json`:** the first delivery's stills (14:04–14:12) let the game rewrite it; it still says
   chapter IV, so a game started from the editor executable offers "DEVAM ET (Prag)" on its title screen. What it held
   before the round is not known. Delete it to start fresh; the second round's stills put it back after each run.
7. **Not through `pipeline/cozykit`:** the order asked for a stand-alone import like `import_scenery_plus.py`. Besides
   the game's own files under `Saved`, the tools write this folder, `Content/Sunturn/Gen/TripoDiorama`, the ten slot
   entries of the game manifest and `Saved/TripoDiorama`.

## Running it again

```powershell
cd C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_diorama
$py = 'C:\Sunturn\.render-venv\Scripts\python.exe'
& $py -I _tools\split_tripo_diorama.py --config _cfg\pk_dio_prg.json
& $py -I _tools\collect_building.py pk_dio_prg
& $py -I _tools\check_halves.py --only pk_dio_prg
.\_tools\ue_silent.ps1 -Mode import -Only pk_dio_prg
.\_tools\ue_silent.ps1 -Mode shot -Tag prg_ch4_parted -Probe probe_chapter4 -Extra '-SunturnPartDiorama' -NoHud -ResX 1600 -ResY 900
& $py -I _tools\make_verify_sheet.py
& $py -I _tools\collect_ue.py
& $py -I _tools\use_hero_buildings.py --check
```

Stills with the camera to the side add `-SunturnViewX=<metres>` to `-Extra` (for chapter IV's first building 39.1
and 48.1); the second placement is `-SunturnViewX=92.2` (chapter I: 94.0, chapter II: 92.4). `ue_silent.ps1`
ends with a line that starts with OK, FAILED or ABORT and a non-zero exit code for anything but a clean run.

`_tools/tripo_api.py` makes a **paid** call only with `submit <building> --paid`: it refuses past the cap of ten, for
a building that already has its download, or while a call's outcome is unknown, and writes the call into
`manifest.json` before it is sent. The key comes from the environment variable `TRIPO_API_KEY` (typed into the
terminal, never on a command line) or from a one-line file named in `TRIPO_API_KEY_FILE`; it is never printed.
`balance --save` and `usage --save` are free.
