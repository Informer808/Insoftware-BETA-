IN-FLIGHT PC - Informer808 Flugsimulator (Windows)
====================================================
Version: IN-Flight V2 Beta (HTML-Stand auf PC portiert,
ZIP-Dateiname unveraendert informer808-flight-pc.zip)

NEU 22.12.2026 (Build 22.12.1): GROSSES GRAFIK-UPDATE
----------------------------------------------------------------
Ziel: weg vom "Ploetzchen-Spiel", so nah an AAA/fotorealistisch,
wie es eine einzelne .exe auf deiner Iris Xe fluessig kann.
Ehrlich: Es bleibt prozedural (keine Fotogrammetrie, keine
Textur-Dateien) - aber Licht, Material und Formen sind jetzt
echte moderne Technik statt flacher Farbflaechen.

1. ECHTE NORMALEN + MATERIAL: Jeder Vertex traegt jetzt Normale
   + Rauheit/Metall. Rumpf (Catmull-Rom-Sektionen, 28 Segmente),
   Triebwerke (24 Segmente, Metall-Einlass-Lippe, Auslass-Konus,
   9 Fan-Schaufeln), Terrain und Wasser werden rund statt
   facettiert beleuchtet. Lack, Glas, Reifen, Metall, Asphalt,
   Gebaeude und Terrain haben eigenes PBR-Material (GGX-
   Reflexion, Fresnel, Umgebungs-Reflexion). Eingebackene
   Seiten-Abdunklung an Boxen/Modellen entfernt - das Licht
   macht jetzt der Shader. Alle 92 Flugzeuge bleiben, alle
   bekommen das neue Material automatisch.
2. EIN SHADER-KERN FUER HLSL + GLSL: DirectX und OpenGL nutzen
   exakt denselben Shader-Code (283 Zeilen Kern): PBR-GGX,
   Hemisphaerenlicht (Himmel oben, Boden-Reflex unten), AO-
   Anmutung, Wolkenschatten (in Sonnenrichtung projiziert,
   driftet mit dem Wind - Flecken, nicht 1:1 unter jeder Wolke),
   Luftperspektive + Hoehennebel, ACES-Filmkurve + Dithering
   gegen Farb-Baender, prozedurale Texturen mit Anti-Flimmer-
   Filter (Panel-Linien/Nieten auf Lack feiner, Fenster nur an
   Gebaeuden), Glas-Reflexion am Terminal/Cockpit.
   Shader-Auswahl (Standard/Realistisch/Ultra/Bunt/Nacht-Neon/
   Eco) bleibt wie bisher, Standard bleibt nicht bunt.
3. 4x MSAA (DirectX): Kanten an Fluegel/Gebaeuden/Bahn ohne
   Treppen. Eco/WARP/Safe-Mode bleiben 1x (Tempo/Stabilitaet),
   bei Treiber-Problemen faellt es automatisch auf 1x zurueck
   statt nicht zu starten. OpenGL bleibt ohne MSAA (Fallback-
   Renderer, ehrlich).
4. WASSER: Fernwasser wird jetzt auch seitlich per Gerstner
   verschoben (spitze Kaemme), die Wellen-Normale im Shader ist
   die exakte Ableitung derselben 5 Wellen wie in der Physik,
   Nahwasser-Normalen kommen aus dem dynamischen Gitter
   (Kielwasser/Bugwelle bekommen Lichtkanten), Schaum aus
   Kamm + Wellenflanke, Sonnen-Glitzerpfad, Tiefen-Farbe,
   Durchleuchten der Wellenkaemme zur Sonne. Physik unveraendert
   echt: Kelvin-V-Kielwasser (19,5 Grad), Mehrpunkt-Auftrieb,
   Heli-Downwash, Ufer-Reflexion.
5. WELT: Wolken sind Puff-Cluster aus Ellipsoiden mit Silberrand
   zur Sonne statt flacher Boxen; Baeume zwei Etagen mit glatten
   Normalen; Akazien/Palmen/Schneemaenner rund; Stadt-Daecher
   mit Antennen + Warnlichtern; Himmel feiner mit echtem
   Farbverlauf, Sonne mit Limb-Darkening, Mond mit Kratern;
   Erde aus der Stratosphaere mit Tag/Nacht-Terminator und
   Stadtlichtern auf der Nachtseite; Schatten-Silhouette feiner
   (11 Segmente); Cockpit mit Scheiben-Reflex, Ecken-AO und
   Nacht-Hintergrundbeleuchtung.
6. Alles andere bleibt: Launcher normal + DevLauncher nur fuer
   dich mit INSTALLER ERSTELLEN, Postman-Setup, Update per ZIP/
   Installer/Auto-Update mit Nachfrage, Deinstallieren,
   Schliessen-X, Shift Gas / Alt Gas weg (Heli: Rotor schneller/
   langsamer), volle Kontrolle (Kamera dreht nicht mit),
   Tempo-Zoom, Stall/Traegheit, Multiplayer LAN, Crash-Physik,
   Hangar mit Bildern, 17 Startorte, Missionen, Winter schaltbar.

TESTPUNKT (wichtig): build_all.bat doppelklicken. Auf der Bau-VM
gibt es keinen Windows-Compiler - geprueft wurde per Stub-
Syntax-/Typcheck (ganze main.cpp) + Logik-Tests + Shader-
Paritaets-Check, aber NICHT auf deiner Iris Xe gestartet.
Bitte testen: Startet es? Steht im Launcher/Titel "4x MSAA"?
Sieht der Rumpf rund aus (Lichtstreifen)? Wasser/Kielwasser?
Wolken? Stratosphaere (Erde + Terminator)? Nacht (Stadtlichter,
Cockpit-Beleuchtung)? OpenGL-Renderer einmal gegentesten.
Bei Fehler: inflight-log.txt + crashlog.txt schicken.

NEU 19.12.2026 (7. Runde): UPDATE PER INSTALLER + AUTO-UPDATE
----------------------------------------------------------------
1. UPDATE-Knopf im Launcher nimmt jetzt die neue
   IN-Flight-Setup.exe (oder wie bisher eine Update-ZIP):
   UPDATE klicken -> neue Setup.exe auswaehlen (Dialog startet
   in Downloads) -> Bestaetigung mit Build-Vergleich -> Setup-
   Fenster oeffnet sich, dort Aktualisieren klicken.
   Einstellungen (instanzen\) und Mods bleiben erhalten.
   Eine fremde/aeltere .exe wird erkannt und gewarnt/abgelehnt.
2. AUTOMATISCHES UPDATE, kein Server einrichten: Beim Start
   sucht der Launcher selbst nach einer neueren Version und
   FRAGT erst ("Update verfuegbar - jetzt installieren?"),
   bevor irgendwas heruntergeladen oder installiert wird.
   - Lokal: neue IN-Flight-Setup.exe in Downloads, auf dem
     Desktop oder im eigenen Ordner wird gefunden (die Build-
     Nummer steckt als Marker in der Setup.exe). Einfach die
     neue Setup.exe z. B. per WhatsApp bekommen, in Downloads
     lassen, Launcher starten - er fragt von selbst.
   - Internet: Der Launcher prueft deine schon vorhandene
     Website informer808.de/inflight/update.json (Fallback
     in-flight.netlify.app/inflight/update.json). Dafuer musst
     du KEINEN Server einrichten: Beim Installer-Erstellen
     entstehen IN-Flight-Setup.exe + inflight-update.json.
     Beide zusammen in den Ordner inflight/ auf informer808.de
     hochladen (die json dort als update.json) - ab dann fragen
     alle Launcher deiner Freunde beim Start automatisch nach
     dem Update, laden das Setup nach Downloads (mit SHA256-
     Pruefung) und starten es nach ihrer Erlaubnis.
     Ehrlich: Ganz ohne irgendeinen Ort im Internet kann ein
     fremder PC nicht wissen, dass es ein Update gibt - die
     zwei Dateien auf deiner vorhandenen Website sind der
     einfachste Weg, kein neuer Server/Konto noetig.
   - Nein beim Fragen = diese Version wird nicht mehr
     angeboten (update-dismissed.txt), manuell geht immer
     ueber den UPDATE-Knopf. Komplett aus: leere Datei
     keine-update-pruefung.txt neben die Launcher-.exe legen.
