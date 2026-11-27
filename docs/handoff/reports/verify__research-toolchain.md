# Report: research:toolchain (shell verification workflow, step 1)

UE 5.8 ON WINDOWS 11: RESEARCH NOTES (27 Nov 2026)
Tags: CONFIRMED = seen in a primary source (Epic, Microsoft or GitHub docs, or an Epic release/hotfix post); REPORTED = forum user or tutorial; FROM MEMORY = not checked today. Epic's dev.epicgames.com pages sit behind a Cloudflare challenge. The Visual Studio setup page and the hardware page could be fetched. The pages on installing the engine, Python and screenshots could not, so those facts come from search snippets or memory.

1. NEWEST ENGINE
- UE 5.8.0 was released on 17 June 2026 ("now available. Download now on the Epic Games Launcher, GitHub…"). CONFIRMED: https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274
- Hotfixes: 5.8.1 on 28 Jul, 5.8.2 on 25 Aug, 5.8.3 on 22 Sep and 5.8.4 on 20 Oct 2026. 5.8.4 is the latest. I found no 5.8.5 in the forum announcements or in forum search. CONFIRMED: https://forums.unrealengine.com/t/5-8-1-hotfix-released/2738864, https://forums.unrealengine.com/t/5-8-2-hotfix-released/2746335, https://forums.unrealengine.com/t/5-8-3-hotfix-released/2833315, https://forums.unrealengine.com/t/5-8-4-hotfix-released/2842775
- A "UE 5.9 Preview" ("MegaJam Preview", posted 9 Nov 2026) is in the launcher. It is not a release, so the guide must tell the beginner to pick 5.8, not "5.9 Preview". CONFIRMED: https://forums.unrealengine.com/t/unreal-engine-5-9-megajam-preview/2852840
- One search snippet said the release date was 23 June. This conflicts with the forum post (17 June). The news page returned 403.

2. VISUAL STUDIO, MSVC, SDK, .NET
- Epic's compatibility table for 5.8: VS 2022 "17.14 or later", VS 2026 "18.0 or later". VS 2026 is recommended for general development. VS 2022 is kept for Nintendo development and AGDE versions below v26.1.102. The page is now titled for 5.9. CONFIRMED: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine
- The same page lists: MSVC minimum 14.38, recommended 14.50; Windows SDK minimum 10.0.22621.0, recommended 10.0.26100 or newer; LLVM 18.1.8 / 20.1.8; ".NET 10.0 for VS 2026". This is the 5.9-era page. CONFIRMED (same URL)
- Epic staff (13 Jul 2026): "the 14.44 (VS2022) or 14.50 (VS2026) toolsets with 5.8", as set in Engine\Config\Windows\Windows_SDK.json. CONFIRMED (Epic staff post): https://forums.unrealengine.com/t/ue-5-8-fails-to-compile-with-visual-studio-2026-hash-map-missing-source-fix/2732357
- The 5.8 release notes say the build farm uses "Visual Studio 2022 17.14, 14.44.35207 toolchain, and Windows 10 SDK (10.0.22621.0)". This line is quoted in a forum thread; the release-notes page did not render for me. REPORTED: https://forums.unrealengine.com/t/5-8-1-project-fails-to-build-with-visual-studio-2026/2743331
- Windows SDK: the 5.8 release notes said 10.0.26100.0, but that was rolled back. The shipped default is 10.0.22621.0 (MinVersion 10.0.19041.0). You can override it with -WindowsSDKVersion=10.0.22621.0. CONFIRMED (Epic staff, 1 Jul 2026): https://forums.unrealengine.com/t/ue5-8-0-windowssdk/2739689
- Latest VS 2022 is 17.14.45 (10 Nov 2026). The 17.14 line ships MSVC 14.44.x. CONFIRMED: https://learn.microsoft.com/en-us/visualstudio/releases/2022/release-notes. That the toolset is 14.44 is CONFIRMED by https://devblogs.microsoft.com/cppblog/whats-new-for-cpp-developers-in-visual-studio-2022-17-14/
- VS 2026 shipped with MSVC 14.50 and also offers 14.44 as an optional toolset. CONFIRMED: https://devblogs.microsoft.com/cppblog/msvc-build-tools-versions-14-30-14-43-now-available-in-visual-studio-2026/
- "5.8.1 project fails to build with VS 2026": with only VS 2026 installed, project-file generation reported "Visual Studio 2022 x64 must be installed in order to build this target" and ended with "Failed (OtherCompilationError)". Workaround: in a Blueprint project, set Edit > Editor Preferences > General > Source Code > "Source Code Editor" to Visual Studio 2026, then regenerate. One user said this worked; another (6 Nov) said it still failed. No Epic reply. REPORTED: https://forums.unrealengine.com/t/5-8-1-project-fails-to-build-with-visual-studio-2026/2743331
  Implication: VS 2022 17.14 is the safe choice.
