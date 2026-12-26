#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef PayloadDir
  #define PayloadDir "..\\dist\\3DMM-Reborn"
#endif
#ifndef MainExe
  #define MainExe "3dmovie.exe"
#endif

[Setup]
AppId={{A2F4C7D1-6D5B-4C80-9B41-3D4D4D000001}
AppName=3DMM Reborn
AppVersion={#AppVersion}
AppPublisher=3DMM Reborn contributors
DefaultDirName={autopf}\\3DMM Reborn
DefaultGroupName=3DMM Reborn
UninstallDisplayIcon={app}\\{#MainExe}
OutputDir=..\\dist\\installer
OutputBaseFilename=3DMM-Reborn-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x86 x64
PrivilegesRequired=admin
DisableProgramGroupPage=yes
SetupLogging=yes
LicenseFile=..\\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#PayloadDir}\\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\\3DMM Reborn"; Filename: "{app}\\{#MainExe}"
Name: "{autodesktop}\\3DMM Reborn"; Filename: "{app}\\{#MainExe}"

[Run]
Filename: "{app}\\{#MainExe}"; Description: "Launch 3DMM Reborn"; Flags: postinstall nowait skipifsilent