3. Version/Build steht jetzt an einer Stelle (version.h,
   Build 2026121907), Launcher-Fusszeile und Setup zeigen sie,
   version.txt im Installationsordner enthaelt sie auch.
Testpunkte: UPDATE -> neue Setup.exe waehlen -> Aktualisieren;
neue Setup.exe (hoehere Build in version.h + Installer neu
erstellen) in Downloads legen -> Launcher starten -> er fragt
von selbst; Nein -> fragt diese Version nicht wieder;
update.json + Setup auf informer808.de/inflight/ -> Freund-
Launcher fragt beim Start und laedt nach Erlaubnis herunter.

NEU 19.12.2026 (6. Runde): UPDATE-FENSTER + HANGAR-GRID + SHADER
----------------------------------------------------------------
1. Installer aktualisiert automatisch: Ist IN-Flight-Setup.exe
   schon da, ueberschreibt INSTALLER ERSTELLEN sie (auch wenn sie
   gerade offen/laeuft - alte .exe wird umbenannt, neue kommt an
   ihren Platz). Ist IN-Flight schon installiert, erkennt die
   Setup.exe das und zeigt "Aktualisieren" statt Installieren;
   Einstellungen in instanzen\ bleiben erhalten, neue Standard-
   Dateien kommen dazu. Laeuft Spiel/Launcher noch, wird die
   gesperrte .exe umbenannt statt Fehler (Rollback bei Abbruch).
2. Schoenes Update-Fenster, KEIN Terminal: ZIP-Update im Launcher
   und INSTALLER ERSTELLEN im DevLauncher laufen mit versteckter
   Konsole und eigenem Fenster: Prozent gross, Fortschrittsbalken,
   Status-Schritte mit Haken (Entpacken/Sichern/Kopieren/Bauen
   bzw. Bauen/Packen/Setup) und Log unten. Fehler stehen im
   Fenster, Protokoll weiter update-log.txt.
3. Launcher Schliessen-X oben rechts: immer sichtbar (Intro,
   Fenster und Vollbild), Hover wird hellrot. ESC bleibt.
4. Cockpit hochwertiger (Kamera C): Panel mit Verlauf/Naht/
   Schrauben/Luftduesen/Sonnenblenden, Display-Glas mit Reflexen
   und Innen-Schatten, runde Standby-Instrumente (KT/FT mit
   Zeiger), Mittel-Pedestal mit GEAR-/FLAPS-Hebeln + Lichtern,
   Steuerhorn mit Griffen/Tasten/Manschette, Gashebel-Quadrant
   mit Rastpunkten, IDLE/MAX, zweitem Hebel und Griff-Rillen.
5. Flugzeugauswahl wie MSFS/BeamNG: Menue FLUGZEUG + Enter/Klick
   oeffnet den HANGAR: Kategorie-Tabs (ALLE + 7, mit Anzahl),
   Karten-Grid (Bild/Silhouette, Name, Kategorie, Werte-Balken
   Tempo/Schub/Wendig), Detail-Streifen unten mit grossem Bild
   und allen Werten. Pfeile/WASD, Q/E Kategorie, Mausrad,
   Hover/Klick, Enter = auswaehlen, ESC = zurueck. A/D blaettert
   im Menue weiter wie bisher.
6. Zerstoerung besser: Dellen/Knautschzonen am Rumpf, Fluegel-
   Beulen + Verdrehung, ausgefranste Abrisskanten, Explosion mit
   Feuerball/Rauchpilz/Staubring bei schwerem Crash, brennende
   Truemmer mit Rauchfahne, Feuer an beiden Triebwerken mit
   Flammenkegel + Glut, Sekundaer-Feuer am Stummel/Heck.
7. Shader realistischer, NICHT bunter: Standard Saettigung
   0,99 (statt 1,08), Realistisch 0,96. PBR-Licht (GGX D*G*F),
   Hemisphaeren-Ambient (Himmel/Boden), AO, Fresnel-Umgebungs-
   reflex, Wasser mit Sonnen-Glitzerpfad + Tiefen-Tint, Terrain
   mit Feuchte-/Makro-Variation, Luftperspektive (Ferne
   entsaettigt), ACES + Film-Highlights. HLSL (DX11) und GLSL
   (OpenGL) mit denselben Formeln.
Testpunkte: DevLauncher INSTALLER ERSTELLEN 2x hintereinander
(2. Mal = Aktualisieren, Fortschrittsfenster, kein Terminal);
Setup.exe auf installiertem PC = Aktualisieren, instanzen bleibt;
Launcher UPDATE (ZIP) = Prozent/Balken/Schritte, kein Terminal;
X oben rechts im Vollbild schliesst; Menue FLUGZEUG Enter =
Hangar-Grid, Kategorie/Karte waehlen; Kamera C = neues Cockpit;
harter Crash = Explosion + Feuer; Shader Standard vs. Bunt (O).

NEU 19.12.2026 (5. Runde): DEVLAUNCHER + WELLEN-FIX + STEUERUNG
----------------------------------------------------------------
1. ZWEI Launcher: build_all.bat baut jetzt
   - IN-Flight-Launcher.exe    = normaler Launcher (Freunde)
   - IN-Flight-DevLauncher.exe = nur fuer Manuel, mit orangefarbenem
     Button "INSTALLER ERSTELLEN" links auf der Szene.
   Im DevLauncher auf INSTALLER ERSTELLEN druecken: Ein Fenster
   baut Spiel + normalen Launcher frisch und buendelt ALLE
   Spieldateien in EINE IN-Flight-Setup.exe (Postman-Stil, kleines
   Fenster). Diese eine Datei an Freunde schicken: Doppelklick,
   Installieren, fertig - kein Entpacken, kein Compiler noetig.
   Der DevLauncher ist NICHT in der Setup.exe, Freunde bekommen
   nur den normalen Launcher ohne Installer-Button.
2. Wellenphysik-Fix: Das Kielwasser war da, aber unsichtbar
   (Peak nur 0,17 m, und das Fernwasser stach durch die
   Wellentaeler des Nahfelds). Jetzt: Quellen 4x staerker
   (~0,7 m Kielwasser/Bugwelle), Heli-Downwash/Boot/Splash
   staerker, Fernwasser wird im Nahfeld-Patch ausgeschnitten.
   Test: Wasserflugzeug am See (Startort SEE) Gas geben und
   hinter dich schauen - V-Kielwasser breitet sich aus und
   schaukelt das Flugzeug; Heli tief ueber Wasser = Delle +
   Ringwelle.
3. Steuerung leichter: Eingabe direkter, Pitch/Roll-Raten
   +35%, Autoritaet schon bei wenig Tempo, Kurven enger,
   Boden-/Wasserlenkung kraeftiger, Schubhebel schneller.
   Shift = Gas, Alt = Gas weg bleibt.


NEU 19.12.2026 (4. Runde): BILD-AUSWAHL + COCKPIT + WELLEN
-----------------------------------------------------------
1. Flugzeugauswahl MIT BILDERN: Im Menue bei FLUGZEUG/KATEGORIE
   erscheint rechts eine Vorschau-Karte: Seiten-Silhouette des
   Typs in seiner Lackierung vor Himmel/Bergen/Bahn (Heli mit
   Rotor, Segler mit langer Flaeche, Wasserflug mit Schwimmern,
   Doppeldecker mit zwei Flaechen, Stealth als Nurfluegler),
   darunter Werte-Balken (Tempo/Schub/Wendig/Langsam), Spann-
   weite/Laenge/Stall und eine Miniaturen-Leiste mit den 2
   Flugzeugen davor/danach. Alles prozedural, keine Bilddateien.
