IN-OS 1.1 (Build 22.12.4) - 808 FORGE / Informer808
====================================================

Dein eigenes Betriebssystem als natives Windows-Programm in
C++/Win32: Desktop mit Fenstern, Startmenü, Apps, Dateien,
Browser, E-Mail, Spiele und mehr - alles in einem eigenen
Fenster, ohne Admin-Rechte. Kein HTML-Desktop, kein Edge-/
Chrome-Fenster als Oberfläche: IN-OS selbst ist echtes C++.

STARTEN (ZIP-Version, für Manuel)
--------------------------------
1. ZIP komplett entpacken (nicht aus der ZIP heraus starten).
2. Nur build_all.bat doppelklicken. Sie sucht den Compiler
   (w64devkit an den üblichen Orten, sonst g++ im PATH, sonst
   Visual Studio über vswhere) und baut IN-OS.exe (os.cpp +
   blockwelt.cpp) und IN-OS-DevLauncher.exe (nur für Manuel).
   Am Ende steht "FERTIG" im Fenster.
   Kein Compiler gefunden? Die .bat erklärt genau, wie du
   w64devkit so entpackst, dass C:\w64devkit\bin\g++.exe existiert.
3. IN-OS.exe doppelklicken - fertig. Es gibt keinen Launcher
   als Startweg, IN-OS.exe ist der Einstieg.

ERSTES SETUP + LOGIN
--------------------
Beim allerersten Start kommt der Setup-Assistent, du bist
NICHT direkt als irgendjemand angemeldet und es gibt kein
voreingestelltes Konto:
1. Benutzername selbst wählen.
2. Passwort optional (leer lassen geht auch).
3. Aussehen wählen.
4. Sprache/Zeitzone wählen.
5. Zusammenfassung prüfen, fertig.
Danach kommt der Login mit deinem gewählten Benutzernamen
(und Passwort, falls gesetzt). Deine Daten, Einstellungen und
dein Konto liegen im Ordner Daten\ neben der IN-OS.exe und
bleiben bei Updates erhalten.

FREUNDE: NUR DIE SETUP.EXE
--------------------------
Manuel erstellt im DevLauncher mit "INSTALLER ERSTELLEN" die
IN-OS-Setup.exe (eigenes Fortschrittsfenster mit Prozent, kein
Terminal; eine vorhandene Setup.exe wird automatisch
aktualisiert). Diese EINE Datei an Freunde schicken:
Doppelklick, kleines Fenster im Postman-Stil, "Installieren",
fertig. Installiert wird ohne Admin nach
%LOCALAPPDATA%\Programs\IN-OS, mit Verknüpfung auf dem Desktop
(abschaltbar) und im Startmenü. Danach direkt "IN-OS starten"
im Setup oder die Verknüpfung - beides startet IN-OS.exe
direkt, ohne Launcher. Beim ersten Start kommt auch bei
Freunden der Setup-Assistent, danach der Login.
Kein Entpacken, kein Compiler beim Freund nötig. Der
DevLauncher und Manuels Daten sind NICHT in der Setup.exe.

DEVLAUNCHER: NUR FÜR MANUEL
--------------------------
IN-OS-DevLauncher.exe ist nur Manuels Werkzeug und bewusst
NICHT der Startweg (kein "IN-OS STARTEN"-Button):
- INSTALLER ERSTELLEN (groß, orange): baut die
  IN-OS-Setup.exe für Freunde.
- UPDATE (ZIP / SETUP): neue IN-OS-Setup.exe oder Update-ZIP
  einspielen, Daten\ bleibt erhalten, Fortschrittsfenster mit
  Prozent, danach startet der DevLauncher neu.
- DEINSTALLIEREN: entfernt nur den eigenen IN-OS-Ordner
  (2x Bestätigung, siehe unten).
IN-OS selbst startest du immer direkt über IN-OS.exe.

