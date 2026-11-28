# PC round M0-F: the friends' zip, the first packaged build (2026-11-28)

**Sahip için (Türkçe):**
1. **Paket nerede:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_2f6c336.zip` (480 MB; açılınca 622 MB). Çift
   tıklayınca his laboratuvarının B bölümü açılıyor. Bu zip bilgisayarında kaldı: hiçbir yere yüklenmedi, git'e girmedi.
2. **Kendin bir kez dene:** zip'e sağ tıkla → "Tümünü ayıkla" → açılan klasörde `Sunturn.exe`ye çift tıkla. Windows "Yayımcı
   doğrulanamadı" ya da "Windows bilgisayarınızı korudu" derse "Çalıştır" ya da "Ek bilgi → Yine de çalıştır" de. Esc ile çıkarsın.
3. **Arkadaşlara HENÜZ GÖNDERME.** İki şey eksik. (a) Zip'in içinde Epic'in örnek mankeni ve Unreal logosu dokusu var:
   eski bir deneme klasöründen geliyor; yönetmen onu dışarıda bırakan ikinci bir paket isteyecek. (b) İkinci Windows
   kullanıcısıyla deneme yapılmadı. İzin vermek istersen yardımcının penceresine şunu yaz: **"Geçici bir yerel standart
   hesap açıp oyunu orada denemene, sonra hesabı ve klasörünü silmene izin veriyorum."**

## Build card

```
zip:        Gundondu_0.1.0_2f6c336.zip, 479.8 MB (503,086,504 bytes; archive folder 622 MB)
cold boot:  7.5 s to first non-black frame; window after 2.1 s (owner's account, Turkish path, caches cleared: %LOCALAPPDATA%\Sunturn yes (it did not exist), NVIDIA DXCache no) [RTX 3090, not the modest machine]
warm boot:  not measured cleanly (the try gave 10.7 s, but a second game copy was running behind a firewall dialog; invalid)
log path:   none: Shipping writes no log (no *.log under %LOCALAPPDATA%\Sunturn\)
second user: not tried (waiting for the owner)  SmartScreen: not shown in my test; "Dosya Aç - Güvenlik Uyarısı" shown instead (see §8)  prerequisites: none asked (this PC has them)
music:      0 of 11 in the containers (proved by UnrealPak.exe <utoc|pak> -List over Sunturn-Windows.utoc, Sunturn-Windows.pak and global.utoc: every id 0 hits, any "mus_" 0 hits)
starts:     feel lab phase B (the strip with the lamp posts; "Bir deneme düzeneği; oyunun görüntüsü değildir"), full screen, no arguments
```

**Blocker found (not in the brief's list): Epic sample content is in the zip.**
- `/Game/Characters/Mannequins/`: 13 assets, about 4.8 MB:
  - `SKM_Manny_Simple`, `SK_Mannequin`, `PA_Mannequin`;
  - `M_Mannequin`, `MI_Manny_01_New`, `MI_Manny_02_New`;
  - six `T_Manny_*` textures;
  - **`T_UE_Logo_M`**.
- They are cooked because `DefaultGame.ini` always cooks `/Game/Sunturn/Gen`. In it, this PC's local round-7
  experiments `Gen/Exp/` (`rtg`, `rtg2`, `rtg3`, `rtg4`, `woman_manny`, `woman_fbx`, `LaleMotion`; 46 assets,
  20 MB) reference the mannequin.
- The feel lab does not use `Gen/Exp`.
- **Smallest fix, for the next cook (not done; one cook per the brief):** under
  `[/Script/UnrealEd.ProjectPackagingSettings]` in `DefaultGame.ini`, add
  `+DirectoriesToNeverCook=(Path="/Game/Sunturn/Gen/Exp")`, re-cook, and re-list.
- Until then this zip should not leave the PC.

## §3 / §3b

- **Pull:** HEAD `7955cd5`. `git diff 3c0b480..HEAD -- Sunturn/Source Sunturn/Config` printed **nothing**.
- **Build:** the editor module was already built clean from the same C++ in round B. The packaging's own build step
  compiled Shipping: `Build command time: 144.84 s`, with `Success - 0 error(s), 0 warning(s)` in the log.
- **§3b (crash reports):** UE 5.8.4 reads the key from the *editor* settings ini:
  `GConfig->GetBool(TEXT("/Script/UnrealEd.CrashReportsPrivacySettings"), TEXT("bSendUnattendedBugReports"), bSendUnattendedBugReports, GEditorSettingsIni);`
  (`Runtime/Core/Private/Windows/WindowsPlatformCrashContext.cpp:783`).
  - A non-editor build reads only `GConfig->GetBool(TEXT("CrashReportClient"), TEXT("bImplicitSend"), bImplicitSend, GEngineIni);`
    (:790). Its default is `bool bImplicitSend = false;` (:764).
  - `bAgreeToCrashUpload` does not exist in that Windows file (only in `UnixPlatformCrashContext.cpp`), so I did not
    add it.
  - `DefaultEngine.ini` now has `[/Script/UnrealEd.CrashReportsPrivacySettings] bSendUnattendedBugReports=False`
    (states intent) and `[CrashReportClient] bImplicitSend=False`, both commented (commit `2f6c336`).
  - **No `CrashReportClient.exe` is staged.** UAT stages it only with `-crashreporter`
    (`CopyBuildToStagingDirectory.Automation.cs:2205`; `BaseGame.ini:110 IncludeCrashReporter=False`).
  - The game did write `%LOCALAPPDATA%\Sunturn\Saved\Config\CrashReportClient\UECC-Windows-*\CrashReportClient.ini`
    (three folders): settings files the engine creates, not a client.

## §4 Switches (UE 5.8.4 automation sources; read by a read-only search agent)

- **`-iostore`:** `ProjectParams.cs:814`. Also the default: `BaseGame.ini:94 bUseIoStore=True`. `-pak` alone would
  still give IoStore unless `-skipiostore` is passed.
- **`-prereqs`:** `ProjectParams.cs:945`. **It stages `Engine\Extras\Redist\en-us\vc_redist.x64.exe` (and
  `vc_redist.arm64.exe`), not `UEPrereqSetup_x64.exe`**: `WinPlatform.Automation.cs:209` has that line commented out,
  and the file is not in the engine install.
  - The bootstrap `Sunturn.exe` asks "The following component(s) are required … install them now?" (Yes/No).
  - It then runs vc_redist with `/passive /norestart`: progress UI, no input.
  - Both points come from the strings in `BootstrapPackagedGame-Win64-Shipping.exe`; its source is not in this
    install.
- **`-archivedirectory`:** `ProjectParams.cs:940`; `DeploymentContext.cs:513-515` appends `Windows`. It was
  confirmed: the archive is `stage_0.1.0_2f6c336\Windows\`.
- **`-nodebuginfo`:** `ProjectParams.cs:964`; `CopyBuildToStagingDirectory.Automation.cs:3043-3045`. There is no
  `.pdb` in the archive (checked).
- **The other switches:**
  - `-clientconfig` :1140, `-compressed` :856, `-unattended` :1053, `-build` :735, `-stage` :905, `-archive` :939
    (all `ProjectParams.cs`);
  - `-utf8output` and `-noP4`: `Automation.cs:465`, `:470`.
- Nothing missing; no switch rejected.

## §5 The run

- **Started:** `Sunturn\Paketle.bat arkadas`. The argument reached the script (`MAQUETTE=2`), so no change was needed.
- **Banner:** **BASARILI**, version `0.1.0+2f6c336`, **not dirty**. The untracked folders of other sessions did not
  count.
- **Times:** wall time 7.6 min.
  - `Build command time: 144.84 s`;
  - `Cook command time: 216.75 s` (a full cook);
  - `Stage command time: 57.20 s` (pak and IoStore inside);
  - `Archive command time: 0.38 s`;
  - `BuildCookRun time: 430.88 s`.
- **Package log:** `package.log`, with the profile path masked. One line contains the word "warning"; the result
  line is `Success - 0 error(s), 0 warning(s)`.
- **Zip:** 479.8 MB. The archive folder is 622 MB.
- **Largest files:**
  - `Sunturn-Windows.ucas` 376 MB;
  - `Sunturn-Win64-Shipping.exe` 167 MB;
  - `vc_redist.x64.exe` 18.6 MB;
  - `DML/x64/DirectML.dll` 18.5 MB;
  - `NNERuntimeORT/.../onnxruntime.dll` 17.3 MB;
  - `vc_redist.arm64.exe` 11.8 MB;
  - `Sunturn-Windows.pak` 11.3 MB;
  - `GFSDK_Aftermath_Lib.x64.dll` 5.8 MB;
  - `d3d12SDKLayers.dll` 4.9 MB;
  - `D3D12Core.dll` 4.8 MB.
- **NNE and onnxruntime (about 120 MB, enabled engine plugins):** they look unused by the game and are worth
  disabling in a later round to shrink the zip.

## Difference 2: music, and what is in the zip

- **The 11 `mus_*` assets:** they are in the flat folder `Content/Sunturn/Gen/Audio/` (228 other audio assets beside
  them), so no folder of their own.
  - I moved the 11 `.uasset` files to `C:\Sunturn\.render-scratch\music_out\` before the cook. I moved them back
    after it (11 are back).
  - `DefaultGame.ini` was not changed for this.
- **Proof:**
  - `UnrealPak.exe Sunturn-Windows.utoc -List` (3175 lines), the same for `Sunturn-Windows.pak` (1738) and
    `global.utoc` (37).
  - Each of the 11 ids gives **0** hits, and the string `mus_` gives **0** hits.
- **Before the cook, `/Game/Sunturn/Gen` held:**
  - `Audio` 239 assets / 223 MB;
  - `Exp` 46 / 52 MB;
  - `Materials` 2 / 1 MB;
  - `Meshes` 349 / 180 MB.

**In the containers (by folder; full table in `asset_table.txt`):**

| folder | assets | MB |
|---|---:|---:|
| `/Game/Sunturn/Gen/Audio` | 228 | 30.7 |
| `/Game/Sunturn/Gen/Meshes` | 349 | 100.9 |
| `/Game/Sunturn/Gen/Exp` (local experiments; see the blocker) | 46 | 20.2 |
| `/Game/Sunturn/Gen/Materials` | 2 | 0.0 |
| **`/Game/Characters/Mannequins` (Epic sample content, incl. `T_UE_Logo_M`)** | 13 | 4.8 |
| engine: `/Engine/Plugins/NNE` | 24 | 103.2 |
| engine: `/Engine/Content/EngineSky` (volumetric clouds) | 25 | 14.7 |
| engine: `EngineMaterials`, `Interchange`, `Animation`, `VREditor`, `BasicShapes` and smaller | — | about 14 |

The project's data files (`Content/Sunturn/Data/*.json`) are loose in the `.pak`: about 0.4 MB.

## §6 Cook check

`SunturnCookCheck.txt` reported **311 of 311 paths missing**, including the six `/Engine/BasicShapes/*`. This is the
check's path layout, not the cook:
- 5.8 cooks into a Zen store: `Saved\Cooked\Windows\` holds `Engine\`, `Sunturn\` and `ue.projectstore`, with **no
  loose `.uasset` files** to look up.
- The container listing shows the basic shapes **are** cooked
  (`../../../Engine/Content/BasicShapes/Cube.uasset` and the rest), and so is all Gen audio and meshes.
- So I did **not** add the `/Engine/BasicShapes` line, and `tools/version.py cook-check` was not edited (per §6.4).
  It should read the container listing instead.

## §7a The Turkish path, the owner's account

- **Extraction:** `C:\Users\Public\Masaüstü\Oyun Deneme\`. I extracted with Explorer's own zip engine
  (`Shell.Application` → `CopyHere`), not by hand-clicking, because I cannot click. It took 8 s.
- **Boot times:** in the build card.
- **What opened:** feel lab phase B, full screen (2560×1440), with the label. Pictures: `packaged_start.jpg`,
  `packaged_after_J.jpg`.
- **J** struck post 1's lamp; the pole carries its flame afterwards. **Esc** quits (in 1-2 s).
- **The keys, in this Shipping build:**
  - **F1:** two overlays. The engine diagnostics ("130 fps · UE 5.8.4 … viewport 2560x1440 …") and the lab's live
    numbers. **They print the full path `C:/Users/<user>/AppData/Local/Sunturn/Saved/...` on screen.**
  - **F2:** no visible change.
  - **F5:** no visible change. It reloads `feel.json`, which in a packaged build is inside the pak.
  - **F9:** writes `SunturnDiagnostics.txt` and a screenshot, and shows a banner with the same full path.
  - **Console key** (`` ` ``): nothing opens.
  - No English engine dialog, other than the one below.
- **Frame rate and memory:** 130 fps in the lab at 2560×1440 on the 3090 (the F1 panel). `nvidia-smi`: 5.1-5.6 GB
  in use on the whole card, of which about 3 GB is the desktop. So the game uses roughly 2-2.5 GB, at 99 % GPU
  (no frame cap).
- **A Windows Firewall dialog appeared over the first launch:**
  - "Windows Güvenliği — Ortak ve özel ağların bu uygulamaya erişmesine izin vermek istiyor musunuz?", for
    **UnrealPak** (Epic Games, Inc.). Picture: `firewall_unrealpak_over_game.jpg`.
  - It was most likely raised by my `UnrealPak -List` run just before, not by the game.
  - It took the keyboard focus, so that first test's keys and Esc went nowhere.
  - I did not answer it (the firewall is the owner's choice). It was gone at the next launch.
- **Files the game writes:** `%LOCALAPPDATA%\Sunturn\Saved\`:
  - `SunturnFeel_<date>.txt` (the session records, every 10 s and at quit);
  - `SunturnDiagnostics.txt` (F9);
  - `Screenshots\Windows\ScreenShot00000.png` (F9);
  - `Config\Windows\GameUserSettings.ini`, `Config\CrashReportClient\UECC-*\CrashReportClient.ini`;
  - `Sunturn_PCD3D_SM6.upipelinecache`.
  - No `.log`.

## Point 4: the read-me's three lines

- **(a) Wrong, corrected.** The archive has `Engine\Extras\Redist\en-us\vc_redist.x64.exe` (and the arm64 one), not
  `UEPrereqSetup_x64.exe`. `tools/version.py` now names `vc_redist.x64.exe` in both languages, with a comment saying
  what was checked. This zip still carries the old line; the next `Paketle.bat` writes the new one.
- **(b) Partly verified.** In a run of the packaged build, the session record shows:
  - Space: a jump, with `took_off` and `landed`;
  - K: the cap (`C`);
  - E: back to the start (`H`);
  - J: the strike (`S`);
  - Esc: quit.
  A / D, S and Shift were sent but do not show: the test's synthetic taps are too short to register as held keys
  (the same as in round A). Not a failure, but not verified here. The pad keys could not be tried (no pad).
- **(c) Session records:** `%LOCALAPPDATA%\Sunturn\Saved\SunturnFeel_<yyyy.mm.dd-hh.mm.ss>.txt`.
  - **The user name in the archive:** 0 real occurrences. Six byte matches in `msquic.dll` and
    `Sunturn-Win64-Shipping.exe` are all inside OpenSSL's "Montgomery Multiplication" string; this PC's user name is
    a substring of that word.
  - **In `%LOCALAPPDATA%\Sunturn\`:** only `SunturnDiagnostics.txt` holds a path under `%USERPROFILE%` (1 file).
    The session records hold none.
  - **On screen:** the F1 panel and the F9 banner show the player's own profile path. That is harmless for the
    player, but a friend who sends back a screenshot or the F9 report sends their own Windows user name.
    Worth hiding in a friends' build (B-002).

## §8 The stranger's Windows

- **Mark-of-the-Web:**
  - I made a copy of the zip with `Zone.Identifier` `ZoneId=3` and extracted it with Explorer's engine. The mark
    carried over: `Sunturn.exe` has its own `Zone.Identifier`.
  - Starting it (ShellExecute from PowerShell) showed **"Dosya Aç - Güvenlik Uyarısı"**: "**Yayımcı doğrulanamadı.
    Bu yazılımı çalıştırmak istediğinizden emin misiniz?**", Yayımcı: "Bilinmeyen Yayımcı", buttons "Çalıştır" /
    "İptal". Picture: `motw_security_warning.png`. I pressed İptal.
  - **SmartScreen's "Windows bilgisayarınızı korudu" did not appear in this test.** It may still appear on a real
    Explorer double-click of a downloaded file. So the read-me's SmartScreen line is **unverified**; it would be
    wise for it to name both dialogs.
  - "Run anyway" was not tried.
- **Defender:** `MpCmdRun -Scan -ScanType 3 -File "C:\Users\Public\Masaüstü\Oyun Deneme"` → "**found no threats**".
  Also installed: Malwarebytes and Norton Security. Neither raised anything during the runs.
- **Long paths:**
  - The longest relative path in the archive is 86 characters, and `LongPathsEnabled=1` here.
  - Extracting to `C:\Users\<a 30-letter name>\Downloads\Gundondu_0.1.0_2f6c336\Gundondu_0.1.0_2f6c336\` gives
    about 96 + 86 = about 182 characters, under 260.

## Not done

- **§7b second user:** waiting for the owner. The sentence is in the Turkish lines above.
- **NVIDIA shader cache:** not cleared (the owner is not here).
- **The pad:** still none connected.

## Changes (commits)

- `2f6c336` `Sunturn/Config/DefaultEngine.ini`: the two crash lines (§3b).
- `tools/version.py`: the prerequisites line (a), in Turkish and English, plus a comment on what was checked.
- Not changed: `Paketle.bat` (the argument worked), `DefaultGame.ini` (the music was moved for the cook instead, and
  the basic shapes line is not needed).
- **The zip and the staged folder are not committed:**
  - `Saved\Builds\Gundondu_0.1.0_2f6c336.zip`;
  - `Saved\Builds\stage_0.1.0_2f6c336\`;
  - the test copies in `C:\Users\Public\Masaüstü\Oyun Deneme\` and `C:\Sunturn\.render-scratch\motw\`.
