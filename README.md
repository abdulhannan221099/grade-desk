# Grade Desk

A separate C++/CLI Windows Forms front end for the new Systems Programming console project. The native report DLL uses the same Person and grade-file reader as the independently written console project. It sorts students by surname and first name. The table shows both grade methods and whether each result passes.

This is a new, AI-assisted implementation from the assignment brief. No earlier third-party repository or commits were reused.

## Build and install

Open `GradeDesk.sln` in Visual Studio 2022 with Desktop development with C++, v143 C++/CLI support, and .NET Framework 4.8 targeting support. Build **Release | x64**. Both `GradeDesk.exe` and `GradeReport.dll` should appear in `out\x64\Release`. The target PC requires .NET Framework 4.8 or later and the Microsoft Visual C++ x64 runtime.

After confirming the application runs, compile `GradeDesk-Setup.iss` with Inno Setup 6.3 or later. It is configured to create `dist\GradeDesk-Setup.exe` and install the app under `C:\Program Files\VVK\Abdul_Hannan`. This source tree does not yet include a verified installer binary.

## Run and check

1. Open a file through **File → Open student file**. Start with `Students.txt`.
2. Check both grade columns, including students who pass in one column and fail in the other.
3. Choose an export file, then save the displayed grades. Open the TSV in a text editor. It should contain the same rows in the same order. Test cancelling the file dialogs and opening a file with an invalid mark.
4. Check **About** and **Exit**, then run the same check after installing from the generated installer.

Native report tests ran on Linux. Windows C++/CLI compilation, actual UI and installer verification are pending.