- MSVC 14.51 (a newer VS 2026 toolset) breaks the 5.8 engine source build (fatal error C1083 on `hash_map` in nvtess.h). Epic will not backport a fix; the workaround is to use 14.50. This hits source builds; launcher users are probably unaffected. CONFIRMED (Epic staff): same hash_map URL.
- What to tick in the Visual Studio Installer:
  - Epic's page, workloads: ".NET desktop development", "Desktop development with C++", ".NET Multi-platform App UI development", "Game development with C++".
  - Epic's page, components under Game development with C++: "C++ profiling tools", "C++ AddressSanitizer", "Windows 10 or 11 SDK (10.0.18362 or newer)", "Unreal Engine installer".
  - Source: CONFIRMED, Epic setup URL above.
  - Microsoft's page, under Workloads > Game development with C++ > Optional: "Visual Studio Tools for Unreal Engine", "Visual Studio debugger tools for Unreal Engine Blueprints", "Unreal Engine Test Adapter", "Windows 10 SDK 10.0.18362.0, or higher", "HLSL Tools" (optional). CONFIRMED: https://learn.microsoft.com/en-us/visualstudio/gamedev/unreal/get-started/vs-tools-unreal-install
  - Older Microsoft blog posts call the first item "IDE support for Unreal Engine". The current name is "Visual Studio Tools for Unreal Engine". REPORTED via search snippets.
  - Individual components labels: "MSVC v143 - VS 2022 C++ x64/x86 build tools (Latest)" and "Windows 11 SDK (10.0.22621.0)". REPORTED (component ID lists): https://gist.github.com/milnak/67e5b7bf036c26827a8eee2911028e37
  - A pinned-toolset entry looks like "MSVC v143 - VS 2022 C++ x64/x86 build tools (v14.44-17.14)". FROM MEMORY.
  - Epic's docs have listed workloads that no longer exist before (UWP in the 5.5 docs). REPORTED: https://forums.unrealengine.com/t/documentation-issue-visual-studio-workloads-not-accurate/2386036
- Updating VS: Start menu, search "installer", open "Visual Studio Installer". The instance shows "Update available"; click "Update", then "Launch". In the IDE: Help > Check for Updates. CONFIRMED: https://learn.microsoft.com/en-us/visualstudio/install/update-visual-studio?view=vs-2022
- Checking the version: Help > About Microsoft Visual Studio; the installer card also shows the version. FROM MEMORY.
- .NET: UBT runs on a .NET SDK bundled under Engine\Binaries\ThirdParty\DotNet, so no separate install is needed. FROM MEMORY.