2. Einstellungen klarer: Jede Menue-Zeile hat einen Gruppen-
   Farbpunkt (Flug/Welt/Sound/Steuerung/Grafik/System) und unten
   steht immer eine Erklaerzeile zur ausgewaehlten Einstellung.
3. Hochwertiges Cockpit (Kamera C): Glareshield, Kompassband,
   Warnlichter (STALL/GEAR/FLAPS/BRAKE/FIRE/WATER) und drei
   Glas-Displays mit Live-Werten: PFD (kuenstlicher Horizont
   mit echtem Pitch/Roll, Speed/Hoehe/Steigrate), ND (Kursrose
   + Missions-Zielpunkt), EICAS (Schub/Tempo/Schaden/Coins).
   Steuerhorn bewegt sich mit deiner Eingabe, Gashebel mit dem
   Schub. Cockpit-Auge sitzt jetzt pro Typ richtig (Heli/Segler
   sassen vorher vor dem Flugzeug), FOV 68 Grad.
4. Kameras gefixt + 2 neue: Fluegel-Kamera folgt der Fluegel-
   Biegung, NEU Bug-Kamera (an der Nase) und Heck-Kamera (wie
   Tail-Cam ueber den Rumpf). C wechselt jetzt 6 Kameras:
   Verfolger / Cockpit / Fluegel / Turm / Bug / Heck.
5. Wellen noch dynamischer: feineres Wellen-Gitter (97x97,
   6-m-Zellen statt 65x65/9 m), Quellen 20x/s statt 10x/s,
   echtes Kelvin-V-Kielwasser (zwei Wellenarme im 19,5-Grad-
   Winkel + Querwellen dazwischen, wie bei echten Booten),
   5. Ambient-Wellen-Komponente (feiner Wind-Chop) in Physik,
   HLSL- und GLSL-Shader identisch, mehr Schaum auf Wellenkaemmen.
6. Schatten + Shader realistischer: Bodenschatten ist jetzt die
   echte Flugzeug-Silhouette (Rumpf + Flaechen + Leitwerk, Heli
   mit Rotor-Scheibe) in drei weichen Penumbra-Schichten statt
   Rechteck, legt sich ueber Hang/Wellen. Shader mit ziehenden
   Wolkenschatten auf dem Gelaende, weichem Wrap-Licht und
   GGX-Glanz statt Phong-Punkt (DirectX + OpenGL gleich).
7. Modelle ueberarbeitet: glatterer 14-eckiger Rumpf (vorher
   10), feinere Triebwerke (14 Segmente), Pitot-Rohr, Antennen
   (GPS-Dom/Blatt/Bauch), APU-Auslass, Panel-Linien-Ringe,
   Formationslichter nachts, Lackierungsstreifen auf den
   Fluegel-Oberseiten - alles am Modell, kein 2D-Overlay.
Testpunkt: Menue -> FLUGZEUG (Bild-Karte rechts), dann C bis
COCKPIT (Displays + Steuerhorn bewegen), Wasserflugzeug auf
dem See schnell gleiten (V-Kielwasser hinter dir), tief ueber
Land fliegen (Silhouetten-Schatten + Wolkenschatten).

NEU 19.12.2026 (3. Runde): INSTALLER WIE POSTMAN
-------------------------------------------------
Kleiner Installer im Postman-Design: kleines weisses Fenster
(540x380) mit Orange, ein Knopf, Fortschrittsbalken, fertig.
So geht es:
1. make_installer.bat doppelt anklicken (baut notfalls erst
   Spiel+Launcher mit build_all.bat). Ergebnis: EINE Datei
   IN-Flight-Setup.exe - die Spieldateien stecken komprimiert
   in ihr drin (installer.cpp + make_installer.ps1).
2. IN-Flight-Setup.exe weitergeben / doppelklicken: Installieren
   klicken, fertig. Kein Entpacken, kein Compiler, KEINE
   Admin-Rechte - installiert wie Postman in den Benutzerordner
   %LOCALAPPDATA%\Programs\IN-Flight, legt Verknuepfungen auf
   Desktop (abschaltbar) und im Startmenue an (inkl.
   "IN-Flight deinstallieren") und startet auf Wunsch direkt.
   Schon installiert? Dann steht da "Aktualisieren" und deine
   Einstellungen (instanzen\) bleiben erhalten.
Ehrlich: Auf der Bau-VM gibt es keinen Windows-Compiler, die
Setup.exe entsteht also erst bei dir per make_installer.bat -
danach ist sie eine einzelne kleine Datei fuer alle anderen.

NEU 19.12.2026 (2. Runde): BUNT + SHADER + MULTIPLAYER + CRASH
---------------------------------------------------------------
1. Bunter + alle Texturen ueberarbeitet: Terrain-Biome satt
   (Gras/Wald/Strand/Fels, Blumenwiesen-Flecken, Herbstbaeume),
   Stadt in Pastell-/Farbpaletten mit Daechern und Fenster-
   Baendern, Bahn mit Gras-Schulter, gelben Chevrons, Aufsetz-
   Zonen, Parklinien, Terminal/Hangars/Tower farbig, Flugzeug
   mit Panel-Linien/Fenstern/Material-Korn im Shader (prozedural,
   keine Bilddateien). Wasser deutlich tiefblau + tuerkis in
   Untiefen: Schlick-Fresnel (flach = Himmel, steil = tiefblau),
   Sonnen-Glitzer, Wellenkamm-Schaum, Tiefen-Farbverlauf.
2. Launcher wie Fortnite/Minecraft: erst KLEINES Intro-Fenster
   mit animierter Szene + prozeduraler Musik aus dem Spiel
   (Klick/Taste = Skip, M = Musik an/aus, kein Ton-Zwang),
   danach VOLLBILD-Launcher. ESC = zurueck ins Fenster,
   Alt+Enter oder F11 = Vollbild umschalten. Editionen/Mods/
   Renderer bleiben, UI skaliert verzerrungsfrei (Letterbox).
3. Shader-Auswahl im Launcher UND Spiel-Menue (Taste O):
   Standard / Realistisch / Ultra / Bunt / Nacht-Neon / Eco.
   Wirkt echt in DirectX-HLSL und OpenGL-GLSL (Saettigung,
   Belichtung, Nebel, Wasser-Blau, Glitzer, Detail-Texturen,
   Neon-Glow, Vignette), pro Instanz gespeichert, als
   --shader=<id> ans Spiel. Eco = fluessiger auf Iris Xe.
4. Multiplayer PC (LAN/UDP Peer, kein Server/Konto): Im Launcher
   Multiplayer LAN oder Direkt-IP waehlen, Raumcode + Name
   eintragen (Direkt: IP des Freundes). Im Spiel auch Menue
   MULTIPLAYER oder Taste L (LAN an/aus). Andere Spieler sind
   echte Flugzeuge mit Namen darueber, Position 10x/s sync,
   Kurz-Chat F5=HALLO! F6=FOLGE MIR! F7=LANDUNG! F8=LOL 808!
   LAN: gleiches WLAN + gleicher Raumcode. Ehrliche Grenze:
   Internet/Direkt-IP braucht beim Host UDP-Port 7777 im Router
   freigegeben (Portfreigabe), sonst kommt nichts an; kein
   Matchmaking, Windows-Firewall kann beim 1. Start fragen.
