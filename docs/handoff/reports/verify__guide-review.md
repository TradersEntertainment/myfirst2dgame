# Report: guide:beginner-walkthrough (shell verification workflow, step 1)

I fixed the guide and Derle.bat; `.gitattributes` was already right and is unchanged. Nothing has run on Windows: cmd.exe is not available here, so the batch file was traced by reading it, not executed. I made no git commands that change anything.

Files changed: /home/user/myfirst2dgame/docs/KURULUM.md and /home/user/myfirst2dgame/Sunturn/Derle.bat.

## Walkthrough fixes (KURULUM.md)
- **Order:** added a tip that Visual Studio (section 3) and the repo download (section 4) can be done while Unreal downloads, but the build (section 5) must wait until both 2 and 3 are finished.
- **Things the guide assumed:**
  - Windows will ask "Bu uygulamanın … değişiklik yapmasına izin…" several times (answer Evet); a non-admin account will be asked for a password.
  - The total download is over 40–60 GB.
  - The PC must not go to sleep during the download.
  - The Visual Studio Installer may first ask to update itself.
  - GitHub Desktop opens a browser to sign in, then may show a "Configure Git" screen.
  - `C:\Sunturn` must not exist yet, or must be empty, before cloning.
- **Engine install dialog:** said clearly that Install opens a small window holding both the install location and Options; Apply closes Options, then Install starts the download. Told the owner to write the install path on paper.
- **Clone location:** added what happens if Choose… was used (the project lands in `C:\Sunturn\myfirst2dgame\Sunturn`); that still works.
- **"Engine not found" fix:** rewrote it as concrete steps:
  - find the folder (the noted path, or search `UE_5.8` in File Explorer, then copy it from the address bar);
  - open the file with "Not Defteri'nde düzenle", or Diğer seçenekleri göster → Düzenle;
  - the exact line to write, then Ctrl+S.
- **First open:** mentioned the splash window, a possible Windows Firewall question (either answer is fine), and that Output Log may also have a button in the bottom bar.
- **Play before the setup finishes:** changed from "serbest" to "do not press Play until `Sunturn setup finished` appears" (item M2 in SHELL_PROBE_STATUS).
- **Comparing with the reference picture:** now says compare only the board, the arrows and the cubes, and that Lale, Lokum, the lantern, the scenery, fog and clouds are not in it (item M6).
- **Mouse and stopping:** the cursor being hidden is normal; Shift+F1 brings it back (and may also toggle the F1 panel). Esc is now "genelde"; Stop is the main way.
- **New rows in section 9:**
  - Derle.bat window closes at once;
  - double-clicking the `.uproject` asks "how do you want to open this?" or opens Notepad (fix: open the editor with the safe-mode command line minus `-SunturnSafe`);
  - picture quality stays low after Stop (item M3; fix: Play, F2 until "Epic + Lumen", Stop).
- Updated the English summary to match.

## Truth check (all against the code as it is now)
These were already correct:
- Branch `claude/quirky-pascal-11u958` (the current branch, and it exists on origin).
- EngineAssociation `"5.8"`, with the Python and Editor Scripting plugins enabled.
- Every key: A/D and arrows walk; Shift hurries; Tab+A/D and LB/RB turn the hour at 2 hours per second; one wheel notch is 15 minutes (up = later); F1, F2, F5, F9 and F3 behave as described.
- `DefaultInput.ini` clears the engine debug keys and keeps only F3.
- The on-screen help text, the `Kalite / Quality: …` label, the "Varlıklar henüz içe aktarılmadı…" note, and 12:30 showing as "noon".
- The F9 notice: "Rapor yazıldı: …", appearing after 0.5 s and staying 10 s.
- F9 writes `Saved/SunturnDiagnostics.txt` and the screenshot folder is printed in full on screen.
- The setup log is `Saved/Logs/SunturnSetup.log`, lines start with `[sunturn]`, progress appears every 5 s, and the summary line is exactly `Sunturn setup finished: %d meshes, %d sounds, %d errors`.
- There really are 3 calibration meshes and 239 sounds.
- `-SunturnSafe` exists and turns off the clouds and the painterly layer.
- The list of files to send back matches section 5 of SHELL_PROBE_STATUS. The guide never suggests moving `Core/` (item M4).

Corrected or hedged because the research notes say REPORTED or FROM MEMORY:
- The default engine path now says "genelde".
- The claim that debug symbols almost double the install size is now "kullanıcıların söylediğine göre".
- The launcher workaround is marked as coming from users, not Epic.
- Esc stopping Play is hedged.
- "Generate Visual Studio project files" now has a fallback if the menu entry is missing.
- I removed the false claim that Derle.bat "searches these two formats on all drives", since the old script did not cover every install path.

## Derle.bat
- I traced three cases: a project at `C:\Sunturn\myfirst2dgame\Sunturn`, a project path with a space, and an engine on `D:`. Quoting holds in all three. `%~dp0` ends in a backslash and every path joins onto it correctly. `RESULT` is captured on the line right after `call`, so the exit code of Build.bat decides BASARILI or HATA. All UBT and compiler output goes to `SunturnBuild.log` (via `>> … 2>&1`), the log is shown with `type`, and every way out of the script ends in `pause`.
- The real gap was finding the engine. If the owner browsed to a folder like `D:\UE_5.8` or any non-standard name, the script would fail. It now searches in this order:
  1. the `UE_DIR` line;
  2. `C:\Program Files\Epic Games\UE_5.8`;
  3. the launcher's own list (`%ProgramData%\Epic\UnrealEngineLauncher\LauncherInstalled.dat`, read with PowerShell, written without a pipe);
  4. the registry value `HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8` InstalledDirectory;
  5. `X:\Program Files\Epic Games\UE_5.8`, `X:\Epic Games\UE_5.8` and `X:\UE_5.8` on every drive.
- `UE_DIR` is now forgiving: quotes typed inside the value are removed, and pointing it at the `…\Engine` folder itself is accepted. It is checked with `if not defined`, so a bad value no longer breaks the script.
- The "not found" message now lists every place it looked and says to check that the launcher shows Launch first.
- On disk the file has CRLF line endings throughout (`od -c` shows `\r\n`; zero lines without CR) and is pure ASCII (the grep printed nothing). Git stores it with LF and `.gitattributes` sets `*.bat text eol=crlf`, so a Windows checkout gets CRLF.

## Not verified
- None of the batch file has been run in real cmd.exe, including the `for /f` PowerShell line and the registry line.
- Whether a missing disk in an empty card-reader drive makes `if exist` pop up a dialog during the drive scan.
- The exact current names in the launcher and Visual Studio Installer.
- Whether UE 5.8 builds with VS 2026 alone.
- The `WindowsEditor` screenshot folder name.
- The wording of the Firewall prompt and the Windows 11 right-click entries.
- Whether `.uproject` file association works on the owner's PC.
- How long downloads and shader compiling really take.
- Anything at runtime in Unreal.

## Verdict
The guide is now concrete enough that a beginner can probably get through installing everything, cloning and running Derle.bat on the first try. I'd put it at about 70–80%; the main risks are launcher quirks and a VS 2026-only machine. Getting from zero to the probe actually running on the first try is unlikely, maybe 25–35%. That is not because of the guide: this code has never been through a real MSVC or Unreal compile, and the guide itself says to expect a failed first build. If it fails, the guide now leads clearly to the one file to send back (`SunturnBuild.log`), so a failure should cost one round trip, not a lost day.
