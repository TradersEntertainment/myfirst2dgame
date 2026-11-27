# PC round M0: the first double-click zip (light maquette, Win64 Shipping), the archive copy, the toolchain report

For the helper session on the owner's PC (Windows 11, UE 5.8.4 at `D:\Epic Games\UE_5.8`, MSVC 14.44, RTX 3090, repo
at `C:\Sunturn`). Written 2026-11-27 (night) by the technical director, package m0-ship-proof
(`docs/handoff/briefs/quality/m0-ship-proof.md`; QUALITY_BAR §10 T-4, T-6, T-8; technology-production P12, AD-59, AD-61).

**Sahip için (Türkçe, 3 satır):** Bu turda yardımcı ilk kez oyunu "paketleyecek": Unreal'sız bir bilgisayarda çift
tıklamayla açılan bir zip. İçinde yalnızca ışık maketi var (deneme düzeneği, oyunun görüntüsü değildir). Sizden iki
şey isteyeceğiz, toplam ~15 dakika: (1) zip'i bir kez çift tıklayıp açılıp açılmadığını söylemek; (2) isterseniz
ikinci bir Windows kullanıcısı açıp aynısını orada denemek (§7'deki kart). Bu zip **kimseye gönderilmez**.

**Nothing in this round has run before.** `Sunturn/Paketle.bat` and the `cook-check` of `tools/version.py` were written on
Linux and never executed on Windows. The BuildCookRun switches are marked [doc] (named in Epic's 5.9 documentation) or
[unv] (from UE 4.27–5.x practice, unverified for 5.8): you verify each one (§4). Do not pretend a step passed: write what
you saw.

## What may change in this round

- **You may edit**: `Sunturn/Paketle.bat` (smallest fix that makes it work; report the diff), and — only where a section
  below says so — `Sunturn/Config/DefaultGame.ini`, `Sunturn/Config/DefaultEngine.ini`, `Sunturn/Sunturn.uproject`.
- **You may not**: change any C++ (Shell or Core), any file under `Content/Sunturn/Data/` in git (the maquette start is
  done only in the *staged copy* by `Paketle.bat`), commit a zip, a staged folder, `version.json` or `_big/`.
- **Commit and push** to the session branch: the report folder, `toolchain_reported.json`, the saved terms PDFs, and any
  of the allowed edits above, each with its reason in the commit message.

## 0. First, before anything else: copy the paid generations that exist only here (5 minutes)

`pipeline/_explore/lale_round1/_big/` (git-ignored) holds **12 Tripo files that exist on no other machine**: the model and
rigged GLBs of Lale candidates a, c, d, e, g and two pole-head tests (`docs/legal/GENERATIONS.md` §2). Their Tripo
download links expire on **2026-11-28 around 20:30 UTC**.

1. Copy the whole folder `C:\Sunturn\pipeline\_explore\` (≈ 400 MB with `_big/`) to the owner's OneDrive:
   `%OneDrive%\Gundondu_Arsiv\2026-11-27\_explore\` (OneDrive is the durable copy chosen as option A in GENERATIONS.md §5;
   if `%OneDrive%` is empty or not syncing, copy to `D:\Gundondu_Arsiv\2026-11-27\` and say so).
2. Report: the number of files and bytes copied (`robocopy` summary), and `dir /s` of the `_big` copy (12 files expected:
   `lale_r1_{a,c,d,e,g}_{model,rigged}.glb`, `pole_head_b_kandil_model.glb`, `pole_full_test_model.glb`).
3. Do not move or delete anything in the repository.

## 1. Toolchain report (5 minutes) → `toolchain_reported.json`

Write `docs/handoff/pc_runs/<date>/m0/toolchain_reported.json` (date = the day you run, `YYYY-MM-DD`) with exactly these
keys (values as strings); the Linux gate compares them with `docs/TOOLCHAIN.md` (`python3 tools/version.py toolchain-check`):

```json
{
  "ue_version": "5.8.4",
  "ue_changelist": "<Engine\\Build\\Build.version: Changelist>",
  "ue_install_dir": "D:\\Epic Games\\UE_5.8",
  "ue_auto_update": "on|off",
  "msvc_toolset": "<the toolset UBT used, from the Derle.bat log: 'Using Visual Studio 2022 14.44.xxxxx toolchain'>",
  "visual_studio": "<VS 2022 version, e.g. 17.14.45>",
  "windows_sdk": "<the SDK UBT used, from the same log>",
  "gpu_driver": "<NVIDIA driver version>",
  "reported_by": "PC helper, round M0",
  "reported_at": "<UTC time>"
}
```

**Auto-update:** in the Epic Games Launcher, Library → the 5.8 engine tile → ▾ → is "Auto-Update" ticked? If the owner is
there, ask him to untick it (`docs/TOOLCHAIN.md` has his Turkish card); you may not be able to click the launcher yourself:
then report what you can read (the launcher's settings file under `%LOCALAPPDATA%\EpicGamesLauncher\Saved\Config\Windows\`)
and say "not confirmed".

## 2. Save two licences we cannot read from Linux (10 minutes)

The Linux machine gets HTTP 403 from these pages. Open each in a browser on this PC and save it as PDF (Print → Save as PDF)
into `docs/legal/terms/` with the date in the name:

| Page | Save as |
|---|---|
| `https://www.unrealengine.com/en-US/eula/unreal` (the Unreal Engine EULA; note its version/date line) | `docs/legal/terms/<date>_unreal_engine_eula.pdf` |
| the Notice of Distribution form or FAQ entry (`https://www.unrealengine.com/en-US/faq`, search "Notice of Distribution") | `docs/legal/terms/<date>_unreal_notice_of_distribution.pdf` |
| `https://www.tripo3d.ai/terms` (Tripo Terms of Service; note the date) | `docs/legal/terms/<date>_tripo_terms_of_service.pdf` |
| `https://www.tripo3d.ai/help/privacy-policy/can-i-use-models-commercially` | `docs/legal/terms/<date>_tripo_help_commercial.pdf` |

If a page needs a login or refuses, write that in the report. Do not summarise the terms yourself beyond one line each
("last updated …"): the director reads them.

## 3. Pull and build the editor (as in every round)

Close the editor. Pull. Run `Sunturn\Derle.bat`: expected 0 errors, 0 warnings (report any). Then start the editor once
(double-click `Sunturn.uproject`) only if `Content\Sunturn\Gen\` is empty or `Content\Sunturn\Data\gen_manifest.json` is
missing: the setup imports the assets, and the cook needs them. Close it again before packaging.

## 4. Verify the switches before the first run (15 minutes)

`Paketle.bat` runs (one line):

```
RunUAT.bat BuildCookRun -project="<C:\Sunturn\Sunturn\Sunturn.uproject>" -noP4 -platform=Win64 -clientconfig=Shipping
  -build -cook -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="<...\Saved\Builds\stage_<ver>>"
  -nodebuginfo -utf8output -unattended
```

For **each** switch, find it in the 5.8.4 automation sources and quote the line (file:line), or say "not found":
`D:\Epic Games\UE_5.8\Engine\Source\Programs\AutomationTool\Scripts\` (look in `ProjectParams.cs`, `BuildCookRun.Automation.cs`,
`CopyBuildToStagingDirectory.Automation.cs`). If the sources are not in the launcher install, run
`RunUAT.bat BuildCookRun -help > uat_help.txt` and quote that instead. In particular:

1. `-iostore`: is it the default in 5.8 (then harmless), and does `-pak` alone still work?
2. `-prereqs`: what does it stage (expected `Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe`) and does the bootstrap
   `Sunturn.exe` run it silently or ask?
3. `-archivedirectory`: in 5.8, is the archive written to `<dir>\Windows\` (UE5 name) or elsewhere?
4. `-nodebuginfo`: confirm the `.pdb` is left out of the archive. (`Paketle.bat` keeps `Binaries\Win64\Sunturn-Win64-Shipping.pdb`
   under `Saved\Builds\symbols\<ver>\` for crash dumps.)
5. Anything 5.8 needs that is missing (e.g. `-target=Sunturn`, `-nocompileeditor`, `-installed`): add it to `Paketle.bat` only if
   the first run fails without it, and say why.

## 5. The dry run: `Sunturn\Paketle.bat` (20–60 minutes; mostly shader compilation)

Double-click `Sunturn\Paketle.bat` (or run it from a console in `C:\Sunturn\Sunturn` and answer the final `pause`). It:
writes `Content\Sunturn\Data\version.json` via `tools\version.py` (the engine's own Python; git from PATH or GitHub Desktop),
runs BuildCookRun, runs the cook check, replaces the **staged** `probe.json` with `probe_demo.json` (so a double-click opens the
maquette), copies `THIRD_PARTY.txt` and writes `OKU_BENI.txt` into the archive, keeps the `.pdb`, and zips to
`Sunturn\Saved\Builds\Gundondu_<version>_<hash>.zip` (`Saved\` is git-ignored: the zip can never be offered for commit).

Report:
- the final banner (BASARILI / HATA) and, on failure, the lines it printed plus the first real error in
  `Saved\Logs\SunturnPackage.log` (keep the log as `package.log` in the report folder, zipped if over 5 MB);
- total wall time, and the time of each UAT phase (build / cook / stage / pak / archive: the log prints them);
- the version string it printed; whether it ended in `.dirty` (it should not, on a clean pull — if it does, list
  `git status`);
- the zip's **size in MB**, the archive folder's size, and the **largest 10 files** in the archive.

**Likely failures and the allowed smallest fixes** (try in this order, one change at a time, re-run, report each):
- the editor-only plugins (`PythonScriptPlugin`, `EditorScriptingUtilities`) break the game target: in `Sunturn.uproject` add
  `"TargetAllowList": ["Editor"]` to those two plugin entries (verify the key name in 5.8: `PluginReferenceDescriptor`);
- the cook cannot find the project's content because the editor never ran the setup on this checkout: run the editor once (§3);
- a switch is rejected: remove it, note the error text.

## 6. Cook check: is every string-loaded asset in the cook?

`Paketle.bat` writes `Saved\Logs\SunturnCookCheck.txt` (`tools/version.py cook-check`: every path in `gen_manifest.json` and
every literal `/Game/...`, `/Engine/...` path in `Shell/*.cpp`, looked up in `Saved\Cooked\Windows\`). **Expected on the first
run: it reports the six `/Engine/BasicShapes/*` assets as NOT COOKED** (the shell loads them by string,
`SunturnAssetLibrary.cpp:26-34`, and nothing in `DefaultGame.ini` cooks that folder). Then:

1. Report the file as it is (that proves the check works).
2. Add one line under `[/Script/UnrealEd.ProjectPackagingSettings]` in `Sunturn/Config/DefaultGame.ini`:
   `+DirectoriesToAlwaysCook=(Path="/Engine/BasicShapes")` with a comment line
   `; The shell loads the basic shapes by path (Shell/SunturnAssetLibrary.cpp); the cook check found them missing.`
3. Re-run `Paketle.bat`; the check must now print 0 missing. Commit the ini change.
4. If the check itself fails (path layout differs: e.g. not `Saved\Cooked\Windows\Sunturn\Content\...`), report the real layout
   with one example path; do not edit `tools/version.py`.

## 7. Smoke test: Turkish path, then a second Windows user (the build card)

**7a — Turkish path, the owner's account (you do this).** Make the folder `C:\Users\Public\Masaüstü\Oyun Deneme\` (spaces and
Turkish letters on purpose; `C:\Users\Public` is readable by every account). Unzip the zip there with Explorer ("Extract all"),
not with a script (Explorer is what a person uses). Then:

- **cold boot**: before the first launch, delete `%LOCALAPPDATA%\Sunturn\` if it exists (the packaged game's saved folder) and —
  only if the owner agrees — `%LOCALAPPDATA%\NVIDIA\DXCache\` (the driver's shader cache; it rebuilds itself, other games
  start slower once). Launch `Sunturn.exe` and measure **double-click → first frame that is not black** with the script below.
- **warm boot**: quit with Esc, launch again, measure the same.
- Look at the picture once (screenshot with Win+PrtScn): is it the maquette ("Saat Bahçesi") with its label "… oyunun görüntüsü
  değildir"? Do the keys work (A/D, E)? Does **Esc** quit? What do **F1, F2, F5, F9** do in Shipping (they are not disabled in
  code yet)? Does the console key (`~` / `ö`) open anything? Is any English engine text or dialog shown?
- **Logs and files**: list everything the game wrote under `%LOCALAPPDATA%\Sunturn\` (`dir /s`). Is there a `Saved\Logs\*.log`
  at all? (Shipping normally strips logging; if none exists, say so: that is the expected finding and it decides the shell's own
  file logger.) Is a `CrashReportClient.exe` anywhere in the archive? (It should not be: `-crashreporter` is not passed, so
  nothing that can upload is staged.)

Boot-time script (PowerShell; it samples the screen every 250 ms and stops at the first frame whose mean brightness is above
a floor; run it from the unzipped folder):

```powershell
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
$exe = Join-Path (Get-Location) 'Sunturn.exe'
$sw = [Diagnostics.Stopwatch]::StartNew(); $p = Start-Process $exe -PassThru
$b = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $bmp = New-Object Drawing.Bitmap 64, 36
while ($sw.Elapsed.TotalSeconds -lt 180) {
  Start-Sleep -Milliseconds 250
  $full = New-Object Drawing.Bitmap $b.Width, $b.Height; $g = [Drawing.Graphics]::FromImage($full)
  $g.CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size); $g.Dispose()
  $g2 = [Drawing.Graphics]::FromImage($bmp); $g2.DrawImage($full, 0, 0, 64, 36); $g2.Dispose(); $full.Dispose()
  $sum = 0; for ($x = 0; $x -lt 64; $x++) { for ($y = 0; $y -lt 36; $y++) { $c = $bmp.GetPixel($x, $y); $sum += $c.R + $c.G + $c.B } }
  $mean = $sum / (64 * 36 * 3)
  if ($p.MainWindowHandle -ne 0 -and $mean -gt 12) { "first non-black frame after {0:N1} s (mean {1:N0})" -f $sw.Elapsed.TotalSeconds, $mean; break }
}
```

(The floor of 12/255 suits the maquette's night start; if the first frame is a black window for a long time, also write the
time the window appeared: `$p.MainWindowHandle -ne 0`. The numbers are a stand-in for QUALITY_BAR T-3, measured on the 3090,
not on the modest machine: label them so.)

**7b — a second Windows user (needs the owner, ~10 minutes; his card is below).** If he agrees, he creates a local account with
a Turkish name (e.g. `Deneme Oyuncu Gülşen`), logs into it once, copies the zip to that account's desktop, makes the folder
`C:\Users\<that user>\Masaüstü\Oyun Deneme\` (on Turkish Windows the real desktop folder is called `Desktop`; we create
`Masaüstü` on purpose so the path has Turkish letters), extracts there with Explorer, double-clicks `Sunturn.exe`, and tells you:
did it open; did Windows show "Windows bilgisayarınızı korudu" (SmartScreen); did anything ask to install (prerequisites).
You record his answers and, if he lets you, the same boot numbers measured in his session.

**The build card** (put it at the top of your report, exactly these five lines):

```
zip:        Gundondu_<ver>_<hash>.zip, <MB> MB (archive folder <MB> MB)
cold boot:  <s> s to first non-black frame (owner's account, Turkish path, caches cleared: yes/no)
warm boot:  <s> s
log path:   <path, or "none: Shipping writes no log">
second user: <opened / did not open / not tried>  SmartScreen: <shown / not shown>  prerequisites: <asked / silent / none>
```

## 8. The stranger's Windows (AD-61), what can be tested here (20 minutes)

1. **Mark-of-the-Web**: mark a copy of the zip as downloaded from the internet —
   `Set-Content -Path .\Gundondu_x.zip -Stream Zone.Identifier -Value "[ZoneTransfer]`r`nZoneId=3"` — extract it with Explorer into
   a new folder, and double-click `Sunturn.exe`. Does SmartScreen show "Windows protected your PC / Windows bilgisayarınızı
   korudu"? Screenshot. Does "More info → Run anyway" start it? Does Explorer show a "this file came from another computer"
   Unblock box in the zip's Properties?
2. **Defender**: `"%ProgramFiles%\Windows Defender\MpCmdRun.exe" -Scan -ScanType 3 -File "<unzipped folder>"` — the result line.
   (Other antivirus products: list any installed; do not install any.)
3. **Long paths**: the longest relative path inside the archive (PowerShell: `Get-ChildItem -Recurse | % { $_.FullName.Length }
   | Measure -Max`, minus the folder prefix), and the value of
   `HKLM\SYSTEM\CurrentControlSet\Control\FileSystem\LongPathsEnabled`. Would extracting into
   `C:\Users\<a long Turkish name>\Downloads\Gundondu_0.1.0_<hash>\Gundondu_0.1.0_<hash>\` pass 260 characters?
4. **`Oyna.bat` from a zip**: not tested (the zip has no `.bat`; the owner's `.bat` files never leave his PC).

## 9. What this zip must never do

It contains the 11 ElevenLabs music pieces (the cook includes all of `/Game/Sunturn/Gen`). They are retired and their licence
for a public build is not settled (`docs/legal/MUSIC_VERDICT.md`). **The zip stays on this PC and with the owner.** Do not upload it
anywhere, do not attach it to the report, do not put it in OneDrive.

## 10. Report

`docs/handoff/pc_runs/<date>/m0/REPORT.md` (small JPEGs only, 1920 px wide, q85):
the build card (§7) at the top; §0 copy summary; §1 the JSON; §2 which PDFs were saved; §3 build result; §4 every switch
with its evidence line; §5 banner, times, size, largest files, any fix with its diff; §6 the cook check before and after;
§7 the pictures (`m0_maquette_cold.jpg`, `m0_smartscreen.jpg` if shown), the F-key/Esc/console findings, the file listing of
`%LOCALAPPDATA%\Sunturn\`; §8 the four answers; anything that crashed (with the dump folder path) or hung.

## 11. What to tell the owner (Turkish), when it works

> İlk paket hazır: `C:\Sunturn\Sunturn\Saved\Builds\` içinde **Gundondu_…zip**. Bu, Unreal kurulu olmayan bir bilgisayarda çift
> tıklamayla açılan oyun dosyası — şimdilik içinde sadece ışık maketi var (deneme düzeneği; oyunun görüntüsü değildir).
> **Bir kez deneyin:** zip'e sağ tıklayın → "Tümünü ayıkla" → açılan klasörde **Sunturn.exe**'ye çift tıklayın. Açıldı mı,
> açılmadı mı — tek kelime yeter. Kapatmak için **Esc**. **Lütfen kimseye göndermeyin** (içindeki eski müziğin lisansı henüz
> netleşmedi; arkadaş testi için ayrı, temiz bir paket yapacağız).
>
> İsterseniz (10 dakika): Ayarlar → Hesaplar → Diğer kullanıcılar → "Hesap ekle" ile **yerel** bir hesap açın (ör. "Deneme
> Oyuncu Gülşen"), o hesaba bir kez girin, zip'i onun masaüstüne kopyalayıp aynısını orada deneyin. Windows "bilgisayarınızı
> korudu" derse "Ek bilgi" → "Yine de çalıştır". Ne gördüğünüzü bize yazın; sonra hesabı silebilirsiniz.
