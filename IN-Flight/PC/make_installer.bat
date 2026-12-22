@echo off
setlocal
cd /d "%~dp0"
title IN-Flight Installer bauen (Postman-Stil)
echo === IN-Flight-Setup.exe bauen ===
echo Erzeugt EINE kleine Setup-Datei wie bei Postman:
echo kleines Fenster, ein Klick, installiert ohne Admin-Rechte
echo nach %%LOCALAPPDATA%%\Programs\IN-Flight.
echo.
if exist IN-Flight-Setup.exe echo Aktualisiere vorhandene IN-Flight-Setup.exe ^(wird ueberschrieben^) ...
del /q "IN-Flight-Setup.exe.alt-*.exe" 2>nul

rem 1) IMMER frisch bauen (sonst landet eine alte .exe im Installer):
rem Spiel + normaler Launcher + DevLauncher per build_all.bat.
rem In die Setup.exe kommen nur Spiel + NORMALER Launcher,
rem der DevLauncher bleibt bei Manuel (siehe make_installer.ps1).
echo Baue Spiel + Launcher frisch mit build_all.bat ...
echo.|call build_all.bat
if not exist IN-Flight-PC.exe goto failed
if not exist IN-Flight-Launcher.exe goto failed

:pack
rem 2) Spieldateien als Payload in den Installer einbetten
echo Packe Spieldateien in den Installer ...
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_installer.ps1"
if errorlevel 1 goto failed
if not exist payload.h goto failed

rem 3) Compiler finden wie bei build_all.bat / INsoftware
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
echo Kein C++-Compiler gefunden - wie bei build_all.bat:
echo w64devkit so entpacken, dass C:\w64devkit\bin\g++.exe existiert.
goto failed

:build_gcc
echo Baue IN-Flight-Setup.exe mit g++ ...
g++ installer.cpp -o IN-Flight-Setup-neu.exe -std=c++17 -Os -s -mwindows -static-libgcc -static-libstdc++ -lgdi32 -luser32 -lshell32
if errorlevel 1 goto failed
call :ersetze "IN-Flight-Setup-neu.exe" "IN-Flight-Setup.exe"
if errorlevel 1 goto failed
goto done

:build_msvc
echo Baue IN-Flight-Setup.exe mit cl ...
cl /nologo /EHsc /std:c++17 /O1 /utf-8 installer.cpp /Fe:IN-Flight-Setup-neu.exe /link /SUBSYSTEM:WINDOWS gdi32.lib user32.lib shell32.lib
if errorlevel 1 goto failed
call :ersetze "IN-Flight-Setup-neu.exe" "IN-Flight-Setup.exe"
if errorlevel 1 goto failed
goto done

:done
if not exist IN-Flight-Setup.exe goto failed
del /q payload.h installer.obj 2>nul
echo.
rem Build-Marker in die Setup.exe + inflight-update.json daneben:
rem So erkennen andere Launcher das Update automatisch (lokal in
rem Downloads/Desktop und - falls hochgeladen - auf informer808.de).
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_update_manifest.ps1"
echo.
echo FERTIG: IN-Flight-Setup.exe
echo Diese EINE Datei kannst du Freunden schicken - Doppelklick,
echo kleines Postman-Fenster, Installieren, fertig.
echo Kein Entpacken und kein Compiler beim Installieren noetig.
echo.
echo AUTOMATISCHES UPDATE fuer alle: IN-Flight-Setup.exe UND
echo inflight-update.json (als update.json) zusammen in den Ordner
echo inflight/ auf informer808.de hochladen - kein neuer Server.
echo Dann fragen alle Launcher beim Start selbst nach dem Update.
echo Ohne Upload geht es auch: Setup in Downloads legen, der
echo Launcher findet sie dort und fragt vor dem Installieren.
pause
exit /b 0

:failed
del /q payload.h 2>nul
echo.
echo Installer bauen fehlgeschlagen - Fehlermeldungen oben kopieren und schicken.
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
