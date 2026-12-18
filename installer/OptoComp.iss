#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\LA2ACompressor_artefacts\Release\VST3"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{8E3C11A2-7B4F-4E2A-9D1C-44A2B1C30003}
AppName=Don - key Opto comp
AppVersion={#AppVersion}
AppVerName=Don - key Opto comp {#AppVersion}
AppPublisher=Don-Key (Manuel Camargo)
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir={#OutputDir}
OutputBaseFilename=Don - key Opto comp {#AppVersion} (Windows x64) Instalador
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don - key Opto comp {#AppVersion} (VST3)
UninstallFilesDir={commonpf64}\Don-Key\Don - key Opto comp

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\Don - key Opto comp.vst3\*"; DestDir: "{commoncf64}\VST3\Don - key Opto comp.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don - key Opto comp.vst3"
