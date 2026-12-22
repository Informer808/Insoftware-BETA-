@echo off
setlocal
cd /d "%~dp0"
title IN-Flight PC bauen (DirectX 11)
rem Umbenannte Alt-.exe-Reste vom Ersetzen laufender Programme aufraeumen
del /q "IN-Flight-*.alt-*.exe" 2>nul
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
echo [1/3] Baue IN-Flight-PC.exe ^(DirectX 11^) ...
g++ main.cpp -o IN-Flight-PC-neu.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -ld3d11 -ld3dcompiler -ldxgi -lopengl32 -lgdi32 -luser32 -lwinmm -lws2_32
if errorlevel 1 goto failed
call :ersetze "IN-Flight-PC-neu.exe" "IN-Flight-PC.exe"
if errorlevel 1 goto failed
echo [2/3] Baue IN-Flight-Launcher.exe ^(normal, fuer Freunde^) ...
g++ launcher.cpp -o IN-Flight-Launcher-neu.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -lcomctl32 -lgdi32 -luser32 -lshell32 -lwinmm
if errorlevel 1 goto failed
call :ersetze "IN-Flight-Launcher-neu.exe" "IN-Flight-Launcher.exe"
if errorlevel 1 goto failed
echo [3/3] Baue IN-Flight-DevLauncher.exe ^(nur fuer dich, mit Installer-Button^) ...
g++ launcher.cpp -DINFLIGHT_DEV_LAUNCHER -o IN-Flight-DevLauncher-neu.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -lcomctl32 -lgdi32 -luser32 -lshell32 -lwinmm
if errorlevel 1 goto failed
call :ersetze "IN-Flight-DevLauncher-neu.exe" "IN-Flight-DevLauncher.exe"
if errorlevel 1 goto failed
goto done

:build_msvc
echo Compiler: cl ^(MSVC / Visual Studio^)
echo [1/3] Baue IN-Flight-PC.exe ^(DirectX 11^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 main.cpp /Fe:IN-Flight-PC-neu.exe /link /SUBSYSTEM:WINDOWS d3d11.lib d3dcompiler.lib dxgi.lib opengl32.lib gdi32.lib user32.lib winmm.lib ws2_32.lib
if errorlevel 1 goto failed
call :ersetze "IN-Flight-PC-neu.exe" "IN-Flight-PC.exe"
if errorlevel 1 goto failed
echo [2/3] Baue IN-Flight-Launcher.exe ^(normal, fuer Freunde^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 launcher.cpp /Fe:IN-Flight-Launcher-neu.exe /link /SUBSYSTEM:WINDOWS comctl32.lib gdi32.lib user32.lib shell32.lib winmm.lib
if errorlevel 1 goto failed
call :ersetze "IN-Flight-Launcher-neu.exe" "IN-Flight-Launcher.exe"
if errorlevel 1 goto failed
echo [3/3] Baue IN-Flight-DevLauncher.exe ^(nur fuer dich, mit Installer-Button^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 /DINFLIGHT_DEV_LAUNCHER launcher.cpp /Fe:IN-Flight-DevLauncher-neu.exe /link /SUBSYSTEM:WINDOWS comctl32.lib gdi32.lib user32.lib shell32.lib winmm.lib
if errorlevel 1 goto failed
call :ersetze "IN-Flight-DevLauncher-neu.exe" "IN-Flight-DevLauncher.exe"
if errorlevel 1 goto failed
goto done

:done
if exist IN-Flight-PC.exe if exist IN-Flight-Launcher.exe if exist IN-Flight-DevLauncher.exe (
    echo.
    echo FERTIG: IN-Flight-PC.exe, IN-Flight-Launcher.exe und IN-Flight-DevLauncher.exe
    echo Normal spielen: IN-Flight-Launcher.exe
    echo Installer fuer Freunde bauen: IN-Flight-DevLauncher.exe, Button INSTALLER ERSTELLEN
    del /q main.obj launcher.obj 2>nul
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

rem :ersetze NEU ZIEL - ersetzt ZIEL auch, wenn es gerade LAEUFT
rem (DevLauncher baut sich selbst neu / Setup.exe ist offen):
rem Windows erlaubt das Umbenennen einer laufenden .exe, die neue
rem kommt an ihren Platz, die alte wird spaeter aufgeraeumt.
:ersetze
set "SRC=%~1"
set "DST=%~2"
if not exist "%SRC%" exit /b 1
move /y "%SRC%" "%DST%" >nul 2>nul
if not errorlevel 1 exit /b 0
set "ALT=%DST%.alt-%RANDOM%%RANDOM%.exe"
move /y "%DST%" "%ALT%" >nul 2>nul
move /y "%SRC%" "%DST%" >nul 2>nul
if errorlevel 1 exit /b 1
echo Ersetze laufende %DST% (alte Version umbenannt, neue ist aktiv).
del /q "%ALT%" >nul 2>nul
exit /b 0
