# Build, run and deploy on Windows

## Prerequisites

The author's working kit is Windows x64, Qt 6.12.1 MinGW, Qt Widgets, Charts,
Sql and SerialPort, CMake and C++17. Use matching Qt and compiler builds. Make
sure the QSQLITE runtime plugin is installed. The source root CMakeLists.txt
and all 31 listed desktop source/header files must be present.

## Qt Creator (recommended)

1. Open the copied repository's CMakeLists.txt, select the matching kit and
   choose a new build folder.
2. Configure and build Debug, then run and inspect all nine tabs.
3. Switch Active build configuration to Release, rebuild and run again.
4. Find the actual Release cognativeRadio.exe from that configuration's build
   directory. Do not copy your Debug binary into a Release package.

## Terminal-only build (optional)

Use classic Windows Command Prompt, not a Qt Creator terminal. Adjust each
example path to your installation and repository location. These paths
reflect the original development kit; they are not universal.

```cmd
call "C:\Qt\6.12.1\mingw_64\bin\qtenv2.bat"
set "PATH=C:\Qt\Tools\mingw1510_64\bin;%PATH%"
cd /d "C:\Users\Library\Documents\cognitive-radio-control-center"
"C:\Qt\Tools\CMake_64\bin\cmake.exe" -S . -B build\release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:\Qt\6.12.1\mingw_64" -DCMAKE_CXX_COMPILER="C:\Qt\Tools\mingw1510_64\bin\g++.exe" -DCMAKE_MAKE_PROGRAM="C:\Qt\Tools\mingw1510_64\bin\mingw32-make.exe"
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build\release --parallel
```

Verify the configure and build command both exit successfully. If a reused
build directory has a conflicting compiler or generator, choose a fresh
directory instead of overwriting or deleting an unrelated project.

## Deploy a portable Release folder

Choose a new output folder. Copy the real Release EXE into it and run the
matching Qt deployment tool. The provided script inherits the original
Step 10 defaults; replace them if your Qt/MinGW installation differs.

From repository root in PowerShell:

```powershell
powershell -NoProfile -File ".\scripts\Deploy-Windows.ps1" -ExePath ".\build\release\cognativeRadio.exe" -OutputDir "$env:USERPROFILE\Documents\CognitiveRadio_Release_v1"
```

If using the Qt Creator configuration, replace ExePath with the actual
Release binary location. The script refuses to overwrite a nonempty output
folder. It checks expected DLL/plugin paths; this is not a full compatibility
test. Windows script execution and deployment have to be verified locally.
If script execution is blocked, use the manual commands below; do not disable
system security protections.

Manual Windows Command Prompt equivalent (adapt EXE source path):

```cmd
call "C:\Qt\6.12.1\mingw_64\bin\qtenv2.bat"
set "PATH=C:\Qt\Tools\mingw1510_64\bin;%PATH%"
mkdir "%USERPROFILE%\Documents\CognitiveRadio_Release_v1"
copy "C:\actual\Release\cognativeRadio.exe" "%USERPROFILE%\Documents\CognitiveRadio_Release_v1\"
windeployqt --release --compiler-runtime "%USERPROFILE%\Documents\CognitiveRadio_Release_v1\cognativeRadio.exe"
```

Expected files include Qt6Core, Qt6Gui, Qt6Widgets, Qt6Charts, Qt6Sql,
Qt6SerialPort, matching MinGW runtime DLLs, platforms/qwindows.dll and
sqldrivers/qsqlite.dll. Other Qt-provided dependencies may appear.

Close Qt Creator and launch the EXE directly from the deployment folder.
Test Dashboard, Messenger, Reports and Validation. Repeat on a clean Windows
x64 test computer without Qt installed. Never use arbitrary downloaded DLLs.

A deployment folder is not a single statically linked executable. Ship its
whole structure as a ZIP (subject to licensing review) rather than only the EXE.
The application uses a separate per-user writable data directory. Include no
private database or exported message logs in release assets.

Official reference: https://doc.qt.io/qt-6/windows-deployment.html