5. Crash-Physik wie BeamNG-Naeherung: Schadenszonen (Nase,
   Fluegel links/rechts, Triebwerk, Leitwerk, Fahrwerk) im HUD,
   Dellen/Verformung + Russ am Modell, ab Schwellen reissen
   Fluegel/Triebwerk/Leitwerk sichtbar ab und fliegen als
   Truemmer (huepfen/liegen bleiben), Funken/Rauch/Feuer am
   Flugzeug, Fahrwerk-Kollaps = Bauchlandung, Flugverhalten
   aendert sich (Roll-/Pitch-Bias, weniger Schub, mehr
   Widerstand, Feuer-Warnung). Fluegel-Ueberlast bei hartem
   Ziehen weit ueber Max-Tempo. Reparatur im Menue (REPARATUR)
   oder R Neustart; Flugzeugwechsel (TAB) gibt ein heiles.
   Ehrlich: keine echte Soft-Body-Simulation wie BeamNG.
6. Deinstallieren im Launcher (roter Button): Loescht nach
   2x Bestaetigung NUR den eigenen entpackten IN-Flight-Ordner
   (Marker main.cpp/launcher.cpp/build_all.bat muessen da sein).
   Uebergeordneter Ordner (z. B. "extrahiert") und ZIP daneben
   bleiben stehen; ZIP im selben Ordner = Abbruch mit Hinweis.
   Root/System/Downloads/Desktop selbst werden nie geloescht.
   Selbstloeschung per Batch in %TEMP% nach Launcher-Ende.

NEU IN V2 BETA (5 Punkte):
1. Verfolger-/Heck-Kamera dreht sich im uneingeschraenkten
   Modus (volle Kontrolle, Taste K) NICHT mehr mit: Sie bleibt
   welt-aufrecht, der Kurs ist geglaettet und ratenbegrenzt und
   friert in Rueckenlage, auf der Loop-Oberseite und bei Nase
   senkrecht ein. Der Horizont bleibt ruhig, das Flugzeug rollt
   sichtbar im Bild. Cockpit- und die neue Fluegel-Kamera
   (Taste C durchschalten: Verfolger/Cockpit/Fluegel/Turm/Bug/Heck)
   rollen dagegen echt mit.
2. Tempo-Zoom, sanft interpoliert: langsam Abstand 46 /
   FOV 62 Grad, ab ca. 340 m/s Abstand 32 / FOV 51 Grad,
   Hyperschall Abstand 30 / FOV 49 Grad. Die 46 ist der
   Referenz-Abstand und wird pro Flugzeug groessenskaliert
   (Jumbo bleibt weiter weg als ein Kampfjet, Mindestabstand
   gegen Clipping) - das Flugzeug bleibt gross und zentriert,
   kein Kamera-Wackeln/Pumpen bei Tempo. Mausrad-Zoom bleibt
   als Basis-Abstand erhalten.
3. Stall und Traegheit schaltbar: Menue (STALL/TRAEGHEIT)
   oder Tasten J (Stall) und T (Traegheit), pro Instanz
   gespeichert, Standard beides AN. Stall AUS = kein
   Auftriebsverlust/Absacken und keine Stall-Warnungen.
   Traegheit AUS = ca. 4x direktere Reaktion und Schub-Spool
   fast sofort, eine Anti-Zitter-Restglättung bleibt.
4. In der Luft stehen / Cobra / Tailslide im
   uneingeschraenkten Modus: echte Geschwindigkeits-Vektor-
   Physik, Schub entlang der Nase gegen die Schwerkraft.
   Jets hovern bei Vollschub (Nase hoch, Tempo ~0, mit etwas
   weniger Schub exakt halten), Propeller und Halbschub
   sinken ehrlich. Bei ~0 Tempo steuert der Schubvektor
   (Pitch/Roll/Gier gehen weiter), im Hover gibt es keinen
   Stall. Cobra: schnell anfliegen, S hart ziehen, Nase hoch
   halten (Tempo blutet durch Anstellwinkel-Widerstand),
   dann W druecken. Tailslide: Nase hoch, Schub weg, das
   Flugzeug rutscht rueckwaerts. Hammerhead: senkrecht hoch,
   oben fast stehen, Nase kippt in Gegenrichtung herunter.
5. Tricks + Punkte, dezent als kleine Zeile unten rechts im
   HUD (kein Effekt-Overlay, Punkte werden gespeichert):
   Looping +50, Barrel Roll +50, Knife-Edge +40 (Fluegel
   senkrecht halten), Rueckenflug +40 (halten), Cobra +80,
   Tailslide +80, Hammerhead +90. Tricks zaehlen in der Luft
   mit voller Kontrolle (K).

NEU 19.12.2026: WASSERPHYSIK + REALISMUS
---------------------------------------
- Echte Mehrpunkt-Wasserphysik: 4-6 Auftriebspunkte (Bug/Heck/
  links/rechts, beim Wasserflugzeug an beiden Schwimmern) tasten
  je ihre Wellenhoehe ab. Eintauchtiefe = Auftrieb pro Punkt,
  daraus echtes Schaukeln in Pitch/Roll, Eintauchen und Aufsetzen
  auf der Stufe beim Gleiten (Planing). Wellenformel in Physik,
  DirectX- und OpenGL-Shader identisch.
- Wasserwiderstand mit Verdrangungs-Huegel (Hump): erst schiebt
  man eine Bugwelle vor sich her, dann bricht man auf die Stufe
  durch und es wird leicht. Spritzer pro Punkt, Bugwelle und
  V-Kielwasser nach Eintauchung + Tempo, langsame Stroemungs-/
  Wind-Drift, Nase dreht sich im Stand in den Wind, Wasserruder
  + Propwash-Lenkung bei wenig Tempo. Schwerer Schaden =
  Schlagseite + Sinken, Notwasserungs-Rumpf flutet langsam.
  Wasserstart loest sich weich, danach tropft es vom Rumpf.
- Wind mit Boeen (Wetter-abhaengig, Jetstream um 10,5 km):
  Seitenwind versetzt in der Luft, Boeen-Turbulenz tief unten,
  Windsack an der Bahn zeigt denselben Wind. Segelboot schaukelt
  echt auf den Wellen.
- Fahrwerk-Federung (Einfedern beim Aufsetzen, Brems-Nicken,
  Holpern abseits der Bahn), Reifen-/Bremsrauch, Regen-/Schnee-
  Spray und Staub beim Rollen, Propwash/Abgas/Heli-Downwash.
- Kondensstreifen nur noch in kalter Hoehenluft (ca. 7-15 km,
  Schub-abhaengig), Bodeneffekt nach Spannweite, Schatten wandert
  mit der Sonne. Wasser-Shader: Schlick-Fresnel, Wellenkamm-
  Schaum, Untiefen-Farben, feiner Chop nah am Flugzeug (DX+GL
  gleich), nasser Uferstreifen, Tal-Nebel. Audio unveraendert.

RENDERER: DirectX 11, OpenGL oder Vulkan-Check
-----------------------------------
Du wolltest einen neueren Renderer wie Vulkan (Minecraft wechselt gerade
darauf). Ehrlich erklaert, warum diese Version DirectX 11 nutzt:

- Vulkan braucht fuer den Build normalerweise das Vulkan SDK (Header,
  Shader-Compiler fuer SPIR-V, Import-Libraries). Das ist auf deinem PC
  mit w64devkit nicht dabei - die .exe wuerde bei dir nicht bauen.
- DirectX 11 ist der moderne Windows-GPU-Renderer: Er ist in jedem
  Windows 10/11 eingebaut, laeuft hardwarebeschleunigt auf deiner
  Intel Iris Xe, und die Header/Libraries sind bei MinGW/w64devkit dabei.
  Die Shader werden zur Laufzeit von Windows selbst kompiliert
  (d3dcompiler_47.dll ist Teil von Windows) - keine Downloads noetig.
