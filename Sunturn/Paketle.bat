@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Sunturn - paketle / package
rem ===========================================================================
rem  Paketle.bat - makes the double-click zip: a Win64 Shipping build of the
rem  project, cooked, staged, packed, archived and zipped to
rem    Saved\Builds\Gundondu_<version>_<hash>.zip   (next to this file)
rem  "Paketle.bat oyna" makes NO zip: the same build is put into the folder
rem  "Oyun" beside the Sunturn folder, the one fixed place GUNDONDU.bat starts.
rem  Double-click it. Close the Unreal Editor first. Build with Derle.bat once
rem  before the first run (the cook uses the editor module).
rem  Full output: Saved\Logs\SunturnPackage.log (next to this file).
rem
rem  Written 2026-11-27 (package m0-ship-proof, docs/handoff/briefs/m0_pc_round.md).
rem  NOTHING HERE HAS RUN YET. The BuildCookRun switches are the ones known
rem  from UE 4.27-5.x use; each one is checked against the 5.8.4 engine in
rem  the PC round (m0_pc_round.md section 4, "flags"). Marked below:
rem    [doc]  named in Epic's 5.9 documentation page "Build Operations"
rem    [unv]  not verified for 5.8 yet - the helper confirms it in
rem           Engine\Source\Programs\AutomationTool\Scripts\*.cs (ProjectParams)
rem ===========================================================================

rem ---------------------------------------------------------------------------
rem  === THE LINES YOU MAY EDIT ===
rem  Only if the engine is not found: the engine folder (the one that contains
rem  the "Engine" folder), for example  set "UE_DIR=E:\Oyunlar\Epic Games\UE_5.8"
set "UE_DIR="
rem  MAQUETTE=1: the zip starts the light maquette on double-click (the staged
rem  copy of probe.json is replaced by probe_demo.json; the source files are
rem  never touched). MAQUETTE=0: the zip starts whatever probe.json says.
rem  MAQUETTE=2: the FRIENDS' zip: it starts the feel lab on double-click (the
rem  staged copy of probe.json is replaced by probe_feel.json) and carries the
rem  friends' read-me (tools\version.py stage-texts --edition friends).
set "MAQUETTE=1"
rem  "Paketle.bat arkadas" (or "friends") is the same as MAQUETTE=2, without editing this file.
if /i "%~1"=="arkadas" set "MAQUETTE=2"
if /i "%~1"=="friends" set "MAQUETTE=2"
rem  "Paketle.bat oyna" (or "play"): the owner's own copy (written 2026-11-29, NOT RUN YET). The same
rem  build as "arkadas" (it starts the feel lab), but no zip: the archived game folder is moved to
rem  <repo>\Oyun, replacing the copy that was there. If the game is running from there (a file in it is
rem  open), nothing is touched and the new build waits in its stage folder.
set "INSTALL=0"
if /i "%~1"=="oyna" set "MAQUETTE=2"
if /i "%~1"=="oyna" set "INSTALL=1"
if /i "%~1"=="play" set "MAQUETTE=2"
if /i "%~1"=="play" set "INSTALL=1"
rem ---------------------------------------------------------------------------

set "PROJECT_DIR=%~dp0"
set "UPROJECT=%~dp0Sunturn.uproject"
for %%I in ("%~dp0..") do set "REPO=%%~fI"
set "LOG_DIR=%~dp0Saved\Logs"
set "LOG_FILE=%~dp0Saved\Logs\SunturnPackage.log"
set "PREV_LOG=%~dp0Saved\Logs\SunturnPackage-prev.log"
set "BUILDS=%~dp0Saved\Builds"
set "PLAY=%REPO%\Oyun"
set "PLAY_OLD=%REPO%\Oyun_eski"
set "BUILD_REL=Engine\Build\BatchFiles\Build.bat"
set "UAT_REL=Engine\Build\BatchFiles\RunUAT.bat"
set "DATA_DIR=%~dp0Content\Sunturn\Data"

echo.
echo  SUNTURN - paketleme / packaging (Win64 Shipping)
echo  Proje / project: "%UPROJECT%"
echo  Once Unreal Editor'u kapat. / Close the Unreal Editor first.
echo.

