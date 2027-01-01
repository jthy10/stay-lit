Unicode true
RequestExecutionLevel user
SetCompressor zlib
!include "MUI2.nsh"
!include "LogicLib.nsh"
!define APP "STAY LIT - Rockledge"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\StayLitPine"
Name "${APP}"
!ifndef RELEASE_DIR
  !define RELEASE_DIR "..\..\BlackwoodCinema"
!endif
!ifndef PACKAGE_DIR
  !define PACKAGE_DIR "..\Builds\Windows"
!endif
; what the unpacked game takes, with some air. build-release.ps1 gives the true number
!ifndef NEED_KB
  !define NEED_KB 3200000
!endif
; the size Windows shows in its list of apps
!ifndef SIZE_KB
  !define SIZE_KB 2400000
!endif
OutFile "${RELEASE_DIR}\Stay-Lit-Pine-Setup.exe"
; TRIAL: a test copy that goes to another folder and leaves shortcuts and the list of installed apps alone
!ifdef TRIAL
InstallDir "${TRIAL}"
!else
InstallDir "$LOCALAPPDATA\Programs\StayLitPine"
!endif
BrandingText "STAY LIT    /    ROCKLEDGE    /    0.33.1"
VIProductVersion "0.33.1.0"
VIAddVersionKey "ProductName" "STAY LIT"
VIAddVersionKey "FileDescription" "STAY LIT - Rockledge Setup"
VIAddVersionKey "FileVersion" "0.33.1"
VIAddVersionKey "LegalCopyright" "STAY LIT contributors. See CREDITS.txt."
!define MUI_ABORTWARNING
!define MUI_ICON "..\Build\Windows\Application.ico"
!define MUI_UNICON "..\Build\Windows\Application.ico"
; made from Launcher/art/splash-lit.jpg, twice 164 x 314
!define MUI_WELCOMEFINISHPAGE_BITMAP "..\Build\Windows\Setup.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "..\Build\Windows\Setup.bmp"
!define MUI_WELCOMEPAGE_TITLE "STAY LIT$\r$\nROCKLEDGE"
!define MUI_WELCOMEPAGE_TEXT "The dead have reached the Meridian line. Play the story alone or with a friend, ride the night train, or hold one town for as long as you can.$\r$\n$\r$\nSetup installs the game for your Windows account and creates shortcuts on your desktop and in the Start menu.$\r$\n$\r$\nAllow 5 GB of free space while it installs. Close the game first. Your career and settings stay.$\r$\n$\r$\nHosting a private lobby opens a temporary public Cloudflare tunnel to the game relay. Only share your invite with your teammate."
!define MUI_WELCOMEPAGE_BUTTON "Install"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\StayLit.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Play STAY LIT"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
; Says it also in a silent update, but not for ever: the updater of v0.32.2 waits for us.
!macro Say TEXT
 System::Call 'user32::MessageBoxTimeoutW(p $HWNDPARENT, w "${TEXT}", w "STAY LIT", i 0x10030, i 0, i 180000)'
!macroend
Function .onInstFailed
 RMDir /r "$INSTDIR\.update\new"
FunctionEnd
Section
 SetShellVarContext current
 ; The new version is laid down beside the old one and then changes places with it (Update/main.go, -adopt).
 ; Whatever goes wrong before that, the game that is there stays as it is.
 StrCpy $1 $INSTDIR 3
 System::Call 'kernel32::GetDiskFreeSpaceExW(w r1, *l .r0, p 0, p 0) i .r2'
 System::Int64Op $0 / 1024
 Pop $0
 System::Int64Op $0 < ${NEED_KB}
 Pop $3
 ${If} $2 != 0
 ${AndIf} $3 != 0
  IntOp $4 ${NEED_KB} / 1000
  IntOp $5 $4 / 1000
  IntOp $4 $4 % 1000
  IntOp $4 $4 / 100
  !insertmacro Say "STAY LIT needs $5.$4 GB of free space on drive $1 to install. Nothing was changed: make some room, then try again."
  SetErrorLevel 3
  Quit
 ${EndIf}
 ${If} ${FileExists} "$INSTDIR\.update\journal.json"
 ${AndIf} ${FileExists} "$INSTDIR\.update\StayUpdate.exe"
  ExecWait '"$INSTDIR\.update\StayUpdate.exe" -finish "$INSTDIR"'
 ${EndIf}
 RMDir /r "$INSTDIR\.update\new"
 SetOutPath "$INSTDIR\.update\new"
 ClearErrors
 File /r "${PACKAGE_DIR}\*.*"
 SetOutPath "$INSTDIR\.update"
 StrCpy $0 9
 ${IfNot} ${Errors}
  CopyFiles /SILENT "$INSTDIR\.update\new\StayLit\Binaries\Win64\Tools\StayUpdate.exe" "$INSTDIR\.update\StayUpdate.exe"
  SetFileAttributes "$INSTDIR\.update" HIDDEN
  ExecWait '"$INSTDIR\.update\StayUpdate.exe" -adopt "$INSTDIR"' $0
 ${EndIf}
 ${If} $0 != 0
  RMDir /r "$INSTDIR\.update\new"
  !insertmacro Say "STAY LIT could not be installed. Close the game if it is still open, then try again. What you had before is still there."
  SetErrorLevel 2
  Quit
 ${EndIf}
 SetOutPath "$INSTDIR"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 !ifndef TRIAL
 CreateShortCut "$DESKTOP\STAY LIT - Pine Ridge.lnk" "$INSTDIR\StayLit.exe" "" "$INSTDIR\StayLit.exe" 0
 CreateShortCut "$SMPROGRAMS\STAY LIT - Pine Ridge.lnk" "$INSTDIR\StayLit.exe" "" "$INSTDIR\StayLit.exe" 0
 WriteRegStr HKCU "${KEY}" "DisplayName" "${APP}"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "0.33.1"
 WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\StayLit.exe"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegStr HKCU "${KEY}" "URLInfoAbout" "https://github.com/jthy10/stay-lit"
 WriteRegDWORD HKCU "${KEY}" "EstimatedSize" ${SIZE_KB}
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
 !endif
 ; Windows remembers the old picture of a program that was replaced: tell it to look again.
 System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
Section "Uninstall"
 SetShellVarContext current
 ${IfNot} ${FileExists} "$INSTDIR\StayLit\Binaries\Win64\StayLit.exe"
  Abort
 ${EndIf}
 Delete "$DESKTOP\STAY LIT - Pine Ridge.lnk"
 Delete "$SMPROGRAMS\STAY LIT - Pine Ridge.lnk"
 DeleteRegKey HKCU "${KEY}"
 ; Only here: setup and updates never touch the login. Whoever takes the game off the PC logs in again next time.
 Delete "$LOCALAPPDATA\StayLit\account.dat"
 Delete "$LOCALAPPDATA\StayLit\account.dat.bak"
 RMDir "$LOCALAPPDATA\StayLit"
 Delete "$INSTDIR\CREDITS.txt"
 Delete "$INSTDIR\NOTICES.txt"
 Delete "$INSTDIR\PLAY.txt"
 Delete "$INSTDIR\StayLit.exe"
 ; Only what an installation brings. StayLit\Saved stays: a career is not ours to throw away.
 RMDir /r "$INSTDIR\Engine"
 RMDir /r "$INSTDIR\StayLit\Binaries"
 RMDir /r "$INSTDIR\StayLit\Content"
 RMDir /r "$INSTDIR\.update"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR\StayLit"
 RMDir "$INSTDIR"
SectionEnd
