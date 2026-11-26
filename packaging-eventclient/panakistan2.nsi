; ===========================================================================
;  4fps Event Client - Instalador del evento "Panakistan 2"
;  Empaqueta: launcher (4fps-event) + instancia Forge 1.20.1 con sus mods.
;  Lo compila armar_instalador.bat en el PC del usuario (los mods ya estan ahi).
; ===========================================================================

Unicode true
SetCompressor /SOLID lzma

!define EVENT_NAME   "Panakistan 2"
!define APP_NAME     "4fps Event Client"
!define PUBLISHER    "4fps"
!define EXE_NAME     "4fps-event.exe"
!define OUT_SETUP    "EventClient-Panakistan2-Setup.exe"

Name "${APP_NAME} - ${EVENT_NAME}"
OutFile "${OUT_SETUP}"
InstallDir "$LOCALAPPDATA\4fps-event"
RequestExecutionLevel user
Icon "panakistan2.ico"
UninstallIcon "panakistan2.ico"
BrandingText "${APP_NAME}"

!include "MUI2.nsh"
!define MUI_ICON "panakistan2.ico"
!define MUI_UNICON "panakistan2.ico"
!define MUI_ABORTWARNING

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE_NAME}"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir ${APP_NAME}"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Spanish"

Section "Launcher" SEC_APP
    SetOutPath "$INSTDIR"
    ; binarios del launcher Event Client (portable, generado al compilar)
    File /r "launcher\*.*"
    ; assets del evento (icono/titulo) y config de eventos
    SetOutPath "$INSTDIR\eventclient"
    File "panakistan2.ico"
SectionEnd

Section "Evento Panakistan 2 (mods incluidos)" SEC_EVENT
    ; la instancia ya trae los mods que armar_instalador.bat descomprimio
    SetOutPath "$INSTDIR\instances\Panakistan 2"
    File /r "instancia\Panakistan 2\*.*"
SectionEnd

Section "-Accesos directos"
    CreateDirectory "$SMPROGRAMS\${PUBLISHER}"
    CreateShortcut "$SMPROGRAMS\${PUBLISHER}\${EVENT_NAME}.lnk" "$INSTDIR\${EXE_NAME}" "" "$INSTDIR\eventclient\panakistan2.ico"
    CreateShortcut "$DESKTOP\${EVENT_NAME}.lnk" "$INSTDIR\${EXE_NAME}" "" "$INSTDIR\eventclient\panakistan2.ico"
    WriteUninstaller "$INSTDIR\Desinstalar.exe"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayName" "${APP_NAME} - ${EVENT_NAME}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayIcon" "$INSTDIR\eventclient\panakistan2.ico"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "UninstallString" "$INSTDIR\Desinstalar.exe"
SectionEnd

Section "Uninstall"
    Delete "$SMPROGRAMS\${PUBLISHER}\${EVENT_NAME}.lnk"
    Delete "$DESKTOP\${EVENT_NAME}.lnk"
    RMDir /r "$INSTDIR"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event"
SectionEnd
