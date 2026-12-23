; Inno Setup 7 script for mu-text
; Compiler: Inno Setup 7 (https://jrsoftware.org/is.php)

#define MyAppName "mu-text"
#define MyAppPublisher "AlexSCH_Official"
#define MyAppURL "https://github.com/web-arxem/mu_text"
#define MyAppExeName "mu_text.exe"
#define MyAppVersion "1.0.0"

[Setup]
AppId={{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}}
AppName={#MyAppName}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
AppVersion={#MyAppVersion}
LicenseFile=release\license.txt
InfoBeforeFile=
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
Compression=lzma
SolidCompression=true
WizardStyle=modern
UninstallDisplayIcon={app}\{#MyAppExeName}
ChangesAssociations=yes
ShowLanguageDialog=yes
AllowNoIcons=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
DefaultDirName={pf}\{#MyAppName}
DefaultGroupName={#MyAppName}

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "quicklaunchicon"; Description: "{cm:CreateQuickLaunchIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; Main executable
Source: "release\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion

; Qt Core libraries
Source: "release\Qt6Core.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "release\Qt6Gui.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "release\Qt6Widgets.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "release\Qt6Network.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "release\Qt6Svg.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "release\opengl32sw.dll"; DestDir: "{app}"; Flags: ignoreversion

; Application assets
Source: "release\logo.png"; DestDir: "{app}"; Flags: ignoreversion

; Qt Plugins - Platforms (required for Qt to start on Windows)
Source: "release\platforms\qwindows.dll"; DestDir: "{app}\platforms"; Flags: ignoreversion

; Qt Plugins - Icon engines
Source: "release\iconengines\qsvgicon.dll"; DestDir: "{app}\iconengines"; Flags: ignoreversion

; Qt Plugins - Image formats
Source: "release\imageformats\*"; DestDir: "{app}\imageformats"; Flags: ignoreversion

; Qt Plugins - Styles
Source: "release\styles\*"; DestDir: "{app}\styles"; Flags: ignoreversion

[Registry]
; File association for .mtx files
Root: HKCR; SubKey: ".mtx"; ValueType: string; ValueName: ""; ValueData: "mu-text.mtx"; Flags: uninsdeletevalue
Root: HKCR; SubKey: "mu-text.mtx"; ValueType: string; ValueName: ""; ValueData: "mu-text Document"; Flags: uninsdeletekey
Root: HKCR; SubKey: "mu-text.mtx\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Flags: uninsdeletekey
Root: HKCR; SubKey: "mu-text.mtx\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon
Name: "{userappdata}\Microsoft\Internet Explorer\Quick Launch\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: quicklaunchicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, "&", "&&")}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: dirifempty; Name: "{app}\platforms"
Type: dirifempty; Name: "{app}\iconengines"
Type: dirifempty; Name: "{app}\imageformats"
Type: dirifempty; Name: "{app}\styles"

[Code]
function InitializeSetup(): Boolean;
begin
  Result := True;
end;
