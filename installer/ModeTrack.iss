; Inno Setup 6: abrir este archivo después de compilar en Release y pulsar Compile.
[Setup]
AppName=ModeTrack
AppVersion=1.0.0
DefaultDirName={commoncf64}\VST3\ModeTrack.vst3
DisableDirPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputBaseFilename=ModeTrack-1.0.0-Setup
PrivilegesRequired=admin

[Files]
Source: "..\build\ModeTrack_artefacts\Release\VST3\ModeTrack.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