if not exist "%UPROJECT%" goto no_project
if not "%PROJECT_DIR: =%"=="%PROJECT_DIR%" echo  UYARI: proje yolunda bosluk var. Sorun cikarsa projeyi C:\Sunturn gibi kisa bir yola tasi.
if not "%PROJECT_DIR:OneDrive=%"=="%PROJECT_DIR%" echo  UYARI: proje OneDrive icinde. Sorun cikarsa projeyi C:\Sunturn gibi kisa bir yola tasi.

rem ---- find the engine (same order as Derle.bat) ----
set "ENGINE="
set "CAND="
if not defined UE_DIR goto find_default
set "UE_DIR=%UE_DIR:"=%"
if exist "%UE_DIR%\%BUILD_REL%" set "ENGINE=%UE_DIR%"
if not defined ENGINE if exist "%UE_DIR%\Build\BatchFiles\Build.bat" for %%I in ("%UE_DIR%\..") do set "ENGINE=%%~fI"
if not defined ENGINE goto no_engine
goto engine_found

:find_default
if exist "C:\Program Files\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=C:\Program Files\Epic Games\UE_5.8"
if not defined ENGINE call :from_launcher_list
if not defined ENGINE call :from_registry
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined ENGINE if exist "%%D:\Program Files\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=%%D:\Program Files\Epic Games\UE_5.8"
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined ENGINE if exist "%%D:\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=%%D:\Epic Games\UE_5.8"
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined ENGINE if exist "%%D:\UE_5.8\%BUILD_REL%" set "ENGINE=%%D:\UE_5.8"
if not defined ENGINE goto no_engine

:engine_found
if not exist "%ENGINE%\%UAT_REL%" goto no_engine

rem ---- Python: the engine's own first, then the py launcher, then python ----
set "PY="
if exist "%ENGINE%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" set "PY=%ENGINE%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if not defined PY for /f "delims=" %%P in ('where py 2^>nul') do if not defined PY set "PY=%%P"
if not defined PY for /f "delims=" %%P in ('where python 2^>nul') do if not defined PY set "PY=%%P"

rem ---- git (for the version hash): PATH, else the copy inside GitHub Desktop ----
where git >nul 2>nul
if not errorlevel 1 goto git_ok
for /d %%G in ("%LOCALAPPDATA%\GitHubDesktop\app-*") do if exist "%%~fG\resources\app\git\cmd\git.exe" set "GITDIR=%%~fG\resources\app\git\cmd"
if defined GITDIR set "PATH=%GITDIR%;%PATH%"
:git_ok

if not exist "%LOG_DIR%\" mkdir "%LOG_DIR%"
if not exist "%BUILDS%\" mkdir "%BUILDS%"
if exist "%LOG_FILE%" copy /y "%LOG_FILE%" "%PREV_LOG%" >nul
> "%LOG_FILE%" echo Sunturn package started %DATE% %TIME%
>> "%LOG_FILE%" echo Engine: "%ENGINE%"
>> "%LOG_FILE%" echo Project: "%UPROJECT%"
>> "%LOG_FILE%" echo Python: "%PY%"
>> "%LOG_FILE%" echo Maquette: %MAQUETTE%
>> "%LOG_FILE%" echo Install: %INSTALL%

