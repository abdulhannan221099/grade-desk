# Grade Desk

A separate C++/CLI Windows Forms front end for the new Systems Programming console project. The native report DLL uses the same Person and grade-file reader as the independently written console project. It sorts students by surname and first name. The table shows both grade methods and whether each result passes.

This is a new, AI-assisted implementation from the assignment brief. No earlier third-party repository or commits were reused.

## Build and install

Open `GradeDesk.sln` in Visual Studio 2022 with Desktop development with C++, v143 C++/CLI support, and .NET Framework 4.8 targeting support. Build **Release | x64**. Both `GradeDesk.exe` and `GradeReport.dll` should appear in `out\x64\Release`. The target PC requires .NET Framework 4.8 or later and the Microsoft Visual C++ x64 runtime.

After confirming the application runs, compile `GradeDesk-Setup.iss` with Inno Setup 6.3 or later. It is configured to create `dist\GradeDesk-Setup.exe` and install the app under `C:\Program Files\VVK\Abdul_Hannan`. The tested unsigned installer is attached to the private GitHub release.

## Run and check

1. Open a file through **File → Open student file**. Start with `Students.txt`.
2. Check both grade columns, including students who pass in one column and fail in the other.
3. Choose an export file, then save the displayed grades. Open the TSV in a text editor. It should contain the same rows in the same order. Test cancelling the file dialogs and opening a file with an invalid mark.
4. Check **About** and **Exit**, then run the same check after installing from the generated installer.

Native report tests passed on Linux. The Windows runner built the Release x64 C++/CLI app and native DLL, verified a WinForms handle, opened a synthetic file through the app’s loader, checked both grade formulas and exported the same TSV before and after installation, then uninstalled the app. The automated test did not click through the interactive Open and Save dialogs.

Windows test: https://github.com/abdulhannan221099/grade-desk/actions/runs/48875336725
Installer SHA-256: `72ee1b5af3b78c1787eabe3ae514111b7982b1889042bbae09792deb54326b21`.

## Encrypted student files (v1.1)

Use **File → Set passphrase**, then **File → Encrypt student file** to create
an encrypted `.gde` copy of a valid student text file. The original stays
unchanged. Set the same passphrase before opening the `.gde` file from the
normal Open menu. A wrong passphrase or modified file is rejected. Reports
exported by **Save displayed grades** are still plain-text TSV. Don't use
the synthetic sample passphrase in real work.

The file format uses .NET cryptography: AES-256-CBC with a fresh IV, PBKDF2
with SHA-256 and a random salt, and HMAC-SHA-256 checked before decryption.
The older v1.0 release and its automated dialog results are unchanged.
