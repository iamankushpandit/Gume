; SPDX-License-Identifier: GPL-3.0-or-later
; SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
;
; Part of Braino! -- https://github.com/iamankushpandit/Gume
; Free software under GPL-3.0-or-later. Reusing any part of this file, in
; any work, must keep this notice, credit iamankushpandit as the
; author, and stay under the same licence with corresponding source
; offered. See LICENSE and NOTICE.md.

; The game maker's Windows installer, for Inno Setup 6.
;
; Not built by hand: tools/game_maker/installer/build.py stages the files
; and passes every value below as a /D define, and GitHub Actions runs that
; (game-maker-installer.yml). What it does, in the owner's words of
; 2026-12-22: one small download, a Start-menu entry, an uninstaller; the
; model and the compiler are downloaded on the first start, not bundled.
;
; It installs for this Windows user only, into %LOCALAPPDATA%\Programs, so it
; never asks for an administrator. The uninstaller removes everything this
; installer put there and everything the first start downloaded, except
; that it asks before deleting the coding model (several gigabytes, and
; worth keeping for a reinstall) and before deleting the games the person
; made with it, which are theirs.

#ifndef StageDir
  #error Build with tools/game_maker/installer/build.py, which defines StageDir and the rest.
#endif

[Setup]
AppId={{3C0B8D52-6E0A-4F0B-9B1E-7A4D2C9F5B61}
AppName=Braino! Game Maker
AppVersion={#AppVersion}
AppVerName=Braino! Game Maker {#AppVersion}
AppPublisher=iamankushpandit
AppPublisherURL=https://github.com/iamankushpandit/Gume
AppSupportURL=https://github.com/iamankushpandit/Gume/issues
AppUpdatesURL=https://iamankushpandit.github.io/Gume/gamemaker.html
AppComments=Built from commit {#Commit}
VersionInfoVersion={#NumericVersion}
VersionInfoDescription=Braino! Game Maker installer
DefaultDirName={autopf}\Braino Game Maker
DefaultGroupName=Braino! Game Maker
DisableWelcomePage=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBase}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Braino! Game Maker
UninstallDisplayIcon={app}\.game-maker\runtime\python\python.exe

[Messages]
WelcomeLabel2=This puts the Braino! game maker on this computer, for you alone: [name/ver].%n%nIt opens a page in your browser and asks for an adult first. It works without the internet. To hear and to speak it needs {#DownloadSize} more, and downloads that only when the adult presses its button.

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Braino! Game Maker"; Filename: "{app}\tools\game_maker\start-windows.cmd"; WorkingDir: "{app}"; IconFilename: "{app}\.game-maker\runtime\python\python.exe"; Comment: "Opens the game maker's page in your browser. Close its window to stop it."
Name: "{group}\Uninstall Braino! Game Maker"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\tools\game_maker\start-windows.cmd"; WorkingDir: "{app}"; Description: "Start the game maker"; Flags: postinstall nowait skipifsilent shellexec

[UninstallDelete]
; What the first start downloaded and what the game maker made while it ran.
; The model (.game-maker\models) and the person's games are asked about in
; the code below instead.
Type: filesandordirs; Name: "{app}\.game-maker\runtime"
Type: filesandordirs; Name: "{app}\.game-maker\toolchain"
Type: filesandordirs; Name: "{app}\.game-maker\downloads"
Type: filesandordirs; Name: "{app}\.game-maker\build"
Type: filesandordirs; Name: "{app}\.game-maker\pip-cache"
Type: filesandordirs; Name: "{app}\.game-maker\preview"
Type: filesandordirs; Name: "{app}\.game-maker\runs"
Type: filesandordirs; Name: "{app}\.game-maker\voice"
Type: files; Name: "{app}\.game-maker\*.json"

[Code]
var
  KeptModel, KeptGames: Boolean;

{ Python leaves a __pycache__ beside every module it imported. They go before
  anything else does: Windows removes only an empty folder, so the folders they
  are in, and the game maker's own, would stay behind. }
procedure DeletePycache(Dir: String);
var
  Found: TFindRec;
begin
  if FindFirst(Dir + '\*', Found) then
  begin
    try
      repeat
        if (Found.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0) and
           (Found.Name <> '.') and (Found.Name <> '..') and
           (Found.Attributes and $400 = 0) then  { not a junction or a link: never followed }
        begin
          if Found.Name = '__pycache__' then
            DelTree(Dir + '\' + Found.Name, True, True, True)
          else if Found.Name <> '.game-maker' then
            DeletePycache(Dir + '\' + Found.Name);
        end;
      until not FindNext(Found);
    finally
      FindClose(Found);
    end;
  end;
end;

{ Removes Dir and the folders above it up to App, each only once empty. }
procedure RemoveEmpty(Dir, App: String);
begin
  while (Length(Dir) >= Length(App)) and RemoveDir(Dir) do
    Dir := ExtractFileDir(Dir);
end;

{ Is this program the game maker's: one that runs out of its own folder (its
  Python, the model, a game that is open), or the window that started it, which
  stands in the folder and waits for a key after the rest has gone? The
  uninstaller's own first copy is in the folder too, and is not one of them.
  What Windows answers is a Variant. It becomes a String only by being assigned
  to one: handed straight to Lowercase, it is a type mismatch. }
function IsOurs(Proc: Variant; App: String): Boolean;
var
  Path, Command: String;
begin
  Path := '';
  Command := '';
  if not VarIsNull(Proc.ExecutablePath) then
    Path := Proc.ExecutablePath;
  if not VarIsNull(Proc.CommandLine) then
    Command := Proc.CommandLine;
  Path := Lowercase(Path);
  Command := Lowercase(Command);
  App := Lowercase(App);
  Result := (Pos(App + '\.game-maker\', Path) = 1) or
            (Pos(App + '\tools\game_maker\start-windows.cmd', Command) > 0);
end;

{ Ends what is running of the game maker, and waits until it is gone. Windows
  deletes no program that runs, so an uninstall while it ran left part of its
  Python behind. }
procedure StopGameMaker(App: String);
var
  Locator, Service, Found, Proc: Variant;
  I, Count, Left, Tries: Integer;
begin
  try
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Service := Locator.ConnectServer('.', 'root\cimv2');
    for Tries := 1 to 40 do
    begin
      Left := 0;
      Found := Service.ExecQuery('SELECT * FROM Win32_Process');
      Count := Found.Count;
      for I := 0 to Count - 1 do
      begin
        try
          Proc := Found.ItemIndex(I);
          if IsOurs(Proc, App) then
          begin
            Left := Left + 1;
            Proc.Terminate();
          end;
        except
          { It ended while it was being looked at. }
        end;
      end;
      if Left = 0 then
        Break;
      Sleep(500);
    end;
  except
    Log('Could not look for the running game maker: ' + GetExceptionMessage);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  App, Models, Games, Talked, Kept: String;
begin
  App := ExpandConstant('{app}');
  Models := App + '\.game-maker\models';
  Games := App + '\.game-maker\games';
  Talked := App + '\.game-maker\made';
  if CurUninstallStep = usUninstall then
  begin
    StopGameMaker(App);
    DeletePycache(App);
    KeptModel := False;
    if DirExists(Models) then
    begin
      if SuppressibleMsgBox('Delete the coding model the game maker downloaded, too?' + #13#10#13#10 +
          'It is several gigabytes, in' + #13#10 + Models + #13#10#13#10 +
          'Choose No to keep it, so that installing the game maker again does not download it again.',
          mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
        DelTree(Models, True, True, True)
      else
        KeptModel := True;
    end;
  end;
  if CurUninstallStep = usPostUninstall then
  begin
    KeptGames := False;
    { What is left in wasm\ after the uninstall is what the person made. }
    if DirExists(Games) or DirExists(Talked) then
    begin
      if SuppressibleMsgBox('Delete the games you made with the game maker, too?' + #13#10#13#10 +
          'They are in ' + Talked + ' and ' + App + '\wasm, and their cards in ' + App + '\.game-maker\card.' + #13#10#13#10 +
          'Choose No to keep them.', mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
      begin
        DelTree(Games, True, True, True);
        DelTree(Talked, True, True, True);
        DelTree(App + '\.game-maker\card', True, True, True);
        DelTree(App + '\wasm', True, True, True);
      end
      else
        KeptGames := True;
    end
    else
      DelTree(App + '\.game-maker\card', True, True, True);
    RemoveEmpty(App + '\.game-maker', App);
    RemoveEmpty(App + '\wasm', App);
    RemoveDir(App);
    Kept := '';
    if KeptModel then
      Kept := Kept + #13#10 + '  the coding model, in ' + Models;
    if KeptGames then
      Kept := Kept + #13#10 + '  the games you made, in ' + Talked + ' and ' + App + '\wasm';
    if Kept <> '' then
      SuppressibleMsgBox('The game maker is removed. Kept, as you asked:' + Kept + #13#10#13#10 +
        'Delete the folder ' + App + ' when you no longer want them.', mbInformation, MB_OK, IDOK);
  end;
end;
