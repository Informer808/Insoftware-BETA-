@echo off
setlocal
cd /d "%~dp0"
title IN-Flight PC bauen (DirectX 11)
echo === IN-Flight PC bauen ===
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
g++ -dumpmachine
echo Baue IN-Flight-PC.exe ...
g++ main.cpp -o IN-Flight-PC.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -ld3d11 -ld3dcompiler -ldxgi -lopengl32 -lgdi32 -luser32 -lwinmm -lws2_32
if errorlevel 1 goto failed
goto done

:build_msvc
echo Compiler: cl ^(MSVC / Visual Studio^)
echo Baue IN-Flight-PC.exe ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 main.cpp /Fe:IN-Flight-PC.exe /link /SUBSYSTEM:WINDOWS d3d11.lib d3dcompiler.lib dxgi.lib opengl32.lib gdi32.lib user32.lib winmm.lib ws2_32.lib
if errorlevel 1 goto failed
goto done

:done
if exist IN-Flight-PC.exe (
    echo.
    echo FERTIG: IN-Flight-PC.exe
    del /q main.obj 2>nul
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