- OpenGL ist jetzt als optionaler Kompatibilitaets-Renderer im
  Launcher waehlbar (echtes OpenGL ueber opengl32, gleiche Welt/HUD).
- Vulkan ist als "experimentell" waehlbar: Das Spiel prueft, ob
  vulkan-1.dll / ein Vulkan-Treiber da ist, und nutzt dann ehrlich
  den OpenGL-Fallback. Ein voller Vulkan-Renderer braucht das
  Vulkan SDK zum Bauen (Header + SPIR-V-Shader-Compiler), das bei
  w64devkit nicht dabei ist - kein Fake-Vulkan.

SO STARTEN:
1. Nur build_all.bat doppelt anklicken - baut Spiel + Launcher in einem.
   Der Compiler wird automatisch gefunden: w64devkit (C:\w64devkit,
   neben der .bat, im Benutzerordner/Downloads), g++ im PATH oder
   Visual Studio (MSVC) ueber vswhere - wie bei INsoftware. Es entsteht IN-Flight-PC.exe.
   Auf der Bau-VM war kein Windows-Cross-Compiler vorhanden, deshalb
   musst du build.bat einmal selbst ausfuehren.
2. IN-Flight-Launcher.exe starten: kleines Intro-Fenster mit
   Musik (Skip per Klick, M = stumm), dann Vollbild-Launcher
   (ESC = Fenster, Alt+Enter = Vollbild). Edition/Renderer/
   Shader/Multiplayer/Mods waehlen, SPIEL STARTEN klicken -
   oder IN-Flight-PC.exe direkt starten.
   Keine Installation noetig.

STEUERUNG:
  Shift             Gas geben (Schub hoch)
  Alt               Gas weg (Schub runter, Strg geht auch)
  TAB / Shift+TAB   Flugzeug wechseln (92 Flugzeuge!), Bild auf/ab =
                    10er-Sprung, 1-7 sind Favoriten (Airliner/Kampfjet/
                    Prop/Jumbo/Heli/Stealth-Bomber/Mach-Jet).
                    Im Menue: KATEGORIE (Linie/Kampf/Prop/Heli/Wasser/
                    Segler/Cargo), Buchstabe = Suche nach Anfangs-
                    buchstaben, z. B. "33/92 STEALTH-BOMBER".
  U                 Welt wechseln: klassisch <-> unendlich
                    (startet sicher am gewaehlten Startort neu).
                    Geht auch im Menue (WELT) und im Launcher.
  Startorte/Maps im Menue (17): Bahn 09, Anflug, Stadt, Berge,
                    See (Wasser), Stratosphaere, Unendlich (fern) und
                    10 NEUE Maps mit eigenem Terrain + Farben: Alpen,
                    Kueste, Wueste (Duenen/Kakteen), Grossstadt
                    (Haeuser-Meer), Tropeninsel (Palmen), Schnee/Nord
                    (nachts Polarlicht!), Canyon (tief durchfliegen),
                    Fjord (Wasserstrasse), Vulkan (Lava-Krater + Rauch),
                    Savanne (Akazien). Bahn 09 bleibt in jeder Map
                    flach und landbar. Wasserflugzeuge koennen auf
                    See/Tropen starten/landen, andere notwassern.
  S / Pfeil runter  Nase hoch (umgekehrte Steuerung wie echtes Flugzeug)
  W / Pfeil hoch    Nase runter
  A/D               Rollen / Kurve
  Q/E               Seitenruder (am Boden lenken)
  F                 Klappen, G Fahrwerk (nur Luft),
  B                 Bremse am Boden / Luftbremse in der Luft
                    (wichtig: Mach-Jet von Mach 10 abbremsen!)
  K                 VOLLE KONTROLLE an/aus (auch im Menue):
                    keine Pitch/Roll-Grenzen - Loopings,
                    Rueckenflug, Messerflug, senkrechter
                    Sturzflug. Wird pro Instanz gespeichert.
                    Ausschalten richtet das Flugzeug sanft aus.
  C                 Kamera: Verfolger / Cockpit / Fluegel / Turm / Bug / Heck
  J                 Stall an/aus (auch im Menue, gespeichert,
                    Standard AN)
  T                 Traegheit an/aus (auch im Menue, gespeichert,
                    Standard AN; AUS = ca. 4x direkter)
  N                 Tag / Abend / Nacht (mit Sternen)
  O                 Shader wechseln (Standard/Realistisch/Ultra/
                    Bunt/Nacht-Neon/Eco, auch Menue + Launcher)
  L                 Multiplayer LAN an/aus (Raumcode aus Launcher/
                    Einstellungen, Standard 808)
  F5-F8             Multiplayer-Kurz-Chat (HALLO!/FOLGE MIR!/
                    LANDUNG!/LOL 808!)
  F11               Vollbild an/aus
  Maus gedrueckt    Kamera umsehen, Mausrad = Zoom
  R                 Neustart, ESC = Beenden

HUD (gross und lesbar direkt im Spiel):
- Links oben: SPEED (kt), HOEHE (ft), KURS (Grad), STEIGEN (ft/min),
  MACH (mit "STRATO" in der Stratosphaere) und Schub-Balken.
- Rechts oben: Flugzeug, Welt (klassisch/unendlich), Fahrwerk,
  Klappen, Bremse, Kamera, Zustand, Schaden.
- Mitte: kuenstlicher Horizont + Flugweg-Marker.
- Warnungen als rotes Banner mit Text (STALL, SINK RATE - PULL UP,
  TOO LOW - GEAR, BANK ANGLE, OVERSPEED, HITZE! STEIGEN!), Nachrichten
  Steuerungs-Hilfe als Leiste ganz unten.

TIPPS:
- NEU VOLLE KONTROLLE (Taste K oder Menue, pro Instanz gespeichert
  in instanzen/<name>/inflight-settings.txt): Die Lage wird als
  Quaternion gerechnet, es gibt KEINE Pitch/Roll-Grenzen mehr.
  S ziehen = Looping, A/D durchrollen = Rolle/Rueckenflug,
  90 Grad = Messerflug (sinkt etwas), W druecken = Sturzflug bis
  senkrecht runter, Schwerkraft beschleunigt dich, S ziehen =
  abfangen (kostet Tempo). Q/E dreht um die Hochachse. Die Verfolger-Kamera dreht sich
  dabei NICHT mit (V2 Beta, siehe oben): welt-aufrecht, Kurs
  friert in Rueckenlage/Loop-Oberseite ein, das Flugzeug rollt
  sichtbar im Bild; Cockpit/Fluegel rollen echt mit.
  K wieder druecken = Flugzeug richtet sich sanft selbst aus (kein
  Sprung), dann gilt wieder die normale Steuerung. Am Boden und
  bei Helis bleibt die Steuerung begrenzt wie gewohnt. Ruecken-
  /Messer-Landung ist ein Crash, also vorher ausrichten!
- NEU Sturzflug auch ohne volle Kontrolle besser: Nase geht bis
  ca. -68 Grad runter, Druecken wirkt staerker, Schwerkraft
  beschleunigt mehr, die Sinkrate folgt direkter und Abfangen
  (S ziehen) hat mehr Auftrieb/Autoritaet, kostet aber Tempo.
  Warnung "STURZFLUG - ABFANGEN!" kommt, wenn die Hoehe zum
  Abfangen knapp wird; B ist im Sturzflug eine staerkere
  Luftbremse.
- Start: Shift bis 100% Schub, bei ca. 110 kt S druecken zum Abheben.
  Mit Alt nimmst du das Gas wieder weg.
