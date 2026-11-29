# Feel lab round Keys (one hand on W A S D, the other on the mouse): PC report, 2026-11-29

**Yeni tuşlar, masaüstündeki Gündöndü kısayoluyla (ya da `C:\Sunturn\GUNDONDU.bat` ile) açtığın oyunda var:** `C:\Sunturn\Oyun` artık bu turun sürümü, `0.1.0+796197e`.

**Sahip için (Türkçe):**
1. Derleme temiz: 0 hata, 0 uyarı. Üç yeni tuş adı (R, Sol Ctrl, orta fare tuşu) Unreal'da sorunsuz derlendi.
2. Dört kayıt birebir tuttu. B kaydı tuşların yolundan da geçirildi; o da birebir tuttu, hiç uyarı yok.
3. Tuşları elle denemedim (bölüm 5'i sen deneyeceksin). Ekranın sağ altındaki üç satır tam ve doğru; Türkçe harflerde bozukluk yok.

**Done:** sections 2, 3, 4 and 6, as the director asked. **Section 5 (keys by hand) was skipped:** the owner will try
them himself.
- HEAD is `796197e`; nothing of mine is committed but this report.
- Every start used the silent path (hidden, off-screen, `-nosound`, never `-log`); the watchdog never fired.
- No Python or Blender process was running before any GPU start, and the owner's game was not running.

## 2. Build

`Build.bat SunturnEditor Win64 Development`: **Succeeded, 0 errors, 0 warnings** (61 s). `EKeys::R`,
`EKeys::LeftControl` and `EKeys::MiddleMouseButton` compile. No fix.

## 3. The replays (silent)

| record | marks | events | digest | result |
|---|---|---|---|---|
| A | 17 OK, 0 MISMATCH | 137/137 | `687493cdf1204f21` | **RESULT OK** |
| B | 19 OK, 0 MISMATCH | 95/95 | `e8476e68a6db4556` | **RESULT OK** |
| goal | 8 OK, 0 MISMATCH | 50/50 | `34c1bfed92fb8254` | **RESULT OK** |
| showpiece (`feel_playthrough_breath_replay.txt`) | 29 OK, 0 MISMATCH | 128/128 | `8425b391d40eb753` | **RESULT OK** |
| **B with `-SunturnDemoReplayKeys`** | 19 OK, 0 MISMATCH | 95/95 | `e8476e68a6db4556` | **RESULT OK** |

In the keys run, `replay keys: ... got [...]` warnings: **0**. Its only `replay keys` line is
`replay keys: 19 frames waited for the controller to read the levels`.

## 4. The start still

`Keys_start.jpg` (silent, `-SunturnShot=3`); the panel enlarged in `Keys_panel.jpg`.
- **The three lines read exactly as the brief gives them.**
- **Every glyph is whole:** `ı ş ğ ç ö ü`, the en dash in `1–5` and the apostrophe in `R'ye`. There are no boxes.
- **Nothing runs past the panel or the screen.** The English line is the tightest: it ends a few pixels inside the
  panel's right edge, as the Linux measure predicted (967 of 968).

## 6. The owner's copy, without a zip: `Paketle.bat oyna`, its first run

- **Before the cook:**
  - `git status` showed no tracked change.
  - `Gen/Meshes` (349 files) and the 11 `mus_*.uasset` were parked in `.render-scratch/Keys_out/` and brought back
    after the cook; the counts match (349, 11).
  - The owner's game was not running (`tasklist`: no `Sunturn.exe`).
- **The script worked on its first run:** exit 0, 173 s. Its end, as printed:
  ```
  BASARILI  (success)   surum / version 0.1.0+796197e
  Oyun / game: "C:\Sunturn\Oyun"   (zip yok / no zip)
  UYARI: bazi dosyalar pisirilmemis olabilir - "C:\Sunturn\Sunturn\Saved\Logs\SunturnCookCheck.txt"
  Oynamak icin: "C:\Sunturn\GUNDONDU.bat" dosyasina cift tikla.
  To play: double-click GUNDONDU.bat beside the Sunturn folder.
  ```
  `SunturnPackage.log` ends with `Installed: "C:\Sunturn\Oyun" (no zip)`.
- **The result:**
  - `C:\Sunturn\Oyun\Sunturn.exe` exists. The folder is 488 MB.
  - `Oyun\Sunturn\Content\Sunturn\Data\version.json` reads `"hash": "796197e"`, `"string": "0.1.0+796197e"`,
    `"dirty": false`.
  - **`C:\Sunturn\Oyun_eski` is gone, the stage folder is gone, and no zip was made.**
  - `Saved\Builds` holds only `symbols\` (`0.1.0_ad245f0` and the new `0.1.0_796197e`).
  - The Desktop shortcut `Gündöndü` points at `C:\Sunturn\Oyun\Sunturn.exe`, so it starts the new build.
- **The cook-check warning is the same false alarm as round Body.** It reports `408 ... 408 missing from
  Saved\Cooked\Windows`, yet the container holds those paths (below).
- **Container proof** (`UnrealPak -List` over `C:\Sunturn\Oyun\Sunturn\Content\Paks`: `Sunturn-Windows.utoc`, `.pak`
  and `global.utoc`):

  | string | count |
  |---|---:|
  | `mus_` | 0 |
  | `Characters/` | 0 |
  | `Mannequin` | 0 |
  | `T_UE_Logo` | 0 |
  | `Gen/Exp` | 0 |
  | `Gen/Meshes` | 0 |
  | `Plugins/NNE` | 0 |
  | onnxruntime / DirectML files | 0 |
  | `Gen/Backdrops/bkd_gurup_` | 24 |
  | `Gen/Backdrops/bkd_serit_` | 152 |
  | **`Gen/Kit/pk_`** | **536** |
  | **`Gen/Body/`** | **8** |
  | her parent `FBXLegacyPhongSurfaceMaterial` | 1 |
  | `M_Sunturn_Card` | 1 |
  | the Interchange glTF parents `MI_Default_*` | 6 |
  | `Gen/Audio/amb_` / `Gen/Audio/sfx_` | 46 / 178 |

## Not done

- **Section 5 (keys by hand):** skipped at the director's word; the owner will try them.
- **The packaged exe's first start:** not tried; the owner was at the PC.

**Stopping here, as the owner asked** ("Temizlik ve WASD tuş işi bitince tamamen DUR"). Nothing is running, and I
start nothing more until he writes.
