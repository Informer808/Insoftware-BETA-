@echo off
setlocal
cd /d "%~dp0"
title IN-Flight Launcher bauen (DirectX 11)
echo === IN-Flight Launcher bauen ===
rem Compiler finden wie bei INsoftware: w64devkit an ueblichen Orten,
rem dann g++ im PATH, dann MSVC (cl) bzw. Visual Studio ueber vswhere.
if exist "C:\w64devkit\w64devkit\bin\g++.exe" set "PATH=C:\w64devkit\w64devkit\bin;%PATH%"
if exist "C:\w64devkit\bin\g++.exe" set "PATH=C:\w64devkit\bin;%PATH%"
if exist "%~dp0w64devkit\w64devkit\bin\g++.exe" set "PATH=%~dp0w64devkit\w64devkit\bin;%PATH%"
if exist "%~dp0w64devkit\bin\g++.exe" set "PATH=%~dp0w64devkit\bin;%PATH%"
if exist "%USERPROFILE%\w64devkit\bin\g++.exe" set "PATH=%USERPROFILE%\w64devkit\bin;%PATH%"
if exist "%USERPROFILE%\Downloads\w64devkit\bin\g++.exe" set "PATH=%USERPROFILE%\Downloads\w64devkit\bin;%PATH%"

where g++ >nul 2>nul
if %errorlevel%==0 goto build_gcc
where cl >nul 2>nul
if %errorlevel%==0 goto build_msvc

set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSW%" (
    for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
    if defined VSDIR if exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
)
if defined VCVARS (
    call "%VCVARS%" >nul
    goto build_msvc
)
if exist "%VSW%" echo Visual Studio gefunden, aber ohne C++-Werkzeuge ^("Desktopentwicklung mit C++"^).

echo Kein C++-Compiler gefunden.
echo.
echo So geht es am einfachsten:
echo 1. w64devkit herunterladen: https://github.com/skeeto/w64devkit/releases
echo 2. Entpacken, sodass diese Datei existiert: C:\w64devkit\bin\g++.exe
echo    ^(oder den Ordner "w64devkit" neben diese build_all.bat legen^)
echo 3. build_all.bat erneut doppelklicken.
echo.
echo Alternativ Visual Studio mit "Desktopentwicklung mit C++" installieren.
pause
exit /b 1

:build_gcc
echo Compiler: g++ ^(MinGW / w64devkit^)
echo Baue IN-Flight-Launcher.exe ^(normal^) ...
g++ launcher.cpp -o IN-Flight-Launcher.exe -std=c++17 -O2 -mwindows -static -lcomctl32 -lgdi32 -luser32 -lshell32 -lwinmm
if errorlevel 1 goto failed
echo Baue IN-Flight-DevLauncher.exe ^(mit Installer-Button^) ...
g++ launcher.cpp -DINFLIGHT_DEV_LAUNCHER -o IN-Flight-DevLauncher.exe -std=c++17 -O2 -mwindows -static -lcomctl32 -lgdi32 -luser32 -lshell32 -lwinmm
if errorlevel 1 goto failed
goto done

:build_msvc
echo Compiler: cl ^(MSVC / Visual Studio^)
echo Baue IN-Flight-Launcher.exe ^(normal^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 launcher.cpp /Fe:IN-Flight-Launcher.exe /link /SUBSYSTEM:WINDOWS comctl32.lib gdi32.lib user32.lib shell32.lib winmm.lib
if errorlevel 1 goto failed
echo Baue IN-Flight-DevLauncher.exe ^(mit Installer-Button^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 /DINFLIGHT_DEV_LAUNCHER launcher.cpp /Fe:IN-Flight-DevLauncher.exe /link /SUBSYSTEM:WINDOWS comctl32.lib gdi32.lib user32.lib shell32.lib winmm.lib
if errorlevel 1 goto failed
goto done

:done
if exist IN-Flight-Launcher.exe if exist IN-Flight-DevLauncher.exe (
    echo.
    echo FERTIG: IN-Flight-Launcher.exe + IN-Flight-DevLauncher.exe
    del /q launcher.obj 2>nul
) else (
    goto failed
)
pause
exit /b 0

:failed
echo.
echo Build fehlgeschlagen - die Fehlermeldungen oben kopieren und mir schicken.
pause
exit /b 1