UPDATE VON DER ALTEN BROWSER-VERSION (Build 22.12.1) AUF DIESE
--------------------------------------------------------------
Ehrlich: Automatisch von allein kann die alte Version diese
neue ZIP nicht finden - Auto-Update gab es dort nur, wenn eine
neuere IN-OS-Setup.exe in Downloads/Desktop liegt oder
Setup.exe + update.json auf informer808.de/inos/ hochgeladen
sind. Beides war nicht der Fall, darum kam keine Nachfrage.
So geht das Update trotzdem, Daten\ bleibt erhalten:
Weg A (im alten Launcher): IN-OS vorher schliessen
(Herunterfahren), im alten Launcher UPDATE klicken und diese
IN-OS.zip auswaehlen. Das Update-Fenster kopiert die neuen
Dateien ueber den alten Ordner (Daten\ wird gesichert und
wiederhergestellt) und ruft build_all.bat auf. build_all.bat
raeumt dabei die alten Reste weg (system-Ordner, alter
Launcher, launcher.cpp). Danach startet NICHT mehr der alte
Launcher - einfach IN-OS.exe doppelklicken.
Weg B (von Hand): Diese ZIP in den alten IN-OS-Ordner
entpacken (Dateien ersetzen, Ordner Daten\ NICHT loeschen),
alte IN-OS-Launcher.exe vorher schliessen, dann nur
build_all.bat doppelklicken. Alte Reste werden wie bei Weg A
entfernt, danach IN-OS.exe doppelklicken.
Was erhalten bleibt: alle echten Dateien im Ordner Daten\.
Was NICHT uebernommen wird: Konto/Einstellungen/Mails der
Browser-Version lagen in deren Browser-Profil (localStorage)
und sind fuer die native Version nicht lesbar - darum kommt
beim ersten Start einmal der Setup-Assistent (eigenes Konto
waehlen), das ist kein Fehler.

UPDATE
------
- Freunde: einfach die neue IN-OS-Setup.exe ausführen und
  "Aktualisieren" klicken. Daten, Einstellungen und Konto
  (Ordner Daten\) bleiben erhalten. Alte Reste früherer
  Versionen (normaler Launcher, HTML-system-Ordner) werden
  dabei entfernt, Daten\ nicht.
- Manuel: neue ZIP entpacken und build_all.bat doppelklicken,
  oder im DevLauncher über UPDATE eine neue Setup.exe /
  Update-ZIP einspielen. Auch hier bleibt Daten\ erhalten.
- Optional: Der DevLauncher (nur bei Manuel) prüft beim Start
  im Hintergrund, ob eine neuere IN-OS-Setup.exe in Downloads/
  Desktop/eigenem Ordner liegt oder auf
  https://informer808.de/inos/update.json eine neuere Version
  steht, und fragt dann erst, bevor er updatet - nie heimlich.
  "Nein" merkt er sich (update-dismissed.txt); aus schalten mit
  einer Datei keine-update-pruefung.txt neben der .exe.
  Für Internet-Updates muss Manuel nur einmal die neue
  IN-OS-Setup.exe UND die inos-update.json (als update.json)
  in den Ordner inos/ auf informer808.de hochladen - kein
  neuer Server einzurichten. Der Download wird per Größe und
  SHA256 geprüft. Freunde brauchen das nicht: Sie updaten per
  neuer Setup.exe + Aktualisieren.


DESKTOP + EIGENES FENSTERSYSTEM (neu in 1.1)
-------------------------------------------
- Desktop wie Windows: Icons und Dateien mit der Maus
  verschieben (Positionen bleiben gespeichert), Doppelklick
  öffnet Programme und Dateien, Rechtsklick auf den Desktop
  erstellt neue Textdateien/Ordner, Rechtsklick auf eine Datei
  kann öffnen, umbenennen, löschen und den Pfad kopieren.
  Echte Desktop-Dateien liegen in Daten\Desktop\ - alles, was
  du dort ablegst, erscheint auf dem Desktop.
- Eigenes Fenstersystem: Apps öffnen sich als eigene IN-OS-
  Fenster INNERHALB von IN-OS, mit eigener Titelleiste zum
  Ziehen, Minimieren (—), Maximieren (▢, auch Doppelklick auf
  die Titelleiste), Schließen (✕), Größe ändern am Rand unten
  rechts, Fokus und Taskleisten-Buttons zum Wiederholen/
  Minimieren. Es werden keine neuen originalen Windows-
  Fenster für IN-OS-Apps geöffnet.
- Startmenü mit Suche (Apps und Desktop-Dateien), Abmelden/
  Neustart/Herunterfahren mit eigener Animation. Power-Button
  und Uhr/Lautstärke rechts in der Taskleiste.
- Benachrichtigungen unten rechts (in Einstellungen ->
  System abschaltbar), Task-Manager und Zwischenablage als
  eigene Apps, Datei-Explorer mit Adressleiste, Umbenennen,
  Pfad kopieren und Eigenschaften.

