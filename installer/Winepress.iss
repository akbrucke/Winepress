[Setup]
AppName=Winepress
AppVersion=2.0.0
AppPublisher=Hanging Puppet Audio
DefaultDirName={autopf64}\Hanging Puppet Audio\Winepress
DefaultGroupName=Hanging Puppet Audio\Winepress
OutputDir=..\installer_out
OutputBaseFilename=Winepress-2.0.0-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes

[Components]
Name: "vst3"; Description: "VST3 Plugin (64-bit)"; Types: full compact custom; Flags: fixed
Name: "presets"; Description: "Factory Presets"; Types: full compact custom
Name: "docs"; Description: "User Manual (PDF)"; Types: full custom

[Files]
; VST3 bundle (recursive copy of the .vst3 folder)
Source: "..\build\Winepress_artefacts\Release\VST3\Winepress.vst3\*"; DestDir: "{commoncf64}\VST3\Hanging Puppet Audio\Winepress.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

; Factory XML presets -> Documents\VST3 Presets\Hanging Puppet Audio\Winepress
Source: "..\Presets\*.xml"; DestDir: "{userdocs}\VST3 Presets\Hanging Puppet Audio\Winepress"; Components: presets; Flags: onlyifdoesntexist

; User Manual -> Program Files\Hanging Puppet Audio\Winepress
Source: "..\docs\Winepress v2.0.0 User Manual.pdf"; DestDir: "{app}"; Components: docs; Flags: ignoreversion

[Run]
Filename: "{app}\Winepress v2.0.0 User Manual.pdf"; Description: "Open User Manual"; Components: docs; Flags: postinstall shellexec skipifsilent unchecked