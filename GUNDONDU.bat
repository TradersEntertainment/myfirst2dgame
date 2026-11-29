@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Gundondu
rem ===========================================================================
rem  GUNDONDU.bat - starts the game. No zip, nothing to unpack: the newest
rem  build is kept in the folder "Oyun" next to this file ("Paketle.bat oyna"
rem  in the Sunturn folder puts it there; the PC rounds do that).
rem  Close the game: Esc (or Alt+F4).
rem  Written 2026-11-29. NOT RUN YET on the owner's PC.
rem ===========================================================================

set "GAME=%~dp0Oyun\Sunturn.exe"
if not exist "%GAME%" goto no_game
start "" "%GAME%"
exit /b 0

:no_game
echo.
echo  ==========================================================================
echo   Oyun henuz bu klasorde degil: "%~dp0Oyun"
echo   Claude'a "oyunu kur" diye yaz; bilgisayardaki yardimci kurar.
echo   The game is not in the play folder yet. Ask Claude to install it.
echo  ==========================================================================
echo.
pause
exit /b 1
