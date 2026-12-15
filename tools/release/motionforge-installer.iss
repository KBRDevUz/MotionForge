; Build with build-installer.ps1 after portable-package verification
#ifndef AppVersion
  #error AppVersion must be supplied by the packaging script
#endif
#ifndef AppNumericVersion
  #error AppNumericVersion must be supplied by the packaging script
#endif
#ifndef VersionKey
  #error VersionKey must be supplied by the packaging script
#endif
#ifndef PackageDir
  #error PackageDir must identify the verified portable payload
#endif
#ifndef HelperDir
  #error HelperDir must identify the compiled Uninstall.exe launcher
#endif
#ifndef OutputDir
  #error OutputDir must be supplied by the packaging script
#endif
#ifndef IconFile
  #error IconFile must be supplied by the packaging script
#endif

#define InstallId "MotionForge." + VersionKey
#define FileProgId "MotionForge.File." + VersionKey
#define CapabilityKey "Software\MotionForge\Installations\" + VersionKey + "\Capabilities"

[Setup]
AppId={#InstallId}
AppName=MotionForge
AppVersion={#AppVersion}
AppVerName=MotionForge {#AppVersion}
AppPublisher=KBRDevUz
AppPublisherURL=https://github.com/KBRDevUz/MotionForge
AppSupportURL=https://github.com/KBRDevUz/MotionForge/issues
DefaultDirName={localappdata}\Programs\MotionForge\{#AppVersion}
DefaultGroupName=MotionForge {#AppVersion}
PrivilegesRequired=lowest
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
UsePreviousAppDir=no
UsePreviousGroup=no
UsePreviousTasks=no
DisableDirPage=no
DisableWelcomePage=no
DisableProgramGroupPage=yes
DirExistsWarning=no
WizardStyle=modern
SetupIconFile={#IconFile}
UninstallDisplayName=MotionForge {#AppVersion}
UninstallDisplayIcon={app}\MotionForge.exe
UninstallFilesDir={app}
ChangesAssociations=yes
CloseApplications=no
RestartApplications=no
OutputDir={#OutputDir}
OutputBaseFilename=MotionForge-{#AppVersion}-windows-x64-Setup
Compression=lzma2/normal
SolidCompression=yes
VersionInfoVersion={#AppNumericVersion}
VersionInfoProductName=MotionForge
VersionInfoDescription=MotionForge Setup (Windows x64)
VersionInfoTextVersion={#AppVersion}
VersionInfoProductTextVersion={#AppVersion}

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for this version"; GroupDescription: "Shortcuts:"; Flags: unchecked
Name: "nativefiles"; Description: "Add MotionForge to Open with for native and legacy files (.miproject, .mproj, .miobject, .mani, .mimodel)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked
Name: "prismafiles"; Description: "Add MotionForge to Open with for Prisma3D files (.prisma, .proj, .pobject, .pclip)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked
Name: "blockbenchfiles"; Description: "Add MotionForge to Open with for Blockbench models (.bbmodel)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked

[Dirs]
Name: "{app}\Data"; Flags: uninsneveruninstall
Name: "{app}\Projects"; Flags: uninsneveruninstall
Name: "{app}\Skins"; Flags: uninsneveruninstall
Name: "{app}\Packs"; Flags: uninsneveruninstall
Name: "{app}\Particles"; Flags: uninsneveruninstall
Name: "{app}\Schematics"; Flags: uninsneveruninstall

[Files]
; Runtime and documentation files are removed normally. Mutable portable folders are retained
Source: "{#PackageDir}\*"; DestDir: "{app}"; Excludes: "\Data,\Data\*,\Projects,\Projects\*,\Skins,\Skins\*,\Packs,\Packs\*,\Particles,\Particles\*,\Schematics,\Schematics\*"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#PackageDir}\Data\*"; DestDir: "{app}\Data"; Flags: ignoreversion recursesubdirs createallsubdirs uninsneveruninstall
Source: "{#PackageDir}\Projects\*"; DestDir: "{app}\Projects"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall
Source: "{#PackageDir}\Skins\*"; DestDir: "{app}\Skins"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall
Source: "{#PackageDir}\Packs\*"; DestDir: "{app}\Packs"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall
Source: "{#PackageDir}\Particles\*"; DestDir: "{app}\Particles"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall
Source: "{#PackageDir}\Schematics\*"; DestDir: "{app}\Schematics"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall
Source: "{#HelperDir}\Uninstall.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\MotionForge {#AppVersion}"; Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"
Name: "{group}\Uninstall MotionForge {#AppVersion}"; Filename: "{app}\Uninstall.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\MotionForge {#AppVersion}"; Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"; Description: "Open MotionForge"; Flags: postinstall nowait skipifsilent unchecked

[Registry]
; All identifiers belong to this version. Removing it cannot remove another version's handler
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}"; ValueType: string; ValueData: "MotionForge {#AppVersion} project or asset"; Flags: uninsdeletekey; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\DefaultIcon"; ValueType: string; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\shell\open\command"; ValueType: string; ValueData: """{app}\MotionForge.exe"" --open ""%1"""; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\Application"; ValueType: string; ValueName: "ApplicationName"; ValueData: "MotionForge {#AppVersion}"; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\Application"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#InstallId}"; ValueData: "{#CapabilityKey}"; Flags: uninsdeletevalue; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "Software\MotionForge\Installations\{#VersionKey}"; Flags: uninsdeletekey; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationName"; ValueData: "MotionForge {#AppVersion}"; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Minecraft scene creation, animation and supported model/project import"; Tasks: nativefiles or prismafiles or blockbenchfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles

Root: HKCU; Subkey: "Software\Classes\.miproject\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: nativefiles
Root: HKCU; Subkey: "Software\Classes\.mproj\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: nativefiles
Root: HKCU; Subkey: "Software\Classes\.miobject\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: nativefiles
Root: HKCU; Subkey: "Software\Classes\.mani\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: nativefiles
Root: HKCU; Subkey: "Software\Classes\.mimodel\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: nativefiles
Root: HKCU; Subkey: "Software\Classes\.prisma\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: prismafiles
Root: HKCU; Subkey: "Software\Classes\.proj\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: prismafiles
Root: HKCU; Subkey: "Software\Classes\.pobject\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: prismafiles
Root: HKCU; Subkey: "Software\Classes\.pclip\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: prismafiles
Root: HKCU; Subkey: "Software\Classes\.bbmodel\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: blockbenchfiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".miproject"; ValueData: "{#FileProgId}"; Tasks: nativefiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".mproj"; ValueData: "{#FileProgId}"; Tasks: nativefiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".miobject"; ValueData: "{#FileProgId}"; Tasks: nativefiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".mani"; ValueData: "{#FileProgId}"; Tasks: nativefiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".mimodel"; ValueData: "{#FileProgId}"; Tasks: nativefiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".prisma"; ValueData: "{#FileProgId}"; Tasks: prismafiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".proj"; ValueData: "{#FileProgId}"; Tasks: prismafiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".pobject"; ValueData: "{#FileProgId}"; Tasks: prismafiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".pclip"; ValueData: "{#FileProgId}"; Tasks: prismafiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".bbmodel"; ValueData: "{#FileProgId}"; Tasks: blockbenchfiles

[Code]
function TargetIsEmpty(const Path: String): Boolean;
var
  Entry: TFindRec;
begin
  Result := not FileExists(Path);
  if not Result then Exit;
  if not DirExists(Path) then Exit;
  Result := False;
  if FindFirst(AddBackslash(Path) + '*', Entry) then begin
    Result := True;
    try
      repeat
        if (Entry.Name <> '.') and (Entry.Name <> '..') then begin
          Result := False;
          Exit;
        end;
      until not FindNext(Entry);
    finally
      FindClose(Entry);
    end;
  end;
end;

function InitializeSetup(): Boolean;
begin
  Result := not RegKeyExists(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#InstallId}_is1');
  if not Result then
    SuppressibleMsgBox('This MotionForge version is already installed. Use its Uninstall.exe before reinstalling the same version, or use the portable ZIP. Uninstall keeps project and data folders.', mbInformation, MB_OK, IDOK);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = wpSelectDir) and not TargetIsEmpty(WizardDirValue) then begin
    SuppressibleMsgBox('Choose a new or empty folder. Setup keeps existing installations and project folders intact.', mbError, MB_OK, IDOK);
    Result := False;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not TargetIsEmpty(WizardDirValue) then
    Result := 'The destination is not empty. Choose a new folder; existing files will not be replaced.';
end;

procedure InitializeWizard();
begin
  WizardForm.WelcomeLabel2.Caption := 'Install MotionForge for your Windows account in a separate version folder.' + #13#10#13#10 +
    'Optional Open with entries do not change existing default apps. Uninstall keeps Projects, Data, Packs, Skins, Particles, Schematics and recovery data.' + #13#10#13#10 +
    'The portable ZIP remains available. Included licenses and third-party notices are kept with the application.';
end;