IN-BROWSER (intern)
-------------------
Webseiten öffnen INTERN im IN-OS-Browser-Fenster, nicht im
Windows-Standardbrowser: Tabs (bis 6), Adressleiste, Zurück/
Vorwärts/Neu laden/Home, Verlauf und Lesezeichen (gespeichert
in Daten\). Ehrlich: Die eingebettete Engine ist die in
Windows vorhandene WebBrowser-Komponente (IWebBrowser2) -
moderne Seiten können damit scheitern oder komisch aussehen.
Fehlt die Engine, meldet IN-OS das klar und öffnet NICHT
heimlich den Standardbrowser.

ERWEITERTE EINSTELLUNGEN
------------------------
Einstellungen hat Kategorien: System (Speicher, Lautstärke,
Helligkeit per Bildschirm-Gamma, Benachrichtigungen),
Anzeige (Hintergrund, Akzent, Hell/Dunkel, Uhr, Zeitzone),
Benutzer, Apps (öffnen/deinstallieren), Update und Info
(Zurücksetzen und IN-OS deinstallieren).

INTERNE UPDATE-FUNKTION + GITHUB
--------------------------------
IN-OS prüft selbst auf Updates (nach dem Anmelden, wenn in
Einstellungen -> Update eingeschaltet) und meldet "Update
verfügbar" wie Windows. Heruntergeladen wird erst nach deiner
Erlaubnis, mit Prozentanzeige im eigenen Update-Fenster,
installiert wird danach auch erst nach deiner Erlaubnis
(Setup.exe -> Aktualisieren, Daten bleiben).
Zwei Quellen, ohne Zugangsdaten im Programm:
1. GitHub (empfohlen): In Einstellungen -> Update GitHub-
   Besitzer und Repo eintragen. IN-OS fragt dann die
   öffentlichen GitHub-Releases dieses Repos ab.
   So richtest du es ein: Auf github.com ein öffentliches
   Repo anlegen (z. B. IN-OS), dort unter "Releases" ein
   neues Release mit Tag wie v1.2 erstellen und die
   IN-OS-Setup.exe (aus dem DevLauncher) als Datei anhängen.
   Fertig - IN-OS erkennt das neuere Release selbst.
   Wichtig: Das Repo muss öffentlich sein, sonst kann IN-OS
   ohne Login nichts sehen. Ein Passwort/Token wird nie
   gebraucht und nie gespeichert.
2. Ohne GitHub-Eintrag: informer808.de/inos/update.json
   (Setup.exe + inos-update.json als update.json in den
   Ordner inos/ hochladen, wie bisher).

DEINSTALLIEREN
--------------
- In IN-OS: Einstellungen -> Info -> "IN-OS deinstallieren"
  (2x Bestätigung).
- Freunde: zusätzlich "IN-OS deinstallieren" im Windows-
  Startmenü. Manuel: zusätzlich DEINSTALLIEREN im DevLauncher.
Der Button in den Einstellungen löscht nur die Programm-
dateien im IN-OS-Ordner und die Verknüpfungen. Dein Daten-
Ordner, der übergeordnete Ordner (z. B. "extrahiert") und eine
ZIP daneben bleiben stehen.
Downloads/Desktop/Windows selbst werden nie gelöscht
(Sicherheitsprüfung wie bei IN-Flight).

WAS ECHT NATIV C++ IST
----------------------
- Die ganze IN-OS-Oberfläche (Desktop, Fenster, Startmenü,
  Apps, Einstellungen, Setup-Assistent, Login) ist natives
  C++/Win32/GDI - kein Browser, kein HTML, kein lokaler Server.
- BlockWelt ist eine echte OpenGL-3D-Welt in C++
  (blockwelt.cpp/.h), mit eigenen Texturen.
- Dateien: Die Dateien-App liest/schreibt echte Dateien im
  Ordner Daten\ neben der IN-OS.exe. Über Öffnen/Speichern-
  Dialoge kannst du auch andere Ordner auf deinem PC wählen.
- Eigene Apps (.inapp): eigenes App-Format mit Manifest
  (Name, Version, Autor) + Code in der eigenen, einfachen
  deutschen IN-Sprache. Im IN-Code-Editor mit "Als App
  verpacken" als .inapp-Datei speichern. Textdateien bleiben
  normale .txt-Dateien.
- Der DevLauncher, die Setup.exe (Postman-Stil) und die
  Build-Skripte sind ebenfalls C++ bzw. .bat/.ps1 wie bei
  IN-Flight: Installer erstellen, Update und Deinstallieren
  sind echt und erhalten bzw. entfernen genau das, was oben
  steht.

