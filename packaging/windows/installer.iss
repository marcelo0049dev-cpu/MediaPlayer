; Inno Setup 6 script. Build with:  ISCC /DAppVersion=1.0.0 /DDeployDir=C:\path\to\dist installer.iss
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef DeployDir
  #define DeployDir "..\..\dist"
#endif

[Setup]
AppId={{B6D5C0B2-6F0B-4B5E-9A52-3E0C2C7D5A11}
AppName=MediaPlayer
AppVersion={#AppVersion}
AppPublisher=MediaPlayer
DefaultDirName={autopf}\MediaPlayer
DefaultGroupName=MediaPlayer
UninstallDisplayIcon={app}\MediaPlayer.exe
OutputBaseFilename=MediaPlayer-{#AppVersion}-setup
OutputDir=..\..
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
LicenseFile=..\..\LICENSE
SetupIconFile=..\icons\app.ico
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "portuguese"; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "assocvideo"; Description: "Abrir vídeos (.mp4 .mkv .avi .webm …) com o MediaPlayer"; GroupDescription: "Associações de ficheiros:"; Flags: unchecked
Name: "assocaudio"; Description: "Abrir música (.mp3 .flac .ogg .wav …) com o MediaPlayer"; GroupDescription: "Associações de ficheiros:"; Flags: unchecked

[Files]
Source: "{#DeployDir}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion createallsubdirs
; Visual C++ runtime installer copied by windeployqt --compiler-runtime (skipped when not present)
Source: "{#DeployDir}\vc_redist*.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall skipifsourcedoesntexist

[Icons]
Name: "{group}\MediaPlayer"; Filename: "{app}\MediaPlayer.exe"
Name: "{autodesktop}\MediaPlayer"; Filename: "{app}\MediaPlayer.exe"; Tasks: desktopicon

[Registry]
; Always list the program in "Open with…"
Root: HKA; Subkey: "Software\Classes\Applications\MediaPlayer.exe\shell\open\command"; ValueType: string; ValueData: """{app}\MediaPlayer.exe"" ""%1"""; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\MediaPlayer.Media"; ValueType: string; ValueData: "Ficheiro multimédia"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\MediaPlayer.Media\DefaultIcon"; ValueType: string; ValueData: "{app}\MediaPlayer.exe,0"
Root: HKA; Subkey: "Software\Classes\MediaPlayer.Media\shell\open\command"; ValueType: string; ValueData: """{app}\MediaPlayer.exe"" ""%1"""
; Optional default associations
Root: HKA; Subkey: "Software\Classes\.mp4\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocvideo
Root: HKA; Subkey: "Software\Classes\.mkv\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocvideo
Root: HKA; Subkey: "Software\Classes\.avi\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocvideo
Root: HKA; Subkey: "Software\Classes\.webm\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocvideo
Root: HKA; Subkey: "Software\Classes\.mp3\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocaudio
Root: HKA; Subkey: "Software\Classes\.flac\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocaudio
Root: HKA; Subkey: "Software\Classes\.ogg\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocaudio
Root: HKA; Subkey: "Software\Classes\.wav\OpenWithProgids"; ValueType: string; ValueName: "MediaPlayer.Media"; ValueData: ""; Flags: uninsdeletevalue; Tasks: assocaudio

[Run]
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "A instalar o Visual C++ Runtime…"; Flags: skipifdoesntexist waituntilterminated
Filename: "{app}\MediaPlayer.exe"; Description: "{cm:LaunchProgram,MediaPlayer}"; Flags: nowait postinstall skipifsilent