3. INSTALLING THE ENGINE
- Download: https://www.unrealengine.com/download (the Epic Games Launcher; needs an Epic account). CONFIRMED that the page exists.
- Flow: Unreal Engine (left panel) > Library tab > "+" next to ENGINE VERSIONS > pick the version > Install > "Choose install location" (Browse) > Options opens "Unreal Engine Installation Options". CONFIRMED via a docs snippet: https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine
- Option names: Core Components (always on), Starter Content, Templates and Feature Packs, Engine Source, Editor symbols for debugging, Target Platforms (Android, iOS, Linux …).
  - Untick to save disk: Editor symbols for debugging (which roughly doubles the size, REPORTED: https://forums.unrealengine.com/t/what-are-the-editor-symbols-for-debugging/350039), Engine Source and all target platforms. FROM MEMORY.
  - Keep Core Components. Templates and Feature Packs plus Starter Content are optional.
  - Option names are FROM MEMORY.
- Default path is C:\Program Files\Epic Games\UE_5.8. REPORTED, seen in 5.8 user logs: https://forums.unrealengine.com/t/need-help-unable-to-change-current-directory/2737729
- Size: there is no official 5.8 figure. On Linux, 5.8.1 is a 39 GB zip and used about 70 GB after extraction; a forum reply advises 150–200 GB free for headroom. REPORTED: https://forums.unrealengine.com/t/storage-required-to-install-unreal-engine-5-8-1/2740177
- Launcher bug (Nov 2026): on launcher 20.3.8 the Library is empty and the "+" and "Install Engine" buttons do nothing. No Epic fix. Untested workaround: install any free store game first, so the launcher creates its data folders. REPORTED: https://forums.unrealengine.com/t/epic-games-launcher-20-3-8-unreal-engine-library-empty-install-engine-and-buttons-disabled/2857213

4. HARDWARE
- Recommended (Epic page, now 5.9): Windows 11; quad-core Intel or AMD at 2.5 GHz or faster; 32 GB RAM; 8 GB or more VRAM; DirectX 12 GPU with the latest drivers. The minimum OS is Windows 10 22H2 64-bit. No disk minimum is given. CONFIRMED: https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine?lang=en-US
- Lumen and MegaLights: DX12, SM6 enabled, and an AMD RX 6000, Intel Arc A or NVIDIA RTX 2000 card or newer. Nanite and virtual shadow maps: DX12 with SM6.6 atomics, SM6 (on by default in new projects). CONFIRMED (same URL)
- On weaker or older GPUs, Lumen and VSM are not available, so the editor falls back to non-Lumen GI and regular shadow maps. Low VRAM gives "video memory exhausted" warnings and blurry textures. FROM MEMORY.

5. OPENING A PROJECT WITHOUT BINARIES
(a) Double-clicking the .uproject
- If EngineAssociation is "5.8", the file opens with 5.8.
- If it is blank, UnrealVersionSelector asks which engine to use (or acts on the "Select Unreal Engine Version" context entry). FROM MEMORY.
- The editor then shows "The following modules are missing or built with a different engine version: Sunturn. Would you like to rebuild them now?" Answering Yes runs UBT on the SunturnEditor target (Development, Win64). On failure it says "… could not be compiled. Try rebuilding from source manually." REPORTED: https://forums.unrealengine.com/t/could-not-be-compiled-try-rebuilding-from-source-manually/1719299
- Logs: <Project>\Saved\Logs\*.log, and UBT's own log at %LOCALAPPDATA%\UnrealBuildTool\Log.txt.
  - In a 5.8 log, UBT writes Trace.uba to C:\Users\<u>\AppData\Local\UnrealBuildTool\, so that folder is UBT's user folder. REPORTED: https://forums.unrealengine.com/t/need-help-unable-to-change-current-directory/2737729
  - The Log.txt file name itself is FROM MEMORY.
  - Packaging (UAT) logs go to %APPDATA%\Unreal Engine\AutomationTool\Logs\C+Program+Files+Epic+Games+UE_5.8\Log.txt. REPORTED (same URL)
- File association can break when PowerToys' "Source code files (Monaco)" add-on owns the .uproject key, or when the launcher's Manifests folder is missing. Fix: run `UnrealVersionSelector.exe /fileassociations` (elevated) or create C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests. REPORTED (Nov 2026): https://forums.unrealengine.com/t/file-association-fix-failing-data-manifests-missing/2856274

(b) Visual Studio route
- On Windows 11: right-click the .uproject > "Show more options" (or Shift+F10) > "Generate Visual Studio project files" / "Switch Unreal Engine version...". FROM MEMORY.
- Open Sunturn.sln; choose the "Development Editor" configuration and "Win64" platform; set Sunturn as the startup project; Build > Build Solution (Ctrl+Shift+B); then F5 or "Local Windows Debugger". FROM MEMORY.
- Errors: Error List shows IntelliSense noise. Tell the beginner to read View > Output ("Show output from: Build") instead. FROM MEMORY.

(c) Command line
- The 5.x form `"…\Engine\Build\BatchFiles\Build.bat" <Target> Win64 Development -Project="<full path>.uproject" -WaitMutex` (VS adds -FromMsBuild). -WaitMutex waits for any other running UBT. REPORTED: https://forums.unrealengine.com/t/can-i-build-multiple-projects-on-one-build-machine-at-the-same-time/1621189
- The 5.8 editor itself calls Build.bat with `-log="…/Saved/Logs/AutoSDKInfo.txt"`, so UBT accepts `-log=<file>`. REPORTED: https://forums.unrealengine.com/t/projects-crash-on-loading/2843146
- Exit codes: 0 means success. Non-zero means failure; 6 = OtherCompilationError is the usual compile failure. REPORTED: the "exited with code 6" threads above.
- In the helper .bat, use `call "<Build.bat>" … > build_log.txt 2>&1`, then check `%ERRORLEVEL%`. FROM MEMORY.
- Spaces in paths must be quoted (exit 6 reports). REPORTED: https://forums.unrealengine.com/t/build-bat-fails-exited-with-code-6/237526
- Finding the engine from a batch file:
  - C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat is JSON. Each entry has an AppName ("UE_5.8") and an InstallLocation. It can be empty until the launcher's Manifests folder exists. REPORTED: https://forums.unrealengine.com/t/file-association-fix-failing-data-manifests-missing/2856274 and https://forums.unrealengine.com/t/where-does-the-engine-launcher-keep-its-settings-specifically-engines-install-locations-on-windows/1168872
  - Registry HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8, value InstalledDirectory: some report it missing in newer versions. REPORTED: https://forums.unrealengine.com/t/how-to-find-engine-install-path-in-script/463222
  - Recommendation: try the .dat (parse with PowerShell ConvertFrom-Json), then the registry, then C:\Program Files\Epic Games\UE_5.8, then ask the user.
- Starting the editor: `"<engine>\Engine\Binaries\Win64\UnrealEditor.exe" "<full path>\Sunturn.uproject"`. FROM MEMORY.

6. FIRST LAUNCH
- The first open compiles shaders and fills the DDC. It can take tens of minutes; the first PIE is also slow with a cold DDC. REPORTED: https://forums.unrealengine.com/t/first-pie-for-editor-session-always-seems-to-be-compiling-shaders-etc/2720302
- No project-conversion prompt if EngineAssociation already says 5.8. FROM MEMORY.
- Python: enable the "Python Editor Script Plugin" (embedded Python 3.11.8, no separate install). Epic also recommends "Editor Scripting Utilities". CONFIRMED via a docs snippet: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
- Output Log: Window > Output Log (also in the bottom status-bar drawer). The dropdown left of the console box switches "Cmd" to "Python" (or "Python (REPL)"). FROM MEMORY.
- Play In Editor: the green Play button on the toolbar, or Alt+P (FROM MEMORY).
- Clicking the viewport gives it input focus. Shift+F1 frees the mouse. The toolbar Stop button ends the session. CONFIRMED: https://dev.epicgames.com/documentation/en-us/unreal-engine/playing-and-simulating-in-unreal-engine. Esc also stops PIE. FROM MEMORY.
- Screenshots: the console command `Shot` or F9; HighResShot 2. Epic's docs give Saved\Screenshots\Windows. CONFIRMED via a docs snippet: https://dev.epicgames.com/documentation/en-us/unreal-engine/taking-screenshots-in-unreal-engine. In the UE5 editor the folder is Saved\Screenshots\WindowsEditor. FROM MEMORY.
- Windows screenshot: Win+Shift+S (Snipping Tool). FROM MEMORY.

7. GETTING THE REPO
- GitHub Desktop: sign in, then File > Clone Repository > GitHub tab (or URL) > pick the repo > "Local Path" Choose... > Clone. CONFIRMED: https://docs.github.com/en/desktop/adding-and-cloning-repositories/cloning-and-forking-repositories-from-github-desktop
- Switching branch: Current Branch > click the branch. CONFIRMED: https://docs.github.com/en/desktop/making-changes-in-a-branch/managing-branches-in-github-desktop
- Updating: "Fetch origin", then "Pull origin". CONFIRMED: https://docs.github.com/en/desktop/working-with-your-remote-repository-on-github-or-github-enterprise/syncing-your-branch-in-github-desktop
- Git for Windows: `git clone -b <branch> https://github.com/<owner>/<repo>.git C:\UE\Sunturn`, later `git pull`. A private repo prompts the Git Credential Manager browser sign-in. FROM MEMORY.
- Path advice:
  - Long paths: UBT and VS hit the 260-character MAX_PATH limit; the usual fix is a short root path such as C:\UE\. REPORTED: https://forums.unrealengine.com/t/pathnames-too-long-causing-build-failures/131759 and https://forums.unrealengine.com/t/unrealbuildtool-generates-system-io-pathtoolongexception/397603
  - Non-ASCII: accented or Cyrillic user or path names break compiles and UBT -log paths (exit 6), and project-file generation fails with non-ASCII .uproject paths (5.7 report). REPORTED: https://forums.unrealengine.com/t/build-error-with-accented-characters-on-file-path/341908, https://forums.unrealengine.com/t/unreal-5-3-2-cant-package-project-for-windows/1759081, https://forums.unrealengine.com/t/trace-files-doesnt-work-with-wchar-unicode/2698074
  - 5.8.1 fixed a MetaHuman Animator crash with non-ASCII install paths. CONFIRMED: https://forums.unrealengine.com/t/5-8-1-hotfix-released/2738864
  - OneDrive: access-denied and failed-delete errors in OneDrive\Documents\Unreal Projects. REPORTED: https://forums.unrealengine.com/t/i-cant-build-my-game/2672140
  - Desktop and Documents are often OneDrive-redirected on Windows 11. FROM MEMORY.
  - A Turkish Windows username (ı, ş, ğ, ü) is a real risk because UBT writes under %LOCALAPPDATA%.

8. KNOWN 5.8 ISSUES FOR A NEW C++ PROJECT
- VS 2026-only machines: generation insists on VS 2022 (see section 2). REPORTED.
- MSVC 14.51 breaks engine source builds; use 14.44 or 14.50. CONFIRMED (Epic staff).
- Windows SDK documentation mismatch: use 10.0.22621.0. CONFIRMED (Epic staff).
- 5.8.4: "Fixed an issue where the editor opened a new instance of Visual Studio 2026"; the editor now recognises .slnx solutions. CONFIRMED: 5.8.4 post.
- Interchange glTF: skinned glTF now imports as several skeletal meshes, because the default glTF pipelines use DoNotCombine. Epic says this is intended. Workaround: set "Combine Skeletal Meshes" to "Combine All That Use Same Skeleton", or in Python set `combine_skeletal_meshes_behavior` on the pipeline's mesh_pipeline. CONFIRMED (Epic staff, Aug 2026): https://forums.unrealengine.com/t/ue-5-8-gltf-skinned-gltf-splits-into-several-skeletal-meshes-the-shipped-gltf-pipeline-preset-ships-do-not-combine-regression-from-5-7/2740512
- 5.8.2 fixed a crash at editor shutdown with Python callbacks. REPORTED via a snippet of the 5.8.2 notes.

OPEN QUESTIONS
- Exact 5.8 download and installed size on Windows with minimal options.
- Exact current names of the launcher's install options.
- Whether UBT in 5.8 still writes %LOCALAPPDATA%\UnrealBuildTool\Log.txt (only Trace.uba in that folder is evidenced).
- The bundled .NET version in 5.8.
- Whether the launcher 20.3.8 empty-Library bug is fixed.
- The Output Log Cmd/Python dropdown labels, the Alt+P and Esc defaults, and the WindowsEditor screenshot folder in 5.8.
- Whether 5.8 builds cleanly with VS 2026 alone today.
- The exact 5.8 release date (17 June per the forum post vs a 23 June snippet).