- Verfolgerkamera: Das Flugzeug dreht jetzt sichtbar in die richtige
  Richtung (frueher spiegelte das Modell die Nase, es sah falsch herum
  aus). Die Kamera folgt dem Kurs geglaettet und ratenbegrenzt,
  bleibt im uneingeschraenkten Modus welt-aufrecht (klassisch
  bankt sie leicht mit) und zoomt bei Tempo sanft heran
  (V2 Beta: 46/62 Grad langsam, 32/51 ab ca. 340 m/s,
  30/49 Hyperschall, groessenskaliert). Maus gedrueckt =
  umsehen, 0 = Mitte.
- NEU Steuerung/Kamera geglaettet (18.12. abends): Eingaben und
  Drehungen laufen ueber kritisch gedaempfte Federn (kein Ruck beim
  Antippen/Loslassen, kein Nachschwingen, gleich bei jeder Bildrate,
  Frame-Drops machen keinen Sprung mehr). Kurven sind koordiniert
  (Bank + Seitenruder, schnell = weiterer Bogen). Shift/Alt-Schub
  bleibt, die Schub-Rate startet/stoppt nur weicher. Die Verfolger-
  kamera ist jetzt komplett gefedert (Kurs, Abstand, Augen-/Blick-
  hoehe, Bank, FOV): Wackeln bei hoher Geschwindigkeit wird stark
  gedeckelt, das Flugzeug bleibt zentriert, echtes Steigen/Kurven
  folgt die Kamera ohne Lag.
- Wasser: Auf dem See (Startort "SEE") mit Wasserflugzeug Shift geben,
  bei Tempo S ziehen. Notwasserung: langsam + flach aufsetzen, dann
  schwimmt das Flugzeug auf den Wellen (Spritzer + Kielwasser).
- Abheben (gefixt): Echter Auftrieb (waechst quadratisch mit dem
  Tempo), Rotation ab 45% Stall-Tempo, Auto-Rotation bei Vr -
  einfach Shift halten und jeder Jet (Kampfjet, Stealth-Bomber,
  Mach-Jet, neue Militaerjets) hebt von Bahn 09 ab; S ziehen geht
  natuerlich auch. Rollreibung sinkt, sobald der Fluegel traegt.
- Doppeldecker (gefixt): untere Flaeche am Rumpfbauch, obere ueber
  dem Rumpf (gestaffelt, laenger), Cabane-/N-Streben, Verspannung,
  offenes Cockpit, Propeller, keine Winglets. Concorde hat jetzt
  Delta-Fluegel und erreicht ihre Geschwindigkeit wirklich.
- 92 Flugzeuge (58 NEU): 13 Modell-Archetypen, 56 Lackierungen,
  eigene Werte/Groessen/Motoren. Kategorien: Linie/Jet 23 (u. a.
  Airliner NEO/MAX, Concorde 808, Solarjet, Doppeldecker-Jet),
  Kampf/Spezial 16 (F-808X, Marinejet, Bomber, Stealth-Bomber S,
  Mach-Jet S), Prop/Klein 18 (Sport, Rennflug, Buschflug), Heli 11
  (Schwerlast, Miniheli), Wasser 10 (Flugboot, See-Rettung),
  Segler 6 (Motorsegler), Cargo 8 (Militaertransport, Tanker).
- NEU Stealth-Bomber B-808 (Taste 6): Nurfluegler wie ein B-2, fast
  schwarz, kein Seitenleitwerk. Von unten sieht er aus wie fehlende
  Pixel: Die Unterseite ist ein Pixel-Muster aus Schwarz/Grau und
  hellen "Loch"-Pixeln, das die Silhouette zerreisst. Schnell
  (Mach ca. 2,4) und hoch (Stratosphaere geht), Kondensstreifen.
- NEU Mach-Jet X-8080 (Taste 7): schnellstes Flugzeug, Mach 9-10
  (2950 m/s = Mach 10,0 in der Stratosphaere). Nase, Fluegelkanten
  und Unterseite gluehen orange-weiss (Hitze-Gluehen), Dampf-Kegel
  bei Mach 1, Abgasstrahl mit Schock-Diamanten, Hitze-Funken.
  Wellen-/Hitze-Widerstand bremst ihn tief unten auf ca. Mach 3,
  Mach 9-10 geht nur in der Stratosphaere (ab ca. 14 km). Wer tief
  zu schnell wird, bekommt Hitze-Schaden (Warnung "HITZE! STEIGEN!")
  und Nase/Kanten gluehen - erst hoch steigen,
  dann Vollgas. Zum Landen frueh Gas weg + B (Luftbremse) + Klappen/
  Fahrwerk, sonst dauert das Abbremsen ewig. Start am besten vom
  Startort "Stratosphaere" oder von Bahn 09 steil hoch.
- NEU Stratosphaere (ab ca. 11 km Hoehe, Startort im Menue): Der
  Himmel wird dunkel bis fast schwarz, Sterne erscheinen auch am
  Tag, die Sonne wird kleiner/schaerfer. Und man sieht jetzt
  wirklich die Erde: eine echte 3D-Kugelkappe unter dir (kein
  2D-Bild) mit gekruemmtem Horizont, der mit der Hoehe graduell
  absinkt, hellblauem Atmosphaeren-Ring am Rand, Kontinenten,
  Ozeanen, Eis und einer Wolkenschicht darunter, die echt unter
  dir durchziehen. NEU schaerfer: fast doppelt so viele Segmente,
  feineres Noise (schaerfere Kuesten, Strukturen, Wolken-Details,
  Sonnen-Glitzer auf dem Ozean) - und gecacht, die Kappe wird nur
  bei Positions-/Hoehenwechsel neu gerechnet statt jeden Frame,
  also kein Lag durch die hoehere Aufloesung.
  Ab ca. 4,5 km blendet die Erde ein, in der
  Stratosphaere ist sie voll da - am besten vom Startort
  "Stratosphaere" oder mit Mach-Jet/Stealth hochsteigen und
  leicht nach unten schauen (Maus gedrueckt = umsehen). Die Luft ist duenn: weniger Auftrieb
  (Stall-Geschwindigkeit steigt), traege Steuerung, weniger Schub
  und Widerstand - darum geht Mach 10 nur dort oben. HUD zeigt
  jetzt auch den Luftdruck (1013 hPa Boden, ca. 189 hPa in 12 km),
  Warnung "DUENNE LUFT - TEMPO!" nahe am Stall. Alle Flugzeuge
  koennen in der Stratosphaere fliegen (Startort startet ueber der
  dortigen Stall-Geschwindigkeit). Helis tragen
  ueber ca. 6,5 km kaum noch (Rotor-Decke). Weiche Dienstgipfel-
  Decke ab ca. 30 km, damit niemand ins Weltall fliegt.
- NEU Unendlicher Modus (Launcher "Welt", Menue WELT oder Taste U):
  prozedurale Welt ohne Bloecke, die nie endet. Chunk-Streaming
  ohne Lag-Spikes: Chunks und Fern-Terrain werden jetzt in kleinen
  Zeilen-Scheiben pro Frame gebaut (nie ein ganzer Chunk auf
  einmal), das Budget passt sich der echten Frame-Zeit an (laeuft
  es langsam, wird weniger gebaut statt noch langsamer), ferne
  Chunks sind grober (LOD, bei sehr hohem Tempo noch grober und
  ohne Deko - wird beim Abbremsen fein nachgebaut), in Flug-
  richtung wird bis 6 km vorausgeladen (Prefetch) und jeder Chunk
  hat einen eigenen GPU-Buffer (Upload nur fuer geaenderte Chunks,
  keine Welt-Kopie beim Chunk-Wechsel, alter Chunk bleibt sichtbar
  bis der neue fertig ist). NEU noch weniger Lag bei Tempo: auch
  Terrain-Dreiecke, Stadt, Deko und Fern-Terrain sind in kleine
  Scheiben geschnitten, das Bau-Budget ist jetzt echte Zeit pro
  Frame (ca. 1-4 ms je nach Frame-Zeit statt nur Scheiben zaehlen),
  Prefetch folgt dem echten Flugweg (auch im Sturzflug/Looping),
  Deko wird beim Abbremsen nachgebaut OHNE den ganzen Chunk neu
  zu bauen, und GPU-Uploads haben ein Frame-Budget (Basis immer,
  Deko darf einen Frame warten statt Upload-Spike).
  5x5 Chunks a 3 km um dich + Fern-Terrain
  bis 26 km. Weiches Wert-Rauschen/fBm statt Block-Landschaft:
  Ozeane, Seen, Straende, Waelder, Huegel und Gebirge bis ca.
  1500 m mit Schnee, dazu prozedurale Staedte mit Strassenkreuz,
  Laternen und Haeusern mit Fenstern (nachts leuchten sie), Baeume
  und Wolken. Der Heimat-Flughafen mit Bahn 09/Stadt/See/Bergen
  bleibt in der Mitte wie immer, ab 9-15 km blendet es endlos
  weiter. Dieselbe Stelle sieht bei jedem Besuch gleich aus
  (deterministisch aus Koordinaten), es wird nichts gespeichert.
  Wasserphysik/Notwasserung geht auch im endlosen Ozean.
