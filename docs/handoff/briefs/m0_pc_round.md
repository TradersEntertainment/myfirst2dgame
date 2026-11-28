# PC round M0: the first double-click zip (light maquette, Win64 Shipping), tested under a second Windows user

For the helper session on the owner's PC (Windows 11, UE 5.8.4 at `D:\Epic Games\UE_5.8`, MSVC 14.44, RTX 3090, repo
at `C:\Sunturn`). Written 2026-11-27 (night) by the technical director, package m0-ship-proof
(`docs/handoff/briefs/quality/m0-ship-proof.md`; QUALITY_BAR §10 T-4, T-6, T-8; technology-production P12, AD-59, AD-61).
Revised 2026-11-28 after review: the archive copy, toolchain report and licence PDFs moved to their own no-build brief
(`m0a_archive_pc_round.md`); the second-user test (§7b) is **required**; the crash-upload setting is stated (§3b).

**Before you start:** (1) `docs/handoff/pc_runs/*/m0a/REPORT.md` exists (round M0a ran); if not, stop and tell the director.
(2) The director sends this file only after `bash tools/ci/gate.sh --head` was green on the commit you pull
(`docs/handoff/pc_queue.md` rule 3); the commit hash the gate checked is in the director's message — compare it with
`git rev-parse --short HEAD` after your pull and report both.

**Sahip için (Türkçe, 3 satır):** Bu turda yardımcı ilk kez oyunu "paketleyecek": Unreal'sız bir bilgisayarda çift
tıklamayla açılan bir zip. İçinde yalnızca ışık maketi var (deneme düzeneği, oyunun görüntüsü değildir). Sizden iki
şey isteyeceğiz, toplam ~15 dakika: (1) zip'i bir kez çift tıklayıp açılıp açılmadığını söylemek; (2) aynısını ikinci bir
Windows kullanıcısında kendiniz denemek ya da yardımcıya bunun için geçici bir hesap izni vermek (açar, sonra siler; §7b). Bu zip **kimseye gönderilmez**.

