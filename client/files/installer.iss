; Inno Setup script for PLC-Sim-Setup.exe. Compiled by build.bat, after the app
; and the pictures in build\ exist. Paths are relative to this file.

#define AppName "PLC Sim"
; Increase this for every release.
#define AppVersion "3.1.0"
#define AppExe "PLC_Sim_ESP32_Bridge.exe"
; Windows caches icons by file name. A new name per version makes shortcuts
; show a changed logo right after an upgrade.
#define ShortcutIcon "PLC-Sim-" + AppVersion + ".ico"

[Setup]
; Never change AppId: Windows uses it to recognise upgrades.
AppId={{7E0B6C52-93B4-4E0D-8C1F-2A5D7F3B9E61}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=PICKETTECH
VersionInfoVersion={#AppVersion}
; Per-user install, so students need no admin rights.
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
; One page before installing: the shortcut page gets the Install button.
DisableReadyPage=yes
; The shortcut is always created, whatever an earlier version was told.
UsePreviousTasks=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
; Same name as APP_MUTEX in client\main.py.
AppMutex=PLC_Sim_ESP32_Bridge_Running
SetupIconFile=..\..\build\icon.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
WizardStyle=modern
WizardImageFile=..\..\build\wizard-large.bmp
WizardSmallImageFile=..\..\build\wizard-small.bmp
OutputDir=..\..
OutputBaseFilename=PLC-Sim-Setup

[Messages]
WizardSelectTasks=Install {#AppName}
SelectTasksDesc=Version {#AppVersion}
SelectTasksLabel2=Setup will install {#AppName} on this computer. It takes less than a minute. Click Install to start.
FinishedHeadingLabel={#AppName} is ready
FinishedLabel=Open it any time from the desktop or the Start Menu.

[Tasks]
; Shown for information: ticked and locked in the code below.
Name: "desktopicon"; Description: "Create a desktop shortcut"

[InstallDelete]
Type: files; Name: "{app}\PLC-Sim-*.ico"

[Files]
; The exe already contains index.html and assets.
Source: "..\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\build\icon.ico"; DestDir: "{app}"; DestName: "{#ShortcutIcon}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\{#ShortcutIcon}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\{#ShortcutIcon}"

[Run]
Filename: "{app}\{#AppExe}"; Description: "Open {#AppName} now"; Flags: nowait postinstall skipifsilent

[Code]
const
  WebView2Key = 'Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';
  WebView2Url = 'https://go.microsoft.com/fwlink/p/?LinkId=2124703';

function HasVersion(RootKey: Integer; Key: String): Boolean;
var
  Version: String;
begin
  Result := RegQueryStringValue(RootKey, Key, 'pv', Version)
    and (Version <> '') and (Version <> '0.0.0.0');
end;

function WebView2Installed: Boolean;
begin
  Result := HasVersion(HKLM32, 'SOFTWARE\' + WebView2Key)
    or HasVersion(HKCU, 'Software\' + WebView2Key);
end;

{ Logo on the left of the page header, titles beside it. }
procedure InitializeWizard;
var
  Logo: TBitmapImage;
  Shift: Integer;
begin
  Logo := WizardForm.WizardSmallBitmapImage;
  Logo.Anchors := [akLeft, akTop];
  Logo.Left := ScaleX(12);
  Shift := Logo.Left + Logo.Width + ScaleX(12) - WizardForm.PageNameLabel.Left;
  WizardForm.PageNameLabel.Left := WizardForm.PageNameLabel.Left + Shift;
  WizardForm.PageNameLabel.Width := WizardForm.MainPanel.Width - WizardForm.PageNameLabel.Left - ScaleX(12);
  WizardForm.PageDescriptionLabel.Left := WizardForm.PageNameLabel.Left;
  WizardForm.PageDescriptionLabel.Width := WizardForm.PageNameLabel.Width;
end;

procedure CurPageChanged(CurPageID: Integer);
var
  I: Integer;
begin
  if CurPageID = wpSelectTasks then begin
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
    for I := 0 to WizardForm.TasksList.Items.Count - 1 do begin
      WizardForm.TasksList.Checked[I] := True;
      WizardForm.TasksList.ItemEnabled[I] := False;
    end;
  end;
end;

{ Returning text stops the install and shows that text. }
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ExitCode: Integer;
begin
  Result := '';
  if WebView2Installed then
    Exit;
  WizardForm.PreparingLabel.Caption := 'Installing Microsoft Edge WebView2, which shows the app window...';
  WizardForm.PreparingLabel.Visible := True;
  WizardForm.Refresh;
  try
    DownloadTemporaryFile(WebView2Url, 'WebView2Setup.exe', '', nil);
    Exec(ExpandConstant('{tmp}\WebView2Setup.exe'), '/silent /install', '',
      SW_HIDE, ewWaitUntilTerminated, ExitCode);
  except
    Log(GetExceptionMessage);
  end;
  if not WebView2Installed then
    Result := '{#AppName} needs Microsoft Edge WebView2, which could not be installed.' + #13#10#13#10
      + 'Check your internet connection and run this setup again.';
end;
