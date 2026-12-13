; Tunuino Console Windows setup (Inno Setup 6)
; Build after cmake --install has produced a deployable Qt folder.
; Example: iscc /DAppSource="C:\\tunuino-stage" /DAppVersion="0.1.0" installer\\TunuinoConsole.iss
#ifndef AppSource
  #error AppSource must point to the deployed Qt application directory
#endif
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif

#define AppName "Tunuino Console"
#define AppExe "TunuinoConsole.exe"

[Setup]
AppId={{8E03B6E2-4A7C-4D70-A7D8-B7A34AB98524}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=Tunuino
DefaultDirName={autopf}\Tunuino Console
DefaultGroupName=Tunuino
OutputDir=output
OutputBaseFilename=Tunuino-Console-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern dark
DisableWelcomePage=no
; Setup always uses English, independently of the Console language.
UsePreviousLanguage=no
ShowLanguageDialog=no
PrivilegesRequired=admin
UninstallDisplayIcon={app}\{#AppExe}
SetupIconFile=..\qt_console\assets\tunuino.ico
DisableProgramGroupPage=no
SetupLogging=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardImageFile=assets\wizard-large.bmp
WizardSmallImageFile=assets\wizard-small.bmp
LicenseFile=..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
WelcomeLabel1=Welcome to Tunuino Console
WelcomeLabel2=Setup will install Tunuino Console {#AppVersion} on your computer.%n%nClose Tunuino Console before continuing. Choose Next to review the license and installation options, or Cancel to exit.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "assets\setup-panel.bmp"; Flags: dontcopy
Source: "{#AppSource}\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\qt_console\assets\tunuino.ico"; DestDir: "{app}"; DestName: "Tunuino-Desktop.ico"; Flags: ignoreversion
Source: "{#AppSource}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "{#AppExe},*.pdb"

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\Tunuino-Desktop.ico"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\Tunuino-Desktop.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent


[Code]
var
  SetupBanner: TBitmapImage;

procedure InitializeWizard;
begin
  if WizardSilent then Exit;
  ExtractTemporaryFile('setup-panel.bmp');
  WizardForm.WizardBitmapImage.Visible := False;
  SetupBanner := TBitmapImage.Create(WizardForm);
  SetupBanner.Parent := WizardForm.WizardBitmapImage.Parent;
  SetupBanner.Bitmap.LoadFromFile(ExpandConstant('{tmp}\setup-panel.bmp'));
  SetupBanner.Stretch := True;
end;

procedure CurPageChanged(CurPageID: Integer);
var
  Margin, W, H: Integer;
begin
  if WizardSilent or (CurPageID <> wpWelcome) then Exit;
  Margin := ScaleX(18);
  W := WizardForm.WelcomePage.ClientWidth - 2 * Margin;
  H := (W * 164) div 760;
  SetupBanner.SetBounds(Margin, ScaleY(14), W, H);
  WizardForm.WelcomeLabel1.AutoSize := False;
  WizardForm.WelcomeLabel1.SetBounds(Margin, SetupBanner.Top + H + ScaleY(14), W, ScaleY(32));
  WizardForm.WelcomeLabel2.AutoSize := False;
  WizardForm.WelcomeLabel2.SetBounds(Margin, WizardForm.WelcomeLabel1.Top + WizardForm.WelcomeLabel1.Height,
    W, WizardForm.WelcomePage.ClientHeight - WizardForm.WelcomeLabel1.Top - WizardForm.WelcomeLabel1.Height - ScaleY(4));
end;