**Nothing in this round has run before.** `Sunturn/Paketle.bat` and the `cook-check` of `tools/version.py` were written on
Linux and never executed on Windows. The BuildCookRun switches are marked [doc] (named in Epic's 5.9 documentation) or
[unv] (from UE 4.27–5.x practice, unverified for 5.8): you verify each one (§4). Do not pretend a step passed: write what
you saw.

## What may change in this round

- **You may edit**: `Sunturn/Paketle.bat` (smallest fix that makes it work; report the diff), and — only where a section
  below says so — `Sunturn/Config/DefaultGame.ini`, `Sunturn/Config/DefaultEngine.ini`, `Sunturn/Sunturn.uproject`.
- **You may not**: change any C++ (Shell or Core), any file under `Content/Sunturn/Data/` in git (the maquette start is
  done only in the *staged copy* by `Paketle.bat`), commit a zip, a staged folder, `version.json` or `_big/`.
- **Commit and push** to the session branch: the report folder and any of the allowed edits above, each with its reason in
  the commit message.
- **`version.json` must not show as a local change.** The director untracks it before this round (`docs/LFS_POLICY.md` §3).
  If GitHub Desktop or `git status` still lists `Sunturn/Content/Sunturn/Data/version.json` as modified after `Paketle.bat`,
  do not commit it: run `git checkout -- Sunturn/Content/Sunturn/Data/version.json` after packaging and report it.

## 0–2. Done in round M0a

The archive copy, `toolchain_reported.json` and the licence PDFs are round M0a (`m0a_archive_pc_round.md`). Do not repeat them.
If the toolchain changed since M0a (an engine or Visual Studio update), write a new `toolchain_reported.json` in this round's
folder, same keys, and say so.

## 3. Pull and build the editor (as in every round)

Close the editor. Pull. Run `Sunturn\Derle.bat`: expected 0 errors, 0 warnings (report any). Then start the editor once
(double-click `Sunturn.uproject`) only if `Content\Sunturn\Gen\` is empty or `Content\Sunturn\Data\gen_manifest.json` is
missing: the setup imports the assets, and the cook needs them. Close it again before packaging.

## 3b. Crash reports must not upload anything (5 minutes; `DefaultEngine.ini`)

QUALITY_BAR T-4 / technology-production §7: the packaged game must not send crash reports anywhere by itself. In the engine
sources find where `bSendUnattendedBugReports` is read (`UE_API_FACTS.md` row `-unattended` points at
`Runtime/Core/Private/Windows/WindowsPlatformCrashContext.cpp:783` in 5.8) and note **the ini section and file it is read from**
— [unv]: from UE 4.2x–5.x practice it is `[/Script/UnrealEd.CrashReportsPrivacySettings]` in the *editor* settings, and the
game's crash client reads `[CrashReportClient]`; neither is verified for 5.8. Then add to `Sunturn/Config/DefaultEngine.ini`,
under the section you found (quote the source line in the report):

```
; Privacy: the packaged game never uploads a crash report by itself (QUALITY_BAR T-4; m0_pc_round.md §3b).
bSendUnattendedBugReports=False
```

If the section is `[CrashReportClient]`, also add `bAgreeToCrashUpload=False` **only if** that key exists in the same 5.8 source
file (quote it). Commit the ini change with its reason. Report: the source line, the section, and whether a
`CrashReportClient.exe` is staged in the archive (§7a asks again).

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
maquette), writes `OKU_BENI.txt` (UTF-8, Turkish letters) and a version-stamped `THIRD_PARTY.txt` into the archive via
`tools\version.py stage-texts`, keeps the `.pdb`, and zips to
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

**7b — a second Windows user: REQUIRED for M0** (QUALITY_BAR T-4: "runs by double-click from a Turkish path with spaces on a
clean Windows account"). Two ways; take the first that the owner allows:

1. **The owner does it (~10 minutes; his card is §11).** He creates a local *standard* account with a Turkish full name (e.g.
   `Deneme Oyuncu Gülşen`), logs into it once, copies the zip to that account, makes the folder
   `C:\Users\<that user>\Masaüstü\Oyun Deneme\` (on Turkish Windows the real desktop folder is called `Desktop`; we create
   `Masaüstü` on purpose so the path has Turkish letters and a space), extracts there with Explorer, double-clicks
   `Sunturn.exe`, and tells you: did it open; did Windows show a SmartScreen box (its exact title); did anything ask to install
   (prerequisites). You record his answers and, if he lets you, the same boot numbers in his session.
2. **If the owner is absent: you do it, after asking once.** Ask the owner (through your permission prompt or one chat line)
   whether you may create a temporary local standard account and delete it afterwards. If yes, in an elevated PowerShell:
   ```powershell
   $pw = Read-Host -AsSecureString 'temporary password (not written anywhere)'
   New-LocalUser -Name 'DenemeOyuncu' -FullName 'Deneme Oyuncu Gülşen' -Password $pw -AccountNeverExpires
   # standard account: do NOT add it to Administrators
   ```
   Then run the game **as that user** so it gets its own empty profile (`%LOCALAPPDATA%`, no shader cache, no admin rights):
   `runas /profile /user:DenemeOyuncu "explorer.exe C:\Users\Public"` to copy and extract with Explorer into
   `C:\Users\DenemeOyuncu\Masaüstü\Oyun Deneme\` (create it), then
   `runas /profile /user:DenemeOyuncu "C:\Users\DenemeOyuncu\Masaüstü\Oyun Deneme\<folder>\Sunturn.exe"`. Record: did it
   open, boot time (the §7a script works if started under the same `runas`), what `C:\Users\DenemeOyuncu\AppData\Local\Sunturn\`
   holds, prerequisites asked or silent. Note in the report that SmartScreen under `runas` may differ from a real log-in (§8
   tests Mark-of-the-Web separately). **Afterwards delete the account and its profile:**
   `Remove-LocalUser DenemeOyuncu` and
   `Get-CimInstance Win32_UserProfile | ? LocalPath -eq 'C:\Users\DenemeOyuncu' | Remove-CimInstance`; report that both ran.
3. **If both are refused or fail: M0 stays open.** Write "second user: not tried (refused)" on the build card; the round is
   then *not* a pass, and the director keeps M0 open until it is done. Do not substitute the owner's own account.

**The build card** (put it at the top of your report, exactly these five lines):

```
zip:        Gundondu_<ver>_<hash>.zip, <MB> MB (archive folder <MB> MB)
cold boot:  <s> s to first non-black frame (owner's account, Turkish path, caches cleared: yes/no)
warm boot:  <s> s
log path:   <path, or "none: Shipping writes no log">
second user: <opened / did not open / not tried> (<owner log-in / helper runas>)  SmartScreen: <shown "<exact title>" / not shown>  prerequisites: <asked / silent / none>
```

## 8. The stranger's Windows (AD-61), what can be tested here (20 minutes)

1. **Mark-of-the-Web** (its screenshot gives the exact Turkish SmartScreen title: `OKU_BENI.txt` quotes "Windows
   bilgisayarınızı korudu" from `tools/version.py` SMARTSCREEN_TR; write the real title in the report so the director can
   correct that one line): mark a copy of the zip as downloaded from the internet —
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
the build card (§7) at the top; the commit you built vs the one the director's gate checked; §3 build result; §3b the
crash-upload source line, section and ini diff; §4 every switch
with its evidence line; §5 banner, times, size, largest files, any fix with its diff; §6 the cook check before and after;
§7 the pictures (`m0_maquette_cold.jpg`, `m0_smartscreen.jpg` if shown), the F-key/Esc/console findings, the file listing of
`%LOCALAPPDATA%\Sunturn\`, whether `OKU_BENI.txt` shows its Turkish letters in Notepad; §7b which way was taken and,
if the helper made the account, that it was deleted; §8 the four answers; anything that crashed (with the dump folder path) or hung.

## 11. What to tell the owner (Turkish), when it works

> İlk paket hazır: `C:\Sunturn\Sunturn\Saved\Builds\` içinde **Gundondu_…zip**. Bu, Unreal kurulu olmayan bir bilgisayarda çift
> tıklamayla açılan oyun dosyası — şimdilik içinde sadece ışık maketi var (deneme düzeneği; oyunun görüntüsü değildir).
> **Bir kez deneyin:** zip'e sağ tıklayın → "Tümünü ayıkla" → açılan klasörde **Sunturn.exe**'ye çift tıklayın. Açıldı mı,
> açılmadı mı — tek kelime yeter. Kapatmak için **Esc**. **Lütfen kimseye göndermeyin** (içindeki eski müziğin lisansı henüz
> netleşmedi; arkadaş testi için ayrı, temiz bir paket yapacağız).
>
> **Bir de ikinci bir Windows kullanıcısında** denememiz gerekiyor (gerçek bir oyuncunun temiz bilgisayarı gibi). İki yol:
> (a) siz yaparsınız, 10 dakika: Ayarlar → Hesaplar → Diğer kullanıcılar → "Hesap ekle" ile **yerel, standart** bir hesap
> açın (ör. "Deneme Oyuncu Gülşen"), o hesaba bir kez girin, zip'i oraya kopyalayıp aynısını deneyin; Windows bir uyarı
> gösterirse "Ek bilgi" → "Yine de çalıştır"; sonra hesabı silebilirsiniz. (b) ya da **izin verin**, yardımcı geçici bir hesap
> açıp denesin ve sonra silsin. Bu deneme yapılmadan paketleme adımı "geçti" sayılmaz.
