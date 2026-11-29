@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Sunturn - his laboratuvari / feel lab
rem ===========================================================================
rem  Hisset.bat - starts the FEEL LAB ("his laboratuvari"): the white strip where
rem  the body is tried by hand, a movement test rig, not the look of the game;
rem  full-screen, without the editor window:
rem  UnrealEditor.exe Sunturn.uproject -game -fullscreen -SunturnProbeFile=probe_feel
rem  Build first with Derle.bat. Close: Esc (or Alt+F4). The session is recorded
rem  to Saved\SunturnFeel_<date>.txt. Engine discovery is the same as in Oyna.bat.
rem ===========================================================================

rem ---------------------------------------------------------------------------
rem  === THE ONE LINE YOU MAY EDIT ===
rem  Only if the engine is not found: put the engine folder between = and ",
rem  for example:  set "UE_DIR=E:\Oyunlar\Epic Games\UE_5.8"
set "UE_DIR="
rem ---------------------------------------------------------------------------

set "UPROJECT=%~dp0Sunturn.uproject"
rem  "Hisset.bat A": rounds 0 and A (zone 1, no strike layer); plain "Hisset.bat": round B (zone 2).
set "PHASE_ARG="
if /I "%~1"=="A" set "PHASE_ARG=-SunturnFeelPhase=A"
set "BUILD_REL=Engine\Build\BatchFiles\Build.bat"
set "EDITOR_REL=Engine\Binaries\Win64\UnrealEditor.exe"

echo.
echo  his laboratuvari: hareket denemesi; oyunun goruntusu degildir
echo  Tuslar: A/D kos, Bosluk zipla, sol tik vur, sag tik kapa, kosarken S + sol tik (ya da Ctrl) sirikla atla, Shift yuru, Esc cikis
echo  Kol: A, X, LB, sol cubuk, B basa don
echo  Duzenek: R'ye uzun bas basa don, 1 2 ve 3 4 5 ayar, Yukari ok kamera, T titresim, F1 sayilar, F5 feel.json
echo.
echo  Feel lab: a movement test rig, not the look of the game.
echo  Keys: A/D run, Space jump, left click strike, right click cap, running S + left click (or Ctrl) vault, Shift walk, Esc quit.
echo  Pad: A, X, LB, the stick, B back to the start.
echo  Rig: hold R back to the start, 1 2 and 3 4 5 settings,
echo  Up camera, T rumble page, F1 live numbers, F5 reload feel.json.
echo.

if not exist "%UPROJECT%" goto no_project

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
if not exist "%ENGINE%\%EDITOR_REL%" goto no_engine
echo  Motor / engine: "%ENGINE%"
echo  Basliyor (ilk acilis 30-60 saniye surebilir) / starting (the first start can take 30-60 s) ...
start "" "%ENGINE%\%EDITOR_REL%" "%UPROJECT%" -game -fullscreen -SunturnProbeFile=probe_feel %PHASE_ARG%
exit /b 0

:no_project
echo  HATA: Sunturn.uproject bu dosyanin yaninda bulunamadi.
echo  Error: Sunturn.uproject is not next to this file.
pause
exit /b 1

:no_engine
echo  HATA: Unreal Engine 5.8 bulunamadi. Bu dosyayi Not Defteri ile ac ve UE_DIR satirina
echo  motor klasorunu yaz (Derle.bat'taki gibi).
echo  Error: engine not found. Write the engine folder on the UE_DIR line near the top.
pause
exit /b 1

rem ---------------------------------------------------------------------------
rem  Helpers (reached only with "call").
rem ---------------------------------------------------------------------------

:from_launcher_list
rem  The launcher keeps a JSON list of installed engines (AppName "UE_5.8").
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
