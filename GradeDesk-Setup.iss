[Setup]
AppId={{472A406B-C66D-44B7-98B1-41702D94CF71}
AppName=Grade Desk
AppVersion=1.0
AppPublisher=VVK
AppCopyright=Abdul Hannan
VersionInfoCompany=VVK
VersionInfoDescription=Grade Desk installer
VersionInfoCopyright=Abdul Hannan
DefaultDirName={commonpf}\VVK\Abdul_Hannan
DisableDirPage=yes
DefaultGroupName=VVK\Grade Desk
UninstallDisplayIcon={app}\GradeDesk.exe
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=dist
OutputBaseFilename=GradeDesk-Setup
Compression=lzma
SolidCompression=yes

[Files]
Source: "out\x64\Release\GradeDesk.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "out\x64\Release\GradeReport.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "Students.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Grade Desk"; Filename: "{app}\GradeDesk.exe"