EHRLICHE GRENZEN (kein Fake)
----------------------------
- IN-Browser-Engine: Webseiten laufen intern in IN-OS,
  aber mit der alten Windows-WebBrowser-Komponente als
  Engine - moderne Seiten können scheitern. Eine eigene
  Browser-Engine von Grund auf ist das ehrlich nicht.
- IN-Mail ist lokal, ohne Mailserver: Die E-Mail-App kann
  keine echten Mails senden/empfangen, solange kein echtes
  Konto angebunden ist. Nichts wird heimlich verschickt.
- Windows-.exe / Microsoft Store: In der App
  "Windows-Programm" kannst du eine .exe direkt auswählen
  oder bereits installierte Store-Apps auf deinem PC laden.
  Konsolen-Programme laufen in einer Kompatibilitäts-Schicht
  und zeigen ihre Ausgabe in IN-OS. Fenster-Programme werden
  nach dem Start wenn möglich in das IN-OS-Fenster eingebettet;
  manche Programme/Store-Apps verhindern das, dann meldet
  IN-OS das klar und der Fallback ist ein normales Windows-
  Fenster nur nach deiner Bestätigung. Store-Apps werden NICHT
  heruntergeladen oder am Microsoft Store vorbei beschafft -
  nur Apps, die schon auf deinem PC installiert sind. Eine
  echte virtuelle Maschine mit eigenem Windows ist das nicht.
- BlockWelt/Minecraft: BlockWelt ist so minecraft-nah wie
  möglich (Voxel-Welt, Abbauen/Setzen, Hotbar, Tag/Nacht),
  bringt aber eigene Texturen mit. Original-Minecraft-
  Texturen/-Dateien werden NICHT aus dem Internet geladen
  oder mitgeliefert. Mit Taste T importierst du Texturen aus
  deiner eigenen Minecraft-Installation auf diesem PC.
- Passwort lokal unverschlüsselt: Dein IN-OS-Passwort wird
  nur lokal im Ordner Daten\ gespeichert und ist nicht
  verschlüsselt. Nimm dafür kein wichtiges Passwort, das du
  auch woanders benutzt.
- Erster Compile-Test auf Manuels PC: Die native C++-Version
  wurde auf der Bau-VM ohne Windows-Compiler erstellt und
  dort nicht kompiliert/getestet. Der erste echte Test ist
  build_all.bat auf deinem PC - wenn Fehlermeldungen kommen,
  kopieren und schicken, dann wird gezielt gefixt.
- Keine Screenshot-/Render-Versprechen: Was IN-OS zeigt, ist
  die echte native Oberfläche.

ORDNERSTRUKTUR
--------------
IN-OS.exe              Das System (nativ C++, direkter Einstieg)
IN-OS-DevLauncher.exe  Nur Manuel (Installer/Update/Deinstallieren)
IN-OS-Setup.exe        Installer für Freunde (wird erstellt)
Daten\                 Deine Dateien/Einstellungen/Konto (bleibt bei Updates)
os.cpp                 Quellcode IN-OS (Win32/GDI)
blockwelt.cpp/.h       Quellcode BlockWelt (OpenGL)
devlauncher.cpp        Quellcode DevLauncher (nur Manuel)
installer.cpp          Quellcode Setup.exe (Postman-Stil)
version.h              Version/Build (eine Stelle für alles)
build_all.bat          IN-OS.exe + DevLauncher bauen (nur diese anklicken)
build.bat              Nur IN-OS.exe bauen
build_devlauncher.bat  Nur DevLauncher bauen
make_installer.bat     Setup.exe bauen (oder DevLauncher-Button)
make_installer.ps1     Packt die Dateien in die Setup.exe
make_update_manifest.ps1  Build-Marker prüfen + inos-update.json
inos-update.json       Update-Manifest (als update.json hochladen)
README.txt             Diese Datei

NEUE VERSION BAUEN (Manuel)
---------------------------
1. In version.h Build-Nummer erhöhen (Datum + laufende Nr.)
   und den Marker in installer.cpp (INOS_BUILD_MARKER=...)
   gleichziehen.
2. DevLauncher -> INSTALLER ERSTELLEN (baut IN-OS.exe +
   DevLauncher frisch, packt IN-OS.exe + Quellen ein,
   aktualisiert IN-OS-Setup.exe und schreibt inos-update.json
   daneben).
3. Freunde: nur IN-OS-Setup.exe schicken. Für die interne
   Update-Funktion: Release auf GitHub erstellen (Tag v1.2,
   Setup.exe anhängen) oder Setup.exe + inos-update.json als
   update.json in den Ordner inos/ auf informer808.de
   hochladen.

808 FORGE - Informer808
