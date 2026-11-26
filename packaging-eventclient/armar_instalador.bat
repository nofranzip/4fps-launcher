@echo off
setlocal EnableDelayedExpansion
chcp 65001 >nul
title Armar instalador - 4fps Event Client (Panakistan 2)

REM ===========================================================================
REM  Cose los mods del evento (ya descargados en tu PC) dentro de la instancia
REM  y genera el instalador final todo-en-uno.  No instala nada en tu sistema.
REM ===========================================================================

set "AQUI=%~dp0"
set "MODS_ORIGEN=%USERPROFILE%\Documents\eventos\panaquistan 2"
set "INSTANCIA=%AQUI%instancia\Panakistan 2"
set "DEST_MODS=%INSTANCIA%\minecraft\mods"
set "MAKENSIS=%AQUI%makensis\makensis.exe"

echo.
echo === 4fps Event Client : Panakistan 2 ===
echo.

if not exist "%MODS_ORIGEN%" (
    echo [ERROR] No encuentro la carpeta de mods:
    echo         %MODS_ORIGEN%
    echo Deja ahi los zip del evento ^(mods_parte1.zip, etc^) y vuelve a correr esto.
    pause & exit /b 1
)

echo [1/3] Descomprimiendo los mods del evento en la instancia...
if not exist "%DEST_MODS%" mkdir "%DEST_MODS%"
for %%Z in ("%MODS_ORIGEN%\*.zip") do (
    echo       - %%~nxZ
    powershell -NoProfile -Command "Expand-Archive -LiteralPath '%%~fZ' -DestinationPath '%DEST_MODS%' -Force"
    if errorlevel 1 (
        echo [ERROR] Fallo al descomprimir %%~nxZ
        pause & exit /b 1
    )
)
echo       Mods listos.

echo.
echo [2/3] Compilando el instalador...
if not exist "%MAKENSIS%" (
    echo [ERROR] No encuentro makensis en: %MAKENSIS%
    echo Falta la carpeta makensis^\ junto a este .bat.
    pause & exit /b 1
)
"%MAKENSIS%" "%AQUI%panakistan2.nsi"
if errorlevel 1 (
    echo [ERROR] makensis fallo al compilar.
    pause & exit /b 1
)

echo.
echo [3/3] Listo.
echo Instalador generado: %AQUI%EventClient-Panakistan2-Setup.exe
echo.
pause
