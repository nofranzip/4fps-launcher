@echo off
setlocal EnableDelayedExpansion
chcp 65001 >nul
title Armar instalador - 4fps Event Client (Panakistan 2)

set "AQUI=%~dp0"
set "MODS=%USERPROFILE%\Documents\eventos\panaquistan 2"
set "DESTMODS=%AQUI%launcher\instances\Panakistan 2\minecraft\mods"
set "SEVENZ=%AQUI%herramientas\7za.exe"
set "SFX=%AQUI%herramientas\7z.sfx"
set "OUT=%AQUI%EventClient-Panakistan2-Setup.exe"
set "TMP7Z=%AQUI%app.7z"

echo.
echo ===========================================
echo   4fps Event Client  :  Panakistan 2
echo ===========================================
echo.

if not exist "%SEVENZ%" ( echo [ERROR] Falta herramientas\7za.exe & pause & exit /b 1 )
if not exist "%SFX%"    ( echo [ERROR] Falta herramientas\7z.sfx & pause & exit /b 1 )

REM --- 1) mods: solo si no estan ya puestos ---
set "YA="
for %%J in ("%DESTMODS%\*.jar") do set "YA=1"
if defined YA (
  echo [1/3] Los mods ya estaban metidos, los dejo igual.
) else (
  if not exist "%MODS%" ( echo [ERROR] No encuentro la carpeta de mods: & echo         %MODS% & pause & exit /b 1 )
  echo [1/3] Metiendo los mods en la instancia...
  if not exist "%DESTMODS%" mkdir "%DESTMODS%"
  for %%Z in ("%MODS%\*.zip") do (
    echo       - %%~nxZ
    "%SEVENZ%" x -y -o"%DESTMODS%" "%%~fZ" >nul
    if errorlevel 1 ( echo [ERROR] Fallo al descomprimir %%~nxZ & pause & exit /b 1 )
  )
)

REM --- 2) empaquetar ---
echo [2/3] Empaquetando el cliente ^(unos minutos^)...
if exist "%TMP7Z%" del "%TMP7Z%"
pushd "%AQUI%launcher"
"%SEVENZ%" a -mx=1 -r "%TMP7Z%" "*" >nul
set "ERR=%errorlevel%"
popd
if not "%ERR%"=="0" ( echo [ERROR] Fallo al empaquetar & pause & exit /b 1 )
if not exist "%TMP7Z%" ( echo [ERROR] No se genero el paquete interno & pause & exit /b 1 )

REM --- 3) generar instalador (RUTA ABSOLUTA) ---
echo [3/3] Generando el instalador final...
if exist "%OUT%" del "%OUT%"
copy /b "%SFX%" + "%AQUI%config.txt" + "%TMP7Z%" "%OUT%" >nul
del "%TMP7Z%"

echo.
if exist "%OUT%" (
  for %%A in ("%OUT%") do set "SZ=%%~zA"
  echo ===========================================
  echo   LISTO - instalador generado:
  echo   %OUT%
  echo   Tamano: !SZ! bytes
  echo ===========================================
) else (
  echo [ERROR] No se genero el instalador. Avisame y lo reviso.
)
echo.
pause
