# Editör kurulum betiği / Editor setup script (`Sunturn/Content/Python/`)

## Ne yapar? / What it does
Unreal Editor açılınca `init_unreal.py` kendiliğinden çalışır, editör yüklenmeyi bitirene kadar
bekler ve sonra `sunturn_setup` paketini başlatır. Paket, sonraki editör karelerinde (tick)
azar azar çalışır; editör donmaz.

0. Yalnızca editörde çalışır: `-game` / bağımsız oyun sürecinde (`unreal.is_editor()` yanlış) hiçbir
   şey yapmaz. / Runs only in the editor; a `-game` / standalone process does nothing.
1. `SourceAssets/meshes/**/*.glb` ve `SourceAssets/audio/**/*.wav|.ogg` dosyalarının SHA-1 özetini alır.
   `Saved/SunturnImportState.json` ile karşılaştırır: yalnızca **yeni / değişmiş / projede kaybolmuş**
   dosyalar yeniden içe aktarılır. Durum dosyası her içe aktarmadan sonra yazılır: editör yarıda
   kapanırsa bir sonraki açılış kaldığı yerden devam eder (biten dosyalar tekrar aktarılmaz).
   / The state file is saved after every import, so an interrupted first run resumes.
   Sıra / order: önce mesh'ler, sonra `Content/Sunturn/Data/probe.json` içindeki `ambience` ve
   `ui_sounds` sesleri, sonra diğer sesler.
2. Her mesh `/Game/Sunturn/Gen/Meshes/<assetId>/` klasörüne, her ses `/Game/Sunturn/Gen/Audio/`
   klasörüne aktarılır. Hiçbir pencere açılmaz (otomatik içe aktarma). Bir yöntem başarısız olursa
   sıradaki denenir: `assettools_default` → `assettools_override` → `interchange_async`
   (ses için `soundfactory` → `assettools_default`).
3. Ne oluştuğu asset registry'den okunur (isimler tahmin edilmez), mesh sınırları ve malzeme slot
   adları okunur, `Content/Sunturn/Data/gen_manifest.json` yazılır. Manifest içe aktarma sırasında da
   (aynı biçimde) yazılır: mesh'lerden hemen sonra, probe seslerinden sonra ve her 25 seste bir.
   Oyun Play (PIE) içinde açıksa **F5** ya da Stop + Play hazır olanları yükler.
   / The manifest is also written while importing (same shape): after the meshes, after the probe
   sounds, then every 25 sounds. In Play, press F5 or Stop and Play again to load what is ready.
4. İsteğe bağlı "geliştirme" malzemeleri kurulur (`glow`, `tint_opaque`); hata olursa sadece o
   malzeme "ok": false olur, oyun Epic'in hazır malzemeleriyle çalışır.
5. Her şey kaydedilir; son satır: `Sunturn setup finished: N meshes, M sounds, K errors`.
   Bir şey içe aktarıldıysa hemen önceki satır F5 / Stop + Play hatırlatmasıdır.
   Çalışırken en az 5 saniyede bir `import progress: …` satırı yazılır. Pencere açılmaz.

Re-running is always safe: unchanged files are skipped, and the manifest is rebuilt from what exists.

## Yeniden çalıştırma / Re-running
Unreal Editor → **Window → Output Log** → alttaki kutuyu **Python** yapın ve yazın:

```python
import sunturn_setup; sunturn_setup.run()             # yalnızca yeni/değişen dosyalar
import sunturn_setup; sunturn_setup.run(force=True)   # her şeyi baştan içe aktar
sunturn_setup.status()                                 # ne durumda?
```
Otomatik çalışmayı kapatmak için: ortam değişkeni `SUNTURN_SETUP_DISABLE=1`.

## Zaman aşımları / Timeouts (`sunturn_setup/config.py`, tek tanım / single definition)
Bir yöntem, **hem** saniye **hem** tick sınırı aşılınca zaman aşımına uğrar (editör saniyesi = tick
sürelerinin toplamı). / A strategy times out only when BOTH limits are exceeded.

