#define AppName "SpaceLens"
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#define Workspace GetEnv("GITHUB_WORKSPACE")
#define SourceDir Workspace + "\dist\windows"
#define InstallerDir Workspace + "\dist\installer"

[Setup]
AppId={{A41D5E39-1D27-4B13-96E2-3C1248D0E871}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=SpaceLens
DefaultDirName={autopf}\SpaceLens
DefaultGroupName=SpaceLens
UninstallDisplayIcon={app}\SpaceLens.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir={#InstallerDir}
OutputBaseFilename=SpaceLens-Setup-windows-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Создать ярлык на рабочем столе"; GroupDescription: "Дополнительные значки:"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\SpaceLens"; Filename: "{app}\SpaceLens.exe"
Name: "{autodesktop}\SpaceLens"; Filename: "{app}\SpaceLens.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\SpaceLens.exe"; Description: "Запустить SpaceLens"; Flags: nowait postinstall skipifsilent
