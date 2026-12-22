@echo off
setlocal
cd /d "%~dp0"
title IN-OS Installer bauen (Postman-Stil)
echo === IN-OS-Setup.exe bauen ===
echo Erzeugt EINE kleine Setup-Datei wie bei Postman:
echo kleines Fenster, ein Klick, installiert ohne Admin-Rechte
echo nach %%LOCALAPPDATA%%\Programs\IN-OS.
echo.
if exist IN-OS-Setup.exe echo Aktualisiere vorhandene IN-OS-Setup.exe ^(wird ueberschrieben^) ...
del /q "IN-OS-Setup.exe.alt-*.exe" 2>nul

rem 1) IMMER frisch bauen (sonst landet eine alte .exe im Installer):
rem IN-OS.exe (nativ C++) + DevLauncher per build_all.bat.
rem In die Setup.exe kommen nur IN-OS.exe (direkter Einstieg,
rem kein Launcher, kein HTML) + Quellen, der DevLauncher
rem bleibt bei Manuel (siehe make_installer.ps1).
echo Baue IN-OS.exe + DevLauncher frisch mit build_all.bat ...
echo.|call build_all.bat
if not exist IN-OS.exe goto failed

:pack
rem 2) Dateien als Payload in den Installer einbetten
echo Packe Dateien in den Installer ...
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
echo Baue IN-OS-Setup.exe mit g++ ...
g++ installer.cpp -o IN-OS-Setup-neu.exe -std=c++17 -Os -s -mwindows -static-libgcc -static-libstdc++ -lgdi32 -luser32 -lshell32
if errorlevel 1 goto failed
call :ersetze "IN-OS-Setup-neu.exe" "IN-OS-Setup.exe"
if errorlevel 1 goto failed
goto done

:build_msvc
echo Baue IN-OS-Setup.exe mit cl ...
cl /nologo /EHsc /std:c++17 /O1 /utf-8 installer.cpp /Fe:IN-OS-Setup-neu.exe /link /SUBSYSTEM:WINDOWS gdi32.lib user32.lib shell32.lib
if errorlevel 1 goto failed
call :ersetze "IN-OS-Setup-neu.exe" "IN-OS-Setup.exe"
if errorlevel 1 goto failed
goto done

:done
if not exist IN-OS-Setup.exe goto failed
del /q payload.h installer.obj 2>nul
echo.
rem Build-Marker in die Setup.exe pruefen + inos-update.json daneben:
rem So erkennt der DevLauncher das Update automatisch (lokal in
rem Downloads/Desktop und - falls hochgeladen - auf informer808.de).
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_update_manifest.ps1"
echo.
echo FERTIG: IN-OS-Setup.exe
echo Diese EINE Datei kannst du Freunden schicken - Doppelklick,
echo kleines Postman-Fenster, Installieren, fertig.
echo Kein Entpacken und kein Compiler beim Installieren noetig.
echo Freunde starten IN-OS danach direkt ueber die Verknuepfung
echo auf dem Desktop / im Startmenue (IN-OS.exe, kein Launcher).
echo Beim allerersten Start kommt der Setup-Assistent
echo (Benutzername selbst waehlen, Passwort optional), danach
echo der Login - kein voreingestelltes Konto.
echo.
echo UPDATE: Freunde fuehren einfach die neue IN-OS-Setup.exe
echo aus und klicken Aktualisieren - ihre Daten und
echo Einstellungen (Ordner Daten) bleiben erhalten.
echo Optional fuer deine DevLauncher-Update-Pruefung:
echo IN-OS-Setup.exe UND inos-update.json (als update.json)
echo zusammen in den Ordner inos/ auf informer808.de hochladen -
echo kein neuer Server. Dann fragt der DevLauncher (nur bei dir)
echo vor dem Installieren.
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
