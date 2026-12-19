#define MyAppName "MorphCube Engine"
#define MyAppVersion "0.3.0-preview"
#define MyAppPublisher "MorphCube"
#define MyAppExeName "MorphCube.exe"

[Setup]
AppId={{8E68E2E7-7A31-4A4E-8E2A-4E0C0D6B0A11}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\MorphCube
DefaultGroupName=MorphCube Engine
OutputDir=..\output
OutputBaseFilename=MorphCubeSetup
ArchitecturesInstallIn64BitMode=x64
Compression=lzma
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#MyAppExeName}

[Files]
Source: "..\build\Release\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\MorphCube Engine"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\MorphCube Engine"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch MorphCube Engine"; Flags: nowait postinstall skipifsilent
