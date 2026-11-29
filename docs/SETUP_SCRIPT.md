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
5. Her şey kaydedilir; son satır: `Sunturn setup finished: N meshes, M sounds, K errors (S s)`
   (S = geçen süre / elapsed seconds). Bir şey içe aktarıldıysa hemen önceki satır F5 / Stop + Play
   hatırlatmasıdır. Her dosya bitince bir satır yazılır; bir dosya 5 saniyeden uzun sürerse
   `import progress: … still working on <dosya> (<yöntem>, N s)` satırı gelir (N = o dosyanın
   başlamasından beri geçen gerçek süre). Pencere açılmaz.
   / Every finished file logs a line; when one file takes longer than 5 s, a
   `still working on …` line names it with the wall-clock seconds since it started.

Re-running is always safe: unchanged files are skipped, and the manifest is rebuilt from what exists.

## Yeniden çalıştırma / Re-running
Unreal Editor → **Window → Output Log** → alttaki kutuyu **Python** yapın ve yazın:

```python
import sunturn_setup; sunturn_setup.run()             # yalnızca yeni/değişen dosyalar
import sunturn_setup; sunturn_setup.run(force=True)   # her şeyi baştan içe aktar
sunturn_setup.status()                                 # ne durumda?
```
Otomatik çalışmayı kapatmak için: ortam değişkeni `SUNTURN_SETUP_DISABLE=1`.

## Pencere açmadan / With no editor window (2026-11-29, after PC round O)
`run()` işini editörün tick'ine bırakır; komut satırı komutu (`-run=pythonscript`) hiç tick atmaz, bu yüzden orada
yalnızca başlık satırı yazılır. Onun yerine aynı içe aktarmayı tek çağrıda baştan sona yapan `run_blocking()`:
/ `run()` works on the editor's tick, which the commandlet never gives; `run_blocking()` does the same import start to
end in one call:

```
"<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<project>\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound
```
Eşzamansız yöntem (`interchange_async`) tick ister: bu yolda atlanır (önce gelen iki AssetTools yöntemi eşzamanlıdır).
Günlüğün son satırı her zaman / The log's last line is always:
`SunturnSetup: blocking run done, N imported, M failed` (M = 0: temiz / clean). The call returns M plus the setup's
errors (0 = clean; -1 = not started, e.g. a ticked run is still going).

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
| `meshes.<assetId>.path` | StaticMesh object path, e.g. `/Game/Sunturn/Gen/Meshes/cal_cube/cal_cube/StaticMeshes/cal_cube.cal_cube` (UE 5.8.4; never guessed, always read from the registry) |
| `meshes.<assetId>.slots` | material slot names in slot order (`opaque`, `emit_window`, …) |
| `meshes.<assetId>.bounds_cm` | mesh-local bounds `[minx,miny,minz,maxx,maxy,maxz]` in Unreal cm |
| `audio.<id>.path` | SoundWave object path |
| `enhancements.<name>` | `{"ok": true/false, "path": "..."}`; not-built ones also carry `"note"` |
| `errors` | everything that failed in the last run (empty = all good) |

A mesh missing from `meshes` failed to import (see `errors`); the game shows a placeholder for it.
The file is written atomically (`gen_manifest.json.tmp` + rename) several times per run, always in this
same shape; an intermediate one simply lists fewer entries. It is strict JSON: never `NaN` / `Infinity`
(the C++ reader would reject the whole file). A mesh whose bounds come back NaN / infinite gets `0.0` on
that axis and a `WARN … non-finite bounds` line; a value that still cannot be written makes that one
write fail with an `ERROR could not write manifest …` line and the previous file stays.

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

## Gerçek Unreal Engine 5.8.4'te görülen (2026-11-27) / Seen on a real Unreal Engine 5.8.4 (2026-11-27)
İlk gerçek çalıştırma, sahibin Windows 11 bilgisayarında (kanıt: `docs/handoff/pc_runs/2026-11-27/`,
`SunturnSetup.log` ve `REPORT.md`). / First real run, on the owner's PC.

- **Sonuç / result**: `Sunturn setup finished: 3 meshes, 239 sounds, 0 errors`, hiç WARN / ERROR yok.
  242 dosya **46 s**'de (18:40:47 → 18:41:33): dosya taraması ~2 s, 3 mesh ~5 s, 239 ses ~36 s
  (kısa `.wav`'lar saniyede ~20, müzik `.ogg`'ları 1-2 s), malzemeler + kayıt ~3 s. / 242 files in
  46 s: scan ~2 s, meshes ~5 s, sounds ~36 s, materials + save ~3 s.
- **Mesh yöntemi / mesh strategy**: `assettools_default` (Interchange'in varsayılan glTF yığını) üç
  mesh'in üçünde de çalıştı; yedek yöntemlere gerek olmadı. Nanite her mesh'te kapatıldı.
- **Klasör düzeni / layout**: `X` dosyası `/Game/Sunturn/Gen/Meshes/X` hedefine aktarılınca
  Interchange dosya adında bir alt klasör ve tür klasörleri açar / Interchange adds a folder named
  after the file and one folder per asset type:
  ```
  /Game/Sunturn/Gen/Meshes/X/X/StaticMeshes/X     the StaticMesh (manifest path …/X.X)
  /Game/Sunturn/Gen/Meshes/X/X/Materials/<name>   one per glTF material, named after it (= slot name)
  /Game/Sunturn/Gen/Meshes/X/X/Textures/<name>    named after the glTF images (cal_board_basecolor …)
  ```
  Betik isim tahmin etmez (registry'den okur), bu yüzden bu düzen değişiklik gerektirmedi. Değişen bir
  mesh yeniden aktarılırken `Meshes/X/` klasörünün **tamamı** silinir. / Nothing needed changing: the
  script reads names from the registry, and a changed mesh replaces the whole `Meshes/X/` folder.
  Slots of `cal_board`: `['opaque', 'emit_test', 'foliage']`.
- **SoundFactory biçimleri / formats**: `wav, aif, aiff, ogg, flac, opus, mp3`. Her `.ogg` (ambiyans,
  döngü, müzik) `soundfactory` ile aktarıldı; `.wav` ikizine gerek yok. / Every `.ogg` imported.
- Testlerdeki sahte `unreal` modülü (`pipeline/tests/fake_unreal`) artık varsayılan olarak tam bu
  düzeni ve biçim listesini, motor sürümünü 5.8.4 olarak üretir; eski düz (flat) düzen yalnızca açık
  bir test seçeneğidir (`_sim.mesh_layout = "flat"`). / The test fake now reproduces exactly this by
  default; the old flat layout is an explicit test option.
- Bilinen açık / open item (REPORT.md, round 2): `cal_axes` and `cal_cube` render with the Default
  Material in `-game` ("missing usage flag InstancedStaticMeshes") — the imported materials need the
  instanced-static-mesh usage. Not handled by the setup yet.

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
