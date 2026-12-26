; Builds the Windows installer with Inno Setup 6:
;   ISCC /DVersion=0.7.0 /DPlugin=<path to RevRev.vst3> installer\RevRev.iss

#ifndef Version
  #error Pass /DVersion
#endif
#ifndef Plugin
  #error Pass /DPlugin
#endif

[Setup]
; Never change the AppId: it is how a new version finds the old one.
AppId={{6D2F2B0E-9C57-4E0B-8A35-3B7B0F6C41D8}
AppName=RevRev
AppVersion={#Version}
AppVerName=RevRev {#Version} beta
AppPublisher=bisu
DefaultDirName={autopf}\RevRev
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
InfoAfterFile=..\docs\BETA-WINDOWS.txt
OutputDir=..\build\installer
OutputBaseFilename=RevRev-{#Version}-Beta-Setup
WizardStyle=modern
UninstallDisplayName=RevRev {#Version} beta

; Dice FX is the same plugin under its old name, and Live can't tell the two apart.
[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Dice FX.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\RevRev.vst3"

[Files]
Source: "{#Plugin}\*"; DestDir: "{commoncf64}\VST3\RevRev.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[Messages]
FinishedLabelNoIcons=RevRev is installed. In Live, open Settings > Plug-Ins, turn on "Use VST3 Plug-In System Folders" and press Rescan.