- Animationen: Steuerflaechen bewegen sich mit A/D, S/W, Q/E, Fahrwerk
  und Klappen fahren sichtbar, Fluegel biegen sich unter Last, Fans/
  Propeller/Rotor drehen, Strobe blitzt doppelt, Reifenrauch,
  Wirbelschleppen, fahrende Autos, Segelboot, Vogelschwarm, Windsack,
  drehendes Radar und laufende Anflug-Blitzlichter.
- NEU 12 Missionen (Menue MISSION): Stadt-/See-/Berg-/Vulkan-Ring
  (leuchtender Ring + Lichtsäule in der Welt), Hoehenflug 5000 m,
  Stratosphaere 12000 m, Mach 1, Wasserlandung, Bahn-Landung,
  Heli-Schweben, Ring-Tour (3 Ringe) und Nachtlandung. Ziel,
  Fortschritt/Entfernung und Belohnung stehen im HUD unten links;
  808-Coins werden gespeichert (inflight-settings.txt).
- NEU Winter/Weihnachten AN/AUS (Menue + Launcher, gespeichert):
  AN = Schnee-Landschaft, Weihnachtsbaum mit Kugeln/Stern,
  Geschenke, Schneemaenner, Lichterketten, Schneehauben auf
  Baeumen. AUS = davon ist nichts zu sehen, normale Landschaft.
  Standard ist AN. Der Winterwelt-Mod erzwingt Winter zusaetzlich.
- NEU Wetter (Menue + Launcher): Klar, Regen leicht, Schnee leicht,
  Nebel leicht. Bewusst NICHT uebertrieben: wenige Partikel in 3D
  + HUD, Sicht bleibt gut (Nebel max. 0.93 statt frueher 0.97).
  Bei leichtem Regen am Tag gibt es einen Regenbogen, in der
  Nord-Map nachts Polarlicht. Einstellungen (Winter, Wetter,
  Flugzeug, Map, Mission, Coins, Musik/Sound, Tageszeit, volle
  Kontrolle, Stall, Traegheit, Trick-Punkte) werden pro Instanz in
  instanzen/<name>/inflight-settings.txt gespeichert (Direktstart
  = Instanz "standard"; eine alte inflight-settings.txt neben der
  .exe wird einmalig als Rueckfall gelesen).
- Shader: ACES-Filmkurve, echte Wasser-Wellen (Geometrie + Physik
  gleich), Sonnen-Glitzer + Schaum-Flecken, Gelaende-Detail mit
  Fels-Schichten/Schnee-Glitzer, Rim-Licht an Kanten, Horizont-
  Band + schaerferer Sonnen-Glow (DirectX-HLSL und OpenGL-GLSL).
  Nebel/Sichtweite skalieren mit Hoehe und Welt (Stratosphaere und
  Endlos-Welt sehen viel weiter, Boden bleibt aus 30 km sichtbar).
- Landung: Klappen (F), Fahrwerk unten, Sinkrate unter ca. 1400 ft/min.
- Harte Landungen/Bauchlandungen geben Schaden, echte Crashs beenden den Flug.

TECHNIK:
- Eine einzige main.cpp, nur Windows-Systembibliotheken (d3d11, dxgi,
  d3dcompiler), HLSL-Shader mit Nebel, Himmelskuppel mit Sonne/Mond/
  Sternen, 3D-Terrain mit Bergen/Schnee/See/Wald/Stadt mit Fenstern,
  Flughafen mit Bahn 09/27, Lichtern, PAPI, Terminal mit Glasfront,
  Jetways, Tower, Hangars, Wolken, Tag/Abend/Nacht, Fenster-Resize
  und F11-Vollbild. Bugfix 18.12.2026: Matrix-Uebergabe an den Shader
  korrigiert (vorher nur blauer Himmel statt 3D-Welt).
- Endlos-Welt-Technik: deterministisches Hash-/Wert-Rauschen (fBm,
  Grat-Rauschen fuer Gebirge, Feuchtigkeits-Karte fuer Wald/Staedte,
  Stadt-Plateaus), 7x7-Chunk-Cache mit LOD-Ringen (nah voll,
  Ring 2 mittel, fern/Prefetch grob, Deko/Haeuser nur nah),
  Chunk-/Fern-Terrain-Bau in Zeilen-Scheiben mit adaptivem Budget
  nach Frame-Zeit (30-ms-Frames = 1 Scheibe, schnelle Frames =
  Eco 3 / Normal 4 / Ultra 6), Speed-LOD, Prefetch bis 6 km in
  Flugrichtung, eigene GPU-Buffer pro Chunk (Upload nur dirty).
  Per ASan/UBSan-Simulation gegen den echten Code geprueft:
  Eingabe-Feder bei 30/60/144 Hz gleich + kein Ueberschwingen,
  alle 81 Nicht-Heli-Flugzeuge heben von Bahn 09 ab (nur Shift),
  koordinierte Kurve, Kamera-Wackeln (40-Hz-Test: 4 m Input ->
  0,1 m Kamera), Mach-10-Chunk-Flug 60 s / 177 km mit Budget nie
  ueberschritten, Erd-Kappe in 14,5 km (Limb sinkt ab, Geometrie
  endlich, keine Kappe in 2,5 km), alle 17 Startorte, Mach-Jet
  erreicht Mach 10,0 in der Stratosphaere.
  Nach
  sehr, sehr langem Flug (tausende km) kann das Bild wegen
  Float-Praezision leicht zittern; Neustart (R) setzt zurueck.
  Auf der Bau-VM gibt es keinen Windows-Compiler: Syntax von
  main.cpp + launcher.cpp wurde mit Stub-Headern geprueft, Logik
  mit ASan/UBSan simuliert (alle 92 Flugzeuge bauen, alle 17 Maps,
  Winter/Wetter/Tag-Kombinationen, Endlos-Welt, Menue, Startlauf/
  Abheben, Shift/Alt-Schub, Wasserstart, Mach-Jet Mach 10,
  Missionen + Coins, Settings-Roundtrip, Vertex-Budgets Eco/
  Normal/Ultra; V2 Beta zusaetzlich: Hover Jet/Prop/Halbschub,
  Cobra/Tailslide/Hammerhead/Looping/Barrel Roll emergent,
  Knife-Edge/Rueckenflug als Logik-Test, Kamera welt-aufrecht
  im Loop/Rolle, Tempo-Zoom 62/51/49 Grad, Stall/Traegheit
  an/aus, Menue-Geometrie; 19.12. 2. Runde zusaetzlich:
  Shader-Parameter aller 6 Presets, Multiplayer-Paket
  Roundtrip + Validierung (NaN/Riesenwerte/Raum-Hash),
  Crash-Zonen (leicht/Bauch/Fluegel links+rechts/fatal/
  Akkumulation, Schub-/Roll-/Pitch-/Drag-Faktoren) und
  Deinstall-Pfad-Sicherheit (Root/Profil/Downloads/System/
  generischer Ordner abgelehnt, eigener Ordner erlaubt),
  alles ASan/UBSan) - der echte Build/Test laeuft mit
  build_all.bat bei dir (w64devkit oder MSVC). Ehrlich: kein
  Windows-Compile und kein echtes Spiel-Fenster auf der VM,
  Grafik/Feel erst auf deinem PC pruefbar. Keine Fake-Screenshots: Das
  Launcher-Bild ist eine gezeichnete Szene, kein echtes Spiel-
  Screenshot; echte Screenshots gibt es erst von deinem PC.

