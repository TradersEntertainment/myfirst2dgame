# PC round M0-F2: the clean friends' zip (2026-11-28)

**Sahip için (Türkçe):**
1. **Gönderilecek zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_498f270.zip` (**245 MB**, 256.384.304 bayt; açılınca 366 MB).
   İçinde Epic'in mankeni, logosu, emekli müzikler ve deneme klasörleri yok; kullanılmayan 120 MB'lık yapay zekâ eklentileri de çıkarıldı.
   Yanındaki `GONDERME_...zip` ve `Gundondu_0.1.0_98632c1.zip` eski sürümler: onları gönderme.
2. **Arkadaşlara göndermeden önce bir tek şey kaldı:** oyun henüz başka bir Windows kullanıcısında denenmedi (temiz bir hesapta
   açılıyor mu?). İstersen kendin dene (yeni bir standart kullanıcı aç, zip'i oraya çıkar, `Sunturn.exe`ye çift tıkla),
   ya da yardımcıya izin ver.
3. İzin vermek için yardımcının penceresine şunu yaz: **"Geçici bir yerel standart hesap açıp oyunu orada denemene, sonra
   hesabı ve klasörünü silmene izin veriyorum."**

## Build card

```
zip:        Gundondu_0.1.0_498f270.zip, 244.5 MB (256,384,304 bytes; archive folder 366 MB)   <- THE ONE TO SEND
            (step 4's zip without the NNE change: Gundondu_0.1.0_98632c1.zip, 357.8 MB, 375,201,714 bytes; archive 498 MB)
cold boot:  not re-measured (window after 2.0-2.3 s in both runs; M0-F measured 7.5 s to the first picture)
warm boot:  not measured
log path:   none: Shipping writes no log
second user: not tried (waiting for the owner)  SmartScreen: not re-tested  prerequisites: none asked on this PC
music:      0 of 11 in the containers (proved by UnrealPak.exe -List over Sunturn-Windows.utoc, Sunturn-Windows.pak, global.utoc)
starts:     feel lab phase B, full screen, no arguments (both zips)
```

## Steps

1. **Pull:** HEAD `0c136ef`. `git diff 3c0b480..HEAD -- Sunturn/Source` printed **nothing**. (`-- Sunturn/Config` shows
   only my own `DefaultEngine.ini` crash lines of M0-F, commit `2f6c336`.)
2. **`DefaultGame.ini`:** `+DirectoriesToNeverCook=(Path="/Game/Sunturn/Gen/Exp")` under
   `[/Script/UnrealEd.ProjectPackagingSettings]`, with a comment line. Commit `98632c1`.
3. **and 4. Moves out and back.** Each move was counted on both sides:

   | cook | out of Content before it | back afterwards |
   |---|---|---|
   | step 4 | `Gen/Meshes` (349 files) and 11 `mus_*.uasset`, to `.render-scratch\f2_out\` | 349 and 11 |
   | step 8 | the same | 349 and 11 |

   Content is as before.
   - **Step 4's cook:** `Paketle.bat arkadas` → **BASARILI**, `0.1.0+98632c1`, 0 errors, 0 warnings.
     Cook 32.85 s, stage 45.95 s, BuildCookRun 84.01 s.
   - **The meshes are not needed:** the lab looks the same without them (`compare_first_vs_second.jpg`: M0-F's
     start at the top left, F2's at the top right, F2 after J at the bottom). No missing-mesh symptom.
5. **Proof** (`UnrealPak.exe "<...>\Paks\<container>" -List`; the listings name paths as
   `../../../Sunturn/Content/...`, so `/Game/Characters` was also searched as `Characters/`):

   | string | step 4 zip (98632c1) | step 8 zip (498f270) |
   |---|---:|---:|
   | `mus_` | 0 | 0 |
   | `/Game/Characters` / `Characters/` | 0 / 0 | 0 / 0 |
   | `Mannequin` | 0 | 0 |
   | `T_UE_Logo` | 0 | 0 |
   | `Gen/Exp` | 0 | 0 |
   | `Gen/Meshes` | 0 | 0 |
   | `Plugins/NNE` | 24 assets | **0** |
   | `onnxruntime*`, `DirectML*` files in the archive | present | **0** |

   - Listing sizes for 98632c1: utoc 2455 lines, pak 1738, global 37.
   - **What is left (498f270):** `/Game/Sunturn/Gen/Audio` 228 assets / 30.7 MB, `Gen/Materials` 2, the loose data
     files 0.4 MB, and engine content: EngineSky 14.7 MB, EngineMaterials 6.6 MB, Interchange, Animation, VREditor
     and smaller.
   - The tables are in `asset_table_498f270.txt` and `asset_table_98632c1.txt`.
6. **Smoke test, both zips:**
   - **How:** extracted with Explorer's zip engine into `C:\Users\Public\Masaüstü\Oyun Deneme\` (and
     `Oyun Deneme 3\`), and launched with no arguments.
   - **Result:** the feel lab phase B, full screen. J struck (the record has `in 1 0 S`; the pole carries the flame).
     For 498f270 Space also jumped (`took_off` / `landed`). Esc quit.
   - **Pictures:** `packaged_start_498f270.jpg`, `packaged_after_J_498f270.jpg`.
   - **Read-me checks** (`OKU_BENI.txt`, read as UTF-8):
     - Turkish letters intact (15 lines with them);
     - `vc_redist.x64.exe` named twice;
     - both dialogs named: «Yayımcı doğrulanamadı» → «Çalıştır» and «Windows bilgisayarınızı korudu» → «Ek bilgi»
       / «Yine de çalıştır» (and in English);
     - 0 lines starting `[DOĞRULANACAK` or `[TO VERIFY`.
   - **`THIRD_PARTY.txt`:** valid UTF-8, Turkish letters intact, 0 such bracket lines.
7. **The first zip** is renamed `GONDERME_Gundondu_0.1.0_2f6c336.zip` (kept). Its test copies under
   `C:\Users\Public\Masaüstü\Oyun Deneme\` and `.render-scratch\motw\` are deleted. So are this round's two test
   folders afterwards: `C:\Users\Public\Masaüstü\` is empty again.
8. **NNE (optional, done):**
   - **What brings it:** `Engine/Plugins/NNE/NNEDenoiser/NNEDenoiser.uplugin` has `"EnabledByDefault" : true`, and it
     depends on `NNEDenoiserShaders` and **`NNERuntimeORT`** (`EnabledByDefault: false`, pulled in as a
     dependency). NNERuntimeORT carries `onnxruntime.dll` and `DirectML.dll`.
   - **The change:** both are now disabled in `Sunturn/Sunturn.uproject` (`"Enabled": false`; JSON checked).
     Commit `498f270`.
   - **The cook:** BASARILI, `0.1.0+498f270`, **0 errors, 0 warnings**. Build 22.29 s (the Shipping exe relinked
     without the plugins), cook 22.82 s, stage 44.42 s.
   - **Result:** zip 357.8 → **244.5 MB** (−113 MB); archive 498 → 366 MB. The lab opens and plays the same (step 6).
     **Kept.**
   - The editor build is not rebuilt in this round. The two plugins are engine plugins that simply do not load now.
     They serve path-traced denoising, which neither the lab nor the maquette uses. `Derle.bat` at the next round
     will show whether the editor target minds.
9. **Second Windows user:** not tried; no sentence from the owner in this session.

## Blocked once (reported, not worked around)

My permission system refused one smoke-test command with:
**"Remove-Item on system path '\d+' is blocked. This path is protected from removal."**
- The command was meant to delete `%LOCALAPPDATA%\Sunturn\` before a cold boot; the checker read a regular
  expression further down in the same script as a path.
- I did not retry the deletion. The smoke test then ran without clearing that folder, so this round has no new
  cold-boot number.

## Commits

- `98632c1`: `DefaultGame.ini`, never cook `Gen/Exp`.
- `498f270`: `Sunturn.uproject`, NNEDenoiser and NNERuntimeORT disabled.
- This report.
- **The zips and the staged folders are not committed** (`Saved\Builds\`).

## Editor path after the plugin change

Checked on HEAD `9d3aff7`, with NNEDenoiser and NNERuntimeORT disabled in `Sunturn.uproject`. No configuration or
facts file changed in this check.
- **`Derle.bat`** (its Build.bat call, `SunturnEditor Win64 Development`): `Target is up to date`,
  `Result: Succeeded`, exit 0, 2 s. No error, no warning, no line naming NNE, no prompt.
- **`Hisset.bat`** (plain):
  - The editor opens the feel lab phase B in game mode in 18 s, full screen (command line
    `-fullscreen -SunturnProbeFile=probe_feel -game`).
  - One J gave `lab 7.89s: contact port pole_takes_copy (post_1.port) hour 18:30 at x 54.00 y 1.74`, and Esc quit
    (`RequestExit(0, ...)`).
  - The log has **0 lines** naming NNE, Denoiser or NNERuntime, and 0 `Error:` lines. No dialog appeared.
- **Result:** the plugin change stays. Nothing was reverted. No game or editor is left running.
