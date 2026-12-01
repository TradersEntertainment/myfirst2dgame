# Ücretli üretimler arşivi / The archive of paid generations

*AD-32 (`paid-generation-archive`), feeds P02's ledger and the AI disclosure; must stand before any pruning of
`pipeline/_explore/` (P03, `docs/LFS_POLICY.md`). Written 2026-11-27 (night) by the technical director (m0-ship-proof).
Nothing was moved or deleted to make this file.*

## Türkçe özet

- **Tripo: 80 çağrı** (4 set). 68 dosya bu depoda ve git'te; **12 dosya yalnızca sizin PC'nizde** (`pipeline/_explore/lale_round1/_big/`,
  git'e alınmıyor): Lale'nin beş adayının (a, c, d, e, g) ilk modelleri ve iskeletli halleri, iki fener başı denemesi.
  **İndirme bağlantıları 28 Kasım 2026 akşamı (~20:30 UTC) sona eriyor.** PC'deki yardımcı bu klasörü bir sonraki turda
  ilk iş olarak güvenli bir yere kopyalamalı (`m0a_archive_pc_round.md` §0). Tripo Studio geçmişi de kopya tutar; yine de güvenmeyin.
- **ElevenLabs: 110 ses kimliği, 134 dosya** (müzik 11, ortam 23, döngü 11, efekt 65 kimlik / 89 dosya; manifeste göre). İşlenmiş dosyalar git'te. **Ham indirmeler
  kayboldu** (`/tmp/sunturn-audio/` makine yeniden başlayınca silindi); gerekirse ElevenLabs geçmişinden yeniden indirilir.
- **Tohum (seed):** hiçbir üretimde verilmedi; sunucu rastgele seçti. Aynı istem aynı modeli yeniden vermez.
- **Kalıcı kopya nerede tutulsun?** Karar yönetmenin; seçenekler ve maliyetleri §5'te. Öneri: sizin OneDrive'ınız +
  özel bir GitHub "release" (iki kopya, AD-60).
- **30 Kasım 2026 eki, yaşayan diorama hero binaları (§7):** 6 Tripo çağrısı (3'ü Studio aracıyla, 3'ü sizin API
  anahtarınızla; biri model vermedi), 5 bina. Dosyalar `Sunturn/SourceAssets/meshes/tripo_diorama/` altında, **yalnızca
  sizin PC'nizde; henüz git'te ve ikinci bir kopyada değil.** Kredi: API ile 3 × 20 = 60; Studio aracı kredi
  göstermiyor. Aynı öğleden sonra bağımsız bir denetimden sonra yarılar düzeltilmiş araçla yeniden üretildi (yeni
  ücretli çağrı yok). Bu ek yalnızca o turu kaydeder: yukarıdaki "80 çağrı" 27 Kasım'ın sayısıdır, 28–30 Kasım'daki
  öteki turlar bu dosyaya henüz yazılmadı.
- **1 Aralık 2026 eki, beş ülkenin kasabalıları (NPC, §8):** 5 Tripo çağrısı (Studio aracıyla, tek tek; hepsi ilk
  denemede tuttu, yedek çağrı yapılmadı), 5 figür. Dosyalar `Sunturn/SourceAssets/meshes/tripo_npcs/` altında, **yalnızca
  sizin PC'nizde; henüz git'te ve ikinci bir kopyada değil.** Studio aracı kredi göstermiyor (kural hesabıyla çağrı
  başına ~30).
- **1 Aralık 2026 öğleni, savaş prototipinin dört yaratığı (§9):** 4 Tripo çağrısı, 08:55–09:06 UTC (sizin saatinizle
  11:55–12:06). Kayıtlara göre 20'şer kredi, toplam 80; büyük olasılıkla API cüzdanından. Çağrıları kimin gönderdiği bu
  depoda kayıtlı değil; v1.0 emrinin Tripo izninin (yalnız beş kasabalı) dışında kaldılar ve yönetmenin isteğiyle aynı
  gün geriye dönük buraya işlendiler. 4 model: kül güvesi, pas çarkı böceği, duman kargası ve 05:17 Gölge Bekçisi. Ham
  dosyalar (~180 MB) `Sunturn/SourceAssets/meshes/tripo_enemies/_raw/` altında, **yalnızca sizin PC'nizde; git'e hiç
  girmeyecek** (`.gitignore`). Prototipin kodu metin olarak `docs/handoff/wip/combat_prototype_pc.patch` dosyasında.

## 1. What counts as a paid generation

Every call to an outside generator that costs credits or is covered by a paid plan: Tripo (text-to-model, rig, export),
ElevenLabs (music, sound generation). Our Blender code, synthesis and the core are not generations. Each row gives: what,
the provider's task id, model version, date, **where the file lives now**, whether it is in git. The full prompt and
negative prompt of every Tripo call are in the set's `manifest.json` (field `params.prompt_text` / `negative_prompt`);
ElevenLabs prompts are in `pipeline/audio/sounds.json` (`prompt`). **Seed:** none of the 80 Tripo calls passes a seed and
the ElevenLabs requests send none (`pipeline/audio/generate.py`): the server chose; a regeneration is a new asset.
**Plan:** Tripo — the owner's paid annual plan (tier unrecorded); ElevenLabs — Pro, inferred (`MUSIC_VERDICT.md` §2).
**Credits:** the Tripo MCP reports no cost or balance (every manifest says so); the spend is visible only in Tripo Studio's
history (lale_round1/REPORT.md gives the window: 2026-11-27 20:22–20:39 UTC, 37 calls). ElevenLabs: 29,606 credits in 107
requests (`audio__audio_elevenlabs.md`).

## 2. Tripo (80 calls, all 2026-11-27)

| Set | Calls | Files on this disk | Purpose | Report |
|---|---:|---:|---|---|
| `pipeline/_explore/tripo_test/` | 14 | 14 | style test, toy prompts (retired look) | `REPORT.md`, `docs/handoff/reports/tripo__evaluation.md` |
| `pipeline/_explore/tripo_test2/` | 15 | 12 (2 animation clips were never downloadable — storage path without signature; 1 FBX export saved under another name) | new direction | `REPORT.md` |
| `pipeline/_explore/tripo_test3/` | 14 | 13 (1 FBX export recorded with no file name; its file is `chr_lale/rigged_export.fbx`) | KF1 look-frame assets; **7 of them shipped** after ingest (`pipeline/assets/*/ingest/*.json`) | `REPORT.md` |
| `pipeline/_explore/lale_round1/` | 37 | 25 (+ **12 under `_big/` on the owner's PC only**, git-ignored) | Lale's eight candidates, pole heads, bags | `REPORT.md` |

Shipped Tripo-based meshes (ingested by `cozykit.ingest`, then decimated, re-textured, rigged by transfer):
`chr_lale` ← `tripo_test3/chr_lale/model.glb` (+ rig from `tripo_test2/v2_woman/rigged.glb`), `chr_lale_bag`, `chr_neighbour`,
`cmn_street_cat_loaf`, `cmn_tortoise`, `sat_shop_clock`, `sat_workshop_door` (sources named in each ingest JSON).

### Every call

### tripo_test (14 calls)

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | test_tortoise | text / text_to_model | `01a21df5-4540-7267-ad65-abf7a64bab75` | v3.1-20260211 hd | 2026-11-27T17:02:23 | `test_tortoise/text.glb` (4.0 MB) | yes | yes |
| 2 | test_tortoise | lowpoly / text_to_model | `01a21e07-8764-752b-a5b0-3b5272a7d62e` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:22:19 | `test_tortoise/lowpoly.glb` (3.1 MB) | yes | yes |
| 3 | test_tortoise | image / image_to_model | `01a21e0d-7f74-7068-9cf7-8a006c2bae3d` | v3.1-20260211 hd | 2026-11-27T17:28:50 | `test_tortoise/image.glb` (2.0 MB) | yes | yes |
| 4 | test_rooster | text / text_to_model | `01a21e07-b3cd-7570-87f6-200235f2f950` | v3.1-20260211 hd | 2026-11-27T17:22:31 | `test_rooster/text.glb` (2.8 MB) | yes | yes |
| 5 | test_rooster | lowpoly / text_to_model | `01a21e09-5b56-76b3-8099-9b54a44b55c1` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:24:19 | `test_rooster/lowpoly.glb` (1.8 MB) | yes | yes |
| 6 | test_cat_loaf | text / text_to_model | `01a21e09-8903-7ddd-89bb-456676b41e3c` | v3.1-20260211 hd | 2026-11-27T17:24:31 | `test_cat_loaf/text.glb` (2.6 MB) | yes | yes |
| 7 | test_cat_loaf | lowpoly / text_to_model | `01a21e09-b523-70f7-a231-5b47d86f5fc6` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:24:42 | `test_cat_loaf/lowpoly.glb` (2.6 MB) | yes | yes |
| 8 | test_donkey | text / text_to_model | `01a21e0b-a621-78a8-8fc8-77c35ee58385` | v3.1-20260211 hd | 2026-11-27T17:26:49 | `test_donkey/text.glb` (3.9 MB) | yes | yes |
| 9 | test_donkey | lowpoly / text_to_model | `01a21e0b-d2eb-7115-af79-c6271249aec1` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:27:01 | `test_donkey/lowpoly.glb` (2.1 MB) | yes | yes |
| 10 | test_chimney_house | text / text_to_model | `01a21e0c-03ab-7913-8add-f1c87d088acf` | v3.1-20260211 hd | 2026-11-27T17:27:13 | `test_chimney_house/text.glb` (2.9 MB) | yes | yes |
| 11 | test_chimney_house | lowpoly / text_to_model | `01a21e0c-350b-7f0f-8d75-628d0501b0a6` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:27:26 | `test_chimney_house/lowpoly.glb` (3.0 MB) | yes | yes |
| 12 | test_chimney_house | image / image_to_model | `01a21e0d-e52c-7a19-8f6e-2545c597df4a` | v3.1-20260211 hd | 2026-11-27T17:29:16 | `test_chimney_house/image.glb` (2.3 MB) | yes | yes |
| 13 | test_fountain | text / text_to_model | `01a21e0e-36e1-7360-a0c6-d6ab0f420dd6` | v3.1-20260211 hd | 2026-11-27T17:29:37 | `test_fountain/text.glb` (3.4 MB) | yes | yes |
| 14 | test_fountain | lowpoly / text_to_model | `01a21e0e-66d8-782d-a377-f57cccbf02f8` | Nexus-v2.0-20260801 smart_mesh | 2026-11-27T17:29:50 | `test_fountain/lowpoly.glb` (3.2 MB) | yes | yes |

### tripo_test2 (15 calls)

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | v2_woman | model / text_to_model | `01a21e41-9625-704e-80fa-8ea472b85431` | v3.1-20260211 hd | 2026-11-27T18:25:44 | `v2_woman/model.glb` (3.7 MB) | yes | yes |
| 2 | v2_tortoise | model / text_to_model | `01a21e41-c786-7165-8f2c-d34cc593c4a7` | v3.1-20260211 hd | 2026-11-27T18:25:57 | `v2_tortoise/model.glb` (5.6 MB) | yes | yes |
| 3 | v2_house_front | model / text_to_model | `01a21e41-f72a-758c-a7ca-1734ddb9da15` | v3.1-20260211 hd | 2026-11-27T18:26:09 | `v2_house_front/model.glb` (4.9 MB) | yes | yes |
| 4 | v2_wall_lantern | model / text_to_model | `01a21e42-7722-7485-957d-acf05d71331d` | v3.1-20260211 hd | 2026-11-27T18:26:42 | `v2_wall_lantern/model.glb` (3.4 MB) | yes | yes |
| 5 | v2_workshop_door | model / text_to_model | `01a21e42-a6d3-78e3-9084-ad3dd6e47161` | v3.1-20260211 hd | 2026-11-27T18:26:54 | `v2_workshop_door/model.glb` (4.0 MB) | yes | yes |
| 6 | v2_street_cat | model / text_to_model | `01a21e42-d615-7909-a887-aa2e45b940b0` | v3.1-20260211 hd | 2026-11-27T18:27:06 | `v2_street_cat/model.glb` (4.3 MB) | yes | yes |
| 7 | v2_astrolabe | model / text_to_model | `01a21e43-059b-7a9f-96dd-1b0fc0c1c6c4` | v3.1-20260211 hd | 2026-11-27T18:27:18 | `v2_astrolabe/model.glb` (4.6 MB) | yes | yes |
| 8 | v2_plane_tree | model / text_to_model | `01a21e43-60ca-748f-8a65-738ba45cfe58` | v3.1-20260211 hd | 2026-11-27T18:27:41 | `v2_plane_tree/model.glb` (4.2 MB) | yes | yes |
| 9 | v2_fountain | model / text_to_model | `01a21e43-8deb-75d9-b36d-1b7040aa84b7` | v3.1-20260211 hd | 2026-11-27T18:27:53 | `v2_fountain/model.glb` (4.8 MB) | yes | yes |
| 10 | v2_flower_pots | model / text_to_model | `01a21e43-bca6-7259-ac5a-88dc966e1ba2` | v3.1-20260211 hd | 2026-11-27T18:28:05 | `v2_flower_pots/model.glb` (3.0 MB) | yes | yes |
| 11 | v2_woman | rigged / rig_model | `01a21e45-3920-7ce7-9d32-97736e7b7f74` |   | 2026-11-27T18:29:42 | `v2_woman/rigged.glb` (3.9 MB) | yes | yes |
| 12 | v2_woman | walk / retarget_model | `01a21e46-b537-798e-a8c1-86dbc697f9c3` |   | 2026-11-27T18:31:20 | `` | - | yes |
| 13 | v2_woman | idle / retarget_model | `01a21e46-dfb0-701e-9adc-5e4b9ca7ed40` |   | 2026-11-27T18:31:30 | `` | - | yes |
| 14 | v2_woman | export_glb / export_model | `01a21e47-e72d-78d7-8c63-d9075de1986c` |   | 2026-11-27T18:32:38 | `v2_woman/rigged_export.glb` (2.3 MB) | yes | yes |
| 15 | v2_woman | export_fbx / export_model | `01a21e49-19fc-75f2-b797-9ecd730d177f` |   | 2026-11-27T18:33:57 | `` | - | yes |

### tripo_test3 (14 calls)

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | chr_lale | model / text_to_model | `01a21e51-026f-7606-b4ad-789da9fc020f` | v3.1-20260211 hd | 2026-11-27T18:42:35 | `chr_lale/model.glb` (3.3 MB) | yes | yes |
| 2 | chr_neighbour | model / text_to_model | `01a21e51-2d2c-73ab-933c-84eb0f863f06` | v3.1-20260211 hd | 2026-11-27T18:42:46 | `chr_neighbour/model.glb` (3.0 MB) | yes | yes |
| 3 | cmn_tortoise | model / text_to_model | `01a21e51-5c8d-7346-acce-2d45e92a872d` | v3.1-20260211 hd | 2026-11-27T18:42:58 | `cmn_tortoise/model.glb` (5.0 MB) | yes | yes |
| 4 | cmn_lokum_lantern | model / text_to_model | `01a21e51-9063-7308-ba10-fe7aebbb86cf` | v3.1-20260211 hd | 2026-11-27T18:43:11 | `cmn_lokum_lantern/model.glb` (2.8 MB) | yes | yes |
| 5 | sat_door_lantern | model / text_to_model | `01a21e52-039d-72d3-93fd-a972fa16d344` | v3.1-20260211 hd | 2026-11-27T18:43:41 | `sat_door_lantern/model.glb` (3.5 MB) | yes | yes |
| 6 | sat_workshop_door | model / text_to_model | `01a21e52-3408-79b7-ab03-a380b6db8b58` | v3.1-20260211 hd | 2026-11-27T18:43:53 | `sat_workshop_door/model.glb` (5.1 MB) | yes | yes |
| 7 | sat_shop_clock | model / text_to_model | `01a21e52-6665-720a-b3c3-84c3ee3cd01b` | v3.1-20260211 hd | 2026-11-27T18:44:06 | `sat_shop_clock/model.glb` (2.7 MB) | yes | yes |
| 8 | cmn_street_cat_loaf | model / text_to_model | `01a21e52-f02e-7d4b-9136-3bc05077a597` | v3.1-20260211 hd | 2026-11-27T18:44:41 | `cmn_street_cat_loaf/model.glb` (4.3 MB) | yes | yes |
| 9 | sat_pots | model / text_to_model | `01a21e53-1dbf-7130-aede-d978d9ceb2c0` | v3.1-20260211 hd | 2026-11-27T18:44:53 | `sat_pots/model.glb` (2.6 MB) | yes | yes |
| 10 | chr_lale_bag | model / text_to_model | `01a21e53-496f-763a-8bae-0459f5e31298` | v3.1-20260211 hd | 2026-11-27T18:45:04 | `chr_lale_bag/model.glb` (3.8 MB) | yes | yes |
| 11 | cmn_street_cat_loaf | model_retry / text_to_model | `01a21e60-90b0-7f34-b160-38dab4feb557` | v3.1-20260211 hd | 2026-11-27T18:59:34 | `cmn_street_cat_loaf/model_retry.glb` (2.8 MB) | yes | yes |
| 12 | chr_lale | rigged / rig_model | `01a21e62-09e5-7db7-b230-a1e082dc5df2` |   | 2026-11-27T19:01:11 | `chr_lale/rigged.glb` (3.4 MB) | yes | yes |
| 13 | chr_lale | export_glb / export_model | `01a21e62-ecdc-75ee-b7c5-9112801a69ea` |   | 2026-11-27T19:02:09 | `chr_lale/rigged_export.glb` (2.1 MB) | yes | yes |
| 14 | chr_lale | export_fbx / export_model | `01a21e63-c700-729d-82e6-be9c5a4b2369` |   | 2026-11-27T19:03:05 | `` | - | yes |

### lale_round1 (37 calls)

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | lale_r1_a | generate / text_to_model | `01a21eac-b4b3-7a7f-85a6-1b4bc8f7324b` | v3.1-20260211 hd | 2026-11-27T20:22:44 | `_big/lale_r1_a_model.glb` | no | no |
| 2 | lale_r1_a | rig / rig_model | `01a21eb0-3f8b-76ed-8e2e-6e392e2d3c03` | v3.0-20260909  | 2026-11-27T20:26:36 | `_big/lale_r1_a_rigged.glb` | no | no |
| 3 | lale_r1_a | export_fbx / export_model | `01a21eb1-488c-76c0-8c14-20478bd5dcfb` | default  | 2026-11-27T20:27:44 | `lale_r1_a/rigged_export.fbx` (7.7 MB) | yes | yes |
| 4 | lale_r1_a | export_glb / export_model | `01a21eb1-b28b-753e-8da9-a6adfa109d13` | default  | 2026-11-27T20:28:11 | `lale_r1_a/rigged_export.glb` (2.1 MB) | yes | yes |
| 5 | lale_r1_b | generate / text_to_model | `01a21eac-f1be-743f-8a4e-5e2b5013dd01` | v3.1-20260211 hd | 2026-11-27T20:23:00 | `lale_r1_b/model.glb` (8.2 MB) | yes | yes |
| 6 | lale_r1_b | rig / rig_model | `01a21eb2-1876-7e55-a034-55c20fedb83c` | v3.0-20260909  | 2026-11-27T20:28:37 | `lale_r1_b/rigged.glb` (8.3 MB) | yes | yes |
| 7 | lale_r1_b | export_fbx / export_model | `01a21eb3-bedd-700d-bc78-c738513a8afc` | default  | 2026-11-27T20:30:26 | `lale_r1_b/rigged_export.fbx` (7.2 MB) | yes | yes |
| 8 | lale_r1_b | export_glb / export_model | `01a21eb4-94c9-7182-bb9e-a9ddd72a2f14` | default  | 2026-11-27T20:31:20 | `lale_r1_b/rigged_export.glb` (2.0 MB) | yes | yes |
| 9 | lale_r1_c | generate / text_to_model | `01a21ead-2082-744d-b1c8-6d569cf5a383` | v3.1-20260211 hd | 2026-11-27T20:23:12 | `_big/lale_r1_c_model.glb` | no | no |
| 10 | lale_r1_c | rig / rig_model | `01a21eb4-ff47-7d00-bce6-6ba6ddf2a3bf` | v3.0-20260909  | 2026-11-27T20:31:48 | `_big/lale_r1_c_rigged.glb` | no | no |
| 11 | lale_r1_c | export_fbx / export_model | `01a21eb6-0500-7c75-849e-af71cc3e7440` | default  | 2026-11-27T20:32:55 | `lale_r1_c/rigged_export.fbx` (7.4 MB) | yes | yes |
| 12 | lale_r1_c | export_glb / export_model | `01a21eb6-6ab7-7bb1-ae10-ec25553f9fb9` | default  | 2026-11-27T20:33:21 | `lale_r1_c/rigged_export.glb` (2.1 MB) | yes | yes |
| 13 | lale_r1_d | generate / text_to_model | `01a21ead-5798-71d5-884b-39562b605d84` | v3.1-20260211 hd | 2026-11-27T20:23:26 | `_big/lale_r1_d_model.glb` | no | no |
| 14 | lale_r1_d | rig / rig_model | `01a21eb6-c98d-7a89-ac9b-8a4378b80567` | v3.0-20260909  | 2026-11-27T20:33:45 | `_big/lale_r1_d_rigged.glb` | no | no |
| 15 | lale_r1_d | export_fbx / export_model | `01a21eb7-d889-7499-993f-f55550b9e102` | default  | 2026-11-27T20:34:54 | `lale_r1_d/rigged_export.fbx` (7.4 MB) | yes | yes |
| 16 | lale_r1_d | export_glb / export_model | `01a21eb8-adc2-7e3e-aa1a-7733837f07d4` | default  | 2026-11-27T20:35:49 | `lale_r1_d/rigged_export.glb` (2.1 MB) | yes | yes |
| 17 | lale_r1_e | generate / text_to_model | `01a21ead-c7cd-7c46-a3e4-ed347d8517c4` | v3.1-20260211 hd | 2026-11-27T20:23:55 | `_big/lale_r1_e_model.glb` | no | no |
| 18 | lale_r1_e | rig / rig_model | `01a21eb0-bbbf-7811-9641-fcd232272752` | v3.0-20260909  | 2026-11-27T20:27:08 | `_big/lale_r1_e_rigged.glb` | no | no |
| 19 | lale_r1_e | export_fbx / export_model | `01a21eb1-d487-7da3-b9ac-3e739f6d42f0` | default  | 2026-11-27T20:28:20 | `lale_r1_e/rigged_export.fbx` (7.3 MB) | yes | yes |
| 20 | lale_r1_e | export_glb / export_model | `01a21eb2-3a0c-74e2-9aa9-1d0c4eb18614` | default  | 2026-11-27T20:28:46 | `lale_r1_e/rigged_export.glb` (2.0 MB) | yes | yes |
| 21 | lale_r1_f | generate / text_to_model | `01a21ead-f81f-7652-89a9-d4e2b9fde656` | v3.1-20260211 hd | 2026-11-27T20:24:07 | `lale_r1_f/model.glb` (8.2 MB) | yes | yes |
| 22 | lale_r1_f | rig / rig_model | `01a21eb3-102c-71c7-8624-18d995f02a27` | v3.0-20260909  | 2026-11-27T20:29:41 | `lale_r1_f/rigged.glb` (8.4 MB) | yes | yes |
| 23 | lale_r1_f | export_fbx / export_model | `01a21eb4-1d76-70ed-9b78-4c2b1c26c0b6` | default  | 2026-11-27T20:30:50 | `lale_r1_f/rigged_export.fbx` (7.6 MB) | yes | yes |
| 24 | lale_r1_f | export_glb / export_model | `01a21eb4-f57d-7c79-a327-89e3e56ce2c5` | default  | 2026-11-27T20:31:45 | `lale_r1_f/rigged_export.glb` (2.1 MB) | yes | yes |
| 25 | lale_r1_g | generate / text_to_model | `01a21eae-2a8f-7c49-9fda-bf27e3239570` | v3.1-20260211 hd | 2026-11-27T20:24:20 | `_big/lale_r1_g_model.glb` | no | no |
| 26 | lale_r1_g | rig / rig_model | `01a21eb5-cce6-79b3-a829-9ecf585275da` | v3.0-20260909  | 2026-11-27T20:32:40 | `_big/lale_r1_g_rigged.glb` | no | no |
| 27 | lale_r1_g | export_fbx / export_model | `01a21eb7-6ef6-74bb-a11d-7e3f06968669` | default  | 2026-11-27T20:34:27 | `lale_r1_g/rigged_export.fbx` (7.3 MB) | yes | yes |
| 28 | lale_r1_g | export_glb / export_model | `01a21eb8-4be0-7580-9e3a-0fa280ca9b71` | default  | 2026-11-27T20:35:24 | `lale_r1_g/rigged_export.glb` (2.0 MB) | yes | yes |
| 29 | lale_r1_h | generate / text_to_model | `01a21eae-6049-7874-9c8e-eec874aadf3d` | v3.1-20260211 hd | 2026-11-27T20:24:34 | `lale_r1_h/model.glb` (8.1 MB) | yes | yes |
| 30 | lale_r1_h | rig / rig_model | `01a21eb9-20cd-7836-a297-281cbf259920` | v3.0-20260909  | 2026-11-27T20:36:18 | `lale_r1_h/rigged.glb` (8.2 MB) | yes | yes |
| 31 | lale_r1_h | export_fbx / export_model | `01a21eba-2a6a-7053-a9a8-d5214fc35993` | default  | 2026-11-27T20:37:26 | `lale_r1_h/rigged_export.fbx` (7.2 MB) | yes | yes |
| 32 | lale_r1_h | export_glb / export_model | `01a21eba-ffb1-796f-837b-a4c240e7110e` | default  | 2026-11-27T20:38:21 | `lale_r1_h/rigged_export.glb` (2.0 MB) | yes | yes |
| 33 | pole_head_a_cengel_fitillik | generate / text_to_model | `01a21eae-cffe-78c7-91cc-066b97fba697` | v3.1-20260211 hd | 2026-11-27T20:25:02 | `pole_head_a_cengel_fitillik/model.glb` (7.7 MB) | yes | yes |
| 34 | pole_head_b_kandil | generate / text_to_model | `01a21eae-fab0-7560-b2d2-cb2b52e879ed` | v3.1-20260211 hd | 2026-11-27T20:25:13 | `_big/pole_head_b_kandil_model.glb` | no | no |
| 35 | pole_full_test | generate / text_to_model | `01a21eaf-2bd4-71b9-a00c-ede84bc200e0` | v3.1-20260211 hd | 2026-11-27T20:25:26 | `_big/pole_full_test_model.glb` | no | no |
| 36 | bag_a_messenger | generate / text_to_model | `01a21eaf-597f-7381-91f9-abd140ce5601` | v3.1-20260211 hd | 2026-11-27T20:25:37 | `bag_a_messenger/model.glb` (7.7 MB) | yes | yes |
| 37 | bag_b_city_shoulder | generate / text_to_model | `01a21eaf-8660-7599-9f2a-d127391309c3` | v3.1-20260211 hd | 2026-11-27T20:25:49 | `bag_b_city_shoulder/model.glb` (7.5 MB) | yes | yes |

## 3. ElevenLabs (107 requests, 29,606 credits, 2026-11-27, plan Pro inferred)

All mastered files are in git under `Sunturn/SourceAssets/audio/<category>/` and listed in `audio_manifest.json`
(`source: elevenlabs`, `generator.model`, `generator.format`). Prompts: `pipeline/audio/sounds.json`. Generation log and raw
downloads were in `/tmp/sunturn-audio/` (`raw/`, `gen_run1.log`): **that folder no longer exists on this machine** (checked
2026-11-27 23:30; the container was restarted since). Raw PCM is therefore lost here; ElevenLabs keeps a generation
history in the account (not checked: the API key answers 401). The `song_id` header was captured in the run's metadata
but is not in the committed manifest. Re-mastering from raw (`generate.py --remaster`) is no longer possible without a
re-download.

| Category | Sounds | Model | Format | Ids |
|---|---|---|---|---|
| music | 11 ids | music_v2_5 | `pcm_44100` | `mus_cmn_arrival`, `mus_cmn_light_caught`, `mus_cmn_menu`, `mus_cmn_postcard`, `mus_fin_theme`, `mus_jpn_theme`, `mus_kap_theme`, `mus_kzy_theme`, `mus_nil_theme`, `mus_prg_theme`, `mus_pro_theme` |
| ambience | 23 ids | eleven_text_to_sound_v2 | `wav_44100` | `amb_fin_festival_square`, `amb_fin_morning_birds_sea`, `amb_fin_town_morning`, `amb_jpn_bamboo_snow`, `amb_jpn_hot_spring`, `amb_jpn_snow_wind`, `amb_kap_dawn_chorus`, `amb_kap_launch_field`, `amb_kap_valley_wind`, `amb_kap_village_waking`, `amb_kzy_arctic_wind`, `amb_kzy_fjord_boats`, `amb_kzy_seabirds`, `amb_nil_palms_insects`, `amb_nil_river_lapping`, `amb_nil_temple_interior`, `amb_nil_village_day`, `amb_prg_evening_city`, `amb_prg_night_street`, `amb_prg_river_bridge`, `amb_pro_crickets`, `amb_pro_town_hush`, `amb_pro_workshop_room` |
| loops | 11 ids | eleven_text_to_sound_v2 | `wav_44100` | `loop_cmn_clock_tick`, `loop_cmn_fountain`, `loop_cmn_lantern_flame`, `loop_cmn_pouring_water`, `loop_cmn_small_fire`, `loop_cmn_stream`, `loop_jpn_steam_vent`, `loop_kap_burner_roar`, `loop_kap_potter_wheel`, `loop_kzy_pier_lapping`, `loop_prg_gears_turning` |
| sfx | 65 ids | eleven_text_to_sound_v2 | `wav_44100` | `sfx_cmn_brush_paper`, `sfx_cmn_candle_catch`, `sfx_cmn_cart_roll`, `sfx_cmn_cat_meow`, `sfx_cmn_cat_purr`, `sfx_cmn_crank`, `sfx_cmn_door_stone`, `sfx_cmn_door_wood`, `sfx_cmn_gate_latch`, `sfx_cmn_hop`, `sfx_cmn_key_turn`, `sfx_cmn_land`, `sfx_cmn_lever`, `sfx_cmn_match_strike`, `sfx_cmn_page_turn`, `sfx_cmn_pencil_scribble`, `sfx_cmn_pickup`, `sfx_cmn_pigeon_flurry`, `sfx_cmn_pottery_clink`, `sfx_cmn_putdown`, `sfx_cmn_rope_release`, `sfx_cmn_shell_hide`, `sfx_cmn_snore`, `sfx_cmn_step_cobble`, `sfx_cmn_step_earth`, `sfx_cmn_step_grass`, `sfx_cmn_step_sand`, `sfx_cmn_step_snow`, `sfx_cmn_st … |

(The 65 sfx ids make 89 files: footsteps are sliced into 4 variants each. The audio report counted 58 sfx and 10 loops when
it was written; the manifest now lists 65 and 11 under the `elevenlabs` source. The manifest is the authority.)

## 4. The `/tmp/sunturn-*` work folders (reviewed 2026-11-27 23:30, nothing deleted)

`/tmp` is wiped when the container restarts (it already lost `/tmp/sunturn-audio`). None of these holds a paid original
that is not also in the repository: the GLBs found are decoded copies (`decoded/`, `dec/`) of Tripo files that are in
`pipeline/_explore/`, or intermediate kit outputs. Recommendation per folder: **keep-elsewhere** = worth a copy outside
`/tmp` (owner's drive) because it is a measured record a report cites; **regenerable** = can be rebuilt from the repo;
**delete-on-purpose** = scratch with no record value (the director decides; this package deletes nothing).

| Folder | Size | Files | Last change | What it is | Recommendation |
|---|---:|---:|---|---|---|
| `sunturn-character` | 218 MB | 554 | 23:04 | character-board renders (PNG/JPG), decoded Tripo GLBs, logs | regenerable (boards rebuild with `pipeline/character`); keep the logs a report cites |
| `sunturn-charmotion` | 369 MB | 337 | 22:01 | motion-test frames and JSON | regenerable from `pipeline/charmotion`; the chosen frames are already in `previews/character/motion/` |
| `sunturn-committed.1Bz6kp` | 18 MB | 375 | 23:01 | `make committed` extract of bd6eec9 | delete-on-purpose (its report asks for it) |
| `sunturn-core`, `sunturn-feel` | 802 MB, 775 MB | 2,524, 3,695 | 22:50, 23:23 | object files of other agents' builds | delete-on-purpose **after** those agents finish (in use tonight) |
| `sunturn-cozykit`, `sunturn-cozykit-lead` | 119 MB, 19 MB | 375, 144 | 18:57, 17:58 | kit test outputs; `cozykit-lead/tripo/` holds decoded copies of tripo_test files | regenerable |
| `sunturn-kf1` | 1.2 GB | 208 | 20:50 | KF1 passes (EXR) and asset builds | keep-elsewhere: the EXR passes behind `previews/kf1/*` (a judged frame); else regenerable at high CPU cost |
| `sunturn-vistas` | 1.1 GB | 209 | 21:53 | vista round renders (EXR, NPY) — round still running | not now (in use); keep-elsewhere the finals the vista report cites |
| `sunturn-hourlight`, `sunturn-hourlight-blind` | 136 MB, 1.7 MB | 182, 8 | 18:45, 20:08 | old-look hour-light renders and the blind-test pictures | keep-elsewhere the blind set (it backs `BLIND_ROUND1.md`); the rest regenerable |
| `sunturn-tripo-eval`, `sunturn-tripo-eval2` | 7.7 MB, 249 MB | 9, 424 | 19:02, 18:20 | Tripo evaluation renders and decimation tests | regenerable (`pipeline/_explore/tripo_eval/` holds the write-up and chosen pictures) |
| `sunturn-tripo-tools` | 38 MB | 521 | 17:12 | Node package used to unpack meshopt GLBs | regenerable (`npm install`) |
| `sunturn-lale` | 7.2 MB | 9 | 19:31 | a plain Lale GLB and its renders | regenerable |
| `sunturn-maint-gate`, `sunturn-gate`, `sunturn-gate3`, `sunturn-gates`, `sunturn-stubs`, `sunturn-fixcpp`, `sunturn-maint-stubs`, `sunturn-schemas` | 253 MB … 4 KB | — | 15:06–23:17 | gate and mock-compile logs, stub builds | delete-on-purpose (the reports quote what matters) |
| `sunturn-review-authoring`, `sunturn-review-logic`, `sunturn-review-port`, `sunturn-review-boot`, `sunturn-pyreview`, `sunturn-compilerev`, `sunturn-fixpy`, `sunturn-maint-py` | 106 MB … 40 KB | — | 14:20–22:15 | review scratch (HTML dumps, solver outputs) | delete-on-purpose |
| `sunturn-judge` | 2.2 MB | 75 | 23:30 | judge-kit work (running) | not now (in use) |
| `sunturn-style-b_fluffy` | 13 MB | 28 | 17:13 | retired style exploration renders | delete-on-purpose (retired look; chosen pictures are in `previews/_explore/`) |
| `sunturn-briefgen`, `sunturn-setup` | 8 KB, 4 KB | 1, 0 | — | a workflow script copy; empty | delete-on-purpose |

Move-into-repo: **none recommended** — every record that matters is already summarised in a committed report, and the
repository must not grow by gigabytes of renders (`docs/LFS_POLICY.md`).

## 5. Where the durable copy goes (the director's decision) — options and costs

What must be copied: the four Tripo sets (≈ 290 MB on this disk, all in git already) **plus the 12 `_big/` files that
exist only on the owner's PC (≈ 100–130 MB, estimated from their siblings at 7–12 MB each)**, plus the ElevenLabs originals if
re-downloaded. About **0.5 GB today**; at the rate of tonight (one character round ≈ 145 MB) about **5–10 GB by version 1**.

| Option | How | Cost | For | Against |
|---|---|---|---|---|
| **A. Owner's OneDrive** (already on his PC) | the PC helper copies `pipeline/_explore/**` and `_big/` to `OneDrive\Gundondu_Arsiv\2026-11-27\` | none up to his plan's quota (OneDrive's free tier is 5 GB; a Microsoft 365 plan has 1 TB — **which he has is not known**) | one step, off-machine, survives a dead disk | a Turkish-lettered OneDrive path must never become the project path (HANDOFF §2); OneDrive sync can be paused |
| **B. Private GitHub release asset** on the same repository (tag `archive-2026-11-27`, one zip per set) | `gh release create … --draft` by the director | GitHub documents a 2 GiB per-file limit for release assets; whether they count against a quota for this account: **to verify** (`gh api`) | lives with the code, no LFS needed, no history rewrite | needs the director's go (it publishes a release, even if private/draft) |
| **C. LFS archive branch** (`archive/generations`) | commit the binaries under Git LFS on an orphan branch | GitHub LFS storage and bandwidth are metered per account; the free allowance and price for this account: **to verify** with `gh api` (P03 deliverable) | same tool as the later LFS migration | every clone of that branch pulls the bandwidth; needs LFS installed (GitHub Desktop bundles it — verify) |
| **D. An external disk** at the owner's | copy by hand | price of a disk | no account, no quota | relies on the owner's hands each week |

**Recommendation: A now (the helper, tonight's next round, 5 minutes, before the 2026-11-28 ~20:30 UTC URL expiry) and B
as the second copy once the director agrees** (AD-60 asks for a second copy of everything not in git). C waits for the LFS
migration package (`lfs-hygiene`, rank 97), which needs the director's go.

## 6. Rules from now on

1. Every generation call appends a row to its set's `manifest.json` (task id, model version, date, full prompt, file) — the
   PC helper already does this; ElevenLabs runs keep `song_id`/`request_id` in the committed manifest from now on.
2. No file listed here is deleted, re-generated over, or pruned from `pipeline/_explore/` until it is in two durable copies
   (A + B) and this file says where.
3. A new generation round adds its section here in the same commit as its files.

## 7. Tripo, 2026-11-30: `Sunturn/SourceAssets/meshes/tripo_diorama/` (6 calls)

*Added 2026-11-30 by the PC session that ran the round (the owner's order "4. TRIPO STUDIO MCP EMRİ (YAŞAYAN DİORAMA
HERO BİNALARI)": at most 10 paid calls, one at a time; 6 used). This section records that round only. The counts in
§2 are those of 2026-11-27; the rounds other sessions ran from 2026-11-28 to 2026-11-30 are not in this file yet.*

Five hero buildings for the living-diorama slots `pk_dio_{ege,kap,jpn,prg,kzy}_L / _R`. Calls 1–3 went through the
Tripo Studio MCP (the owner's Studio account). The third stuck in the MCP's billing step and expired without a model,
so, on the owner's word, calls 4–6 went through the Tripo OpenAPI v3 with a key he gave in the session (a separate
platform wallet; the key is stored nowhere in the repository). Full prompt and negative prompt of every call,
parameters, file hashes and measurements: the set's `manifest.json` (`buildings.<id>.source`; for call 3, which gave
no model, `paid_calls[2].request`); report: the set's `REPORT.md`.
**Seed:** none sent; the server chose. **Credits:** the MCP reports none (reference rule: 30 per call); the OpenAPI
reported 20 per call (`credits_consumed`, 60 in all). The wallet read 8,885 available at 10:48 UTC and 7,700 after
call 6 (10:59 UTC): of the 1,185 credits that left it in those 12 minutes, 60 are this round's; the other 1,125 were
spent by someone else using the same wallet at the same time, who was not established (nine readings and the usage
listing: `manifest.json` `preflight`).

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | pk_dio_prg | generate / text_to_model (Studio MCP) | `01a22be0-d0aa-7d90-ba15-791a729f2e4c` | v3.1-20260211 hd | 2026-11-30T09:54:43 | `_raw/pk_dio_prg/.pk_dio_prg_tripo_raw.glb` (5.0 MB) | yes | no |
| 2 | pk_dio_kap | generate / text_to_model (Studio MCP) | `01a22be8-c737-7296-8638-6daac12b768c` | v3.1-20260211 hd | 2026-11-30T10:03:25 | `_raw/pk_dio_kap/.pk_dio_kap_tripo_raw.glb` (3.7 MB) | yes | no |
| 3 | pk_dio_jpn | generate / text_to_model (Studio MCP) | `01a22beb-fb32-7d76-8a03-6e27b3b6717b` | v3.1-20260211 hd | 2026-11-30T10:06:55 | none: the submit answered "submission unknown" (billing service error); the task stayed in "admitting" and expired at 10:36:57 without running | no | no |
| 4 | pk_dio_jpn | generate / text-to-model (OpenAPI v3) | `29cd22b0-7749-4c15-aa7c-091d1c5caa5a` | v3.1-20260211 | 2026-11-30T10:51:21 | `_raw/pk_dio_jpn/.pk_dio_jpn_tripo_raw.glb` (7.3 MB) | yes | no |
| 5 | pk_dio_kzy | generate / text-to-model (OpenAPI v3) | `b6aa2aa4-110d-4817-8918-a7efb12bde6f` | v3.1-20260211 | 2026-11-30T10:54:45 | `_raw/pk_dio_kzy/.pk_dio_kzy_tripo_raw.glb` (6.8 MB) | yes | no |
| 6 | pk_dio_ege | generate / text-to-model (OpenAPI v3) | `00ebe301-78a3-4356-b575-da3fe32195a8` | v3.1-20260211 | 2026-11-30T10:57:09 | `_raw/pk_dio_ege/.pk_dio_ege_tripo_raw.glb` (7.2 MB) | yes | no |

The five downloads carry a leading dot in their names (renamed the same day, bytes and SHA-1 unchanged) so that the
project's editor setup, which imports every `*.glb` under `SourceAssets/meshes` whose name does not start with a dot,
leaves them alone.

Made from them by our own code (not generations): the ten halves `pk_dio_<cc>_L.glb` / `pk_dio_<cc>_R.glb`
(`_tools/split_tripo_diorama.py`; 5.4–6.8 MB each), imported into `/Game/Sunturn/Gen/TripoDiorama/`. They were made a
second time the same afternoon, after an independent review, with a corrected tool (no new generation; what changed:
`manifest.json` `revisions`); the current hashes are in `manifest.json`. The foundation, the cut panel and the gilded
strip of each half are code-built stand-ins around the generated building. **Nothing of it is in git or in a second
durable copy yet** (rules 2 and 3 above): the session that made it runs no git command; the director commits the set
together with this section, or says where it goes. The download addresses of calls 1–2 and 4–6 expire; the files above
are the copies.

## 8. Tripo, 2026-12-01: `Sunturn/SourceAssets/meshes/tripo_npcs/` (5 calls)

*Added 2026-12-01 by the PC session that ran the round (the owner's order "GÜNDÖNDÜ · SUNTURN — TAM SÜRÜM (v1.0)",
phase 2: only the five country NPCs, at most 10 paid calls, one at a time; 5 used).*

Five standing townspeople, one per country, drawn by the game as `pk_npc_{ege,kap,jpn,prg,kzy}`. All five went through
the Tripo Studio MCP (the owner's Studio account), one at a time; each was looked at before the next was sent, and none
needed a retry. Prompt and negative prompt of every call: `_cfg/prompts.json` (composed as `prompt + style_clause`,
`negative_common + negative_extra`; checked by `_tools/check_npc_prompts.py` with the diorama round's `prompt_rules.py`:
no name of the game, the owner, a town, a character or a studio). Parameters, task ids, file hashes and the fit:
the set's `manifest.json`. **Seed:** none sent. **Credits:** the MCP reports none (reference rule: 30 per call).

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | pk_npc_ege | generate / text_to_model (Studio MCP) | `01a22f5b-8af9-7382-87c9-60332dff61b3` | v3.1-20260211 hd | 2026-12-01T02:07:38 | `_raw/pk_npc_ege/.pk_npc_ege_tripo_raw.glb` (4.1 MB) | yes | no |
| 2 | pk_npc_kap | generate / text_to_model (Studio MCP) | `01a22f5e-33db-715a-bfa9-1d90eea2bc30` | v3.1-20260211 hd | 2026-12-01T02:10:32 | `_raw/pk_npc_kap/.pk_npc_kap_tripo_raw.glb` (4.3 MB) | yes | no |
| 3 | pk_npc_jpn | generate / text_to_model (Studio MCP) | `01a22f60-3042-7264-9f41-c4ebe39f1c18` | v3.1-20260211 hd | 2026-12-01T02:12:42 | `_raw/pk_npc_jpn/.pk_npc_jpn_tripo_raw.glb` (3.7 MB) | yes | no |
| 4 | pk_npc_prg | generate / text_to_model (Studio MCP) | `01a22f61-ff62-7d27-b643-6d38a7fd939a` | v3.1-20260211 hd | 2026-12-01T02:14:41 | `_raw/pk_npc_prg/.pk_npc_prg_tripo_raw.glb` (3.2 MB) | yes | no |
| 5 | pk_npc_kzy | generate / text_to_model (Studio MCP) | `01a22f64-d9d9-7616-9927-3b279ff5f08f` | v3.1-20260211 hd | 2026-12-01T02:17:48 | `_raw/pk_npc_kzy/.pk_npc_kzy_tripo_raw.glb` (3.8 MB) | yes | no |

The downloads carry a leading dot so that the project's editor setup does not import them. Made from them by our own
code (not generations): `.pk_npc_<cc>.glb` in the set's folder (`_tools/fit_npc.py`: one rotation about the vertical,
one uniform scale to the figure's height, the feet on the ground; mesh, UVs, the three 2K pictures and the generator's
normals unchanged; 5.8–6.8 MB each), imported into `/Game/Sunturn/Gen/TripoNpcs/`. **Nothing of it is in git or in a
second durable copy yet** (rules 2 and 3 above).

## 9. Tripo, 2026-12-01: `Sunturn/SourceAssets/meshes/tripo_enemies/` (4 calls)

*Added 2026-12-01, after the fact, by the PC session at the director's request. The calls were made on the owner's PC
between 08:55 and 09:06 UTC by a session or tool this repository has no record of, outside the v1.0 order's Tripo
allowance (the five townspeople only). The director keeps the four models as the art of the moth, the rust beetle, the
smoke crow and keeper I (the first of the five keepers in the director's rework design; the prototype calls it
"05:17 Gölge Bekçisi").*

Four creatures for the combat prototype (`docs/handoff/wip/combat_prototype_pc.patch`), drawn by it as
`pk_enemy_moth`, `pk_enemy_crab`, `pk_enemy_crow` and `pk_boss_warden`. Each call's own record (task id, parameters, the
full prompt and negative prompt, created and completed times, credits) is `_raw/<id>/task.json` on the PC; the set's
`manifest.json` holds the fit and the Unreal entry but not those, and `_raw/` is git-ignored, so the full prompts are
copied below to keep rule 1 of §6 met in git. The task ids are random UUIDs and every record carries `credits_consumed: 20`, which points to the OpenAPI
wallet rather than the Studio MCP; which channel sent them is not recorded. Parameters of all four: `text_to_model`,
model `v3.1-20260211` (not hd), texture `v3.5-20260815`, standard geometry and texture quality, PBR, delight, UV export.
The prompts carry no name of the game, the owner, a town, a character or a studio (each ends "… animated film creature
art … in gouache and watercolour washes …"; checked against those names on 2026-12-01). **Seed:** none sent.
**Credits:** 4 × 20 = 80 (from the records).

| # | asset | step / tool | task_id | model version | created (UTC) | file | on disk | in git |
|---|---|---|---|---|---|---|---|---|
| 1 | pk_enemy_moth | generate / text_to_model (probably OpenAPI) | `e34f5ef7-5f0a-4303-aff5-0f3d52f0fb00` | v3.1-20260211 | 2026-12-01T08:55:58 | `_raw/pk_enemy_moth/model.glb` (44.7 MB) | yes | no |
| 2 | pk_enemy_crab | generate / text_to_model (probably OpenAPI) | `a64b4e9c-a940-4638-8b53-be2fccadfae3` | v3.1-20260211 | 2026-12-01T08:58:50 | `_raw/pk_enemy_crab/model.glb` (46.8 MB) | yes | no |
| 3 | pk_enemy_crow | generate / text_to_model (probably OpenAPI) | `9e04fafb-253d-4baa-a514-b7bc93e66abd` | v3.1-20260211 | 2026-12-01T09:01:46 | `_raw/pk_enemy_crow/model.glb` (43.1 MB) | yes | no |
| 4 | pk_boss_warden | generate / text_to_model (probably OpenAPI) | `f3b38c7d-6248-40ef-aaf5-089d81025134` | v3.1-20260211 | 2026-12-01T09:04:28 | `_raw/pk_boss_warden/model.glb` (44.9 MB) | yes | no |

Completed (UTC): 08:57:28, 09:00:58, 09:03:45 and 09:06:15. Each `_raw/<id>/` also holds the generator's intermediate
image and its render (JPEG, WebP; `preview.png` is a byte copy of the WebP render). Made from them by code (not generations): the fitted `pk_enemy_moth.glb` (55,000
triangles, 5.4 MB), `pk_enemy_crab.glb` (60,000, 6.1 MB), `pk_enemy_crow.glb` (54,999, 3.9 MB) and `pk_boss_warden.glb`
(84,999, 5.9 MB, 2.65 m tall) in the set's folder (`_tools/fit_enemies.py`, Blender, decimated to those caps), imported
into `/Game/Sunturn/Gen/TripoEnemies/` (`_tools/import_tripo_enemies.py`) and kept in `gen_manifest.json` by
`_tools/use_enemies.py`. `_raw/` is git-ignored (about 180 MB). **No GLB of this set is in git or in a second durable
copy yet** (rules 2 and 3 above).

The prompts as sent (copied from the four records; the negative prompt was the same for all four):

- `pk_enemy_moth`: "A whimsical dark fantasy giant ash moth creature hovering with wide outstretched symmetrical wings, complete single free-standing creature. Velvety soot-black and deep indigo body with two bright amber eyes, delicate tattered dusky moth wings edged with tarnished antique brass clockwork filigree and pale ash spots, curled bronze antennae, and a tiny tarnished brass bell beneath its thorax. Stylized animated film creature art painted in soft gouache and watercolour washes, crisp readable silhouette, matte painted surfaces, neutral even lighting."
- `pk_enemy_crab`: "A stylized fantastical armored beetle-crab spirit standing upright on six jointed dark wrought-iron legs, complete single free-standing creature. Its heavy domed carapace is forged from weathered oxidized bronze clockwork gears, tarnished brass plates, and cracked dark slate stone with faint glowing violet seam cracks; two sturdy antique brass pincers in front and two small bright amber eyes peeking beneath the shell hood. Hand-painted animated film creature art in soft gouache and watercolour washes, crisp readable side silhouette, matte painted surfaces, neutral even lighting."
- `pk_enemy_crow`: "A mystical dark shadow crow spirit mid-swoop with wide swept-back wings and sharp profile silhouette, complete single free-standing fantasy creature. Sleek charcoal-violet feathered body trailing tattered smoky ink-black wingtip plumes, wearing a small ornate cracked ivory porcelain owl mask with glowing pale cyan eyes and a tarnished antique brass beak, tiny brass compass medallion at its chest. Hand-painted animated film creature art in soft gouache and watercolour washes, dramatic readable silhouette, matte painted surfaces, neutral even lighting."
- `pk_boss_warden`: "A towering mystical clockwork guardian boss spirit standing upright in a dramatic sweeping cloak, complete single free-standing fantasy figure. Tall slender armored phantom draped in tattered midnight-indigo and weathered charcoal robes trimmed with tarnished antique gold embroidery; its head is an ornate broken antique brass pocket-watch dial with cracked glass, crooked clock hands, and two glowing amber eyes; broad oxidized bronze clock-gear pauldrons on its shoulders, and a long crooked wrought-iron lantern-snuffer halberd held vertically in its right hand. Stylized animated film creature art painted in rich gouache and watercolour washes, majestic iconic silhouette, matte painted surfaces, neutral even lighting."
- negative (all four): "base, pedestal, ground plane, stand, text, watermark, logo, multiple objects, low poly, glossy plastic, photorealistic, gore, blood, blurry, cropped, cut off"
