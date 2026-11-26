Unicode true
!include "MUI2.nsh"
SetCompressor /SOLID lzma

Name "4fps Event Client - Panakistan 2"
OutFile "EventClient-Panakistan2-Setup.exe"
InstallDir "$LOCALAPPDATA\4fps-event"
InstallDirRegKey HKCU "Software\4fps-event" "InstallDir"
RequestExecutionLevel user
Icon "panakistan2.ico"
UninstallIcon "panakistan2.ico"
BrandingText "4fps Event Client"

!define MUI_ICON "panakistan2.ico"
!define MUI_UNICON "panakistan2.ico"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\4fps.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir 4fps Event Client"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Spanish"

Section "Install"
  SetOutPath "$INSTDIR"
  File /r "app\*.*"
  CreateDirectory "$SMPROGRAMS\4fps"
  CreateShortcut "$SMPROGRAMS\4fps\Panakistan 2.lnk" "$INSTDIR\4fps.exe" "" "$INSTDIR\panakistan2.ico"
  CreateShortcut "$DESKTOP\Panakistan 2.lnk" "$INSTDIR\4fps.exe" "" "$INSTDIR\panakistan2.ico"
  WriteRegStr HKCU "Software\4fps-event" "InstallDir" "$INSTDIR"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayName" "4fps Event Client - Panakistan 2"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayIcon" "$INSTDIR\panakistan2.ico"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "UninstallString" "$INSTDIR\uninstall.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\4fps\Panakistan 2.lnk"
  Delete "$DESKTOP\Panakistan 2.lnk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKCU "Software\4fps-event"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event"
SectionEnd