rem ---- 1. version.json (semver + short hash + date) before the cook ----
set "VER="
if not defined PY goto version_fallback
"%PY%" "%REPO%\tools\version.py" write --repo "%REPO%" >> "%LOG_FILE%" 2>&1
if errorlevel 1 goto version_fallback
for /f "delims=" %%V in ('""%PY%" "%REPO%\tools\version.py" print --repo "%REPO%""') do set "VER=%%V"
goto version_done
:version_fallback
echo  UYARI: Python ya da git bulunamadi; surum "0.0.0+unknown" yazildi.
>> "%LOG_FILE%" echo version.py could not run: writing a fallback version.json
> "%DATA_DIR%\version.json" echo {"version": "0.0.0", "hash": "unknown", "dirty": true, "date": "unknown", "string": "0.0.0+unknown", "channel": "test"}
set "VER=0.0.0+unknown"
:version_done
if not defined VER set "VER=0.0.0+unknown"
set "ZIPVER=%VER:+=_%"
set "STAGE=%BUILDS%\stage_%ZIPVER%"
set "ZIP=%BUILDS%\Gundondu_%ZIPVER%.zip"
echo  Surum / version: %VER%
echo  Motor / engine:  "%ENGINE%"
echo  Gunluk / log:    "%LOG_FILE%"
echo.
echo  Paketleniyor. Ilk sefer 20-60 dakika surebilir (shader'lar derlenir); pencere uzun sure
echo  bos kalabilir, bu normal. / Packaging. The first run can take 20-60 minutes.
echo.
>> "%LOG_FILE%" echo Version: %VER%
>> "%LOG_FILE%" echo Stage: "%STAGE%"
>> "%LOG_FILE%" echo.
if exist "%STAGE%\" rmdir /s /q "%STAGE%"

rem ---- 1b. guard (v1.0): the generated pieces the game loads by path must point at their own meshes - the ten
rem  hero-building halves (tripo_diorama) and the five townspeople (tripo_npcs). A normal editor start (without
rem  SUNTURN_SETUP_DISABLE=1) can repoint or drop them, and a package made then shows stand-ins or nobody. The rework
rem  (2026-12-01): the four combat creatures' parts too (tripo_enemies\_tools\use_enemies.py: the moth, the beetle,
rem  the crow and 05:17 Golge Bekcisi split into Gen\Foes; missing, the game draws grey stand-in boxes). The checks
rem  only read; a failure stops here and names the fix. A creature not split yet is only a warning in the log (exit 0:
rem  the PC brief lets a creature that will not cut stay grey boxes); a part split but not imported stops it.
if not defined PY goto guards_done
"%PY%" -I "%~dp0SourceAssets\meshes\tripo_diorama\_tools\use_hero_buildings.py" --check >> "%LOG_FILE%" 2>&1
if errorlevel 1 goto guard_failed
"%PY%" -I "%~dp0SourceAssets\meshes\tripo_npcs\_tools\use_npcs.py" --check >> "%LOG_FILE%" 2>&1
if errorlevel 1 goto guard_failed
"%PY%" -I "%~dp0SourceAssets\meshes\tripo_enemies\_tools\use_enemies.py" --check >> "%LOG_FILE%" 2>&1
if errorlevel 1 goto guard_failed
>> "%LOG_FILE%" echo guard: hero buildings, townspeople and the combat creatures' parts are in gen_manifest.json
goto guards_done
:guard_failed
echo  HATA: Kahraman binalar, kasabalilar ya da yaratik parcalari oyunun listesinde yerinde degil (ayrinti gunlukte).
echo  ERROR: the hero buildings, the townspeople or the creatures' parts are not in the game's manifest (details in the log).
echo  Duzeltmek icin / to fix, then package again:
echo    "%PY%" -I "%~dp0SourceAssets\meshes\tripo_diorama\_tools\use_hero_buildings.py"
echo    "%PY%" -I "%~dp0SourceAssets\meshes\tripo_npcs\_tools\use_npcs.py"
echo    yaratik parcalari / the creatures' parts: docs\handoff\briefs\rework_pc_round1.md (split, then the editor setup once)
>> "%LOG_FILE%" echo ERROR guard: a generated piece is not in gen_manifest.json (see the check lines above)
set "RESULT=guard"
goto failure
:guards_done

