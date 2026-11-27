# Report: guide:write (shell verification workflow, step 1)

## Files written
- `/home/user/myfirst2dgame/docs/KURULUM.md`: the Turkish setup guide. It has sections 0–11 and an English summary. It is still untracked.
- `/home/user/myfirst2dgame/Sunturn/Derle.bat`: the build helper, 130 lines.
  - Pure ASCII, CRLF on disk (checked with `file`).
  - It finds the engine in this order:
    1. the `UE_DIR` line, the one line the owner may edit;
    2. `C:\Program Files\Epic Games\UE_5.8`;
    3. `X:\Program Files\Epic Games\UE_5.8` and then `X:\Epic Games\UE_5.8` on drives C–Z.
  - It does not read the registry or `LauncherInstalled.dat`, because the notes only REPORT them.
  - It runs `call "<engine>\Engine\Build\BatchFiles\Build.bat" SunturnEditor Win64 Development -Project="<dir>Sunturn.uproject" -WaitMutex >> Saved\Logs\SunturnBuild.log 2>&1`.
  - `ERRORLEVEL` is captured right after the call. The log is then shown with `type`, so the window shows the output only at the end, not live; a pipe would hide the exit code.
  - On failure it also runs `findstr` for lines containing ": error" or "error:" and prints them above the big `HATA` line. Success ends with `BASARILI`. Both end with `pause`.
  - It warns (and still builds) when the path has a space or "OneDrive".
  - Nothing is deleted. The only overwrite: the previous `SunturnBuild.log` is copied over `SunturnBuild-prev.log`, then the log is rewritten.
- `/home/user/myfirst2dgame/.gitattributes`: one line, `*.bat text eol=crlf`.

The main session's "Snapshot work in progress" commit (e8b6f11) already contains `Derle.bat` and `.gitattributes` with the same content. I ran no git commands that change anything. `docs/SHELL_PROBE_STATUS.md` did not exist while I worked.

## Where I had to guess, and what the owner sees if the guess is wrong
1. **Launcher install options** ("Editor symbols for debugging", "Engine Source", "Target Platforms"…) are FROM MEMORY. The wording in the guide is hedged ("ya da ona benzer"). If wrong, the labels differ and the owner might install more than needed, which costs disk but nothing else.
2. **Disk sizes** (150 GB free; engine 50–70 GB): no official figure exists. If wrong, the download stops with "not enough space".
3. **Visual Studio Installer details**: the "Modify" button, the names under Installation details, and the Individual components labels (`MSVC v143 … (Latest)`, `Windows 11 SDK (10.0.22621.0)`) are REPORTED or FROM MEMORY. The owner's screen may also be in Turkish. If wrong, the owner can't find a label; the guide says to search for "MSVC v143" and "10.0.22621".
   - I told them to skip ".NET Multi-platform App UI" even though Epic lists it, because I believe UBT uses the .NET bundled with the engine (FROM MEMORY). If that is wrong, the build log will show a .NET or dotnet error.
4. **Screenshot folder** `Saved\Screenshots\WindowsEditor\` is FROM MEMORY. If wrong, the files are in a sibling folder. The guide says the exact folder is shown on screen after F9 and is written in `SunturnDiagnostics.txt`, as the code does.
5. **Smaller UI details**:
   - Esc stopping Play and the "Compiling Shaders" counter are FROM MEMORY; Shift+F1 is CONFIRMED.
   - "Show more options → Generate Visual Studio project files" is FROM MEMORY.
   - The attach button in the Claude chat is described loosely (drag and drop, a paperclip or "+" button, or paste the text).
6. **Safe-mode command** uses `…\Engine\Binaries\Win64\UnrealEditor.exe`, which is FROM MEMORY. If wrong, cmd prints "is not recognized" and nothing else happens.
7. **Drive scan in Derle.bat**: `if exist "Q:\…"` on an empty card-reader drive could, rarely, pop a Windows "No disk" dialog. The scan only runs when the engine is not in the default C: folder.
8. **I did not check Build.bat itself.** If UE 5.8's `Build.bat` ever did a plain `exit` instead of `exit /b`, the window would close with no verdict. The log file would still exist.
9. **Expected setup summary** "3 meshes, 239 sounds, 0 errors" is counted from `SourceAssets`. If `.ogg` import is unsupported, it will show fewer sounds and some errors. Both probe ambience beds (`amb_kap_dawn_chorus`, `amb_pro_crickets`) are `.ogg`, so there would then be no birds or crickets. The guide calls this harmless.
10. **Scene description** comes from `probe.json`, `SunturnProbe.cpp` and `SunturnProbeUi.cpp` as they are now.
    - Lale's stand-in starts at x = −3, just left of the axes; Lokum at x = −4.2; the lantern post at x = 6.
    - The camera holds the calibration framing until the first walk, so the guide says to press F9 before walking.
    - The mood word under the dial is English ("noon").
    - The first F2 press goes to "High + Lumen".
    - **If the shell fix pass changes keys, texts or paths, sections 7–9 need re-checking.**

## Three steps most likely to go wrong for a beginner
1. **Visual Studio components** (section 3): the wrong or old toolset or SDK, VS older than 17.14, or a Turkish-language installer whose labels don't match. This is the usual reason a first UE C++ build fails before our code even matters.
2. **Getting the repo onto the right path and branch** (section 4): leaving GitHub Desktop's default path (Documents\GitHub, often OneDrive-synced), or not switching to `claude/quirky-pascal-11u958`. In that case `Derle.bat` or `Sunturn.uproject` may be missing, or an old snapshot gets built. A Turkish Windows username is a related risk the guide can only flag.
3. **The first open** (section 6): the long shader compile plus the Python import. The owner may press Play too early and see pink boxes, or close the editor thinking it hung. If the Python plugin never runs, `SunturnSetup.log` is missing. The guide covers each case, but this step involves the most waiting and the most confusion.
