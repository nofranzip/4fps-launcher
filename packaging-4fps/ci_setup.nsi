; Instalador simple de 4fps, generado en GitHub Actions.
; Se invoca:  makensis -DSRC=<carpeta install> -DSETUP_OUT=<ruta\4fps-Setup.exe> ci_setup.nsi
; Empaqueta todo el contenido de SRC (la build del launcher) en un instalador por-usuario.

Unicode true
Name "4fps"
OutFile "${SETUP_OUT}"
InstallDir "$LOCALAPPDATA\4fps"
InstallDirRegKey HKCU "Software\4fps" "InstallDir"
RequestExecutionLevel user
ShowInstDetails show
SetCompressor /SOLID lzma

Page directory
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "4fps"
    SetOutPath "$INSTDIR"
    File /r "${SRC}\*.*"
    CreateDirectory "$SMPROGRAMS\4fps"
    CreateShortcut "$SMPROGRAMS\4fps\4fps.lnk" "$INSTDIR\4fps.exe"
    CreateShortcut "$DESKTOP\4fps.lnk" "$INSTDIR\4fps.exe"
    WriteRegStr HKCU "Software\4fps" "InstallDir" "$INSTDIR"
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    ; entrada en Agregar o quitar programas
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps" "DisplayName" "4fps"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps" "DisplayIcon" "$INSTDIR\4fps.exe"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps" "UninstallString" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
    Delete "$SMPROGRAMS\4fps\4fps.lnk"
    RMDir "$SMPROGRAMS\4fps"
    Delete "$DESKTOP\4fps.lnk"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps"
    DeleteRegKey HKCU "Software\4fps"
    RMDir /r "$INSTDIR"
SectionEnd