rem ---- 2. BuildCookRun ----
rem  -project= [doc]  -clientconfig=Shipping [doc]  -platform=Win64 [unv]
rem  -build -cook -stage -pak [unv]   -iostore [unv] (utoc/ucas containers; the 5.x default for pak)
rem  -compressed [unv]   -prereqs [unv] (stages the engine's prerequisites installer)
rem  -archive -archivedirectory= [unv] (UE5 archives into <dir>\Windows\)
rem  -nodebuginfo [unv] (no .pdb in the zip; the .pdb is kept under Saved\Builds\symbols)
rem  -noP4 -utf8output -unattended [unv]
rem  Not used on purpose: -crashreporter (nothing that can upload is staged), -distribution.
call "%ENGINE%\%UAT_REL%" BuildCookRun -project="%UPROJECT%" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="%STAGE%" -nodebuginfo -utf8output -unattended >> "%LOG_FILE%" 2>&1
set "RESULT=%ERRORLEVEL%"
>> "%LOG_FILE%" echo.
>> "%LOG_FILE%" echo RunUAT exit code: %RESULT%
if not "%RESULT%"=="0" goto failure

rem ---- 3. find the archived game folder ----
set "GAME="
if exist "%STAGE%\Windows\Sunturn.exe" set "GAME=%STAGE%\Windows"
if not defined GAME if exist "%STAGE%\WindowsNoEditor\Sunturn.exe" set "GAME=%STAGE%\WindowsNoEditor"
if not defined GAME if exist "%STAGE%\Sunturn.exe" set "GAME=%STAGE%"
if not defined GAME goto no_game
>> "%LOG_FILE%" echo Archived game folder: "%GAME%"

rem ---- 4. cook check: every string-loaded path is cooked (warning only) ----
set "COOKWARN=0"
if not defined PY goto cook_skip
if not exist "%DATA_DIR%\gen_manifest.json" goto cook_skip
"%PY%" "%REPO%\tools\version.py" cook-check --repo "%REPO%" --manifest "%DATA_DIR%\gen_manifest.json" --cooked "%~dp0Saved\Cooked\Windows" --utoc "%GAME%\Sunturn\Content\Paks\Sunturn-Windows.utoc" > "%LOG_DIR%\SunturnCookCheck.txt" 2>&1
if errorlevel 1 set "COOKWARN=1"
type "%LOG_DIR%\SunturnCookCheck.txt" >> "%LOG_FILE%"
goto cook_done
:cook_skip
echo  UYARI: pisirme kontrolu atlandi (Python ya da gen_manifest.json yok).
>> "%LOG_FILE%" echo cook-check skipped (no Python or no gen_manifest.json)
set "COOKWARN=1"
:cook_done

rem ---- 5. the staged copy only: maquette start, notices, read-me ----
set "GDATA=%GAME%\Sunturn\Content\Sunturn\Data"
set "EDITION=maquette"
set "STARTFILE="
if "%MAQUETTE%"=="1" set "STARTFILE=probe_demo.json"
if "%MAQUETTE%"=="2" set "STARTFILE=probe_feel.json"
if "%MAQUETTE%"=="2" set "EDITION=friends"
if not defined STARTFILE goto no_maquette
if not exist "%GDATA%\%STARTFILE%" goto no_maquette
if exist "%GDATA%\probe.json" move /y "%GDATA%\probe.json" "%GDATA%\probe_calibration.json" >nul
copy /y "%GDATA%\%STARTFILE%" "%GDATA%\probe.json" >nul
>> "%LOG_FILE%" echo staged probe.json replaced by %STARTFILE% (what the zip starts on double-click)
:no_maquette
rem The read-me and the notice carry Turkish letters, which an ASCII .bat cannot: tools\version.py
rem writes them as UTF-8 (with BOM) and stamps the version into THIRD_PARTY.txt.
set "TEXTS_OK=0"
if defined PY "%PY%" "%REPO%\tools\version.py" stage-texts --repo "%REPO%" --out "%GAME%" --edition %EDITION% >> "%LOG_FILE%" 2>&1 && set "TEXTS_OK=1"
if "%TEXTS_OK%"=="1" goto texts_done
echo  UYARI: OKU_BENI.txt Python olmadan yazildi (yalnizca Ingilizce).
>> "%LOG_FILE%" echo stage-texts failed: English-only read-me written
if exist "%REPO%\THIRD_PARTY.txt" copy /y "%REPO%\THIRD_PARTY.txt" "%GAME%\THIRD_PARTY.txt" >nul
> "%GAME%\OKU_BENI.txt" echo Test build %VER% (light maquette: a test rig of the mechanic, not the look of the game).
>> "%GAME%\OKU_BENI.txt" echo To start: double-click Sunturn.exe. To quit: Esc or Alt+F4. Please do not share this file.
:texts_done

rem ---- 6. keep the symbols of this build (for crash dumps), outside the zip ----
if exist "%~dp0Binaries\Win64\Sunturn-Win64-Shipping.pdb" (
  if not exist "%BUILDS%\symbols\%ZIPVER%\" mkdir "%BUILDS%\symbols\%ZIPVER%"
  copy /y "%~dp0Binaries\Win64\Sunturn-Win64-Shipping.pdb" "%BUILDS%\symbols\%ZIPVER%\" >nul
)

rem ---- 7a. "oyna": no zip; the archived game folder becomes <repo>\Oyun ----
rem  A folder with an open file inside cannot be renamed: that is how a running game is noticed, and
rem  nothing has been touched when it is. "move" of a folder on one drive is a rename.
if not "%INSTALL%"=="1" goto do_zip
if exist "%PLAY_OLD%\" rmdir /s /q "%PLAY_OLD%"
if exist "%PLAY_OLD%\" goto play_busy
if exist "%PLAY%\" ren "%PLAY%" "Oyun_eski"
if exist "%PLAY%\" goto play_busy
move "%GAME%" "%PLAY%" >> "%LOG_FILE%" 2>&1
if not exist "%PLAY%\Sunturn.exe" goto play_failed
if exist "%PLAY_OLD%\" rmdir /s /q "%PLAY_OLD%"
if exist "%STAGE%\" rmdir /s /q "%STAGE%"
>> "%LOG_FILE%" echo Installed: "%PLAY%" (no zip)
>> "%LOG_FILE%" echo Sunturn package finished %DATE% %TIME%

echo.
echo  ==========================================================================
echo   BASARILI  (success)   surum / version %VER%
echo   Oyun / game: "%PLAY%"   (zip yok / no zip)
if "%COOKWARN%"=="1" echo   UYARI: bazi dosyalar pisirilmemis olabilir - "%LOG_DIR%\SunturnCookCheck.txt"
echo   Oynamak icin: "%REPO%\GUNDONDU.bat" dosyasina cift tikla.
echo   To play: double-click GUNDONDU.bat beside the Sunturn folder.
echo  ==========================================================================
echo.
pause
exit /b 0

rem ---- 7. zip (tar from Windows 10/11, else PowerShell) ----
:do_zip
if exist "%ZIP%" del /q "%ZIP%"
pushd "%GAME%"
tar -a -c -f "%ZIP%" * >> "%LOG_FILE%" 2>&1
popd
if exist "%ZIP%" goto zipped
powershell -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path (Join-Path $env:GAME '*') -DestinationPath $env:ZIP -Force" >> "%LOG_FILE%" 2>&1
if not exist "%ZIP%" goto no_zip
:zipped
for %%Z in ("%ZIP%") do set "ZIPBYTES=%%~zZ"
>> "%LOG_FILE%" echo Zip: "%ZIP%" (%ZIPBYTES% bytes)
>> "%LOG_FILE%" echo Sunturn package finished %DATE% %TIME%

echo.
echo  ==========================================================================
echo   BASARILI  (success)   surum / version %VER%
echo   Zip:   "%ZIP%"
echo   Boyut / size: %ZIPBYTES% bayt / bytes
echo   Klasor / folder: "%GAME%"
if "%COOKWARN%"=="1" echo   UYARI: bazi dosyalar pisirilmemis olabilir - "%LOG_DIR%\SunturnCookCheck.txt"
echo   Denemek icin zip'i baska bir klasore ac, Sunturn.exe'ye cift tikla.
echo   To try it: unzip it into another folder and double-click Sunturn.exe.
echo  ==========================================================================
echo.
pause
exit /b 0

:failure
echo  Hata iceren satirlar / lines with errors:
findstr /i /c:"error:" /c:": error" /c:"ERROR " /c:"ExitCode=" /c:"BUILD FAILED" /c:"Cook failed" "%LOG_FILE%"
echo.
echo  ==========================================================================
echo   HATA  (failure, kod / code %RESULT%)
echo   Bu dosyayi Claude'a gonder / send this file to Claude:
echo   "%LOG_FILE%"
echo  ==========================================================================
echo.
pause
exit /b 1

:no_game
echo  ==========================================================================
echo   HATA: paketleme bitti ama Sunturn.exe arsiv klasorunde bulunamadi:
echo   "%STAGE%"
echo   Error: packaging ended but no Sunturn.exe in the archive folder.
echo   Bu dosyayi Claude'a gonder / send this file to Claude: "%LOG_FILE%"
echo  ==========================================================================
echo.
pause
exit /b 1

:no_zip
echo  ==========================================================================
echo   HATA: zip yapilamadi. Oyun klasoru hazir / the game folder is ready:
echo   "%GAME%"
echo   Bu dosyayi Claude'a gonder / send this file to Claude: "%LOG_FILE%"
echo  ==========================================================================
echo.
pause
exit /b 1

:play_busy
>> "%LOG_FILE%" echo Install skipped: "%PLAY%" is in use; the new build stays in "%GAME%"
echo  ==========================================================================
echo   OYUN ACIK: "%PLAY%" kullanimda, dokunulmadi.
echo   Yeni surum hazir / the new build is ready: "%GAME%"
echo   Oyunu kapat, sonra bu klasoru "%PLAY%" olarak tasi.
echo   The game is running from the play folder: nothing was touched. Close it,
echo   then move the new build's folder to the play folder.
echo  ==========================================================================
echo.
pause
exit /b 2

:play_failed
>> "%LOG_FILE%" echo Install failed: no Sunturn.exe in "%PLAY%" after the move
if not exist "%PLAY%\" if exist "%PLAY_OLD%\" ren "%PLAY_OLD%" "Oyun"
echo  ==========================================================================
echo   HATA: yeni surum "%PLAY%" klasorune tasinamadi. Eski kopya yerinde.
echo   Yeni surum / the new build: "%GAME%"
echo   Bu dosyayi Claude'a gonder / send this file to Claude: "%LOG_FILE%"
echo  ==========================================================================
echo.
pause
exit /b 1

:no_project
echo  ==========================================================================
echo   HATA: Sunturn.uproject bu dosyanin yaninda bulunamadi.
echo   Paketle.bat, Sunturn.uproject ile ayni klasorde olmali.
echo   Error: Sunturn.uproject is not next to this file.
echo  ==========================================================================
echo.
pause
exit /b 1

:no_engine
echo  ==========================================================================
echo   HATA: Unreal Engine 5.8 (RunUAT.bat) bulunamadi.
echo   Bu dosyayi Not Defteri ile ac, ustteki UE_DIR satirina motor klasorunu yaz
echo   (Derle.bat'taki gibi), kaydet, tekrar cift tikla.
echo   Error: engine not found. Write the engine folder on the UE_DIR line near the top.
echo  ==========================================================================
echo.
pause
exit /b 1

rem ---------------------------------------------------------------------------
rem  Helpers (reached only with "call"), the same as in Derle.bat.
rem ---------------------------------------------------------------------------

:from_launcher_list
set "SUNTURN_DAT=%ProgramData%\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
if not exist "%SUNTURN_DAT%" exit /b 0
set "CAND="
for /f "usebackq delims=" %%P in (`powershell -NoProfile -ExecutionPolicy Bypass -Command "try { $j = ConvertFrom-Json (Get-Content -Raw -LiteralPath $env:SUNTURN_DAT); foreach ($e in $j.InstallationList) { if ($e.AppName -eq 'UE_5.8') { $e.InstallLocation; break } } } catch { }" 2^>nul`) do set "CAND=%%P"
if defined CAND if exist "%CAND%\%BUILD_REL%" set "ENGINE=%CAND%"
exit /b 0

:from_registry
set "CAND="
for /f "skip=2 tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8" /v InstalledDirectory 2^>nul') do set "CAND=%%B"
if defined CAND if exist "%CAND%\%BUILD_REL%" set "ENGINE=%CAND%"
exit /b 0