LAUNCHER, INSTANZEN, RENDERER, MODS
-----------------------------------
- build_all.bat baut Spiel + Launcher (IN-Flight-Launcher.exe).
- Launcher wie ein grosser Game-Launcher (Minecraft-Stil): erst
  kleines Intro-Fenster (Fortnite-Stil) mit 808-FORGE-Logo,
  IN-FLIGHT-Schriftzug, gelbem Splash-Text, Ladebalken und
  prozeduraler Musik (Klick/Taste ueberspringt, M = Musik an/aus),
  danach VOLLBILD-Launcher (ESC = Fenster, Alt+Enter/F11 =
  Vollbild umschalten), Liquid-Glass-
  Oberflaeche mit Start-Animation (Flugzeug steigt auf, Bahnlichter
  pulsieren, Wolken ziehen vorbei; beim Starten gibt es eine
  Startsequenz mit Phasen "Triebwerke starten / Checkliste /
  Abheben", Fortschrittsbalken und Speed-Linien). Doppelstart wird
  verhindert, solange das Spiel schon laeuft.
- Editionen wie bei Minecraft, oben in der Karte oder als klickbare
  Karten unten links waehlbar; jede Edition faerbt Launcher,
  Flugzeug und Himmel um und wird beim Start als Argument ans Spiel
  uebergeben:
  * IN-Flight V1 - Standard   (--edition=v1)
  * Kampfjet Edition          (--edition=kampfjet)
  * Classic Edition           (--edition=classic)
  * Ultra Edition             (--edition=ultra)
- Im Launcher auswaehlbar und pro Instanz gespeichert
  (instanzen/<name>/config.txt + mods.txt, wird wieder geladen):
  * Edition (siehe oben, steht als edition=... in der config.txt)
  * Instanz (eigene Einstellungen/Mods, "Neue Instanz" erstellt eine)
  * Renderer: DirectX 11 Hardware (empfohlen), DirectX 11 Eco
    (weniger Baeume/Wolken/Stadt fuer Iris Xe und Akku), OpenGL
    (Kompatibilitaet), Vulkan experimentell (Treiber-Check +
    OpenGL-Fallback, siehe oben) oder DirectX 11 WARP Software
    (Notfall, wenn die Grafikkarte zickt).
  * Fenster/Aufloesung: 1280x720, 1600x900, 1920x1080 oder Vollbild
  * Grafikpaket: standard oder ultra (mehr Details)
  * Welt: Klassisch (18 km) oder Unendlich (endlos prozedural),
    wird als --welt=klassisch/unendlich uebergeben und pro Instanz
    als welt=... in der config.txt gespeichert. Im Spiel jederzeit
    mit U oder im Menue (WELT) umschaltbar.
  * Winter/Weihnachten AN/AUS (--winter=an/aus, winter=... in der
    config.txt) und Wetter Klar/Regen leicht/Schnee leicht/Nebel
    leicht (--wetter=..., wetter=... in der config.txt).
  * Shader: Standard/Realistisch/Ultra/Bunt/Nacht-Neon/Eco
    (--shader=..., shader=... in der config.txt; im Spiel Menue
    SHADER oder Taste O, wirkt sofort).
  * Multiplayer: AUS / LAN / Direkt-IP + Dein Name + Raumcode +
    IP (--mp=..., --mp-raum=..., --mp-ip=..., --name=...;
    mp=/mp_raum=/mp_ip=/mp_name= in der config.txt). LAN braucht
    nur gleiches WLAN + gleichen Raumcode; Direkt-IP ueber
    Internet braucht UDP 7777 Portfreigabe beim Host.
  * Deinstallieren (roter Button): loescht nach 2x Bestaetigung
    nur den eigenen entpackten Ordner, uebergeordneter Ordner
    und ZIP daneben bleiben stehen (siehe oben).
  * Mods: anklicken = aktiv, Beschreibung steht unter der Liste,
    "Mods-Ordner" oeffnet den Ordner fuer eigene Mods.
- 13 Mods sind dabei und wirken alle im Spiel: Rotes Flugzeug,
  Nacht-Neon, 808-Blau, Gold-Flugzeug, Sonnenuntergang, Turbo-Schub,
  Arcade-Steuerung, Regenwetter, Winterwelt, Riesen-/Mini-Flugzeug,
  Wolkenmeer, Sternen-Nacht. Details in mods/MODDING.md.
- Absturz-Schutz: Safe-Mode startet immer in der klassischen Welt
  (kleinste/sicherste), danach kannst du im Menue auf unendlich
  schalten. Welt wird nur noch bei Aenderung zur GPU geladen
  (weniger Treiber-Last), minimiert wird nicht gerendert, Physik in
  kleinen Schritten, Resize/Present-Fehler bauen den Renderer neu
  auf statt abzustuerzen, Fallback-Kette Hardware -> WARP bzw.
  OpenGL -> WARP. Das Spiel schreibt inflight-log.txt; bei einem
  Absturz entsteht crashlog.txt und der naechste Start laeuft
  automatisch im Safe-Mode (Stufe 1: WARP + Eco, Stufe 2 falls auch
  das abstuerzt: OpenGL + Eco + kleines Fenster). Der Launcher zeigt
  den Absturz-Code an. Crash-Fix 18.12.2026: Access Violation kurz
  nach dem Start behoben/abgesichert (Tiefenpuffer exakt Backbuffer-
  Groesse, kein Start-Resize, COM-State sauber loesen, kleinere
  GPU-Buffer, erster Frame vor dem Safe-Mode-Dialog). inflight-log.txt
  zeigt jetzt jeden Schritt der ersten Frames und crashlog.txt das
  Modul + Offset + Zugriffsart. Falls es klemmt: beide Dateien
  schicken und Renderer WARP oder OpenGL testen.
- Launcher-Bild links sieht aus wie ein Gameplay-Screenshot
  (Verfolgerkamera ueber Bahn 09 mit Terminal, Stadt, See, HUD).

NEU 19.12.2026:
- Dynamische Wasserphysik: Wellen reagieren auf Flugzeug/Heli/Boot,
  Kielwasser und Bugwelle breiten sich aus und wirken auf den Auftrieb,
  Ufer-Reflexion, Wind-/Wetter-Wellen (GTA-Naeherung, kein 1:1).
- Hochwertigere prozedurale Texturen (Terrain/Wasser/Flugzeug/Stadt),
  Standard nicht mehr uebertrieben bunt (Shader BUNT bleibt waehlbar).
- Heli: Shift = Collective/Rotor schneller = steigen,
  Alt = Collective/Rotor langsamer = sinken, Hover-Marke im HUD.
- Launcher UPDATE (ZIP): neue ZIP auswaehlen, sie wird geprueft,
  automatisch entpackt, alte Dateien ersetzt (Einstellungen/Mods bleiben),
  build_all.bat laeuft automatisch, bei Fehler Rollback.
  Protokoll: update-log.txt im Spielordner.
