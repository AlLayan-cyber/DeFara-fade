; DeFara installer (Inno Setup 6). Built by GitHub Actions:
;   iscc /DAppVer=1.0.0 installer\DeFara.iss
#ifndef AppVer
  #define AppVer "1.0.0"
#endif

[Setup]
AppId={{6F1B3C2A-9D4E-4B7A-8E21-DEFA2A000001}
AppName=DeFara
AppVersion={#AppVer}
AppVerName=DeFara {#AppVer}
AppPublisher=Moon Music Label
AppPublisherURL=https://www.moonmusiclabel.com/
DefaultDirName={autopf}\Moon Music Label\DeFara
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\out
OutputBaseFilename=DeFara-{#AppVer}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=DeFara (VST3)
CloseApplications=no

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\DeFara_artefacts\Release\VST3\DeFara.vst3\*"; DestDir: "{commoncf64}\VST3\DeFara.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\DeFara.vst3"
