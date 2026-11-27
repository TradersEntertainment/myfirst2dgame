@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Sunturn - derleme / build
rem ===========================================================================
rem  Derle.bat - builds the Sunturn editor module (SunturnEditor, Win64,
rem  Development) with Unreal's own Build.bat. Double-click it.
rem  Close the Unreal Editor first.
rem  Full output: Saved\Logs\SunturnBuild.log (next to this file).
rem ===========================================================================

rem ---------------------------------------------------------------------------
rem  === THE ONE LINE YOU MAY EDIT ===
rem  Only if the engine is not found: put the engine folder between = and ",
rem  for example:  set "UE_DIR=E:\Oyunlar\Epic Games\UE_5.8"
rem  (the folder that contains the "Engine" folder). Leave it empty otherwise.
set "UE_DIR="
rem ---------------------------------------------------------------------------

set "PROJECT_DIR=%~dp0"
set "UPROJECT=%~dp0Sunturn.uproject"
set "LOG_DIR=%~dp0Saved\Logs"
set "LOG_FILE=%~dp0Saved\Logs\SunturnBuild.log"
set "PREV_LOG=%~dp0Saved\Logs\SunturnBuild-prev.log"
set "BUILD_REL=Engine\Build\BatchFiles\Build.bat"

echo.
echo  SUNTURN - derleme / build
echo  Proje / project: "%UPROJECT%"
echo  Once Unreal Editor'u kapat. / Close the Unreal Editor first.
echo.

if not exist "%UPROJECT%" goto no_project

rem ---- path warnings (the build still runs) ----
if not "%PROJECT_DIR: =%"=="%PROJECT_DIR%" echo  UYARI: proje yolunda bosluk var. Sorun cikarsa projeyi C:\Sunturn gibi kisa bir yola tasi.
if not "%PROJECT_DIR:OneDrive=%"=="%PROJECT_DIR%" echo  UYARI: proje OneDrive icinde. Sorun cikarsa projeyi C:\Sunturn gibi kisa bir yola tasi.

rem ---- find the engine ----
set "ENGINE="
if not "%UE_DIR%"=="" if exist "%UE_DIR%\%BUILD_REL%" set "ENGINE=%UE_DIR%"
if not "%UE_DIR%"=="" if not defined ENGINE goto bad_ue_dir
if not defined ENGINE if exist "C:\Program Files\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=C:\Program Files\Epic Games\UE_5.8"
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined ENGINE if exist "%%D:\Program Files\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=%%D:\Program Files\Epic Games\UE_5.8"
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined ENGINE if exist "%%D:\Epic Games\UE_5.8\%BUILD_REL%" set "ENGINE=%%D:\Epic Games\UE_5.8"
if not defined ENGINE goto no_engine

echo  Motor / engine:  "%ENGINE%"
echo  Gunluk / log:    "%LOG_FILE%"
echo.
echo  Derleniyor. Bu 5-30 dakika surebilir; pencere uzun sure bos kalabilir, bu normal.
echo  Building. This can take 5-30 minutes; the window may stay quiet for a long time.
echo.

if not exist "%LOG_DIR%\" mkdir "%LOG_DIR%"
if exist "%LOG_FILE%" copy /y "%LOG_FILE%" "%PREV_LOG%" >nul

> "%LOG_FILE%" echo Sunturn build started %DATE% %TIME%
>> "%LOG_FILE%" echo Engine: "%ENGINE%"
>> "%LOG_FILE%" echo Project: "%UPROJECT%"
>> "%LOG_FILE%" echo.

call "%ENGINE%\%BUILD_REL%" SunturnEditor Win64 Development -Project="%UPROJECT%" -WaitMutex >> "%LOG_FILE%" 2>&1
set "RESULT=%ERRORLEVEL%"

>> "%LOG_FILE%" echo.
>> "%LOG_FILE%" echo Build.bat exit code: %RESULT%

rem ---- show the whole output, then the verdict ----
type "%LOG_FILE%"
echo.
if "%RESULT%"=="0" goto success
goto failure

:success
echo  ==========================================================================
echo   BASARILI  (success)
echo   Simdi bu klasordeki Sunturn.uproject dosyasina cift tikla.
echo   Now double-click Sunturn.uproject in this folder.
echo  ==========================================================================
echo.
pause
exit /b 0

:failure
echo  Hata iceren satirlar / lines with errors:
findstr /i /c:": error" /c:"error:" "%LOG_FILE%"
echo.
echo  ==========================================================================
echo   HATA  (failure, kod / code %RESULT%)
echo   Bu dosyayi Claude'a gonder / send this file to Claude:
echo   "%LOG_FILE%"
echo  ==========================================================================
echo.
pause
exit /b 1

:no_project
echo  ==========================================================================
echo   HATA: Sunturn.uproject bu dosyanin yaninda bulunamadi.
echo   Derle.bat, Sunturn.uproject ile ayni klasorde olmali.
echo   Error: Sunturn.uproject is not next to this file.
echo  ==========================================================================
echo.
pause
exit /b 1

:bad_ue_dir
echo  ==========================================================================
echo   HATA: UE_DIR satirina yazdigin klasorde Unreal bulunamadi:
echo   "%UE_DIR%"
echo   Icinde "Engine" klasoru olan klasoru yaz, ornek: C:\Program Files\Epic Games\UE_5.8
echo   Error: no engine in the folder written on the UE_DIR line.
echo  ==========================================================================
echo.
pause
exit /b 1

:no_engine
echo  ==========================================================================
echo   HATA: Unreal Engine 5.8 bulunamadi.
echo   Su klasorlere baktim / looked in:
echo     C:\Program Files\Epic Games\UE_5.8   (ve diger suruculerde / and other drives)
echo     X:\Epic Games\UE_5.8
echo   Motoru baska bir yere kurduysan: bu dosyayi Not Defteri ile ac,
echo   ustteki UE_DIR satirina motor klasorunu yaz, kaydet, tekrar cift tikla.
echo   Error: engine not found. Edit the UE_DIR line near the top of this file.
echo  ==========================================================================
echo.
pause
exit /b 1