| setting | value | meaning |
|---|---|---|
| `SYNC_STRATEGY_TIMEOUT_S` / `_TICKS` | 60 s / 60 | sync import (AssetTools) still producing something |
| `SYNC_NOTHING_TIMEOUT_S` / `_TICKS` | 10 s / 200 | sync import returned and nothing appeared at all |
| `ASYNC_STRATEGY_TIMEOUT_S` / `_TICKS` | 180 s / 60 | Interchange async import (mesh strategy 3) |
| `AUDIO_RESCAN_EVERY` | 10 polls | a sound not visible yet: rescan the audio folder every 10th poll |
| `OGG_FAIL_STREAK` | 2 | .ogg files in a row that must fail (with SoundFactory not listing .ogg) before the rest are skipped |
| `PROGRESS_INTERVAL_S` | 5 s | longest gap between progress lines |
| `MANIFEST_EVERY_AUDIO` | 25 | intermediate manifest every N non-probe sounds |

## Günlük / Log
`<Proje>/Saved/Logs/SunturnSetup.log` (UTF-8). Bir önceki çalıştırma: `SunturnSetup-prev.log`.
Aynı satırlar Output Log'da `[sunturn]` önekiyle görünür. Hata ayıklama için ek ayrıntılar
(hangi yöntem kullanıldı, malzeme parametre adları, üçgen sayısı):
`<Proje>/Saved/SunturnSetupDetails.json`. Sorun bildirirken bu iki dosyayı gönderin.

## Manifest'i okumak / Reading the manifest
`Content/Sunturn/Data/gen_manifest.json` (C++ kabuğu ile paylaşılan biçim, sürüm 1):

| key | meaning |
|---|---|
| `meshes.<assetId>.path` | StaticMesh object path, e.g. `/Game/Sunturn/Gen/Meshes/cal_cube/cal_cube.cal_cube` |
| `meshes.<assetId>.slots` | material slot names in slot order (`opaque`, `emit_window`, …) |
| `meshes.<assetId>.bounds_cm` | mesh-local bounds `[minx,miny,minz,maxx,maxy,maxz]` in Unreal cm |
| `audio.<id>.path` | SoundWave object path |
| `enhancements.<name>` | `{"ok": true/false, "path": "..."}`; not-built ones also carry `"note"` |
| `errors` | everything that failed in the last run (empty = all good) |

A mesh missing from `meshes` failed to import (see `errors`); the game shows a placeholder for it.
The file is written atomically (`gen_manifest.json.tmp` + rename) several times per run, always in this
same shape; an intermediate one simply lists fewer entries.

Enhancement parameter names (for the shell): `glow` → `Color` (vector), `Intensity` (scalar);
`tint_opaque` → `BaseColor` (vector), `Roughness` (scalar).

## Yeni bir geliştirme malzemesi eklemek / Adding an enhancement material
In `sunturn_setup/materials.py`:
1. Write `def build_<name>(mat):` which adds nodes to an **empty** material with the helpers
   `_expr(mat, "MaterialExpressionX", x, y, prop=value)`, `_connect(src, dst, "A", 0)`,
   `_to_output(node, "MP_EMISSIVE_COLOR")`, `_set_enum(mat, "blend_mode", "BlendMode", "BLEND_ADDITIVE")`.
   Use only classes/properties listed in `docs/UE_API_FACTS.md` (the tests enforce this).
2. Add `Enhancement("<name>", "M_Sunturn_<Name>", 1, build_<name>, "description")` to `REGISTRY`
   (replace the stub if there is one). Bump the recipe number whenever you change the graph.
3. If the fake lacks a node class you need, add it to `pipeline/tests/fake_unreal/unreal.py` with its
   facts comment, then run `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`.

Stubs today (reported `"not built yet"`): `wind_foliage`, `water`, `sky_dome`, `particles`, `painterly_post`.

## Sık görülen sorunlar / Likely problems
- **`.ogg` not imported** → log: `SoundFactory does not list .ogg` … `ship a .wav twin`. Fix: put a
  `.wav` with the same id next to the `.ogg` in `SourceAssets` (the `.wav` wins automatically).
  One bad `.ogg` only fails itself; the remaining `.ogg` files are skipped only when SoundFactory
  does not list `.ogg` and 2 `.ogg` files in a row failed (log: `… the remaining .ogg files are skipped`).
- **A re-import fails but the old asset is still there** → log: `import failed, kept the previous asset`;
  the manifest keeps the working asset and the error is listed.
- **A mesh times out** → log: `strategy … failed: timed out … (nothing appeared)` for every strategy.
  Check the Output Log for Interchange errors about that file; run again with `force=True`.
- **An enhancement failed** → log: `enhancement glow failed: …`. Harmless: stock materials are used.
