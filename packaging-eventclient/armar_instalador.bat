@echo off
setlocal EnableDelayedExpansion
chcp 65001 >nul
title Armar instalador - 4fps Event Client (Panakistan 2)

set "AQUI=%~dp0"
set "MODS=%USERPROFILE%\Documents\eventos\panaquistan 2"
set "DESTMODS=%AQUI%launcher\instances\Panakistan 2\minecraft\mods"
set "SEVENZ=%AQUI%herramientas\7za.exe"
set "SFX=%AQUI%herramientas\7z.sfx"

echo.
echo ===========================================
echo   4fps Event Client  :  Panakistan 2
echo ===========================================
echo.

if not exist "%MODS%" (
  echo [ERROR] No encuentro la carpeta de mods:
  echo         %MODS%
  echo Deja ahi los zip del evento y vuelve a intentar.
  pause & exit /b 1
)
if not exist "%SEVENZ%" ( echo [ERROR] Falta herramientas\7za.exe & pause & exit /b 1 )
if not exist "%SFX%"    ( echo [ERROR] Falta herramientas\7z.sfx & pause & exit /b 1 )

echo [1/3] Metiendo los mods del evento en la instancia...
if not exist "%DESTMODS%" mkdir "%DESTMODS%"
for %%Z in ("%MODS%\*.zip") do (
  echo       - %%~nxZ
  "%SEVENZ%" x -y -o"%DESTMODS%" "%%~fZ" >nul
  if errorlevel 1 ( echo [ERROR] Fallo al descomprimir %%~nxZ & pause & exit /b 1 )
)

echo [2/3] Empaquetando el cliente ^(puede tardar unos minutos^)...
if exist "%AQUI%app.7z" del "%AQUI%app.7z"
pushd "%AQUI%launcher"
"%SEVENZ%" a -mx=1 -r "%AQUI%app.7z" "*" >nul
if errorlevel 1 ( echo [ERROR] Fallo al empaquetar & popd & pause & exit /b 1 )

echo [3/3] Generando el instalador final...
copy /b "%SFX%" + "%AQUI%config.txt" + "%AQUI%app.7z" "EventClient-Panakistan2-Setup.exe" >nul
del "%AQUI%app.7z"
popd

echo.
echo ===========================================
echo   LISTO
echo   Instalador: %AQUI%EventClient-Panakistan2-Setup.exe
echo ===========================================
echo.
pause
