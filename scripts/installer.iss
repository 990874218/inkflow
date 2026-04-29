#define MyAppName "InkFlow"
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef ReleaseRoot
  #define ReleaseRoot "..\\dist\\InkFlow-" + AppVersion
#endif

[Setup]
AppId={{D3F24B28-2E9A-4C1D-B1E3-49ECA2AA10B3}
AppName={#MyAppName}
AppVersion={#AppVersion}
DefaultDirName={autopf}\InkFlow
DefaultGroupName=InkFlow
OutputBaseFilename=InkFlow-{#AppVersion}-setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
Source: "{#ReleaseRoot}\\app\\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
Source: "{#ReleaseRoot}\\updates\\*"; DestDir: "{app}\\updates"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{group}\\InkFlow"; Filename: "{app}\\InkFlow.exe"
Name: "{autodesktop}\\InkFlow"; Filename: "{app}\\InkFlow.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\\InkFlow.exe"; Description: "Launch InkFlow"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\\updates"
