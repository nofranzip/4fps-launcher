Unicode true
!include "MUI2.nsh"
SetCompressor /SOLID lzma

Name "4fps Event Client - Panakistan 2"
OutFile "EventClient-Panakistan2-Setup.exe"
InstallDir "$LOCALAPPDATA\4fps-event"
InstallDirRegKey HKCU "Software\4fps-event" "InstallDir"
RequestExecutionLevel user
Icon "launcher.ico"
UninstallIcon "launcher.ico"
BrandingText "4fps Event Client"

!define MUI_ICON "launcher.ico"
!define MUI_UNICON "launcher.ico"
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
  CreateShortcut "$SMPROGRAMS\4fps\4fps Event Client.lnk" "$INSTDIR\4fps.exe" "" "$INSTDIR\launcher.ico"
  CreateShortcut "$DESKTOP\4fps Event Client.lnk" "$INSTDIR\4fps.exe" "" "$INSTDIR\launcher.ico"
  WriteRegStr HKCU "Software\4fps-event" "InstallDir" "$INSTDIR"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayName" "4fps Event Client - Panakistan 2"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "DisplayIcon" "$INSTDIR\launcher.ico"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event" "UninstallString" "$INSTDIR\uninstall.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\4fps\4fps Event Client.lnk"
  Delete "$DESKTOP\4fps Event Client.lnk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKCU "Software\4fps-event"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\4fps-event"
SectionEnd
