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

#define InstallId "MotionForge"
#define FileProgId "MotionForge.File"
#define CapabilityKey "Software\MotionForge\Installations\Current\Capabilities"

[Setup]
AppId={code:GetInstallId}
AppName=MotionForge
AppVersion={#AppVersion}
AppVerName=MotionForge
AppPublisher=KBRDevUz
AppPublisherURL=https://github.com/KBRDevUz/MotionForge
AppSupportURL=https://github.com/KBRDevUz/MotionForge/issues
DefaultDirName={localappdata}\Programs\MotionForge
DefaultGroupName=MotionForge
PrivilegesRequired=lowest
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
; Dynamic AppId must not consult a prior language before the script resolves identity
UsePreviousLanguage=no
UsePreviousPrivileges=no
UsePreviousAppDir=yes
UsePreviousGroup=no
UsePreviousTasks=yes
DisableDirPage=no
DisableWelcomePage=no
DisableProgramGroupPage=yes
DirExistsWarning=no
#if Ver >= EncodeVer(6,6,0)
WizardStyle=modern dynamic windows11 excludelightbuttons
#else
WizardStyle=modern
#endif
WizardSizePercent=125
WizardImageFile={#HelperDir}\wizard-panel.bmp
WizardSmallImageFile={#HelperDir}\wizard-brand.bmp
SetupIconFile={#IconFile}
UninstallDisplayName=MotionForge
UninstallDisplayIcon={app}\MotionForge.exe
UninstallFilesDir={app}
ChangesAssociations=yes
CloseApplications=yes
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
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"; Flags: unchecked
Name: "nativefiles"; Description: "Add MotionForge to Open with for native and legacy files (.miproject, .mproj, .miobject, .mani, .mimodel)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked
Name: "prismafiles"; Description: "Add MotionForge to Open with for Prisma3D files (.prisma, .proj, .pobject, .pclip)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked
Name: "blockbenchfiles"; Description: "Add MotionForge to Open with for Blockbench models (.bbmodel)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked
Name: "meshfiles"; Description: "Add MotionForge to Open with for 3D meshes (.obj, .glb)"; GroupDescription: "Optional file associations (existing defaults stay unchanged):"; Flags: unchecked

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
Source: "{#PackageDir}\Data\*"; DestDir: "{app}\Data"; Flags: ignoreversion recursesubdirs createallsubdirs onlyifdoesntexist uninsneveruninstall
Source: "{#PackageDir}\Projects\*"; DestDir: "{app}\Projects"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall
Source: "{#PackageDir}\Skins\*"; DestDir: "{app}\Skins"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall
Source: "{#PackageDir}\Packs\*"; DestDir: "{app}\Packs"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall
Source: "{#PackageDir}\Particles\*"; DestDir: "{app}\Particles"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall
Source: "{#PackageDir}\Schematics\*"; DestDir: "{app}\Schematics"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall
; Runtime-owned language and native libraries need refresh on upgrade.
Source: "{#PackageDir}\Data\Languages\english.milanguage"; DestDir: "{app}\Data\Languages"; Flags: ignoreversion skipifsourcedoesntexist uninsneveruninstall
Source: "{#PackageDir}\Data\Libraries\*.dll"; DestDir: "{app}\Data\Libraries"; Flags: ignoreversion skipifsourcedoesntexist uninsneveruninstall
Source: "{#HelperDir}\Uninstall.exe"; DestDir: "{app}"; Flags: ignoreversion

; Delete only the retired application-owned executable on verified in-place upgrade.
[InstallDelete]
Type: files; Name: "{app}\MotionForgePluginHost.exe"

[Icons]
Name: "{group}\MotionForge"; Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"
Name: "{group}\Uninstall MotionForge"; Filename: "{app}\Uninstall.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\MotionForge"; Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\MotionForge.exe"; WorkingDir: "{app}"; Description: "Open MotionForge"; Flags: postinstall nowait skipifsilent unchecked

[Registry]
; All identifiers belong to this version. Removing it cannot remove another version's handler
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}"; ValueType: string; ValueData: "MotionForge project or asset"; Flags: uninsdeletekey; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\DefaultIcon"; ValueType: string; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\shell\open\command"; ValueType: string; ValueData: """{app}\MotionForge.exe"" --open ""%1"""; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\Application"; ValueType: string; ValueName: "ApplicationName"; ValueData: "MotionForge"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\Classes\{#FileProgId}\Application"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#InstallId}"; ValueData: "{#CapabilityKey}"; Flags: uninsdeletevalue; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "Software\MotionForge\Installations\Current"; Flags: uninsdeletekey; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationName"; ValueData: "MotionForge"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Minecraft scene creation, animation and supported model/project import"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles
Root: HKCU; Subkey: "{#CapabilityKey}"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\MotionForge.exe"",0"; Tasks: nativefiles or prismafiles or blockbenchfiles or meshfiles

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
Root: HKCU; Subkey: "Software\Classes\.obj\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: meshfiles
Root: HKCU; Subkey: "Software\Classes\.glb\OpenWithProgids"; ValueType: string; ValueName: "{#FileProgId}"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: meshfiles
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
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".obj"; ValueData: "{#FileProgId}"; Tasks: meshfiles
Root: HKCU; Subkey: "{#CapabilityKey}\FileAssociations"; ValueType: string; ValueName: ".glb"; ValueData: "{#FileProgId}"; Tasks: meshfiles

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

const
  UninstallBase = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\';

var
  ExistingId, ExistingPath: String;
  InstallScanned, AmbiguousInstall: Boolean;

function IsMotionForgeInstall(const Path: String): Boolean;
begin
  Result := DirExists(Path) and FileExists(AddBackslash(Path) + 'MotionForge.exe') and
    FileExists(AddBackslash(Path) + 'Uninstall.exe') and FileExists(AddBackslash(Path) + 'unins000.dat');
end;

procedure FindExistingInstall();
var
  Keys: TArrayOfString;
  I: Integer;
  Key, Path: String;
begin
  if InstallScanned then Exit;
  InstallScanned := True;
  ExistingId := '{#InstallId}';
  if RegQueryStringValue(HKCU, UninstallBase + '{#InstallId}_is1', 'InstallLocation', Path) and IsMotionForgeInstall(Path) then begin
    ExistingPath := Path;
    Exit;
  end;
  // Upgrading one legacy registered install retains its Inno AppId/uninstall log.
  // Do not create a competing uninstaller or guess between multiple installations.
  if RegGetSubkeyNames(HKCU, UninstallBase, Keys) then
    for I := 0 to GetArrayLength(Keys) - 1 do begin
      Key := Keys[I];
      if (Pos('MotionForge.', Key) = 1) and (Copy(Key, Length(Key) - 3, 4) = '_is1') then
        if RegQueryStringValue(HKCU, UninstallBase + Key, 'InstallLocation', Path) and IsMotionForgeInstall(Path) then begin
          if ExistingPath <> '' then AmbiguousInstall := True;
          ExistingId := Copy(Key, 1, Length(Key) - 4);
          ExistingPath := Path;
        end;
    end;
end;

function GetInstallId(Param: String): String;
begin
  FindExistingInstall();
  Result := ExistingId;
end;

function ValidDestination(const Path: String): Boolean;
begin
  FindExistingInstall();
  if ExistingPath <> '' then
    Result := CompareText(RemoveBackslashUnlessRoot(Path), RemoveBackslashUnlessRoot(ExistingPath)) = 0
  else
    Result := TargetIsEmpty(Path);
end;

type
  TMemoryStatusEx = record
    Length, Load: Cardinal;
    TotalPhys, AvailPhys, TotalPageFile, AvailPageFile, TotalVirtual, AvailVirtual, AvailExtendedVirtual: Int64;
  end;

function GlobalMemoryStatusEx(var Buffer: TMemoryStatusEx): Boolean;
  external 'GlobalMemoryStatusEx@kernel32.dll stdcall';

function InitializeSetup(): Boolean;
var
  Memory: TMemoryStatusEx;
begin
  FindExistingInstall();
  Result := not AmbiguousInstall;
  if not Result then begin
    SuppressibleMsgBox('More than one older MotionForge installation was detected. Keep the installation you want to update and uninstall the others first. Project and data folders are retained.', mbError, MB_OK, IDOK);
    Exit;
  end;
  Memory.Length := 64;
  // Nominal 4 GB machines may report less due to hardware reservation.
  if GlobalMemoryStatusEx(Memory) and (Memory.TotalPhys < 3758096384) then begin
    SuppressibleMsgBox('MotionForge requires at least 4 GB of installed RAM (3.5 GiB usable). 8 GB or more is recommended.', mbError, MB_OK, IDOK);
    Result := False;
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = wpSelectDir) and not ValidDestination(WizardDirValue) then begin
    SuppressibleMsgBox('Choose an empty folder for a new installation, or retain the detected MotionForge installation directory.', mbError, MB_OK, IDOK);
    Result := False;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not ValidDestination(WizardDirValue) then
    Result := 'The destination is not the detected MotionForge installation or an empty folder. No files were changed.';
end;

procedure InitializeWizard();
begin
  WizardForm.Caption := 'MotionForge Setup';
  WizardForm.Font.Name := 'Segoe UI';
  WizardForm.Font.Size := 10;
  WizardForm.WelcomeLabel1.Font.Style := [fsBold];
  if ExistingPath <> '' then begin
    WizardForm.DirEdit.Text := RemoveBackslashUnlessRoot(ExistingPath);
    WizardForm.WelcomeLabel1.Caption := 'Update MotionForge';
  end else
    WizardForm.WelcomeLabel1.Caption := 'Install MotionForge';
  WizardForm.WelcomeLabel2.Caption := 'Windows 10/11 x64; 4 GB RAM or more.' + #13#10#13#10 +
    'Your projects, recovery and custom assets stay in place. Close MotionForge before continuing.' + #13#10#13#10 +
    'Optional file associations preserve your existing default apps.';
end;

// Presentation only: preserve page navigation, system checks and install actions
procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpInstalling then begin
    if ExistingPath <> '' then
      WizardForm.PageNameLabel.Caption := 'Updating MotionForge'
    else
      WizardForm.PageNameLabel.Caption := 'Installing MotionForge';
    WizardForm.PageDescriptionLabel.Caption := 'Writing verified application files. Please keep Setup open.';
  end;
  if CurPageID = wpFinished then
    WizardForm.FinishedHeadingLabel.Caption := 'MotionForge is ready';
end;

procedure InitializeUninstallProgressForm();
begin
  UninstallProgressForm.Caption := 'MotionForge Uninstall';
  UninstallProgressForm.Font.Name := 'Segoe UI';
  UninstallProgressForm.Font.Size := 10;
  UninstallProgressForm.PageNameLabel.Caption := 'Removing MotionForge';
  UninstallProgressForm.PageDescriptionLabel.Caption := 'Removing installed program files. Your project and data folders are retained.';
end;


