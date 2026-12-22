@echo off
setlocal
cd /d "%~dp0"
title IN-OS bauen (nativ: IN-OS.exe + DevLauncher)
rem Umbenannte Alt-.exe-Reste vom Ersetzen laufender Programme aufraeumen
del /q "IN-OS-*.alt-*.exe" 2>nul
echo === IN-OS bauen (nativ C++) ===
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
echo [1/2] Baue IN-OS.exe ^(nativ C++/Win32 + BlockWelt^) ...
g++ os.cpp blockwelt.cpp -o IN-OS-neu.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -luser32 -lgdi32 -lshell32 -lcomctl32 -lcomdlg32 -lopengl32 -lgdiplus -lole32 -loleaut32 -luuid -lwinmm -lwininet -lpsapi
if errorlevel 1 goto failed
call :ersetze "IN-OS-neu.exe" "IN-OS.exe"
if errorlevel 1 goto failed
echo [2/2] Baue IN-OS-DevLauncher.exe ^(nur fuer Manuel, Installer erstellen^) ...
g++ devlauncher.cpp -DINOS_DEV_LAUNCHER -o IN-OS-DevLauncher-neu.exe -std=c++17 -O2 -mwindows -static-libgcc -static-libstdc++ -lcomctl32 -lgdi32 -luser32 -lshell32 -lwininet
if errorlevel 1 goto failed
call :ersetze "IN-OS-DevLauncher-neu.exe" "IN-OS-DevLauncher.exe"
if errorlevel 1 goto failed
goto done

:build_msvc
echo Compiler: cl ^(MSVC / Visual Studio^)
echo [1/2] Baue IN-OS.exe ^(nativ C++/Win32 + BlockWelt^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 os.cpp blockwelt.cpp /Fe:IN-OS-neu.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib comctl32.lib comdlg32.lib opengl32.lib gdiplus.lib ole32.lib oleaut32.lib uuid.lib winmm.lib wininet.lib psapi.lib
if errorlevel 1 goto failed
call :ersetze "IN-OS-neu.exe" "IN-OS.exe"
if errorlevel 1 goto failed
echo [2/2] Baue IN-OS-DevLauncher.exe ^(nur fuer Manuel, Installer erstellen^) ...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 /DINOS_DEV_LAUNCHER devlauncher.cpp /Fe:IN-OS-DevLauncher-neu.exe /link /SUBSYSTEM:WINDOWS comctl32.lib gdi32.lib user32.lib shell32.lib wininet.lib
if errorlevel 1 goto failed
call :ersetze "IN-OS-DevLauncher-neu.exe" "IN-OS-DevLauncher.exe"
if errorlevel 1 goto failed
goto done

:done
call :migration
if exist IN-OS.exe if exist IN-OS-DevLauncher.exe (
    echo.
    echo FERTIG: IN-OS.exe + IN-OS-DevLauncher.exe
    echo.
    echo IN-OS starten: einfach IN-OS.exe doppelklicken - kein Launcher noetig.
    echo Beim allerersten Start kommt der Setup-Assistent ^(Benutzername selbst
    echo waehlen, Passwort optional^), danach der Login. Kein voreingestelltes Konto.
    echo.
    echo IN-OS-DevLauncher.exe ist nur fuer Manuel: dort mit dem Button
    echo INSTALLER ERSTELLEN die IN-OS-Setup.exe fuer Freunde bauen.
    del /q os.obj blockwelt.obj devlauncher.obj 2>nul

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
rem (DevLauncher baut sich selbst neu / IN-OS laeuft / Setup.exe ist offen):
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

rem :migration - alte Browser-Version-Reste entfernen (Daten bleibt).
rem Greift auch, wenn der alte Launcher per UPDATE diese ZIP
rem eingespielt und danach build_all.bat aufgerufen hat: danach
rem startet NICHT mehr der alte Launcher, sondern IN-OS.exe direkt.
:migration
if not exist "system\index.html" exit /b 0
echo Alte Browser-Version gefunden - raeume alte Reste auf, Daten bleibt ...
rmdir /s /q "system" 2>nul
del /q "IN-OS-Launcher.exe" "launcher.cpp" "build_launcher.bat" 2>nul
echo Migration fertig: ab jetzt IN-OS.exe doppelklicken, kein Launcher mehr.
exit /b 0
