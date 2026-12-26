#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef PayloadDir
  #define PayloadDir "..\dist\3D-Movie-Maker"
#endif
#ifndef MainExe
  #define MainExe "3dmovie.exe"
#endif

[Setup]
AppId={{A2F4C7D1-6D5B-4C80-9B41-3D4D4D000001}
AppName=3D Movie Maker
AppVersion={#AppVersion}
AppPublisher=3D Movie Maker contributors
DefaultDirName={autopf}\3D Movie Maker
DefaultGroupName=3D Movie Maker
UninstallDisplayIcon={app}\{#MainExe}
OutputDir=..\dist\installer
OutputBaseFilename=3DMM-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x86 x64
PrivilegesRequired=admin
DisableProgramGroupPage=yes
SetupLogging=yes
LicenseFile=..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#PayloadDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\3D Movie Maker"; Filename: "{app}\{#MainExe}"
Name: "{autodesktop}\3D Movie Maker"; Filename: "{app}\{#MainExe}"

[Run]
Filename: "{app}\{#MainExe}"; Description: "Launch 3D Movie Maker"; Flags: postinstall nowait skipifsilent
