@echo off
setlocal
cd /d "%~dp0"
echo === INsoftware bauen ===
if exist "C:\w64devkit\w64devkit\bin\g++.exe" set "PATH=C:\w64devkit\w64devkit\bin;%PATH%"
if exist "C:\w64devkit\bin\g++.exe" set "PATH=C:\w64devkit\bin;%PATH%"
if exist "%~dp0w64devkit\bin\g++.exe" set "PATH=%~dp0w64devkit\bin;%PATH%"

where g++ >nul 2>nul
if %errorlevel%==0 (
    echo Compiler: g++ ^(MinGW^)
    g++ main.cpp -o INsoftware.exe -std=c++17 -O2 -mwindows -static -municode -lgdi32 -lcomdlg32 -lshell32 -luser32
    goto done
)

where cl >nul 2>nul
if %errorlevel%==0 (
    echo Compiler: cl ^(MSVC^)
    cl /nologo /EHsc /std:c++17 /O2 /utf-8 main.cpp /Fe:INsoftware.exe /link /SUBSYSTEM:WINDOWS
    goto done
)

set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSW%" (
    for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
    if defined VSDIR (
        if exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (
            call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
            cl /nologo /EHsc /std:c++17 /O2 /utf-8 main.cpp /Fe:INsoftware.exe /link /SUBSYSTEM:WINDOWS
            goto done
        )
    )
    echo Visual Studio gefunden, aber ohne C++-Werkzeuge ^("Desktopentwicklung mit C++"^).
)

echo.
echo Kein C++-Compiler gefunden.
echo.
echo 1. w64devkit herunterladen: https://github.com/skeeto/w64devkit/releases
echo 2. Entpacken, sodass diese Datei existiert: C:\w64devkit\bin\g++.exe
echo    ^(oder den Ordner "w64devkit" neben diese build.bat legen^)
echo 3. build.bat erneut doppelklicken.
pause
exit /b 1

:done
if exist INsoftware.exe (
    echo.
    echo FERTIG: INsoftware.exe
    del /q main.obj 2>nul
) else (
    echo.
    echo Build fehlgeschlagen - Fehlermeldungen oben kopieren und mir schicken.
)
pause
