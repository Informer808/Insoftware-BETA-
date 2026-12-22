// IN-Flight PC - Informer808 Flugsimulator fuer Windows
// Renderer: DirectX 11 (Standard), OpenGL (Kompatibilitaet) oder
// Vulkan-Check mit OpenGL-Fallback (echtes Vulkan braucht das SDK).
// Shader werden zur Laufzeit mit D3DCompile (System-DLL) kompiliert.
// Bauen: build_all.bat ausfuehren -> IN-Flight-PC.exe + Launcher
//
// Grafik-Update 22.12.2026 (Build 22.12.1): Vertex-Layout mit
// echten Normalen + Material (Roughness/Metalness), EIN Shader-
// Kern fuer HLSL + GLSL (PBR-GGX, Hemisphaerenlicht, AO-Anmutung,
// Wolkenschatten, Luftperspektive, ACES + Dithering), 4x MSAA
// (DirectX, Eco/WARP 1x, Fallback ohne MSAA), glatte Ruempfe
// (Catmull-Rom-Sektionen, 28 Segmente) + Triebwerke (24 Segmente,
// Einlass-Lippe/Auslass), Terrain/Wasser mit glatten Normalen,
// Puff-Wolken statt Boxen, feinerer Himmel + Mond-Krater, Erde
// mit Terminator + Stadtlichtern. Ehrlich: prozedural, keine
// Fotogrammetrie - aber maximal, was Iris Xe fluessig kann.

// Crash-Fix 18.12.2026 (Access Violation ~1s nach "Renderer aktiv"):
// Signed-Overflow-UB im Terrain-Hash entfernt, Tiefenpuffer/Viewport
// exakt auf die echte Backbuffer-Groesse, kein ueberfluessiges
// ResizeBuffers beim Start, ClearState vor jedem COM-Release,
// kleinere dynamische Vertex-Buffer, Map-Zeiger geprueft, erster
// Frame VOR dem Safe-Mode-Dialog, Schritt-Log fuer die ersten Frames
// und Crashlog mit Modul+Offset+Zugriffsart. Safe-Mode eskaliert:
// 1. Crash -> WARP, 2. Crash -> OpenGL+Eco+kleines Fenster.
//
// WICHTIG (Bugfix 18.12.2026): Die MVP-Matrix wird als vier explizite
// Zeilen (float4) an den Shader uebergeben und dort per dot() angewendet.
// Frueher wurde eine float4x4 in falscher Reihenfolge/Transposition
// uebergeben (mul(p, view*proj) statt proj*view*p) - die komplette
// 3D-Welt landete hinter der Kamera und man sah nur blauen Himmel.
//
// Steuerung:
//   S/Pfeil runter = Nase hoch (umgekehrt, wie echtes Flugzeug), W = Nase runter
//   A/D Rollen, Q/E Seitenruder, Shift = Schub geben, Alt = Schub weg
//   (Strg geht auch), F Klappen, G Fahrwerk,
//   B Bremse, C Kamera, 0 Kamera-Mitte, N Tag/Abend/Nacht, F11 Vollbild,
//   K = VOLLE KONTROLLE an/aus (Looping/Rueckenflug, Menue auch),
//   R Neustart, TAB/Shift+TAB oder Bild auf/ab: 92 Flugzeuge wechseln
//   (im Menue: Kategorie waehlen, Bild auf/ab = 10er-Sprung,
//   Buchstabe = Suche nach Anfangsbuchstaben)
//   (1-7 = Favoriten, 6 = Stealth-Bomber, 7 = Mach-Jet), U = Welt
//   klassisch/unendlich wechseln, B = Bremse/Luftbremse, ESC/P Menue,
//   M Ton stumm, Maus gedrueckt = umsehen, Mausrad = Zoom.
//   J = Stall an/aus, T = Traegheit an/aus (auch im Menue,
//   gespeichert, Standard beides AN), C = Verfolger/Cockpit/
//   Fluegel/Turm.
// IN-Flight V2 Beta (18.12.2026, HTML-Stand portiert):
// 1) Verfolger/Heck dreht im uneingeschraenkten Modus NICHT mit:
//    welt-aufrecht, Kurs geglaettet + ratenbegrenzt, friert in
//    Rueckenlage/Loop-Oberseite/Nase-senkrecht ein, Horizont
//    ruhig, Flugzeug rollt sichtbar im Bild. Cockpit + Fluegel
//    rollen echt mit.
// 2) Tempo-Zoom sanft: langsam Abstand 46/FOV 62 Grad (46 =
//    Referenz, pro Flugzeug groessenskaliert, kein Clipping),
//    ab ~340 m/s 32/51 Grad, Hyperschall 30/49 Grad.
// 3) Stall + Traegheit schaltbar (Menue + J/T, gespeichert,
//    Standard AN). Stall aus = kein Auftriebsverlust/Absacken,
//    keine Stall-Warnungen. Traegheit aus = ca. 4x direkter,
//    Schub-Spool fast sofort, Anti-Zitter-Restglättung bleibt.
// 4) In der Luft stehen/Cobra/Tailslide (volle Kontrolle):
//    echte Geschwindigkeits-Vektor-Physik, Schub entlang Nase
//    gegen Schwerkraft (9,81), Jets hovern bei Vollschub,
//    Prop/Halbschub sinken ehrlich, Schubvektor-Steuerung bei
//    ~0 Tempo, kein Stall im Hover.
// 5) Tricks + Punkte dezent im HUD: Looping +50, Barrel Roll
//    +50, Knife-Edge +40, Rueckenflug +40, Cobra +80,
//    Tailslide +80, Hammerhead +90 (Punkte gespeichert).
// Neu 18.12.2026 (4. Runde): Unendlicher Modus (prozedurale Welt ohne
// Bloecke: Chunk-Streaming mit Wert-Rauschen/fBm, Ozeane, Berge,
// Staedte mit Strassen, Waelder - Heimat-Flughafen bleibt in der
// Mitte), Stratosphaere (ab ca. 11 km dunkler Himmel + Sterne auch
// am Tag, duenne Luft = weniger Auftrieb/Steuerung/Schub, eigene
// Nebel-/Sichtweiten-Skalierung), Stealth-Bomber B-808 (Nurfluegler,
// Unterseite wie fehlende Pixel, schnell + hoch) und Mach-Jet X-8080
// (Mach 9-10 in der Stratosphaere, Hitze-Gluehen an Nase/Kanten,
// unter Mach 4,5 in tiefer Luft gibt es Hitze-Schaden). Auswahl im
// Menue (WELT), per Taste U, im Launcher oder --welt=unendlich.
// Neu 18.12.2026 (8. Runde): VOLLE KONTROLLE (Menue + Taste K,
// gespeichert pro Instanz): Quaternionen-Lage ohne Pitch/Roll-
// Limits - Loopings, Rueckenflug, Messerflug, Sturzflug senkrecht,
// kein Gimbal-Sprung/NaN (normiert + Finite-Check), Vektor-Physik
// (Flugweg folgt der Nase ueber Auftrieb, Schwerkraft beschleunigt
// im Sturzflug), Kamera bankt mit. Ausschalten richtet das
// Flugzeug sanft aus statt zu springen. Dazu: Chunk-Bau in noch
// feineren Scheiben (Terrain/Stadt/Deko/Fern) mit echtem Zeit-
// Budget pro Frame, Deko-Nachbau ohne Basis-Neubau, GPU-Upload-
// Budget (nur geaenderte Buffer, Deko darf einen Frame warten),
// Erde aus der Stratosphaere deutlich schaerfer (mehr Segmente/
// Noise-Oktaven, feine Kuesten/Wolken, gecacht statt pro Frame
// neu gerechnet) und besserer Sink-/Sturzflug auch ohne volle
// Kontrolle (steiler, schnelleres Abfangen, STURZFLUG-Warnung
// mit Abfang-Hoehe). Shift = Gas, Alt = Gas weg bleibt.
// Neu 18.12.2026 (7. Runde, Manuels Feedback 19:08): Steuerung
// geglaettet (kritisch gedaempfte Eingabe-/Drehgeschwindigkeits-
// Federn, dt-unabhaengig, koordinierte Kurven, Frame-Drops werden
// gedeckelt statt als Sprung simuliert), Chunk-Lag weiter runter
// (Chunk-/Fern-Terrain-Bau in Zeilen-Scheiben pro Frame, adaptives
// Budget nach echter Frame-Zeit, Speed-LOD/Prefetch, Upload nur
// fuer geaenderte Buffer, kein Welt-Kopie), Stratosphaere zeigt die
// Erde als echte 3D-Kugelkappe (gekrummter Horizont, Atmosphaeren-
// Ring, Kontinente/Ozeane/Wolken darunter, Sterne, dunkler Himmel)
// und Verfolgerkamera kritisch gedaempft (Kurs/Abstand/Blick/Bank/
// FOV als Federn, Wackeln bei Tempo gedeckelt, Flugzeug zentriert).
// Neu 18.12.2026 (6. Runde): Lag-Fix Endlos-Welt (Chunk-Streaming
// zeitgeschnitten mit Frame-Budget, LOD-Ringe, Prefetch in
// Flugrichtung, eigene GPU-Buffer pro Chunk - Upload nur fuer
// geaenderte Chunks, keine Welt-Kopie pro Chunk-Wechsel), alle Jets
// heben von der Bahn ab (echter Auftrieb ~ (v/Stall)^2, Rotation ab
// 45% Stall, Auto-Rotation bei Vr, Rollreibung sinkt mit Auftrieb),
// Stratosphaere fuer alle (Luftdruck-Anzeige, duenne Luft senkt
// Schub/Auftrieb, Stall steigt, Wellen-/Hitze-Widerstand macht
// Mach 9-10 nur oben moeglich, Hitze-Gluehen an Nase/Kanten) und
// Doppeldecker korrekt (untere Flaeche am Rumpfbauch, obere ueber
// dem Rumpf mit Staffelung, Cabane-/N-Streben, Verspannung, Prop).
// Neu 18.12.2026 (5. Runde): 58 weitere Flugzeuge (92 gesamt,
// 13 Archetypen, Kategorien + Suche im Menue), 10 neue Maps/
// Startorte (Alpen, Kueste, Wueste, Grossstadt, Tropeninsel,
// Schnee/Nord mit Polarlicht, Canyon, Fjord, Vulkan, Savanne;
// 17 Startorte gesamt), 12 Missionen mit Zielen/Ringen und
// 808-Coin-Belohnung (HUD + gespeichert), Winter-/Weihnachts-
// Update an-/ausschaltbar (Menue + Launcher, gespeichert, Deko
// verschwindet wenn aus), leichtes Wetter (Regen/Schnee/Nebel,
// bewusst NICHT uebertrieben: gute Sicht, wenige Partikel) und
// bessere Shader (Rim-Licht, Fels-Schichten, Schnee-Glitzer,
// Wasser-Schaum, Horizont-Band, Regenbogen/Polarlicht).
//   Im Menue: Pfeile/W/S waehlen, A/D oder Links/Rechts Wert aendern,
//   Enter bestaetigen, Maus klicken geht auch.
//
// Neu 18.12.2026 (2. Runde): Shader mit Licht aus Flaechen-Normalen
// (ddx/ddy, kein Vertex-Layout-Wechsel), Wasser-Glanz mit Wellen,
// Hoehen-/Sonnen-Nebel, Tonemapping-artige Schulter + Vignette -
// in DirectX-HLSL und als GLSL fuer OpenGL (mit Fixed-Function-
// Fallback, falls der Treiber das Programm ablehnt). 5 Flugzeuge
// (Airliner, Kampfjet, Prop, Jumbo, Heli mit eigenem Flugverhalten),
// Haupt-/Pause-Menue, prozedurale Musik + Triebwerk/Wind/Warnton
// ueber winmm (keine Dateien, alles synthetisiert), Kamera-Fixes
// (Cockpit folgt Pitch/Roll, Verfolger geglaettet + zentriert,
// eine gemeinsame Kamera-Funktion fuer beide Renderer) und
// --edition=v1|kampfjet|classic|ultra vom Launcher.
//
// Neu 18.12.2026 (3. Runde): Verfolgerkamera wirklich gefixt - die
// Flugzeug-Transformation spiegelte die Nase in X (beim Kurven zeigte
// das Modell optisch in die falsche Richtung, obwohl es richtig flog).
// Jetzt echte Drehung (Nase = Flugrichtung, rechter Fluegel = rechts),
// Kamera folgt dem Kurs geglaettet statt der Position (kein Wegdriften
// aus der Bildmitte), leichtes Mitbanking + Tempo-FOV + Start-Schwenk.
// Dazu 32 Flugzeuge (11 Modell-Archetypen, eigene Lackierungen/Werte),
// Wasserphysik (Auftrieb/Wellen/Planing/Spritzer, Wasserflugzeug kann
// auf dem See starten, Notwasserung statt Boden-Crash), bessere Shader
// (ACES-Tonemapping, mehrschichtige Wasser-Wellen mit Vertex-Wellen,
// Gelaende-Detail/Schnee/Fels im Shader, Sonnen-Glitzer) und Animationen
// (Steuerflaechen, Fahrwerk/Klappen fahren sichtbar, Fluegel-Flex,
// Fan-Drehung, Strobe, Partikel: Spritzer/Rauch/Wirbelschleppen,
// fahrende Autos, Boot, Voegel, Windsack, Radar). Shift = Gas geben,
// Alt = Gas weg (WM_SYSKEYDOWN wird abgefangen, kein Windows-Menue).
//
// Neu 19.12.2026 (Wasserphysik + Realismus): Echte Mehrpunkt-
// Wasserphysik statt Sinus-Deko: 4-6 Auftriebspunkte (Bug/Heck/
// links/rechts, beim Wasserflugzeug an den beiden Schwimmern)
// tasten je ihre eigene Wellenhoehe ab, Eintauchtiefe bestimmt
// den Auftrieb pro Punkt (gesaettigt wie verdrangtes Volumen),
// Daempfung gegen die echte Wellen-Bewegung (analytische Ableitung
// der Wellenformel). Daraus entstehen Schaukeln in Pitch/Roll,
// Bug-/Heck-Eintauchen und Aufsetzen auf der Stufe (Planing-Lift
// traegt mit Tempo, Rumpf steigt aus dem Wasser). Wasserwiderstand
// linear + quadratisch mit Verdrangungs-Huegel (Hump) vor dem
// Gleiten - erst schiebt man Wasser vor sich her, dann bricht man
// auf die Stufe durch und es wird leicht. Spritzer/Bugwelle/
// Kielwasser (V-Wake) haengen an Eintauchung + Tempo pro Punkt,
// dazu langsame Stroemungs-/Wind-Drift, Weathervaning im Stand,
// Wasserruder + Propwash-Lenkung bei wenig Tempo, Schlagseite +
// Sinken bei schwerem Schaden (Notwasserungs-Rumpf flutet langsam),
// Wasserstart mit Tropf-Spray nach dem Abheben. Wellenformel in
// Physik, HLSL- und GLSL-Vertex-Shader identisch (mit langsamer
// Duenung als 4. Komponente). Realismus dazu: Wind mit Boeen
// (Wetter-abhaengig, Jetstream in der Hoehe) driftet das Flugzeug
// in der Luft, Boeen-Turbulenz tief unten, Windsack zeigt denselben
// Wind; Fahrwerk-Federung (Aufsetz-Einfedern, Brems-Nicken,
// Roll-Bumps abseits der Bahn), Reifen-/Bremsrauch + Nass-/Schnee-
// Spray beim Rollen, Propwash/Abgas/Heli-Downwash als Partikel,
// Kondensstreifen nur in kalter Hoehenluft (Band + Schub, unten
// keine), Bodeneffekt spannenweiten-abhaengig, Schatten wandert
// mit der Sonne, Wasser-Shader mit Schlick-Fresnel, Wellenkamm-
// Schaum, Tiefen-Farbverlauf und zweiter Glitzer-Lobe (DX+GL
// gleich), nasser Uferstreifen + Hoehennebel im Terrain-Shader.
// Kein Audio-/Pegel-Change, keine neuen Abhaengigkeiten.
// Neu 19.12.2026 (3. Runde): Flugzeugauswahl mit Bild-Vorschau
// (Silhouette pro Typ + 5 Miniaturen + Werte-Balken im Menue),
// feineres dynamisches Wellen-Gitter (97x97, 6-m-Zellen) + Kelvin-
// V-Kielwasser + 5. Ambient-Komponente, Silhouetten-Schatten mit
// weicher Penumbra statt Rechteck, Shader mit Wolkenschatten/
// Wrap-Licht/GGX-Glanz, glattere Modelle (14-eckiger Rumpf,
// Antennen/Pitot/APU/Panel-Details), klarere Einstellungen
// (Gruppen-Punkte + Erklaerzeile pro Zeile), Kameras gefixt
// (Cockpit-Auge pro Typ, Fluegel mit Skalierung, neu Bug/Heck,
// C wechselt 6 Kameras) und hochwertiges Cockpit-Panel mit
// PFD/ND/EICAS, beweglichem Steuerhorn + Gashebel, Warnlichtern.
// Neu 19.12.2026 (2. Runde): Buntere prozedurale Texturen/Farben
// (Terrain-Biome, Stadt, Bahn, Flugzeug-Panel-Linien/Fenster im
// Shader), tiefblaues Wasser (Fresnel/Glitzer/Schaum/Tiefe),
// Shader-Presets Standard/Realistisch/Ultra/Bunt/Nacht-Neon/Eco
// (Launcher + Menue + Taste O, pro Instanz gespeichert, wirken in
// HLSL UND GLSL), LAN-/Direkt-IP-Multiplayer per UDP 7777 ohne
// Server/Konto (Raumcode, Namen, Kurz-Chat F5-F8, Taste L = LAN)
// und BeamNG-nahe Crash-Physik (Schadenszonen, Dellen/Verformung,
// abgerissene Fluegel/Triebwerk/Leitwerk als Truemmer, Funken/
// Rauch/Feuer, Fahrwerk-Kollaps, Flugverhalten aendert sich,
// Reparatur im Menue / R Neustart). Ehrlich: Internet-Multiplayer
// braucht Portfreigabe UDP 7777 beim Host, kein Matchmaking.
// Neu 19.12.2026 (3. Runde): Dynamische Wasserphysik (GTA-
// Naeherung): Ambient-Wellen als wind-/wetterabhaengige Gerstner-/
// Stokes-Komponenten (Dispersion omega=sqrt(g*k), spitze Kaemme,
// flache Taeler, horizontale Gerstner-Verschiebung im Nahfeld) PLUS
// ein echtes dynamisches Wellen-Gitter (Wellengleichung, 65x65,
// 9-m-Zellen um das Flugzeug): Kielwasser/Bugwelle/Verdrangung von
// Flugzeug + Segelboot, Eintauch-Impuls, Heli-Downwash und Regen
// speisen als Quellen ein, Wellen breiten sich aus, reflektieren
// am Ufer (Neumann-Rand an Landzellen), werden im Flachwasser
// langsamer/staerker gedaempft (Shoaling) und wirken ueber
// waterY/waterSlope/waterVelY direkt auf den Mehrpunkt-Auftrieb.
// Nahfeld-Wasser wird pro Frame als Gitter mit exakt dieser Hoehe
// gebaut (Alpha 0.87), Fernwasser nutzt dieselbe Ambient-Formel im
// HLSL-/GLSL-Vertex-Shader (Alpha 0.86, Wind/Wetter als Uniforms).
// Texturen hochwertiger statt bunter (Bunt zurueckgenommen, Winter
// bleibt): mehrschichtiges prozedurales Detail in beiden Shadern
// (Terrain-Bump/Gras/Erde/Fels, Wasser-Normalen/Schaum/SSS,
// Flugzeug-Panel/Nieten, Stadt-Fenster/Daecher/Strassen, Asphalt-
// Korn/Risse), Farben entsaettigt, BUNT-Preset bleibt opt-in.
// Heli: Shift = Collective hoch (Rotor schneller = steigen),
// Alt = Collective runter (Rotor langsamer = sinken), Hover-Punkt
// bei 52% Collective (sinkt mit Fahrt = Translational Lift,
// steigt in duenner Luft), Rotor-Drehzahl als eigener Zustand:
// sichtbar (integrierter Rotorwinkel + Scheibe), hoerbar
// (Blade-Pass-Frequenz/Tiefe), im HUD (Collective-Balken mit
// Hover-Marke + Rotor-%/RPM + STEIGEN/SCHWEBEN/SINKEN).
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h> // Multiplayer UDP (vor windows.h!)
#include <ws2tcpip.h>
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <d3dcompiler.h>
#include <GL/gl.h>
#include <mmsystem.h> // waveOut fuer prozeduralen Sound (winmm)
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

// DPI-Awareness ohne Header-Abhaengigkeit: SetProcessDPIAware ist in
// MinGW-Headern nur mit _WIN32_WINNT>=0x0600 deklariert (sonst Fehler
// "'SetProcessDPIAware' was not declared in this scope"). Darum die
// Funktion zur Laufzeit aus user32.dll holen - kompiliert immer und
// wirkt ab Windows Vista, auf aelteren Systemen einfach wirkungslos.
static void makeDpiAware(){
  HMODULE u=GetModuleHandleA("user32.dll");
  if(!u)return;
  typedef BOOL (WINAPI *PfnSetProcessDPIAware)(void);
  PfnSetProcessDPIAware fn=(PfnSetProcessDPIAware)
    GetProcAddress(u,"SetProcessDPIAware");
  if(fn)fn();
}

static const double PI=3.14159265358979323846;
static double clampd(double v,double a,double b){return v<a?a:(v>b?b:v);}
static double lerpd(double a,double b,double t){return a+(b-a)*t;}
static double sstep(double a,double b,double v){ // weiche 0..1-Rampe
  double t=clampd((v-a)/(b-a),0,1);return t*t*(3-2*t);}
// dt-unabhaengige Daempfung: exp statt lerp(dt*k) - gleiches
// Verhalten bei 30/60/144 Hz und kein Ueberschwingen bei Frame-Drop.
static double dampTo(double cur,double target,double dt,double rate){
  return cur+(target-cur)*(1.0-exp(-std::max(dt,0.0)*rate));}
// Kritisch gedaempfte Feder (kein Ueberschwingen/Oszillieren):
// omega = Eigenfrequenz rad/s. Intern in <=1/240-s-Schritten
// integriert, damit grosse dt (Frame-Drop) stabil bleiben.
static void springStep(double&x,double&v,double target,double omega,
                       double dt){
  if(dt<=0)return;
  int n=1+(int)(dt*240.0);if(n>24)n=24;
  double h=dt/n;
  for(int i=0;i<n;i++){
    v+=(omega*omega*(target-x)-2.0*omega*v)*h;
    x+=v*h;
  }
}
// Feder mit Geschwindigkeits-Feedforward: folgt einer Rampe
// (steigendes Flugzeug) ohne Lag, filtert aber Zittern raus.
static void springStepFF(double&x,double&v,double target,
                         double targetVel,double omega,double dt){
  if(dt<=0)return;
  int n=1+(int)(dt*240.0);if(n>24)n=24;
  double h=dt/n;
  for(int i=0;i<n;i++){
    v+=(omega*omega*(target-x)-2.0*omega*(v-targetVel))*h;
    x+=v*h;
  }
}
static double angDiff(double a,double b){ // kuerzester Winkel a-b
  double d=fmod(a-b,2*PI);
  if(d>PI)d-=2*PI;if(d<-PI)d+=2*PI;
  return d;
}
// Echte Frame-Zeit (EMA, ms) fuer adaptives Chunk-Budget.
static double gFrameMs=16.7;
// ---------- Atmosphaere / Stratosphaere ----------
// Luftdichte relativ zum Boden (exp-Abfall, Skalenhoehe 8,5 km):
// 11 km ~0,27 (Tropopause), 20 km ~0,095, 30 km ~0,03. Steuert
// Auftrieb (Stall steigt), Widerstand, Schub und Steuer-Autoritaet.
static double airDensity(double y){
  return clampd(exp(-std::max(y,0.0)/8500.0),0.0015,1.0);}
// 0 = normale Luft, 1 = voll in der Stratosphaere (Himmel dunkel,
// Sterne am Tag). Sichtbar ab ca. 8 km, voll ab ca. 18 km.
static double stratoFactor(double y){return sstep(7000,16500,y);}
// Schallgeschwindigkeit: 340 m/s am Boden, 295 m/s in der Strato.
static double speedOfSound(double y){
  return 340.0-clampd(y,0,11000)*0.0041;}
static double machOf(double speed,double y){
  return speed/std::max(200.0,speedOfSound(y));}
// Luftdruck in hPa (1013 am Boden, ~230 in 11 km, ~55 in 20 km).
static double airPressureHpa(double y){
  return 1013.25*pow(airDensity(y),1.19);}
// Hitze-Index: Reibungshitze ~ Dichte^2 * Mach^3. >1 = Schaden,
// 0.75..1 = Warnung. Darum: Mach 4 tief unten ist schon heiss,
// Mach 10 in der Stratosphaere (duenne Luft) bleibt okay.
static double heatIndex(double speed,double y){
  double dens=airDensity(y),m=machOf(speed,y);
  double k=m/4.5;return dens*dens*k*k*k;}
// Hitze-Gluehen am Modell: 0 = kalt, 1 = weiss-orange.
static double heatGlowOf(double speed,double y){
  double m=machOf(speed,y),dens=airDensity(y);
  return clampd((m-2.0)/6.0,0,1)*(0.45+0.55*(1.0-dens))
        +clampd(heatIndex(speed,y)-0.55,0,0.45);}
static bool modRot=false,modNeon=false,gfxUltra=false;
static bool modGold=false,mod808=false,modSunset=false,modTurbo=false;
static bool modArcade=false,modRain=false,modWinter=false;
static bool modGiant=false,modMini=false,modClouds=false,modStars=false;
// Winter-/Weihnachts-Update: im Menue + Launcher an-/ausschaltbar,
// wird in inflight-settings.txt gespeichert. Standard AN (Dezember),
// AUS entfernt Schnee-Deko, Baum, Lichter und Schnee-Landschaft.
// Der Winterwelt-Mod erzwingt Winter zusaetzlich.
static bool winterEvent=true;
static bool winterOn(){return winterEvent||modWinter;}
// Wetter: 0 klar, 1 Regen leicht, 2 Schnee leicht, 3 Nebel leicht.
// Bewusst dezent (Manuels Regel): Sicht bleibt gut, Partikel moderat.
// Der Regenwetter-Mod schaltet leichten Regen ein, wenn sonst klar.
static int weatherMode=0;
static int effectiveWeather(){
  if(weatherMode<0||weatherMode>3)return 0;
  return (weatherMode==0&&modRain)?1:weatherMode;}
static const char* weatherName(){
  switch(effectiveWeather()){
    case 1:return "REGEN LEICHT";case 2:return "SCHNEE LEICHT";
    case 3:return "NEBEL LEICHT";default:return "KLAR";}}
// Nebel-Staerke pro Wetter: frueher Regen 0.97 (fast blind), jetzt
// maximal 0.90 - man sieht immer noch weit.
static float weatherFogA(){
  switch(effectiveWeather()){
    case 1:return 0.90f;case 2:return 0.88f;case 3:return 0.93f;
    default:return 0.85f;}}

// ---------- Shader-Presets (Launcher + Menue + Taste O) ----------
// Wirken echt in HLSL + GLSL: Saettigung, Belichtung, Nebel, Wasser-
// Blau, Glitzer, Detail-Texturen, Neon-Glow, Vignette. Eco senkt
// Detail/Glitzer (Iris Xe/Akku), Ultra hebt alles an.
// SHADER-LOGIK-START (reine Logik, per Test-Harness pruefbar)
struct ShaderParams{float sat,exposure,fogMul,water,glitter,detail,neon,vignette;};
static const int SHADER_N=6;
static const char* SHADER_NAMES[SHADER_N]={
  "STANDARD","REALISTISCH","ULTRA","BUNT","NACHT-NEON","ECO"};
static const char* SHADER_IDS[SHADER_N]={
  "standard","realistisch","ultra","bunt","nacht-neon","eco"};
static ShaderParams shaderParamsFor(int idx){
  switch(idx){
    case 1:return{0.96f,1.02f,1.04f,0.92f,0.80f,1.45f,0.0f,0.20f}; // Realistisch: entsaettigt, Licht+Detail
    case 2:return{1.04f,1.08f,0.82f,1.05f,1.45f,1.90f,0.04f,0.18f}; // Ultra: mehr Detail, kaum mehr Farbe
    case 3:return{1.68f,1.24f,0.88f,1.40f,1.30f,1.35f,0.18f,0.10f};
    case 4:return{1.48f,1.20f,1.12f,1.30f,1.65f,1.25f,1.00f,0.32f};
    case 5:return{0.98f,1.02f,1.28f,0.78f,0.35f,0.35f,0.0f,0.0f};
    default:return{0.99f,1.04f,1.0f,0.98f,0.90f,1.25f,0.0f,0.14f}; // Standard: natuerlich, nicht bunt
  }
}
static int shaderIndexForId(const std::string&id){
  for(int i=0;i<SHADER_N;i++)if(id==SHADER_IDS[i])return i;
  return -1;
}
// SHADER-LOGIK-ENDE
static int shaderPreset=0;
static ShaderParams shaderParams(){return shaderParamsFor(shaderPreset);}
static void setShaderPreset(int idx,bool announce=true);

// ---------- Multiplayer (LAN/Direkt-IP, UDP 7777, kein Server) ----------
// Peer-to-Peer: Jeder sendet seine Position 10x/s. LAN = Broadcast
// im Heimnetz (gleicher Raumcode = gleiche Runde), Direkt-IP =
// an eine IP senden (Internet: Host braucht UDP-7777-Portfreigabe
// im Router, sonst kommt nichts an - ehrlich, kein Matchmaking).
// MP-LOGIK-START (reine Logik, per Test-Harness pruefbar)
static const int MP_PORT=7777;
static const char* MP_CHAT[5]={"","HALLO!","FOLGE MIR!","LANDUNG!","LOL 808!"};
static std::string mpSanitize(const std::string&in,int maxLen,
                              bool upper){
  std::string out;
  for(char c:in){
    if(upper&&c>='a'&&c<='z')c=(char)(c-'a'+'A');
    if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')
       ||c=='-'||c=='_'||c=='.')out+=c;
    if((int)out.size()>=maxLen)break;
  }
  return out;
}
static unsigned mpRoomHash(const std::string&room){
  unsigned h=2166136261u; // FNV-1a
  for(char c:room){h^=(unsigned char)c;h*=16777619u;}
  return h?h:1;
}
struct MpPacket{
  unsigned room=0,id=0;char name[20]={0};
  double x=0,y=0,z=0,heading=0,pitch=0,roll=0,speed=0,damage=0;
  int aircraft=0,chat=0;
};
static int mpFormatPacket(char*buf,size_t cap,const MpPacket&q){
  return snprintf(buf,cap,
    "IF1 %u %u %s %.1f %.1f %.1f %.4f %.4f %.4f %.1f %d %.0f %d",
    q.room,q.id,q.name[0]?q.name:"PILOT",q.x,q.y,q.z,
    q.heading,q.pitch,q.roll,q.speed,q.aircraft,q.damage,q.chat);
}
static bool mpParsePacket(const char*line,MpPacket&q){
  if(!line||strncmp(line,"IF1 ",4)!=0)return false;
  char name[32]={0};
  int n=sscanf(line,"IF1 %u %u %31s %lf %lf %lf %lf %lf %lf %lf %d %lf %d",
    &q.room,&q.id,name,&q.x,&q.y,&q.z,&q.heading,&q.pitch,&q.roll,
    &q.speed,&q.aircraft,&q.damage,&q.chat);
  if(n!=13)return false;
  // Plausibilitaet: keine NaN/Inf/Riesenwerte aus dem Netz uebernehmen
  double vals[8]={q.x,q.y,q.z,q.heading,q.pitch,q.roll,q.speed,q.damage};
  for(double v:vals)if(!(v==v)||v>4e6||v<-4e6)return false;
  if(fabs(q.x)>2000000||fabs(q.z)>2000000||q.y<-500||q.y>120000)
    return false;
  if(q.aircraft<0||q.aircraft>500)q.aircraft=0;
  if(q.chat<0||q.chat>4)q.chat=0;
  q.speed=clampd(q.speed,-50,4000);
  q.damage=clampd(q.damage,0,100);
  std::string clean=mpSanitize(name,16,true);
  if(clean.empty())clean="PILOT";
  snprintf(q.name,sizeof(q.name),"%s",clean.c_str());
  return true;
}
// MP-LOGIK-ENDE
static int mpMode=0; // 0 aus, 1 LAN, 2 Direkt-IP
static std::string mpRoom="808",mpIp="",mpName="MANUEL808";
static int mpBindPort=MP_PORT,mpTargetPort=MP_PORT;
static std::string mpStatus="AUS";
static void mpSetMode(int mode,bool announce=true);
static void mpSendChat(int code);
static void mpUpdate(double dt);
static int mpPeerCount();
static void mpShutdown();
// Renderer aus dem Launcher: directx11 (Hardware), directx11-eco
// (weniger Objekte fuer Iris Xe/Akku), directx11-warp (Software-Notfall).
static std::string rendererId="directx11",rendererActual="DirectX 11";
static bool safeMode=false;
// ---------- Absturz-Log + Safe-Mode ----------
// Schreibt inflight-log.txt neben die .exe und bei einem Absturz
// crashlog.txt. Bleibt die "laeuft"-Markierung liegen (Absturz),
// startet das Spiel beim naechsten Mal automatisch im sicheren
// WARP-Software-Renderer statt wieder abzustuerzen.
static std::string exeDirPath(){
  char buf[MAX_PATH]={0};GetModuleFileNameA(NULL,buf,MAX_PATH-1);
  std::string t=buf;size_t q=t.find_last_of("\\/");
  return q==std::string::npos?std::string("."):t.substr(0,q);
}
static void logLine(const std::string&msg){
  FILE*f=fopen((exeDirPath()+"\\inflight-log.txt").c_str(),"a");
  if(!f)return;
  SYSTEMTIME st;GetLocalTime(&st);
  fprintf(f,"%02d:%02d:%02d %s\n",st.wHour,st.wMinute,st.wSecond,msg.c_str());
  fclose(f);
}
static LONG WINAPI crashHandler(EXCEPTION_POINTERS*ep){
  FILE*f=fopen((exeDirPath()+"\\crashlog.txt").c_str(),"w");
  if(f){
    fprintf(f,"IN-Flight PC Absturz\nRenderer: %s (gewuenscht: %s)\n",
            rendererActual.c_str(),rendererId.c_str());
    fprintf(f,"Prozess: %d Bit\n",(int)(sizeof(void*)*8));
    if(ep&&ep->ExceptionRecord){
      EXCEPTION_RECORD*er=ep->ExceptionRecord;
      fprintf(f,"Ausnahmecode: 0x%08lX\nAdresse: %p\n",
              (unsigned long)er->ExceptionCode,er->ExceptionAddress);
      // Modul + Offset: sagt, ob der Crash in der .exe, in einer
      // Windows-DLL oder im Grafiktreiber (z. B. igd*.dll) passiert ist.
      MEMORY_BASIC_INFORMATION mbi;
      if(er->ExceptionAddress&&
         VirtualQuery(er->ExceptionAddress,&mbi,sizeof(mbi))){
        char mod[MAX_PATH]={0};
        GetModuleFileNameA((HMODULE)mbi.AllocationBase,mod,MAX_PATH-1);
        fprintf(f,"Modul: %s\nOffset im Modul: 0x%llX\n",mod[0]?mod:"?",
          (unsigned long long)((char*)er->ExceptionAddress-
                               (char*)mbi.AllocationBase));
      }
      if(er->ExceptionCode==0xC0000005&&er->NumberParameters>=2){
        ULONG_PTR kind=er->ExceptionInformation[0];
        fprintf(f,"Zugriff: %s auf Adresse %p\n",
          kind==0?"Lesen":(kind==1?"Schreiben":"Ausfuehren (DEP)"),
          (void*)er->ExceptionInformation[1]);
      }
    }
    fprintf(f,"Bitte diese Datei + inflight-log.txt an Informer Junior schicken.\n"
              "Naechster Start laeuft automatisch im Safe-Mode.\n");
    fclose(f);
  }
  logLine("ABSTURZ - crashlog.txt geschrieben");
  return EXCEPTION_EXECUTE_HANDLER;
}
// Schritt-Log nur fuer die ersten Frames: zeigt im Log exakt, welcher
// Schritt (Welt bauen / Upload / Draw / Present) zuletzt lief.
static int frameNo=0;
static void frameLog(const char*step){
  if(frameNo>3)return;
  char b[160];snprintf(b,sizeof(b),"Frame %d: %s",frameNo,step);logLine(b);
}
static bool startFullscreen=false;
static double planeScale(){return (modGiant?1.35:1.0)*(modMini?0.72:1.0);}
// ---------- Flugzeuge ----------
// Jedes Flugzeug hat eigenes Modell UND eigenes Flugverhalten.
// Heli (Index 4) fliegt anders: Schub = Steigen/Sinken, Nase runter
// = vorwaerts, Drehen mit A/D+Q/E auch im Schwebeflug.
// Modell-Archetypen: 0 Airliner, 1 Kampfjet, 2 Prop, 3 Jumbo, 4 Heli,
// 5 Tiefdecker-Jet, 6 Turboprop, 7 Segelflug, 8 Wasserflugzeug,
// 9 Doppeldecker, 10 Hochdecker/Cargo, 11 Stealth-Bomber (Nurfluegler),
// 12 Mach-Jet (Hyperschall). Varianten teilen sich den
// Archetyp, haben aber eigene Werte, Groesse, Motoren, Spannweite,
// Laenge und Lackierung (livery = Farbpalette, Mods schlagen sie).
struct AircraftInfo{
  const char*name;const char*shortName;
  double stall,stallFlaps,thrust,maxSpeed,dragK,pitchRate,rollRate;
  double gearH,bellyH,camDist;
  int model;double scale;int engines;double span,len;int livery;
  int cat; // 0=aus Modell ableiten, sonst 1..7 (siehe CAT_NAMES)
};
static const AircraftInfo AIRCRAFT[92]={
  {"AIRLINER 808",  "AIRLINER",48,38,55,260,0.0016,0.55,1.5,5.3,2.3,54,0,1.0,2,39,45,0},
  {"KAMPFJET F-808","KAMPFJET",62,50,95,340,0.0009,0.95,2.6,3.4,1.6,42,1,1.0,2,22,29,0},
  {"PROP C-808",    "PROP",    30,24,34, 95,0.0040,0.60,1.7,2.6,1.5,36,2,1.0,1,23,17,0},
  {"JUMBO 808-400", "JUMBO",   56,44,62,270,0.0013,0.38,0.95,6.2,3.0,80,3,1.0,4,55,54,0},
  {"HELI H-808",    "HELI",     0, 0, 0, 85,0.0035,0.70,1.4,2.2,2.2,40,4,1.0,2,26,23,0},
  {"REGIOJET R-808","REGIOJET",44,35,58,245,0.0017,0.62,1.7,4.4,1.9,46,5,0.82,2,32,37,1},
  {"BIZJET B-808",  "BIZJET",  42,34,66,285,0.0014,0.70,1.9,3.6,1.7,42,5,0.72,2,27,32,2},
  {"VIP JET V-808", "VIP JET", 40,32,72,300,0.0012,0.66,1.8,3.8,1.8,44,5,0.78,2,29,34,3},
  {"CARGO C-8080",  "CARGO",   52,42,60,240,0.0018,0.42,1.05,5.6,2.8,66,10,1.15,4,48,46,4},
  {"TURBOPROP T-808","TURBOPROP",36,29,44,150,0.0028,0.60,1.6,3.8,1.9,44,6,0.95,2,34,30,5},
  {"SEGELFLUG S-808","SEGLER",  17,15, 7, 82,0.0011,0.55,1.5,1.5,1.0,34,7,1.0,0,34,14,6},
  {"WASSERFLUG W-808","WASSER", 29,23,38,118,0.0034,0.58,1.55,2.7,1.6,40,8,1.0,2,27,19,7},
  {"DOPPELDECKER D-808","DOPPEL",26,21,36,105,0.0046,0.75,2.1,2.3,1.4,34,9,1.0,1,21,15,8},
  {"KUNSTFLUG A-808","KUNSTFLUG",27,22,52,165,0.0026,1.15,3.2,2.1,1.2,34,5,0.55,1,17,15,9},
  {"RETTUNGSHELI H-808R","RETTUNG",0,0, 0, 92,0.0032,0.72,1.45,2.46,2.46,44,4,1.12,2,29,26,10},
  {"TRANSPORT H-808T","TRANSPORT",0,0, 0, 78,0.0038,0.58,1.15,2.82,2.82,50,4,1.28,2,33,29,11},
  {"ABFANGJAEGER F-808A","ABFANG",66,53,112,380,0.0007,1.05,2.9,3.57,1.68,44,1,1.05,2,23,31,12},
  {"STEALTH F-808S","STEALTH", 64,52,98,350,0.0008,0.92,2.5,3.23,1.52,42,1,0.95,2,25,30,13},
  {"ULTRALEICHT U-808","ULTRA", 20,16,24, 78,0.0052,0.68,1.8,1.87,1.08,30,2,0.72,1,19,13,14},
  {"AMPHIBIEN W-808A","AMPHIBIE",31,25,42,128,0.0031,0.56,1.45,2.9,1.7,42,8,1.12,2,30,21,15},
  {"FEUERLOESCH F-808W","LOESCH",34,27,50,142,0.0030,0.52,1.35,3.4,1.8,46,8,1.25,2,34,24,16},
  {"POLIZEIHELI H-808P","POLIZEI",0,0, 0, 98,0.0030,0.78,1.6,2.02,2.02,40,4,0.92,2,24,21,17},
  {"FRACHT JUMBO 808F","FRACHT",58,46,64,265,0.0014,0.36,0.9,6.57,3.18,82,3,1.06,4,58,57,18},
  {"DOPPELPROP P-808","DOPPELPROP",33,27,46,158,0.0027,0.62,1.65,3.5,1.8,42,6,0.88,2,31,27,19},
  {"STOL S-808X",   "STOL",    24,18,48,132,0.0032,0.72,1.9,3.2,1.7,40,10,0.8,2,32,28,20},
  {"GLEITER PRO S-808P","GLEITER",15,13, 5, 95,0.0008,0.5,1.35,1.4,0.9,36,7,1.18,0,40,16,21},
  {"RAKETENJET X-808","RAKETE", 72,60,140,430,0.00055,0.85,2.4,3.0,1.4,46,1,0.88,1,19,27,22},
  {"LANGSTRECKE L-808","LANGSTR.",50,40,58,275,0.00135,0.46,1.25,6.25,2.71,64,0,1.18,2,46,53,23},
  {"CITYHOPPER C-808C","CITY",  38,30,50,205,0.0020,0.66,1.8,4.0,1.8,42,5,0.68,2,28,31,24},
  {"BERGHELI H-808B","BERGHELI",0, 0, 0, 88,0.0034,0.82,1.7,1.87,1.87,38,4,0.85,1,23,20,25},
  {"WASSERBOMBER W-808B","W-BOMBER",36,29,54,150,0.0029,0.5,1.3,3.6,1.9,48,8,1.35,4,38,27,26},
  {"SCHULFLUG E-808","SCHULE",  28,22,30, 98,0.0042,0.64,1.75,2.34,1.31,34,2,0.9,1,22,16,27},
  // Stealth-Bomber: Nurfluegler, Mach ~2,4 hoch oben, Pixel-Unterseite
  {"STEALTH-BOMBER B-808","STEALTH-B",58,46,120,720,0.00022,0.60,1.45,4.2,1.9,80,11,1.0,4,52,34,13},
  // Mach-Jet: 2950 m/s = Mach 10,0 in der Stratosphaere (295 m/s),
  // Mach 8,7 am Boden - dort gibt es aber Hitze-Schaden (siehe Physik)
  {"MACH-JET X-8080","MACH-JET",78,64,260,2950,0.000012,0.55,1.35,3.6,1.5,66,12,1.0,2,24,38,22},
  // ---- 58 weitere Flugzeuge (5. Runde): eigene Namen, Werte,
  // Groessen, Motoren und Lackierungen pro Archetyp ----
  {"AIRLINER 808 NEO","NEO",53,42,49,231,0.00179775,0.51,1.38,5.51,2.39,58,0,1.04,2,41,47,3,1},
  {"AIRLINER 808 MAX","MAX",49,39,54,254,0.00163599,0.61,1.52,5.83,2.53,59,0,1.1,2,43,50,10,1},
  {"REGIOJET R-808S","REGIO S",39,31,66,288,0.00140713,0.73,2.04,2.96,1.4,42,5,0.78,2,30,35,17,1},
  {"BIZJET B-808X","BIZ X",46,37,57,246,0.00164474,0.71,1.81,2.58,1.22,41,5,0.68,2,26,30,24,1},
  {"VIP JET V-808G","VIP GOLD",42,34,62,270,0.0015,0.69,1.98,3.19,1.51,43,5,0.84,2,31,36,31,1},
  {"CITYHOPPER C-808D","CITY D",38,30,67,294,0.00137868,0.67,1.76,2.43,1.15,40,5,0.64,2,27,29,38,1},
  {"LANGSTRECKE L-808X","LANG X",51,41,51,243,0.00171306,0.52,1.56,6.68,2.9,62,0,1.26,2,49,56,45,1},
  {"JUMBO 808-800","JUMBO 800",55,44,63,276,0.00127202,0.35,0.87,6.7,3.24,87,3,1.08,4,58,57,52,1},
  {"DOPPELDECKER JET 808","DOPPELJET",50,40,69,300,0.00117117,0.42,0.96,7.56,3.66,91,3,1.22,4,64,62,3,1},
  {"TRIJET T-808","TRIJET",50,40,53,249,0.00167364,0.59,1.65,5.09,2.21,57,0,0.96,3,38,44,10,1},
  {"CONCORDE 808","CONCORDE",58,46,105,620,0.00028,0.71,1.81,3.5,1.66,44,5,0.92,4,26,52,17,1},
  {"SOLARJET S-808S","SOLAR",24,19,26,150,0.00168539,0.69,1.98,3.04,1.44,43,5,0.8,2,44,30,24,1},
  {"NACHTLINER N-808","NACHT",49,39,54,254,0.00163599,0.54,1.43,5.41,2.35,58,0,1.02,2,40,46,31,1},
  {"INSELHOPPER I-808","INSEL",34,27,47,160,0.00262664,0.57,1.66,3.12,1.56,44,6,0.82,2,29,26,38,1},
  {"KAMPFJET F-808X","F-808X",67,54,87,310,0.000986842,0.87,2.39,3.67,1.73,46,1,1.08,2,23,31,45,2},
  {"ABFANGJAEGER F-808B","ABFANG B",62,50,95,340,0.0009,1.04,2.63,3.81,1.79,46,1,1.12,2,24,33,52,2},
  {"STEALTH F-808N","STEALTH N",57,46,103,370,0.000827206,1.02,2.86,3.33,1.57,44,1,0.98,2,26,31,3,2},
  {"TRAINERJET J-808","TRAINER",66,53,89,318,0.000963597,0.99,2.55,2.79,1.31,42,1,0.82,1,19,25,10,2},
  {"MARINEJET M-808","MARINE",61,49,97,347,0.000880626,0.96,2.78,3.47,1.63,45,1,1.02,2,23,30,17,2},
  {"BOMBER B-808K","BOMBER K",46,37,67,266,0.00162162,0.41,1.0,7.28,3.64,77,10,1.3,4,52,46,24,2},
  {"AUFKLAERER U-808A","AUFKLAR",65,52,91,325,0.000941423,0.9,2.7,3.91,1.84,47,1,1.15,1,34,30,31,2},
  {"STEALTH-BOMBER B-808S","STEALTH-S",55,44,125,752,0.000210728,0.55,1.33,3.61,1.63,81,11,0.86,4,46,30,38,2},
  {"MACH-JET X-808S","MACH S",87,70,231,2626,1.34831e-05,0.61,1.36,3.17,1.32,67,12,0.88,2,21,34,45,2},
  {"RAKETENJET X-808R","RAKETE R",63,50,93,333,0.000920245,1.02,2.86,3.2,1.5,44,1,0.94,1,20,29,52,2},
  {"PROP C-808S","PROP S",28,22,36,101,0.00375235,0.62,1.67,2.39,1.38,37,2,0.92,1,22,16,3,3},
  {"SPORTFLUG S-808F","SPORT",33,26,31,87,0.00438596,0.61,1.82,2.08,1.2,36,2,0.8,1,20,14,10,3},
  {"KUNSTFLUG A-808X","KUNST X",27,22,55,175,0.0024,1.20,3.30,1.9,0.9,38,5,0.5,1,16,14,17,3},
  {"ULTRALEICHT U-808X","ULTRA X",27,22,37,103,0.00367647,0.57,1.77,1.72,0.99,34,2,0.66,1,18,12,24,3},
  {"DOPPELDECKER D-808R","DOPPEL R",28,22,34,98,0.00492505,0.69,1.93,2.16,1.32,35,9,0.94,1,20,14,31,3},
  {"DOPPELDECKER D-808G","DOPPEL G",25,20,37,107,0.00450098,0.83,2.12,2.48,1.51,37,9,1.08,1,23,16,38,3},
  {"TURBOPROP T-808X","TURBO X",32,26,49,166,0.00252252,0.64,1.76,3.95,1.98,47,6,1.04,2,36,32,45,3},
  {"DOPPELPROP P-808X","DPROP X",38,30,42,143,0.00292887,0.62,1.57,3.65,1.82,46,6,0.96,2,33,29,52,3},
  {"SCHULFLUG E-808S","SCHULE S",29,23,35,99,0.00383142,0.61,1.82,2.18,1.26,36,2,0.84,1,21,15,3,3},
  {"BUSCHFLUG B-808B","BUSCH",26,20,46,122,0.0034,0.70,1.85,4.82,2.41,67,10,0.86,1,30,24,10,3},
  {"STOL S-808Y","STOL Y",24,18,52,140,0.0031,0.74,1.95,4.93,2.46,67,10,0.88,2,34,29,17,3},
  {"RENNFLUG R-808","RENNEN",30,24,72,215,0.0019,0.95,2.90,1.75,0.83,38,5,0.46,1,15,13,24,3},
  {"HELI H-808X","HELI X",0,0,0,100,0.00383772,0.77,1.41,2.33,2.33,43,4,1.06,2,27,24,31,4},
  {"RETTUNGSHELI H-808S","RETTUNG S",0,0,0,118,0.0035,0.75,1.54,2.6,2.6,45,4,1.18,2,30,27,38,4},
  {"POLIZEIHELI H-808X","POLIZEI X",0,0,0,109,0.00321691,0.73,1.37,2.16,2.16,42,4,0.98,2,25,22,45,4},
  {"BERGHELI H-808X","BERG X",0,0,0,89,0.00374732,0.71,1.5,1.98,1.98,41,4,0.9,1,24,21,52,4},
  {"SCHWERLASTHELI H-808L","SCHWER",0,0,0,141,0.00342466,0.69,1.33,3.12,3.12,48,4,1.42,2,36,32,3,4},
  {"MINIHELI H-808M","MINI HELI",0,0,0,76,0.00315315,0.67,1.46,1.36,1.36,37,4,0.62,1,17,15,10,4},
  {"WASSERFLUG W-808X","WASSER X",30,24,36,113,0.00355649,0.53,1.43,2.92,1.73,43,8,1.08,2,29,20,17,5},
  {"AMPHIBIEN W-808X","AMPHI X",28,22,40,123,0.0032567,0.64,1.57,3.19,1.89,45,8,1.18,2,32,22,24,5},
  {"FEUERLOESCH F-808X","LOESCH X",32,26,34,105,0.00382022,0.62,1.71,3.56,2.11,47,8,1.32,2,36,25,31,5},
  {"WASSERBOMBER W-808X","WBOMB X",30,24,37,115,0.00347648,0.6,1.52,3.89,2.3,48,8,1.44,4,41,29,38,5},
  {"FLUGBOOT F-808B","FLUGBOOT",27,22,41,126,0.00318949,0.59,1.66,2.48,1.47,41,8,0.92,2,25,18,45,5},
  {"SEE-RETTUNG W-808R","SEE RETT",32,26,35,108,0.00372807,0.57,1.47,3.29,1.95,45,8,1.22,2,33,23,52,5},
  {"SEGELFLUG S-808X","SEGLER X",17,14,7,82,0.0011,0.52,1.56,1.65,1.1,37,7,1.1,0,37,15,3,6},
  {"GLEITER PRO S-808X","GLEITER X",16,13,8,89,0.00101103,0.51,1.38,1.95,1.3,40,7,1.3,0,44,17,10,6},
  {"MOTORSEGLER M-808","MOTORSEGL",18,14,20,120,0.00117773,0.61,1.52,1.41,0.94,35,7,0.94,1,32,14,17,6},
  {"HOCHLEISTUNG S-808H","HOCHLEIST",17,14,7,84,0.00107632,0.59,1.65,1.83,1.22,39,7,1.22,0,41,16,24,6},
  {"CARGO C-808X","CARGO X",46,37,67,266,0.00162162,0.44,1.03,6.94,3.47,75,10,1.24,4,51,49,31,7},
  {"FRACHT JUMBO 808X","FRACHT X",58,46,59,258,0.00135983,0.38,1.02,7.07,3.42,89,3,1.14,4,61,60,38,7},
  {"MILITAERTRANSPORT M-808T","MILITAR",50,40,63,251,0.00172414,0.41,1.0,7.62,3.81,78,10,1.36,4,55,50,45,7},
  {"TANKER T-808K","TANKER",53,42,49,231,0.00179775,0.52,1.56,6.15,2.67,60,0,1.16,2,46,52,52,7},
  {"SCHWERFRACHT S-808C","SCHWERFR",53,42,59,235,0.00184049,0.39,0.97,8.29,4.14,81,10,1.48,4,58,54,3,7},
  {"POSTFLUG P-808P","POST",34,27,47,160,0.00262664,0.66,1.62,3.42,1.71,45,6,0.9,2,32,28,10,7},
};
static const int AIRCRAFT_N=92;
static int aircraft=0;
static const AircraftInfo& ac(){return AIRCRAFT[aircraft];}
static bool isHeli(){return ac().model==4;}
static bool isSeaplane(){return ac().model==8;}
static bool isStealthBomber(){return ac().model==11;}
static bool isMachJet(){return ac().model==12;}
// ---------- Flugzeug-Kategorien + Suche (92 Flugzeuge) ----------
static const char* CAT_NAMES[7]={"LINIE/JET","KAMPF/SPEZIAL","PROP/KLEIN",
  "HELI","WASSER","SEGLER","CARGO"};
static int categoryOf(int idx){
  if(idx<0||idx>=AIRCRAFT_N)return 0;
  int c=AIRCRAFT[idx].cat;
  if(c>=1&&c<=7)return c-1;
  switch(AIRCRAFT[idx].model){ // alte 34: aus dem Archetyp ableiten
    case 1:case 11:case 12:return 1;
    case 4:return 3; case 8:return 4; case 7:return 5;
    case 10:return 6;
    case 2:case 6:case 9:return 2;
    default:return 0; // Airliner/Jumbo/Tiefdecker-Jet
  }
}
static int countCategory(int cat){
  int n=0;for(int i=0;i<AIRCRAFT_N;i++)if(categoryOf(i)==cat)n++;return n;}
static double stallSpeed(bool flaps){
  double v=flaps?ac().stallFlaps:ac().stall;
  return modArcade?v*0.82:v;
}
// Effektive Stall-Geschwindigkeit in duenner Luft: weniger Dichte =
// weniger Auftrieb = man muss schneller fliegen, um oben zu bleiben.
static double stallSpeedEff(bool flaps,double y){
  return stallSpeed(flaps)/sqrt(std::max(airDensity(y),0.0012));
}
// ---------- Menue / Spielzustand ----------
enum MenuState{MS_MAIN=0,MS_PLAY=1,MS_PAUSE=2,MS_HANGAR=3};
static int menuState=MS_MAIN,menuSel=0,spawnIdx=0;
// Hangar (Flugzeug-Karten-Grid wie MSFS/BeamNG): Kategorie-Filter
// -1=ALLE, sonst 0..6; hangarSel = Position in der gefilterten
// Liste; Rueckkehr ins Haupt-/Pause-Menue, aus dem man kam.
static int hangarCat=-1,hangarSel=0,hangarReturn=MS_MAIN;
static bool hangarOpenRequest=false; // Enter/Klick auf FLUGZEUG
static const int SPAWN_N=17;
static const char* SPAWN_NAMES[SPAWN_N]={"BAHN 09","ANFLUG","STADT","BERGE",
  "SEE (WASSER)","STRATOSPHAERE","UNENDLICH (FERN)",
  // 10 neue Maps/Regionen (5. Runde): eigenes Terrain + Farben
  "ALPEN","KUESTE","WUESTE","GROSSSTADT","TROPENINSEL",
  "SCHNEE/NORD","CANYON","FJORD","VULKAN","SAVANNE"};
// Biom pro Startort: 0 normal, 1 Alpen, 2 Kueste, 3 Wueste,
// 4 Grossstadt, 5 Tropen, 6 Nord, 7 Canyon, 8 Fjord, 9 Vulkan,
// 10 Savanne. Steuert Terrain-Form + Farben (klassische Welt,
// in der Endlos-Welt nahe der Heimat + Farb-Thema).
static const int SPAWN_BIOME[SPAWN_N]={0,0,0,1,0,0,0,1,2,3,4,5,6,7,8,9,10};
static int biomeIdx=0;
// Spawn-Daten der neuen Maps: x,z,Kurs, Hoehe ueber Gelaende, Meldung
struct MapSpawn{double x,z,heading,alt;const char*msg;};
static const MapSpawn MAP_SPAWNS[10]={
  {-5200,-5200,0.785,850,"ALPEN - hohe Gipfel, Schnee und Taeler!"},
  {-2600,2600,1.571,620,"KUESTE - Strand und Meer voraus (Ost)!"},
  {-4800,1800,1.571,620,"WUESTE - Duenen bis zum Horizont!"},
  {-1800,-2600,0.9,700,"GROSSSTADT - Haeuser-Meer voraus!"},
  {900,3600,1.571,560,"TROPENINSEL - Palmeninsel voraus (Ost)!"},
  {-4200,-1800,1.571,650,"SCHNEE/NORD - weisse Weite, nachts Polarlicht!"},
  {650,5600,3.142,330,"CANYON - tief durch die Schlucht (Nord)!"},
  {-5600,-610,1.571,240,"FJORD - Wasserstrasse zwischen Steilwaenden!"},
  {500,-3800,1.571,900,"VULKAN - Krater mit Lava voraus (Ost)!"},
  {-4600,3200,1.571,560,"SAVANNE - goldenes Grasland, Akazien!"},
};
// ---------- Missionen (12 neue, mit Belohnung in 808-Coins) ----------
// Typen: 0 aus, 1 Ring/Punkt, 2 Hoehe, 3 Tempo, 4 Wasserlandung,
// 5 Landung Bahn, 6 Heli-Schweben (Timer), 7 Ring-Tour (3 Ringe),
// 8 Nachtlandung. Fortschritt + Ziel stehen im HUD, der Ring
// leuchtet in der Welt (Lichtsäule + pulsierender Ring).
struct MissionInfo{const char*name;const char*goal;int type;
  double x,y,z,radius,target;int reward;};
static const int MISSION_N=13;
static const MissionInfo MISSIONS[MISSION_N]={
  {"AUS (FREIER FLUG)","Kein Ziel - einfach fliegen",0,0,0,0,0,0,0},
  {"STADT-RING","Flieg durch den Ring ueber der Stadt",1,2300,650,900,260,0,150},
  {"SEE-TIEFFLUG","Ring tief ueber dem See (Suedosten)",1,3000,130,7300,240,0,200},
  {"BERG-RING","Ring in den Bergen (Nordwesten)",1,-3400,1450,-3400,300,0,250},
  {"HOEHENFLUG 5000","Steig auf 5000 m Hoehe",2,0,0,0,0,5000,300},
  {"STRATOSPHAERE","Steig auf 12000 m (Stratosphaere)",2,0,0,0,0,12000,600},
  {"MACH 1","Erreiche Mach 1 (Kampfjet/Mach-Jet)",3,0,0,0,0,1.0,400},
  {"WASSERLANDUNG","Lande sanft auf dem Wasser und stoppe",4,0,0,0,0,0,300},
  {"BAHN-LANDUNG","Lande auf Bahn 09 und rolle aus",5,0,0,0,0,0,250},
  {"HELI-SCHWEBEN","Heli: 5 s ruhig schweben (100-400 m)",6,0,0,0,0,5,350},
  {"VULKAN-RING","Ring ueber dem Vulkan-Krater (Map VULKAN)",1,4200,1250,-3800,320,0,450},
  {"RING-TOUR","3 Ringe: Stadt, See, Berge",7,2300,650,900,280,3,700},
  {"NACHTLANDUNG","Lande nachts auf Bahn 09 (N = Nacht)",8,0,0,0,0,0,500},
};
static const double TOUR_RINGS[3][3]={{2300,650,900},{3000,220,7300},{-3400,1450,-3400}};
static int missionIdx=0,missionStep=0,coins808=0;
static bool missionDone=false;static double missionTimer=0;
static void resetMissionState(){missionStep=0;missionTimer=0;missionDone=false;}
// Weltmodus: 0 = klassisch (feste 18-km-Welt), 1 = unendlich
// (prozedurales Chunk-Streaming, Heimat-Flughafen in der Mitte).
static int worldMode=0;
static bool worldColorsDirty=false; // Chunk-Cache wegen Farbe leeren
static bool worldDirty=true;        // Welt (neu) bauen + hochladen
static long long lastChunkX=0,lastChunkZ=0;static bool chunkInit=false;
static const double CHUNK_SIZE=3000.0;
static long long chunkCoord(double v){
  return (long long)floor(v/CHUNK_SIZE);}
static bool running=true;
static std::string editionId=""; // --edition vom Launcher (v1/kampfjet/classic/ultra)
// ---------- Audio-Schalter (Synthese weiter unten) ----------
static bool musicOn=true,soundOn=true,masterMute=false;
static void sfxClick(); // Menue-Klick, definiert im Audio-Teil

// ---------- kleine Mathe (Spaltenvektor-Konvention, column-major) ----------
struct Vec3{float x,y,z;};
struct Mat4{float m[16];}; // m[col*4+row]
static Mat4 matIdentity(){Mat4 r={};r.m[0]=r.m[5]=r.m[10]=r.m[15]=1;return r;}
static Mat4 matMul(const Mat4&a,const Mat4&b){Mat4 r={}; // r = a*b
  for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;
    for(int k=0;k<4;k++)s+=a.m[k*4+i]*b.m[j*4+k]; r.m[j*4+i]=s;} return r;}
static Mat4 matPersp(float fov,float asp,float zn,float zf){ // linkshaendig, NDC z 0..1
  Mat4 r={};float f=1.0f/tanf(fov/2);
  r.m[0]=f/asp;r.m[5]=f;r.m[10]=zf/(zf-zn);r.m[11]=1;r.m[14]=-zn*zf/(zf-zn);return r;}
static Vec3 vsub(Vec3 a,Vec3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static Vec3 vadd(Vec3 a,Vec3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static Vec3 vscale(Vec3 a,float s){return{a.x*s,a.y*s,a.z*s};}
static Vec3 vcross(Vec3 a,Vec3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static Vec3 vnorm(Vec3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);if(l<1e-6f)l=1;return{a.x/l,a.y/l,a.z/l};}
static float vdot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static Mat4 matLook(Vec3 eye,Vec3 at,Vec3 up){
  // Welt ist rechtshaendig (X=Ost, Y=oben, Z=Sued), Blick +Z in View-Space.
  // x muss nach rechts zeigen: cross(Blick, oben), sonst ist die Welt gespiegelt.
  Vec3 z=vnorm(vsub(at,eye)),x=vnorm(vcross(z,up)),y=vcross(x,z);
  Mat4 r=matIdentity();
  r.m[0]=x.x;r.m[4]=x.y;r.m[8]=x.z;   // Zeile 0 = x-Achse
  r.m[1]=y.x;r.m[5]=y.y;r.m[9]=y.z;   // Zeile 1 = y-Achse
  r.m[2]=z.x;r.m[6]=z.y;r.m[10]=z.z;  // Zeile 2 = z-Achse
  r.m[12]=-vdot(x,eye);r.m[13]=-vdot(y,eye);r.m[14]=-vdot(z,eye);
  return r;}

// ---------- Welt ----------
// Klassische Welt: feste Formel, 18x18 km, Flughafen in der Mitte.
static double terrainClassicH(double x,double z){
  double d=sqrt(x*x+z*z), flat=clampd((d-900)/1400,0,1), h=0;
  h+=180*sin(x*0.00045)*cos(z*0.00038);
  h+=90*sin(x*0.0016+1.7)*sin(z*0.0013+0.6);
  h+=35*sin(x*0.006)*cos(z*0.005);
  h+=460*pow(clampd((fabs(x)-3500)/4500,0,1),2);
  h+=420*pow(clampd((-z-3800)/4500,0,1),2);
  h-=55*pow(clampd((z-4200)/3500,0,1),2); // See im Sueden
  double base=h*flat; // am Flughafen exakt 0 = Bahnhoehe
  // Neue Maps: eigene Terrain-Form pro Biom. Alles mit flat
  // skaliert, damit Bahn 09 in jeder Map flach + landbar bleibt.
  switch(biomeIdx){
    case 1:{ // ALPEN: hohe Grate + Taeler
      double ridge=pow(0.5+0.5*sin(x*0.00052+sin(z*0.00041)*2.2),2.0);
      double ridge2=pow(0.5+0.5*sin(z*0.00061+sin(x*0.00037)*1.8),2.0);
      return base+flat*(520*ridge+430*ridge2+140*sin(x*0.0021)*cos(z*0.0018));}
    case 2:{ // KUESTE: im Osten Meer, Strand + Duenen davor
      double t=sstep(1700,4300,x);
      double dunes=26*sin(x*0.004+z*0.0015)*sstep(900,2000,x)*(1-t);
      return lerpd(base,-58,t*flat)+flat*dunes;}
    case 3: // WUESTE: flach + Duenenwellen
      return base*0.30+flat*(58*sin(x*0.0016+sin(z*0.0011)*1.6)
             *sin(z*0.0013)+30*fabs(sin(x*0.0035+z*0.0012))
             +14*sin(x*0.009)*cos(z*0.007));
    case 4: // GROSSSTADT: fast flache Ebene fuer Haeuser-Meer
      return base*0.16+flat*10*sin(x*0.0012)*cos(z*0.001);
    case 5:{ // TROPENINSEL: zwei Inseln im Meer
      double d1=sqrt((x-3600)*(x-3600)+(z-3600)*(z-3600));
      double d2=sqrt((x+4300)*(x+4300)+(z-5400)*(z-5400));
      double isl=std::max(300*exp(-pow(d1/2150,2)),
                          210*exp(-pow(d2/1650,2)))-72;
      return flat*isl+base*0.12;}
    case 6: // SCHNEE/NORD: sanfte weisse Huegel
      return base*0.72+flat*(85*sin(x*0.0009+1.3)*cos(z*0.0008)
             +38*sin(x*0.0031)*sin(z*0.0026));
    case 7:{ // CANYON: Plateau mit tiefer Schlucht (Fluss unten)
      double cx=900*sin(z*0.00045),dist=fabs(x-cx);
      double plateau=340+75*sin(x*0.0008)*cos(z*0.0007)
                     +45*sin(x*0.004)*sin(z*0.003);
      return flat*(plateau-470*exp(-pow(dist/540,2)));}
    case 8:{ // FJORD: Wasserstrasse zwischen Steilwaenden
      double cz=700*sin(x*0.0004),dist=fabs(z-cz);
      double wall=780*(1-exp(-pow(dist/950,2)))
                  +180*pow(0.5+0.5*sin(x*0.0007+dist*0.001),2.0);
      return flat*(-58+wall)+base*0.10;}
    case 9:{ // VULKAN: Kegel mit Krater (Ost, -3800)
      double d=sqrt((x-4200)*(x-4200)+(z+3800)*(z+3800));
      return base*0.38+flat*(1020*exp(-pow(d/1950,2))
             -300*exp(-pow(d/430,2))+60*sin(x*0.002)*cos(z*0.002));}
    case 10: // SAVANNE: goldenes, sanftes Grasland
      return base*0.34+flat*(42*sin(x*0.0011+0.7)*cos(z*0.0009)
             +18*sin(x*0.005)*sin(z*0.004));
    default:return base;
  }
}
// ---------- Unendliche Welt: prozedurales Terrain ohne Bloecke ----------
// Wert-Rauschen (value noise) mit glatter Interpolation + fBm
// (mehrere Oktaven) ergibt weiche Huegel/Berge/Kuesten statt
// Block-Landschaft. Alles deterministisch aus Koordinaten-Hashes:
// derselbe Ort sieht bei jedem Besuch gleich aus, es wird nichts
// gespeichert und die Welt endet nie.
static uint64_t hash64(uint64_t v){ // splitmix64-Finalizer
  v^=v>>30;v*=0xbf58476d1ce4e5b9ULL;v^=v>>27;
  v*=0x94d049bb133111ebULL;v^=v>>31;return v;}
static double hash01(long long ix,long long iz,uint64_t seed){
  uint64_t h=hash64((uint64_t)ix*0x9E3779B97F4A7C15ULL^
                    (uint64_t)iz*0xC2B2AE3D27D4EB4FULL^seed);
  return (double)(h>>11)*(1.0/9007199254740992.0); // 0..1
}
static double vnoise(double x,double z,uint64_t seed){
  long long ix=(long long)floor(x),iz=(long long)floor(z);
  double fx=x-(double)ix,fz=z-(double)iz;
  double ux=fx*fx*(3-2*fx),uz=fz*fz*(3-2*fz); // glatt, keine Kanten
  double a=hash01(ix,iz,seed),b=hash01(ix+1,iz,seed);
  double c=hash01(ix,iz+1,seed),d=hash01(ix+1,iz+1,seed);
  return lerpd(lerpd(a,b,ux),lerpd(c,d,ux),uz);
}
static double fbm(double x,double z,int oct,uint64_t seed){
  double sum=0,amp=0.5,norm=0;
  for(int i=0;i<oct;i++){
    sum+=amp*vnoise(x,z,seed+(uint64_t)i*0x165667919E3779F9ULL);
    norm+=amp;
    // drehen + verdoppeln: keine Achsen-Artefakte, feinere Details
    double nx=x*1.6-z*1.2,nz=x*1.2+z*1.6;x=nx;z=nz;amp*=0.5;
  }
  return sum/norm; // 0..1
}
static double moistureAt(double x,double z){ // fuer Gruen/Wald/Stadt
  return fbm(x/17000.0+31.7,z/17000.0-12.3,3,0xA0761D6478BD642FULL);
}
// Roh-Hoehe der Endlos-Welt (ohne Stadt-Plateaus, siehe unten):
// Kontinente (grosse Wellenlaenge) entscheiden Land/Ozean, eine
// Berg-Maske + Grat-Rauschen (ridged) macht Gebirge, feine Oktaven
// Huegel und Details. Wasserlinie ist WATER_Y=-16 wie klassisch.
static double terrainRawH(double x,double z){
  double cont=fbm(x/27000.0,z/27000.0,4,0x9E3779B97F4A7C15ULL);
  double h=(cont-0.465)*980.0;                    // Ozean .. Huegelland
  double mask=sstep(0.54,0.78,
    fbm(x/16000.0+7.3,z/16000.0-3.1,3,0xC2B2AE3D27D4EB4FULL));
  double ridge=1.0-fabs(2.0*fbm(x/5400.0-5.2,z/5400.0+9.4,4,
                                0x165667919E3779F9ULL)-1.0);
  h+=mask*ridge*ridge*1250.0;                     // Gebirge bis ~1400 m
  h+=(fbm(x/2600.0+2.9,z/2600.0+6.1,4,0x27D4EB2F165667C5ULL)-0.5)*150.0;
  h+=(fbm(x/640.0-8.4,z/640.0+1.2,3,0x85EBCA77C2B2AE63ULL)-0.5)*22.0;
  // Heimat: nahe dem Flughafen gilt die klassische Welt (Bahn, Stadt,
  // See im Sueden, Berge wie immer - alle Startorte bleiben gleich),
  // erst ab 9-15 km blendet es in die endlose Welt ueber.
  double d=sqrt(x*x+z*z);
  if(d<15000.0){
    double t=sstep(9000,15000,d);
    h=lerpd(terrainClassicH(x,z),h,t);
  }
  return h;
}
// Staedte der Endlos-Welt: grobes 7-km-Raster, pro Zelle entscheidet
// der Hash, ob es eine Stadt gibt (nur auf flachem Land, nicht im
// Ozean/Gebirge, nicht bei der Heimat-Stadt). Das Gelaende wird zur
// Stadt hin sanft auf ein Plateau gezogen, damit Haeuser/Strassen
// nicht am Hang haengen. Kleine Slot-Cache, weil terrainH oft laeuft.
struct CityInfo{bool valid=false,exists=false;
  long long cx=0,cz=0;double x=0,z=0,baseH=0,radius=750;};
static CityInfo cityCache[256];
static const double CITY_CELL=7000.0;
static const CityInfo& cityInfo(long long cx,long long cz){
  unsigned slot=(unsigned)(hash64((uint64_t)cx*0x9E3779B97F4A7C15ULL^
                                  (uint64_t)cz*0xC2B2AE3D27D4EB4FULL)&255u);
  CityInfo&ci=cityCache[slot];
  if(ci.valid&&ci.cx==cx&&ci.cz==cz)return ci;
  ci=CityInfo();ci.valid=true;ci.cx=cx;ci.cz=cz;
  double jx=hash01(cx,cz,0x1111ULL),jz=hash01(cx,cz,0x2222ULL);
  ci.x=(cx+0.22+0.56*jx)*CITY_CELL;
  ci.z=(cz+0.22+0.56*jz)*CITY_CELL;
  ci.radius=620+hash01(cx,cz,0x3333ULL)*360;
  double distHome=sqrt(ci.x*ci.x+ci.z*ci.z);
  double base=terrainRawH(ci.x,ci.z);
  double slope=fabs(terrainRawH(ci.x+520,ci.z)-base)+
               fabs(terrainRawH(ci.x,ci.z+520)-base);
  ci.exists=hash01(cx,cz,0x4444ULL)<0.58&&distHome>16500&&
            base>-4&&base<280&&slope<260&&
            moistureAt(ci.x,ci.z)>0.26;
  ci.baseH=base;
  return ci;
}
static double terrainInfiniteH(double x,double z){
  double h=terrainRawH(x,z);
  long long cx=(long long)floor(x/CITY_CELL);
  long long cz=(long long)floor(z/CITY_CELL);
  for(long long j=cz-1;j<=cz+1;j++)
  for(long long i=cx-1;i<=cx+1;i++){
    const CityInfo&ci=cityInfo(i,j);
    if(!ci.exists)continue;
    double dx=x-ci.x,dz=z-ci.z,d=sqrt(dx*dx+dz*dz);
    double lim=ci.radius+520;
    if(d<lim){ // Plateau: innen flach, Rand weich auslaufen lassen
      double t=sstep(lim,ci.radius*0.72,d)*0.90;
      h=lerpd(h,ci.baseH+5.0,t);
    }
  }
  return h;
}
static double terrainH(double x,double z){
  return worldMode?terrainInfiniteH(x,z):terrainClassicH(x,z);
}
static bool onRunway(double x,double z){return fabs(x)<58&&z>-920&&z<920;}
static bool onApron(double x,double z){return x>70&&x<480&&z>-400&&z<400;}

// ---------- Flugzeug / Physik ----------
struct Plane{
  double x=0,y=5.3,z=720,heading=PI,pitch=0,roll=0,speed=0,vy=0;
  double throttle=0,engine=0,damage=0,msgT=0;
  bool gear=true,flaps=false,brake=false,airborne=false,crashed=false,landed=false;
  bool inWater=false;
  double gearAnim=1,flapAnim=0; // fahren sichtbar ein/aus statt zu springen
  double pitchVel=0,rollVel=0,thrVel=0; // Dreh-/Schub-Raten (geglättet)
  double yawVel=0;                 // Seitenruder-Rate (volle Kontrolle)
  double qw=1,qx=0,qy=0,qz=0;     // Lage-Quaternion (volle Kontrolle)
  double vx=0,vz=0;                // Geschwindigkeits-Vektor (vy oben)
  // Wasserphysik-Zustand (Mehrpunkt-Auftrieb, siehe stepPhysics)
  double buoyPitchVel=0,buoyRollVel=0; // Drehgeschwindigkeiten im Wasser
  double driftX=0,driftZ=0;       // Stroemungs-/Wind-Drift im Wasser
  double waterTime=0;             // Zeit seit Eintauchen (Fluten)
  double waterList=0;             // Schlagseite bei Schaden (rad)
  double dripT=0;                 // Tropf-Spray nach Wasserstart (s)
  // Heli-Collective + Rotor-Drehzahl (0..~1.1, 1 = Nenndrehzahl).
  // Shift hebt den Collective (Rotor schneller = steigen), Alt
  // senkt ihn (Rotor langsamer = sinken), Hover bei 52%.
  double collective=0,rotor01=0.18;
  // Fahrwerk-Federung: Einfederweg + Geschwindigkeit (m, m/s)
  double gearSusp=0,gearSuspVel=0;
  char msg[160]="";
};
// Geglaettete Steuer-Eingaben (-1..1): Steuerflaechen + Physik nutzen
// dieselben Werte, darum bewegt sich das Modell wie es fliegt.
static double inP=0,inR=0,inY=0;
static double inPv=0,inRv=0,inYv=0; // Feder-Geschwindigkeiten der Eingabe
static Vec3 planePoint(double lx,double ly,double lz); // weiter unten
static Plane P;
static double rotorAngle=0,tailRotorAngle=0; // integriert, nie simT*f(t)

// ---------- Crash-Physik (BeamNG-Naeherung) ----------
// Schadenszonen statt nur einer Prozentzahl: Nase, linker/rechter
// Fluegel, Triebwerk, Leitwerk, Fahrwerk. Ab Schwellen reissen
// Teile sichtbar ab (Truemmer fliegen, Modell zeigt Stummel),
// Dellen/Verformung in planePoint(), Russ in pQuad(), Funken/
// Rauch/Feuer als Partikel am Flugzeug (kein 2D-Overlay),
// Flugverhalten aendert sich (Schub/Roll-/Pitch-Bias/Widerstand).
// Reparatur: Menue REPARATUR oder R Neustart. Ehrlich: keine
// echte Soft-Body-Simulation wie BeamNG, aber Zonen+Abreissen.
// CRASH-LOGIK-START (reine Logik, per Test-Harness pruefbar)
struct DmgZones{
  double nose=0,wingL=0,wingR=0,engine=0,tail=0,gear=0,fire=0;
  bool wingLoff=false,wingRoff=false,engineOff=false,tailOff=false;
  bool gearCollapsed=false;
};
static double dmgTotal(const DmgZones&z){
  double t=0.20*z.nose+0.17*z.wingL+0.17*z.wingR+0.20*z.engine
          +0.16*z.tail+0.10*z.gear;
  if(z.wingLoff||z.wingRoff)t=std::max(t,72.0);
  if(z.tailOff)t=std::max(t,78.0);
  if(z.engineOff)t=std::max(t,62.0);
  return clampd(t,0,100);
}
// severity 0..130, rollBias>0 = linke Seite getroffen,
// pitchBias>0 = Nase getroffen, belly = Bauchlandung (Fahrwerk oben)
static void dmgApply(DmgZones&z,double severity,double rollBias,
                     double pitchBias,bool belly){
  double sev=clampd(severity,0,140);
  double left=clampd(0.5+rollBias*0.5,0,1),right=1.0-left;
  double noseF=clampd(0.5+pitchBias*0.5,0,1);
  z.nose=clampd(z.nose+sev*(0.25+0.75*noseF),0,100);
  z.tail=clampd(z.tail+sev*(0.42+0.50*(1.0-noseF)),0,100);
  z.wingL=clampd(z.wingL+sev*(0.25+0.85*left),0,100);
  z.wingR=clampd(z.wingR+sev*(0.25+0.85*right),0,100);
  z.engine=clampd(z.engine+sev*0.62,0,100);
  z.gear=clampd(z.gear+sev*(belly?0.85:0.55),0,100);
  if(z.wingL>=78)z.wingLoff=true;
  if(z.wingR>=78)z.wingRoff=true;
  if(z.engine>=82)z.engineOff=true;
  if(z.tail>=72)z.tailOff=true;
  if(z.gear>=62)z.gearCollapsed=true;
  if(z.engine>=64)z.fire=std::max(z.fire,clampd((z.engine-58)/42.0,0,1));
}
static double dmgThrustFactor(const DmgZones&z){
  if(z.engineOff)return 0.16;
  return clampd(1.0-z.engine*0.0075,0.30,1.0);
}
static double dmgRollBias(const DmgZones&z){ // + = rollt nach links
  return clampd((z.wingL-z.wingR)*0.006
    +(z.wingLoff?0.55:0)-(z.wingRoff?0.55:0),-0.85,0.85);
}
static double dmgPitchBias(const DmgZones&z){ // - = Nase sinkt
  return clampd(-z.tail*0.004-(z.tailOff?0.45:0)-z.nose*0.0015,-0.8,0);
}
static double dmgDragK(const DmgZones&z){ // Zusatz-Widerstand 1/s-Anteil
  return (z.wingL+z.wingR)*0.00045+(z.wingLoff||z.wingRoff?0.05:0)
        +(z.tailOff?0.04:0);
}
// CRASH-LOGIK-ENDE
static DmgZones DMG;
struct Debris{double x,y,z,vx,vy,vz,ang,angV,yaw,sx,sy,sz,life;
              float r,g,b;double yawV=0;bool burning=false;};
static std::vector<Debris> debris;
static void spawnParticle(double,double,double,double,double,double,
                          double,double,float,float,float,float);
static double partRand();
static double waterY(double,double); // definiert im Wasser-Teil
static void spawnDebris(double lx,double ly,double lz,
                        double sx,double sy,double sz,
                        float r,float g,float b,double kick){
  if(debris.size()>90)return;
  Vec3 wp=planePoint(lx,ly,lz);
  double fx=sin(P.heading),fz=cos(P.heading);
  double rx2=-fz,rz2=fx;
  Debris d;
  d.x=wp.x;d.y=wp.y;d.z=wp.z;
  d.vx=fx*P.speed*0.55+rx2*(partRand()-0.5)*kick;
  d.vz=fz*P.speed*0.55+rz2*(partRand()-0.5)*kick;
  d.vy=2.5+partRand()*kick*0.45;
  d.ang=partRand()*6.28;d.angV=(partRand()-0.5)*9;
  d.yaw=P.heading+(partRand()-0.5)*1.2;
  d.yawV=(partRand()-0.5)*4.5;
  d.burning=DMG.fire>0.25&&partRand()<0.45;
  d.sx=sx;d.sy=sy;d.sz=sz;d.life=26;d.r=r;d.g=g;d.b=b;
  debris.push_back(d);
}
// Explosion: Feuerball (Kern->orange->dunkler Rauch), Druckwellen-
// Staubring am Boden, Glueteilchen. Nur bei schwerem Aufprall /
// Crash, nicht bei jeder harten Landung. Partikel am Flugzeug /
// am Boden, kein 2D-Overlay.
static void explosionFx(double strength){
  double fx=sin(P.heading),fz=cos(P.heading);
  int nCore=(int)clampd(26*strength,10,60);
  for(int i=0;i<nCore;i++){ // heller Kern, steigt als Pilz auf
    double a=partRand()*6.283,rr=partRand()*4.5;
    spawnParticle(P.x+cos(a)*rr,P.y-1+partRand()*3,P.z+sin(a)*rr,
      cos(a)*(4+partRand()*10)-fx*P.speed*0.18,7+partRand()*11,
      sin(a)*(4+partRand()*10)-fz*P.speed*0.18,
      0.55+partRand()*0.7,2.6f+(float)strength*1.6f,
      1.0f,0.82f,0.42f,0.92f);
  }
  int nFire=(int)clampd(44*strength,16,90);
  for(int i=0;i<nFire;i++){ // orange Flammenzungen nach aussen/oben
    double a=partRand()*6.283,rr=2+partRand()*7;
    spawnParticle(P.x+cos(a)*rr,P.y-1.5+partRand()*4,P.z+sin(a)*rr,
      cos(a)*(7+partRand()*16)-fx*P.speed*0.22,5+partRand()*10,
      sin(a)*(7+partRand()*16)-fz*P.speed*0.22,
      0.8+partRand()*1.1,3.2f+(float)strength*2.0f,
      1.0f,0.42f+partRand()*0.25f,0.08f,0.88f);
  }
  int nSmoke=(int)clampd(36*strength,14,70);
  for(int i=0;i<nSmoke;i++){ // dunkler Rauch, bleibt laenger stehen
    double a=partRand()*6.283,rr=3+partRand()*9;
    spawnParticle(P.x+cos(a)*rr,P.y+1+partRand()*6,P.z+sin(a)*rr,
      cos(a)*(3+partRand()*7),4.5+partRand()*6.5,
      sin(a)*(3+partRand()*7),
      2.2+partRand()*2.6,4.0f+(float)strength*2.4f,
      0.13f,0.13f,0.15f,0.55f);
  }
  if(!P.inWater){ // Staubring flach am Boden (Druckwelle)
    int nDust=(int)clampd(30*strength,10,60);
    for(int i=0;i<nDust;i++){
      double a=i*6.283/nDust+partRand()*0.2;
      spawnParticle(P.x+cos(a)*5,P.y-2.2,P.z+sin(a)*5,
        cos(a)*(16+partRand()*14),1.2+partRand()*2.2,
        sin(a)*(16+partRand()*14),
        1.1+partRand()*1.2,3.4f,0.55f,0.48f,0.38f,0.45f);
    }
  }
  DMG.fire=std::max(DMG.fire,clampd(0.55*strength,0,1));
}
// Aufprall: Zonen, abgerissene Teile als Truemmer, Funken-Burst.
static void crashImpact(double severity,double rollBias,
                        double pitchBias,bool belly){
  bool wasWL=DMG.wingLoff,wasWR=DMG.wingRoff;
  bool wasEng=DMG.engineOff,wasTail=DMG.tailOff;
  dmgApply(DMG,severity,rollBias,pitchBias,belly);
  P.damage=dmgTotal(DMG);
  double span=ac().span*ac().scale,len=ac().len*ac().scale;
  float ar=0.85f,ag=0.87f,ab=0.90f;
  if(DMG.wingLoff&&!wasWL)
    spawnDebris(-span*0.34,0,len*0.05,span*0.42,0.5,len*0.16,
                ar,ag,ab,16);
  if(DMG.wingRoff&&!wasWR)
    spawnDebris(span*0.34,0,len*0.05,span*0.42,0.5,len*0.16,
                ar,ag,ab,16);
  if(DMG.engineOff&&!wasEng)
    spawnDebris(span*0.16,-1.2,-len*0.10,2.6,2.6,5.5,
                0.35f,0.37f,0.42f,13);
  if(DMG.tailOff&&!wasTail)
    spawnDebris(0,2.2,len*0.42,span*0.34,3.2,len*0.14,
                ar,ag,ab,14);
  // Kleine Truemmer + Funken, Staerke aus severity
  int nDeb=(int)clampd(severity*0.22,2,22);
  for(int i=0;i<nDeb;i++)
    spawnDebris((partRand()-0.5)*span*0.7,(partRand()-0.5)*3,
                (partRand()-0.5)*len*0.7,
                0.8+partRand()*2.4,0.35,0.8+partRand()*2.0,
                0.55f,0.57f,0.62f,10+severity*0.16);
  // Zusaetzliche Kleinteile in Lackierungs-/Metallfarben
  if(severity>38){
    int nExtra=(int)clampd((severity-30)*0.35,4,26);
    for(int i=0;i<nExtra;i++){
      float shade=0.35f+partRand()*0.55f;
      spawnDebris((partRand()-0.5)*span*0.85,(partRand()-0.5)*3.5,
                  (partRand()-0.5)*len*0.8,
                  0.5+partRand()*3.2,0.22+partRand()*0.5,
                  0.5+partRand()*2.6,
                  shade,shade*0.98f,shade*1.05f,12+severity*0.22);
    }
  }
  if(severity>=82&&!P.inWater)explosionFx(clampd(severity/110.0,0.7,1.35));
  else if(severity>=96&&P.inWater)explosionFx(0.55); // Wasserdampf/Feuerball kleiner
  int nSpark=(int)clampd(severity*0.9,6,70);
  double fx=sin(P.heading),fz=cos(P.heading);
  for(int i=0;i<nSpark;i++){
    double side=(partRand()-0.5)*span*0.55;
    spawnParticle(P.x-fz*side,P.y-1.5+partRand()*2.5,P.z+fx*side,
      (partRand()-0.5)*22-fx*P.speed*0.25,2+partRand()*9,
      (partRand()-0.5)*22-fz*P.speed*0.25,
      0.35+partRand()*0.7,0.55f,1.0f,0.72f,0.25f,0.95f);
  }
}
static void repairPlane(){
  DMG=DmgZones();debris.clear();P.damage=0;P.crashed=false;
}
// Truemmer-Physik + Feuer/Rauch/Funken am Flugzeug
static void updateCrashFx(double dt){
  for(size_t i=0;i<debris.size();){
    Debris&d=debris[i];
    d.life-=dt;
    if(d.life<=0){debris.erase(debris.begin()+i);continue;}
    d.vy-=9.81*dt;
    double drag=exp(-0.22*dt);d.vx*=drag;d.vz*=drag; // Luftwiderstand
    d.x+=d.vx*dt;d.y+=d.vy*dt;d.z+=d.vz*dt;
    d.ang+=d.angV*dt;d.yaw+=d.yawV*dt;
    if(d.burning&&partRand()<dt*30) // brennendes Truemmerteil
      spawnParticle(d.x,d.y,d.z,(partRand()-0.5)*2,2.5+partRand()*3,
        (partRand()-0.5)*2,0.5+partRand()*0.6,1.5f,
        1.0f,0.45f+partRand()*0.25f,0.10f,0.85f);
    double ground=std::max(terrainH(d.x,d.z),waterY(d.x,d.z));
    if(d.y<ground+0.4){ // Aufprall: huepfen + Reibung, dann liegen
      d.y=ground+0.4;
      if(d.vy<-3){d.vy=-d.vy*0.32;d.angV*=0.5;d.yawV*=0.6;
        if(!P.inWater&&partRand()<0.7) // Aufprall-Funken am Boden
          for(int k=0;k<5;k++)
            spawnParticle(d.x,d.y,d.z,(partRand()-0.5)*13,
              1.5+partRand()*5,(partRand()-0.5)*13,
              0.3+partRand()*0.4,0.5f,1.0f,0.74f,0.28f,0.95f);
      }else{d.vy=0;d.burning=d.burning&&partRand()<dt*0.5?false:d.burning;}
      d.vx*=std::max(0.0,1.0-3.2*dt);
      d.vz*=std::max(0.0,1.0-3.2*dt);
      d.angV*=std::max(0.0,1.0-2.5*dt);
    }
    i++;
  }
  // Feuer waechst bei schwerem Motorschaden, loescht im Wasser
  if(DMG.engine>64&&!P.inWater)
    DMG.fire=clampd(DMG.fire+dt*0.05,0,1);
  if(P.inWater)DMG.fire=std::max(0.0,DMG.fire-dt*0.35);
  bool smoking=DMG.engine>42||DMG.fire>0.05||P.crashed;
  if(smoking&&partRand()<dt*(18+DMG.fire*70)){
    // Feuer/Rauch an BEIDEN Triebwerkspositionen (bzw. Mitte bei
    // einem Motor), Flammenkegel entgegen der Flugrichtung,
    // Rauch steigt und waechst, Glutpartikel fliegen mit.
    double fx=sin(P.heading),fz=cos(P.heading);
    double side=(ac().engines>1&&partRand()<0.5)?-1:1;
    double ex=ac().engines>1?side*ac().span*0.16:0;
    Vec3 ep=planePoint(ex,-0.8,-ac().len*0.02);
    double roll=partRand();
    if(DMG.fire>0.08&&roll<0.52) // Flamme: Kern hell, Rand orange
      spawnParticle(ep.x+(partRand()-0.5)*2.4,ep.y+partRand()*1.8,
        ep.z+(partRand()-0.5)*2.4,
        -fx*(P.speed*0.34+4)+(partRand()-0.5)*3.5,3.0+partRand()*4.5,
        -fz*(P.speed*0.34+4)+(partRand()-0.5)*3.5,
        0.38+partRand()*0.45,1.6f+DMG.fire*2.2f,
        1.0f,0.40f+partRand()*0.38f,0.08f,0.88f);
    else if(DMG.fire>0.15&&roll<0.62) // Glut / Funkenregen
      spawnParticle(ep.x,ep.y+0.8,ep.z,
        -fx*P.speed*0.45+(partRand()-0.5)*9,2+partRand()*6,
        -fz*P.speed*0.45+(partRand()-0.5)*9,
        0.5+partRand()*0.8,0.55f,1.0f,0.66f,0.22f,0.95f);
    else // Rauch: dunkel, dicht, steigt ueber dem Wrack auf
      spawnParticle(ep.x+(partRand()-0.5)*2,ep.y+1.4,ep.z+(partRand()-0.5)*2,
        -fx*P.speed*0.36+(partRand()-0.5)*2.4,2.6+partRand()*3.2,
        -fz*P.speed*0.36+(partRand()-0.5)*2.4,
        1.4+partRand()*1.8,2.2f+DMG.fire*2.4f,
        0.14f,0.14f,0.16f,0.52f);
  }
  // Sekundaer-Feuer am abgerissenen Fluegelstummel / Heck
  if(DMG.fire>0.35&&(DMG.wingLoff||DMG.wingRoff||DMG.tailOff)
     &&partRand()<dt*26){
    double sx2=DMG.tailOff?0:(DMG.wingLoff?-ac().span*0.17:ac().span*0.17);
    double sz2=DMG.tailOff?ac().len*0.30:0;
    Vec3 tp=planePoint(sx2,0.4,sz2);
    spawnParticle(tp.x,tp.y,tp.z,(partRand()-0.5)*3,3.5+partRand()*4,
      (partRand()-0.5)*3,0.45+partRand()*0.5,1.8f,
      1.0f,0.46f+partRand()*0.28f,0.10f,0.86f);
  }
  // Funken an abgerissenen Stellen / beim Rutschen am Boden
  bool grinding=P.crashed&&P.speed>6&&!P.inWater;
  if(((DMG.wingLoff||DMG.wingRoff)&&P.airborne&&partRand()<dt*22)
     ||(grinding&&partRand()<dt*60)){
    double side=DMG.wingLoff?-1:1;
    if(grinding)side=partRand()<0.5?-1:1;
    Vec3 tp=planePoint(side*ac().span*0.20,-1.2,0);
    spawnParticle(tp.x,tp.y,tp.z,(partRand()-0.5)*16,
      1.5+partRand()*6,(partRand()-0.5)*16,
      0.3+partRand()*0.5,0.5f,1.0f,0.74f,0.28f,0.95f);
  }
}

// ---------- Volle Kontrolle (8. Runde) ----------
// AN: Lage als Quaternion ohne Pitch/Roll-Klemmen (Looping,
// Ruecken-/Messerflug, senkrechter Sturzflug), Flugweg als Vektor.
// AUS waehrend Kunstflug: Modus 2 richtet sanft per Slerp aus,
// erst dann greift wieder die klassische Euler-Steuerung - kein
// Sprung, kein Gimbal-Lock, Quaternion wird jeden Schritt normiert.
// Einstellung wird pro Instanz gespeichert (inflight-settings.txt
// im Instanzen-Ordner), Umschalten per Menue oder Taste K.
static bool fullControl=false;
static int attitudeMode=0; // 0 klassisch, 1 volle Kontrolle, 2 Ausrichten
static double basisR[3]={1,0,0},basisU[3]={0,1,0},basisF[3]={0,0,-1};
static std::string instanceName="standard"; // --instanz vom Launcher
static void saveSettings(); // definiert bei den Einstellungen
struct QuatD{double w,x,y,z;};
static QuatD quatMul(const QuatD&a,const QuatD&b){
  return{a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
         a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
         a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
         a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};}
static QuatD quatAxis(double ax,double ay,double az,double ang){
  double h=ang/2,sh=sin(h);return{cos(h),ax*sh,ay*sh,az*sh};}
// Euler (Kurs/Pitch/Roll wie planePoint) -> Quaternion:
// q = RotY(Kurs-PI) * RotX(Pitch) * RotZ(Roll), lokal Nase=-Z.
static QuatD quatFromEuler(double heading,double pitch,double roll){
  return quatMul(quatAxis(0,1,0,heading-PI),
         quatMul(quatAxis(1,0,0,pitch),quatAxis(0,0,1,roll)));}
static bool quatFiniteNorm(){ // normieren, false bei NaN/Inf/Null
  double n=sqrt(P.qw*P.qw+P.qx*P.qx+P.qy*P.qy+P.qz*P.qz);
  if(!std::isfinite(n)||n<1e-9)return false;
  P.qw/=n;P.qx/=n;P.qy/=n;P.qz/=n;return true;}
static void quatToBasis(){ // Spalten R/U/B (B=-Nase) aus Quaternion
  double w=P.qw,x=P.qx,y=P.qy,z=P.qz;
  basisR[0]=1-2*(y*y+z*z);basisR[1]=2*(x*y+w*z);basisR[2]=2*(x*z-w*y);
  basisU[0]=2*(x*y-w*z);basisU[1]=1-2*(x*x+z*z);basisU[2]=2*(y*z+w*x);
  basisF[0]=-(2*(x*z+w*y));basisF[1]=-(2*(y*z-w*x));
  basisF[2]=-(1-2*(x*x+y*y));}
// Kurs/Pitch/Roll fuer HUD/Kamera/Warnungen aus der Quaternion
// ableiten (Pitch -90..+90, Roll klappt im Rueckenflug um - der
// kuenstliche Horizont zeigt das korrekt an).
static void syncEulerFromQuat(){
  quatToBasis();
  double horiz=sqrt(basisF[0]*basisF[0]+basisF[2]*basisF[2]);
  if(horiz>0.04)P.heading=atan2(basisF[0],basisF[2]);
  P.pitch=asin(clampd(basisF[1],-1,1));
  P.roll=atan2(basisR[1],basisU[1]);}
static void initQuatFromEuler(){
  QuatD q=quatFromEuler(P.heading,P.pitch,P.roll);
  P.qw=q.w;P.qx=q.x;P.qy=q.y;P.qz=q.z;quatFiniteNorm();quatToBasis();
  P.vx=sin(P.heading)*P.speed;P.vz=cos(P.heading)*P.speed;
  P.yawVel=0;}
static void setFullControl(bool on,bool announce=true){
  fullControl=on;
  if(on){
    if(P.airborne&&!isHeli()&&!P.crashed){
      initQuatFromEuler();attitudeMode=1;}
    if(announce){snprintf(P.msg,sizeof(P.msg),isHeli()?
      "VOLLE KONTROLLE AN (Heli bleibt begrenzt, K = aus)":
      "VOLLE KONTROLLE AN - Looping/Rueckenflug! K = aus");
      P.msgT=5;}
  }else{
    if(attitudeMode==1){attitudeMode=2; // sanft ausrichten
      if(announce){snprintf(P.msg,sizeof(P.msg),
        "VOLLE KONTROLLE AUS - Flugzeug richtet sich aus");
        P.msgT=4;}}
    else if(announce){snprintf(P.msg,sizeof(P.msg),
      "VOLLE KONTROLLE AUS - normale Steuerung (K = an)");P.msgT=4;}
  }
  sfxClick();saveSettings();}
// ---------- V2 Beta: Stall/Traegheit schaltbar + Tricks ----------
// Standard beides AN, pro Instanz gespeichert (inflight-settings.txt).
// Tasten: J = Stall, T = Traegheit (K bleibt volle Kontrolle).
static bool stallOn=true,inertiaOn=true;
static int trickScore=0;              // Trick-Punkte (gespeichert)
static char trickMsg[64]="";          // z. B. "LOOPING +50"
static double trickMsgT=0;
static double trickPitchAcc=0,trickRollAcc=0;   // Loop-/Roll-Winkel
static double trickPitchIdle=0,trickRollIdle=0;
static double knifeT=0,invertedT=0,tailT=0;
static bool knifeArmed=true,invertedArmed=true,tailArmed=true;
static int cobraStage=0,hammerStage=0;
static double cobraT=0,hammerT=0,cobraHead=0,hammerHead=0,cobraArmSpeed=0;
static double hammerMaxDiff=0;
static void resetTrickState(){
  trickPitchAcc=trickRollAcc=0;trickPitchIdle=trickRollIdle=0;
  knifeT=invertedT=tailT=0;
  knifeArmed=invertedArmed=tailArmed=true;
  cobraStage=hammerStage=0;cobraT=hammerT=0;
}
static void awardTrick(const char*name,int pts){
  trickScore+=pts;
  snprintf(trickMsg,sizeof(trickMsg),"%s +%d",name,pts);
  trickMsgT=3.5;sfxClick();saveSettings();
}
// Schub/Gewicht bei ~0 Tempo (Hover ehrlich): Kampf-/Mach-Jets
// >1 = hovern bei Vollschub, Prop/Airliner <1 = sinken ehrlich,
// Halbschub reicht auch beim Jet nicht. Bei Fahrt geht der
// Schub weich in den bisherigen Arcade-Schub ueber (kein Bruch
// im normalen Fluggefuehl).
static double thrustWeightRatio(){
  switch(ac().model){
    case 1:return 1.12;  // Kampfjet: hovert bei Vollschub
    case 12:return 1.35; // Mach-Jet
    case 11:return 0.88; // Stealth-Bomber: sinkt langsam
    case 5:return ac().scale<0.65?1.08:0.92; // Kunstflug/Bizjet
    case 0:return 0.78;  // Airliner
    case 3:return 0.72;  // Jumbo
    case 10:return 0.80; // Cargo/Hochdecker
    case 6:return 0.68;  // Turboprop
    case 9:return 0.66;  // Doppeldecker
    case 2:case 8:return 0.62; // Prop/Wasser
    case 7:return 0.08;  // Segler: fast kein Schub
    default:return 0.75;
  }
}
static bool hoverRegime(){ // Nase hoch + langsam, volle Kontrolle
  return attitudeMode==1&&P.airborne&&basisF[1]>0.50&&
         P.speed<stallSpeedEff(P.flaps,P.y)*1.05;
}
static void setStallOn(bool on){
  stallOn=on;
  snprintf(P.msg,sizeof(P.msg),on?
    "STALL AN - Auftrieb reisst unter Stall-Tempo ab (J)":
    "STALL AUS - kein Absacken, keine Stall-Warnung (J)");
  P.msgT=4;sfxClick();saveSettings();
}
static void setInertiaOn(bool on){
  inertiaOn=on;
  snprintf(P.msg,sizeof(P.msg),on?
    "TRAEGHEIT AN - ruhige, schwere Steuerung (T)":
    "TRAEGHEIT AUS - ca. 4x direkter, Spool fast sofort (T)");
  P.msgT=4;sfxClick();saveSettings();
}
// Trick-Erkennung (nur volle Kontrolle, in der Luft). Dezent:
// nur Punkte-Zeile im HUD, kein Effekt-Overlay.
static void updateTricks(double dt){
  if(trickMsgT>0)trickMsgT-=dt;
  if(!P.airborne||P.crashed||attitudeMode!=1||isHeli()){
    trickPitchAcc=trickRollAcc=0;knifeT=invertedT=tailT=0;
    cobraStage=hammerStage=0;return;
  }
  double stallEff=stallSpeedEff(P.flaps,P.y);
  if(stallEff<1)stallEff=1;
  bool upright=basisU[1]>0.65;
  trickPitchAcc+=P.pitchVel*dt;
  trickRollAcc+=P.rollVel*dt;
  if(upright&&fabs(trickPitchAcc)>=5.5){
    awardTrick("LOOPING",50);trickPitchAcc=0;}
  if(upright&&fabs(trickRollAcc)>=5.5){
    awardTrick("BARREL ROLL",50);trickRollAcc=0;}
  if(upright&&fabs(P.pitchVel)<0.06)trickPitchIdle+=dt;
  else trickPitchIdle=0;
  if(trickPitchIdle>1.2)trickPitchAcc=0;
  if(upright&&fabs(P.rollVel)<0.06)trickRollIdle+=dt;
  else trickRollIdle=0;
  if(trickRollIdle>1.2)trickRollAcc=0;
  bool knife=fabs(basisR[1])>0.82&&fabs(basisU[1])<0.38&&
             fabs(basisF[1])<0.60&&P.speed>stallEff*0.75;
  if(knife){knifeT+=dt;
    if(knifeT>=1.2&&knifeArmed){awardTrick("KNIFE-EDGE",40);
      knifeArmed=false;}}
  else{knifeT=0;knifeArmed=true;}
  bool inv=basisU[1]<-0.72&&fabs(basisF[1])<0.55&&
           P.speed>stallEff*0.75;
  if(inv){invertedT+=dt;
    if(invertedT>=1.5&&invertedArmed){awardTrick("RUECKENFLUG",40);
      invertedArmed=false;}}
  else{invertedT=0;invertedArmed=true;}
  double fwdVel=P.vx*basisF[0]+P.vy*basisF[1]+P.vz*basisF[2];
  if(basisF[1]>0.72&&fwdVel<-8){tailT+=dt;
    if(tailT>=0.55&&tailArmed){awardTrick("TAILSLIDE",80);
      tailArmed=false;}}
  else tailT=std::max(0.0,tailT-dt*2);
  if(fwdVel>stallEff*0.9)tailArmed=true;
  if(cobraStage==0){
    if(P.speed>stallEff*1.7&&basisF[1]<0.45){
      cobraStage=1;cobraT=0;cobraHead=P.heading;
      cobraArmSpeed=P.speed;}
  }else if(cobraStage==1){
    cobraT+=dt;
    if(basisF[1]>0.78&&P.speed<std::max(stallEff*1.35,
                                        cobraArmSpeed*0.68))
      cobraStage=2;
    else if(cobraT>6||(P.speed<stallEff*0.9&&basisF[1]<0.4))
      cobraStage=0;
  }else{
    cobraT+=dt;
    if(basisF[1]<0.35){
      if(fabs(angDiff(P.heading,cobraHead))<1.3)
        awardTrick("COBRA",80);
      cobraStage=0;
    }else if(cobraT>7||(P.speed<stallEff*0.35&&basisF[1]>0.9))
      cobraStage=0;
  }
  if(hammerStage==0){
    if(basisF[1]>0.88&&P.speed>stallEff*0.8){
      hammerStage=1;hammerT=0;hammerHead=P.heading;
      hammerMaxDiff=0;}
  }else if(hammerStage==1){
    hammerT+=dt;
    if(P.speed<stallEff*0.85)hammerStage=2;
    else if(basisF[1]<0.15||hammerT>8)hammerStage=0;
  }else{
    hammerT+=dt;
    // Kurs klappt am Top um ~180 Grad um und rotiert im Fallen
    // weiter - darum die groesste Differenz der Top-Phase zaehlen.
    hammerMaxDiff=std::max(hammerMaxDiff,
                           fabs(angDiff(P.heading,hammerHead)));
    if(basisF[1]<0.35){
      if(hammerMaxDiff>2.4)
        awardTrick("HAMMERHEAD",90);
      hammerStage=0;
    }else if(hammerT>12)hammerStage=0;
  }
}
// ---------- Partikel (Spritzer, Rauch, Wirbelschleppen) ----------
struct Particle{double x,y,z,vx,vy,vz,life,maxLife,size;float r,g,b,a;};
static std::vector<Particle> particles;
static void spawnParticle(double x,double y,double z,double vx,double vy,double vz,
                          double life,double size,float r,float g,float b,float a){
  if(particles.size()>700)return; // harte Obergrenze
  particles.push_back({x,y,z,vx,vy,vz,life,life,size,r,g,b,a});
}
static void updateParticles(double dt){
  for(size_t i=0;i<particles.size();){
    Particle&q=particles[i];q.life-=dt;
    if(q.life<=0){particles[i]=particles.back();particles.pop_back();continue;}
    q.vy-=3.2*dt;                 // leichter Fall (Spritzer staerker)
    if(q.b>q.r*1.2f&&q.a>0.3f)q.vy-=9.0*dt; // Wasser faellt echt
    double dragK=exp(-0.55*dt);q.vx*=dragK;q.vz*=dragK;
    q.x+=q.vx*dt;q.y+=q.vy*dt;q.z+=q.vz*dt;
    q.size+=dt*2.6;               // Rauch/Spritzer breiten sich aus
    i++;
  }
}
static unsigned partRng=1234567;
static double partRand(){partRng=partRng*1664525u+1013904223u;
  return ((partRng>>9)&0x7FFFFF)/8388608.0;} // 0..1
static int camMode=0,dayMode=0,winW=1280,winH=720;
static double camYaw=0,camPitch=0.22,camDist=54,simT=0,warnFlash=0;
static bool keys[256]={0};
static bool camSnap=true; // Kamera beim naechsten Frame hart setzen
// ---------- Wind + Boeen ----------
// Ein Wind fuer alles: Drift in der Luft, Boeen-Turbulenz,
// Wasser-Drift/Weathervaning und der Windsack an der Bahn zeigen
// denselben Wind. Richtung wandert langsam, Boeen kommen in
// Wellen (drei ueberlagerte Sinus), Staerke nach Wetter, mit
// Bodenreibung unten und Jetstream-Band um 10,5 km.
static double windDirAngle(){ // wohin der Wind weht (0 = +Z/Sued)
  return 0.7+0.45*sin(simT*0.013)+0.20*sin(simT*0.047+2.0);}
static void windVec(double y,double&wx,double&wz,double&gust01){
  double base=3.4; // klar: leichter Wind
  switch(effectiveWeather()){
    case 1:base=8.0;break;  // Regen: frischer Wind + Boeen
    case 2:base=5.2;break;  // Schnee
    case 3:base=1.9;break;  // Nebel: fast windstill
    default:break;
  }
  double gust=clampd(0.5+0.28*sin(simT*0.83)+0.22*sin(simT*2.17+1.7)
                     +0.14*sin(simT*4.9+0.6),0,1);
  gust01=gust;
  double dir=windDirAngle();
  double prof=0.62+0.38*sstep(0,700,y); // unten bremst der Boden
  double jy=(y-10500.0)/2700.0;
  double jet=24.0*exp(-jy*jy);          // Jetstream in Reisehoehe
  double spd=base*(0.72+0.55*gust)*prof+jet;
  wx=sin(dir)*spd;wz=cos(dir)*spd;
}
// Kondensstreifen nur in kalter Hoehenluft: unten gibt es keine
// (frueher schon ab 900 m - unrealistisch), das Band liegt um
// 7-15 km, ganz oben in trockener Stratosphaerenluft werden sie
// wieder duenner. Schub + feuchte Luft (Regen/Nebel) verstaerken.
static double contrailAlpha(double maxA){
  if(!P.airborne||P.engine<0.08)return 0;
  double band=sstep(6200,8600,P.y)*(1.0-0.55*sstep(15000,21500,P.y));
  double hum=(effectiveWeather()==1||effectiveWeather()==3)?1.15:1.0;
  return clampd(maxA*band*(0.30+0.70*P.engine)*hum,0,maxA);
}
// ---------- Wasser: dynamische Wellen (GTA-Naeherung) ----------
// Zwei Schichten, Physik und sichtbare Oberflaeche identisch:
// 1) Ambient-Wellen: 4 Gerstner-/Stokes-Komponenten in Wind-
//    richtung (Hauptwelle, Kreuzsee, Chop, Duenung). Dispersion
//    omega=sqrt(g*k) (lange Wellen laufen schneller), Stokes-
//    Term (q/2)*cos(2*Phase) macht Kaemme spitz und Taeler flach
//    wie Gerstner, Amplitude nach Wetter/Winter/Boeen, im
//    Flachwasser Shoaling (hoeher, dann brechend flacher).
//    Fernwasser rechnet exakt diese Formel im HLSL-/GLSL-Vertex-
//    Shader (Windrichtung + Amplitude als Uniforms wat1/wat2).
// 2) Dynamisches Wellen-Gitter (Wellengleichung) um das Flugzeug:
//    Kielwasser, Bugwelle, Verdrangung, Eintauch-Impuls, Heli-
//    Downwash, Boot und Regen speisen als Quellen ein; Wellen
//    breiten sich mit c=sqrt(g*Tiefe) aus, reflektieren am Ufer
//    (Landzellen = Neumann-Rand), daempfen im Flachen staerker
//    und am Gitterrand (Sponge, keine Reflexion vom Patch-Rand).
//    Das Nahfeld wird pro Frame als Gitter mit exakt waterY()
//    gebaut, der Mehrpunkt-Auftrieb tastet dieselbe Hoehe ab -
//    das eigene Kielwasser schaukelt das Flugzeug also echt.
// WATER-LOGIK-START (reine Logik, per Test-Harness pruefbar)
struct WaveComp{double amp,k,off,q;}; // Amplitude, Wellenzahl,
// Richtungs-Offset zum Wind, Stokes-Steilheit q
static const WaveComp WAVE_COMPS[5]={
  {0.34,0.035, 0.00,0.55},  // Haupt-Windwelle, lambda ~180 m
  {0.20,0.066, 0.62,0.45},  // Kreuzsee,        lambda ~95 m
  {0.10,0.114,-0.85,0.35},  // Chop,            lambda ~55 m
  {0.42,0.020, 2.65,0.30},  // Duenung fast gegen den Wind, ~314 m
  {0.06,0.190, 1.90,0.25}}; // feiner Wind-Chop, lambda ~33 m
// Ambient-Welle an einem Punkt: Hoehe, Steigung, Vertikaltempo
// und horizontale Gerstner-Verschiebung (dx,dz fuer das Nahfeld).
static void ambientWaveEval(double x,double z,double t,double windDir,
                            double ampScale,double shoal,
                            double&h,double&sx,double&sz,double&vel,
                            double&dx,double&dz){
  double wx=sin(windDir),wz=cos(windDir);
  h=sx=sz=vel=dx=dz=0;
  for(int i=0;i<5;i++){
    const WaveComp&c=WAVE_COMPS[i];
    double co=cos(c.off),so=sin(c.off);
    double dirx=wx*co+wz*so,dirz=wz*co-wx*so; // Wind um off drehen
    double omega=sqrt(9.81*c.k);              // Tiefwasser-Dispersion
    double ph=c.k*(dirx*x+dirz*z)-omega*t;
    double norm=1.0+0.5*c.q;
    double cp=cos(ph),sp=sin(ph); // cos2/sin2 per Identitaet (CPU)
    double f=(cp+0.5*c.q*(2*cp*cp-1))/norm;         // spitzer Kamm
    double df=(-sp-c.q*2*sp*cp)/norm;               // df/dPhase
    double a=c.amp*ampScale*shoal;
    h+=a*f;
    sx+=a*df*c.k*dirx;sz+=a*df*c.k*dirz;
    vel+=a*df*(-omega);
    dx-=dirx*a*c.q*cp;dz-=dirz*a*c.q*cp;            // Gerstner-XZ
  }
}
// Ein Schritt der Wellengleichung auf einem N x N Gitter.
// depth[i] = Wassertiefe (m, <=0 = Land), solid = Ufer/Landzelle.
// Land-Nachbarn zaehlen als der eigene Wert (Neumann): die Welle
// reflektiert am Ufer statt durch die Wand zu laufen.
static void dynWaveStep(float*h,float*v,const float*depth,
                        const bool*solid,int N,double cell,double dt){
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){
    int id=j*N+i;
    if(solid[id]){h[id]=0;v[id]=0;continue;}
    double hc=h[id];
    double hl=(i>0&&!solid[id-1])?h[id-1]:hc;   // Ufer = Spiegel
    double hr=(i<N-1&&!solid[id+1])?h[id+1]:hc;
    double hu=(j>0&&!solid[id-N])?h[id-N]:hc;
    double hd=(j<N-1&&!solid[id+N])?h[id+N]:hc;
    double lap=hl+hr+hu+hd-4.0*hc;
    double d=clampd(depth[id],1.2,14.0);
    double c2=9.81*d;                            // c=sqrt(g*Tiefe)
    // Daempfung: Grundreibung im Flachen + Sponge am Gitterrand
    double edge=std::min(std::min(i,N-1-i),std::min(j,N-1-j));
    double sponge=edge<7?(7.0-edge)/7.0:0.0;
    double damp=0.10+0.55*clampd(1.0-depth[id]/9.0,0,1)
               +2.6*sponge*sponge;
    double nv=(v[id]+c2*lap/(cell*cell)*dt)*exp(-damp*dt);
    v[id]=(float)clampd(nv,-6.0,6.0);
  }
  for(int id=0;id<N*N;id++){
    if(solid[id]){h[id]=0;continue;}
    h[id]=(float)clampd(h[id]+v[id]*dt,-1.8,1.8);
  }
}
// Heli-Collective-Logik: Hover-Punkt + Rotor-Ziel + Steigrate.
static double heliHoverCollective(double speed,double dens){
  // 52% im Schweben; Fahrt gibt Translational Lift (Hover-Punkt
  // sinkt), duenne Luft braucht mehr Collective (steigt).
  return clampd(0.52-0.11*sstep(4,38,fabs(speed))
                +(1.0-clampd(dens,0,1))*0.30,0.30,0.95);
}
static double heliRotorTarget(double collective){
  return 0.18+0.92*clampd(collective,0,1); // Hover ~0.66, voll 1.10
}
static double heliClimbRate(double collective,double rotor01,
                            double speed,double dens,double agl){
  double hover=heliHoverCollective(speed,dens);
  double lift=clampd(collective,0,1)-hover;
  // Rotor-Drehzahl traegt quadratisch mit: Rotor langsamer als
  // zum Collective passend (Spool-Lag) = weniger Auftrieb.
  double rotorF=clampd(rotor01/std::max(0.2,heliRotorTarget(collective)),
                       0.35,1.15);
  double tVy=(lift>0?lift*52.0:lift*58.0)*(0.45+0.55*rotorF*rotorF);
  // Bodeneffekt: unter einer Rotorebene Hoehe traegt es besser,
  // der Hover-Punkt fuehlt sich dort niedriger an (Luftkissen).
  if(agl<26)tVy+=clampd(collective,0,1)*3.4*(1.0-agl/26.0);
  return clampd(tVy,-26.0,26.0);
}
// WATER-LOGIK-ENDE
static const double WATER_Y=-16.0;
// Wetter-/Winter-Amplitude der Ambient-Wellen (Regen = rauher,
// Nebel = fast glatt, Winter = Eisbrei daempft die Wellen).
static double waveAmpScale(){
  double a=1.0;
  switch(effectiveWeather()){
    case 1:a=1.55;break;  // Regen: frischer Wind, groessere Wellen
    case 2:a=1.15;break;  // Schnee
    case 3:a=0.45;break;  // Nebel: fast windstill, glattes Wasser
    default:break;
  }
  if(winterOn())a*=0.55;  // Winter: Eisbrei/Schollen daempfen
  double gust=clampd(0.5+0.28*sin(simT*0.83)+0.22*sin(simT*2.17+1.7)
                     +0.14*sin(simT*4.9+0.6),0,1);
  return a*(0.82+0.36*gust); // Boeen lassen die See mitatmen
}
// Dynamisches Gitter: 97x97 Punkte, 6-m-Zellen = 576 m Patch
// (feiner als frueher 65x65/9 m: Kielwasser + Bugwelle bleiben
// als scharfe, ausbreitende Wellen sichtbar statt weicher Fleck).
static const int DW_N=97;
static const double DW_CELL=6.0;
static float dwH[DW_N*DW_N]={0},dwV[DW_N*DW_N]={0};
static float dwDepth[DW_N*DW_N]={0};
static bool dwSolid[DW_N*DW_N]={0};
static bool dwActive=false;
static double dwOx=0,dwOz=0;      // Weltkoordinate von Punkt (0,0)
static double dwAccum=0,dwSrcT=0;
static void dwFillDepthCell(int i,int j){
  double wx=dwOx+i*DW_CELL,wz=dwOz+j*DW_CELL;
  int id=j*DW_N+i;
  double th=terrainH(wx,wz);
  dwDepth[id]=(float)(WATER_Y-th);
  dwSolid[id]=th>WATER_Y-0.35;    // Ufer/Land reflektiert
  if(dwSolid[id]){dwH[id]=0;dwV[id]=0;}
}
static void dwInit(double cx,double cz){
  dwOx=floor((cx-(DW_N-1)*DW_CELL/2)/DW_CELL)*DW_CELL;
  dwOz=floor((cz-(DW_N-1)*DW_CELL/2)/DW_CELL)*DW_CELL;
  for(int id=0;id<DW_N*DW_N;id++){dwH[id]=0;dwV[id]=0;}
  for(int j=0;j<DW_N;j++)for(int i=0;i<DW_N;i++)dwFillDepthCell(i,j);
  dwActive=true;dwAccum=0;
}
// Gitter um ganze Zellen verschieben (Wellen bleiben in der Welt
// liegen, nur neue Randstreifen bekommen frische Tiefenwerte).
static void dwShift(int dcx,int dcz){
  static float tH[DW_N*DW_N],tV[DW_N*DW_N],tD[DW_N*DW_N];
  static bool tS[DW_N*DW_N];
  for(int j=0;j<DW_N;j++)for(int i=0;i<DW_N;i++){
    int si=i+dcx,sj=j+dcz,id=j*DW_N+i;
    if(si>=0&&si<DW_N&&sj>=0&&sj<DW_N){
      int sid=sj*DW_N+si;
      tH[id]=dwH[sid];tV[id]=dwV[sid];tD[id]=dwDepth[sid];
      tS[id]=dwSolid[sid];
    }else{tH[id]=0;tV[id]=0;tD[id]=-9999;tS[id]=false;}
  }
  dwOx+=dcx*DW_CELL;dwOz+=dcz*DW_CELL;
  for(int id=0;id<DW_N*DW_N;id++){
    dwH[id]=tH[id];dwV[id]=tV[id];dwDepth[id]=tD[id];
    dwSolid[id]=tS[id];
  }
  for(int j=0;j<DW_N;j++)for(int i=0;i<DW_N;i++)
    if(dwDepth[j*DW_N+i]<-9000.0f)dwFillDepthCell(i,j);
}
static bool dwInside(double x,double z){
  return dwActive&&x>=dwOx&&z>=dwOz&&
         x<=dwOx+(DW_N-1)*DW_CELL&&z<=dwOz+(DW_N-1)*DW_CELL;
}
static double dwSample(const float*arr,double x,double z){
  if(!dwInside(x,z))return 0;
  double gx=clampd((x-dwOx)/DW_CELL,0,DW_N-1.001);
  double gz=clampd((z-dwOz)/DW_CELL,0,DW_N-1.001);
  int i=(int)gx,j=(int)gz;double fx=gx-i,fz=gz-j;
  int id=j*DW_N+i;
  return lerpd(lerpd(arr[id],arr[id+1],fx),
               lerpd(arr[id+DW_N],arr[id+DW_N+1],fx),fz);
}
// Quellen-Einspeisung: Gauss-Impuls auf die Vertikalgeschwindigkeit
// des Gitters (positiv = Wasser wird hochgedrueckt/Bugwelle,
// negativ = Verdrangungs-Tal/Downwash-Delle). Breitet sich danach
// als echte Welle aus und schaukelt alles, was darauf schwimmt.
static void dwInject(double x,double z,double radius,double impulse){
  if(!dwActive||radius<=0)return;
  int i0=(int)floor((x-radius*2.2-dwOx)/DW_CELL);
  int i1=(int)ceil((x+radius*2.2-dwOx)/DW_CELL);
  int j0=(int)floor((z-radius*2.2-dwOz)/DW_CELL);
  int j1=(int)ceil((z+radius*2.2-dwOz)/DW_CELL);
  for(int j=std::max(j0,0);j<=std::min(j1,DW_N-1);j++)
  for(int i=std::max(i0,0);i<=std::min(i1,DW_N-1);i++){
    int id=j*DW_N+i;
    if(dwSolid[id])continue;
    double dx=dwOx+i*DW_CELL-x,dz=dwOz+j*DW_CELL-z;
    double r2=(dx*dx+dz*dz)/(radius*radius);
    if(r2>4.8)continue;
    dwV[id]=(float)clampd(dwV[id]+impulse*exp(-r2*1.6),-6.0,6.0);
  }
}
// Eintauch-/Splash-Impuls (Notwasserung, Wasserstart-Abloesung)
static void waterSplashImpulse(double x,double z,double strength,
                               double radius){
  dwInject(x,z,radius,-strength*1.8);        // erst Delle...
  dwInject(x,z,radius*1.9,strength*1.08);    // ...dann Ringwelle
}
// Shoaling-Faktor aus der Gitter-Tiefe (1 = tiefes Wasser)
static double waterShoal(double x,double z){
  if(!dwInside(x,z))return 1.0;
  double depth=dwSample(dwDepth,x,z);
  double g=(depth-6.0)/5.0;
  return 0.50+0.50*sstep(0,20,depth)+0.22*exp(-g*g);
}
static double waterY(double x,double z){
  double h,sx,sz,vel,dx,dz;
  ambientWaveEval(x,z,simT,windDirAngle(),waveAmpScale(),
                  waterShoal(x,z),h,sx,sz,vel,dx,dz);
  return WATER_Y+h+dwSample(dwH,x,z); // Ambient + dynamische Welle
}
// Steigung der Oberflaeche (Boot + Schaukeln): analytisch fuer
// Ambient, Gitter-Gradient fuer die dynamische Welle.
static void waterSlope(double x,double z,double&sx,double&sz){
  double h,vel,dx,dz;
  ambientWaveEval(x,z,simT,windDirAngle(),waveAmpScale(),
                  waterShoal(x,z),h,sx,sz,vel,dx,dz);
  if(dwInside(x,z)){
    double e=DW_CELL;
    sx+=(dwSample(dwH,x+e,z)-dwSample(dwH,x-e,z))/(2*e);
    sz+=(dwSample(dwH,x,z+e)-dwSample(dwH,x,z-e))/(2*e);
  }
}
// Vertikalgeschwindigkeit der Oberflaeche: Auftriebs-Daempfung
// wirkt gegen die Relativbewegung zum Wasser, das sich selbst
// hebt und senkt (Ambient analytisch + Gitter-Geschwindigkeit).
static double waterVelY(double x,double z){
  double h,sx,sz,vel,dx,dz;
  ambientWaveEval(x,z,simT,windDirAngle(),waveAmpScale(),
                  waterShoal(x,z),h,sx,sz,vel,dx,dz);
  return vel+dwSample(dwV,x,z);
}
// Horizontale Gerstner-Verschiebung fuer das Nahfeld-Gitter
static void waterGerstnerXZ(double x,double z,double&dx,double&dz){
  double h,sx,sz,vel;
  ambientWaveEval(x,z,simT,windDirAngle(),waveAmpScale(),
                  waterShoal(x,z),h,sx,sz,vel,dx,dz);
}
// Nahfeld-Punkt in EINER Ambient-Auswertung (Hoehe + Gerstner-XZ),
// damit das Gitter pro Frame nicht doppelt Trig rechnet.
static void waterNearPoint(double x,double z,double&y,
                           double&dx,double&dz){
  double h,sx,sz,vel;
  ambientWaveEval(x,z,simT,windDirAngle(),waveAmpScale(),
                  waterShoal(x,z),h,sx,sz,vel,dx,dz);
  y=WATER_Y+h+dwSample(dwH,x,z);
}
// Uniforms fuer HLSL/GLSL: wat1 = Windrichtung XZ, Ambient-
// Amplitude, Winter-Faktor; wat2 = Patch-Mitte XZ, Patch-Radius
// (0 = kein Nahfeld), Zeit-Skalierung der Chop-Normalen.
static void waterShaderParams(float wat1[4],float wat2[4]){
  double wd=windDirAngle();
  wat1[0]=(float)sin(wd);wat1[1]=(float)cos(wd);
  wat1[2]=(float)waveAmpScale();wat1[3]=winterOn()?1.0f:0.0f;
  double half=(DW_N-1)*DW_CELL/2;
  wat2[0]=(float)(dwOx+half);wat2[1]=(float)(dwOz+half);
  wat2[2]=dwActive?(float)half:0.0f;
  wat2[3]=(float)(0.6+0.4*waveAmpScale());
}
static bool isWaterAt(double x,double z); // unten definiert
// Segelboot-Position (eine Formel fuer Physik-Quelle + Modell)
static void boatPos(double&bx,double&bz,double&fx,double&fz){
  double a=simT*0.021;
  bx=3000+sin(a)*600;bz=7200+cos(a)*600;
  fx=cos(a);fz=-sin(a); // Fahrtrichtung (Tangente)
}
// Dynamisches Gitter fortschreiben + Quellen einspeisen.
// Laeuft in stepPhysics (Substeps <=1/120 s), Gitter selbst mit
// festem 1/30-s-Schritt (stabil, c*dt/dx ~ 0.04).
static void updateDynamicWater(double dt){
  bool nearWater=P.inWater||
    (terrainH(P.x,P.z)<WATER_Y+6&&P.y<WATER_Y+170);
  if(!nearWater){dwActive=false;return;}
  if(!dwActive){dwInit(P.x,P.z);}
  else{
    double half=(DW_N-1)*DW_CELL/2;
    double cx=dwOx+half,cz=dwOz+half;
    int dcx=(int)floor((P.x-cx)/DW_CELL);
    int dcz=(int)floor((P.z-cz)/DW_CELL);
    if(abs(dcx)>=DW_N/2||abs(dcz)>=DW_N/2)dwInit(P.x,P.z); // Teleport
    else if(dcx||dcz)dwShift(dcx,dcz);
  }
  dwAccum+=dt;
  const double h=1.0/30.0;
  int guard=0;
  while(dwAccum>=h&&guard++<4){
    dwAccum-=h;
    dynWaveStep(dwH,dwV,dwDepth,dwSolid,DW_N,DW_CELL,h);
  }
  if(dwAccum>h)dwAccum=h; // Frame-Drop: keine Nachhol-Spirale
  // Quellen mit 20 Hz einspeisen (Impulse unten entsprechend
  // halbiert): Kielwasser wird eine durchgehende Linie statt
  // einzelner Tupfen bei schnellem Gleiten.
  dwSrcT+=dt;
  if(dwSrcT<0.05)return;
  dwSrcT=0;
  double fx=sin(P.heading),fz=cos(P.heading);
  double rx2=-fz,rz2=fx;
  double lenW=ac().len*ac().scale,spanW=ac().span*ac().scale;
  if(P.inWater&&!P.crashed){
    // Verdrangung + Bugwelle + Kielwasser: Bug drueckt Wasser hoch
    // und zur Seite, Heck zieht ein Tal hinter sich her, die
    // Schwimmer/Rumpfseiten verdraengen seitlich. Staerke aus
    // Tempo + Eintauchung (langsam = sanftes Verdraengen, auf der
    // Stufe = schmale, schnelle Kielwasser-Linie).
    double spd=P.speed;
    double sub=clampd(1.15-spd/std::max(18.0,stallSpeed(false)*1.15),
                      0.25,1.0);
    // Quellen 4x staerker als vorher: Simulation zeigte Peak nur
    // 0,17 m (unter den Ambient-Wellen unsichtbar - Manuels Bug
    // "Wellenphysik geht nicht"). Jetzt ~0,7 m Kielwasser, das
    // man sieht und das den Auftrieb echt schaukeln laesst.
    double bow=(0.12+spd*0.022)*sub;
    double stern=-(0.10+spd*0.026)*sub;
    dwInject(P.x+fx*lenW*0.34,P.z+fz*lenW*0.34,
             std::max(5.0,spanW*0.16),bow);
    dwInject(P.x-fx*lenW*0.40,P.z-fz*lenW*0.40,
             std::max(5.0,spanW*0.15),stern);
    for(int sd=-1;sd<=1;sd+=2)
      dwInject(P.x+rx2*sd*spanW*0.10,P.z+rz2*sd*spanW*0.10,
               std::max(4.0,spanW*0.12),(0.04+spd*0.008)*sub);
    // Kelvin-V-Kielwasser: zwei Wellenarme im festen Winkel
    // (~19,5 Grad) hinter dem Heck, wie bei echten Booten/Flug-
    // zeugen auf dem Wasser. Punkte wandern mit dem Tempo nach
    // hinten, die Wellen bleiben in der Welt liegen.
    if(spd>8){
      double arm=clampd(spd*0.9,14.0,95.0);
      for(int sd=-1;sd<=1;sd+=2)for(int k=1;k<=4;k++){
        double back=lenW*0.40+arm*k/4.0;
        double side=sd*(spanW*0.10+back*0.354); // tan(19,5 Grad)
        dwInject(P.x-fx*back+rx2*side,P.z-fz*back+rz2*side,
                 4.5+k*1.6,(0.080+spd*0.0064)*sub/(1.0+k*0.45));
      }
      // Querwellen im V (die "Leiter" zwischen den Armen)
      for(int k=1;k<=3;k++){
        double back=lenW*0.40+arm*k/3.0;
        dwInject(P.x-fx*back,P.z-fz*back,5.0+k*2.0,
                 -(0.056+spd*0.0044)*sub/(1.0+k*0.5));
      }
    }
    // Propwash beim Gasgeben im Stand wuehlt das Wasser auf
    if(P.throttle>0.35&&spd<14&&!isHeli())
      dwInject(P.x-fx*lenW*0.5,P.z-fz*lenW*0.5,7.0,
               -P.throttle*0.44);
  }else if(P.airborne&&isWaterAt(P.x,P.z)){
    double agl=P.y-WATER_Y;
    if(isHeli()&&agl<48){
      // Downwash: Rotor drueckt eine Delle ins Wasser, am Rand
      // laeuft eine Ringwelle nach aussen (wie echt beim Hovern
      // ueber Wasser). Staerke folgt Collective + Rotor-Drehzahl.
      double wash=clampd(P.collective,0,1)*P.rotor01
                  *(1.0-agl/48.0);
      if(wash>0.03){
        dwInject(P.x,P.z,std::max(8.0,spanW*0.34),-wash*0.70);
        for(int k=0;k<8;k++){
          double a=k*PI/4+simT*0.7;
          dwInject(P.x+sin(a)*spanW*0.52,P.z+cos(a)*spanW*0.52,
                   6.0,wash*0.25);
        }
      }
    }else if(!isHeli()&&agl<26&&P.speed>38){
      // Tiefflug ueber Wasser: Druckwelle zieht eine Furche
      dwInject(P.x-fx*lenW*0.4,P.z-fz*lenW*0.4,
               std::max(6.0,spanW*0.20),-0.20);
    }
  }
  // Segelboot: eigenes Kielwasser, wenn es im Patch faehrt -
  // seine Wellen schaukeln dann auch das Flugzeug (und umgekehrt,
  // weil das Boot waterY/waterSlope mit Gitter abtastet).
  {
    double bx,bz,bfx,bfz;boatPos(bx,bz,bfx,bfz);
    if(dwInside(bx,bz)){
      dwInject(bx+bfx*8,bz+bfz*8,4.5,0.27);   // Bugwelle
      dwInject(bx-bfx*9,bz-bfz*9,5.0,-0.30);  // Kielwasser-Tal
    }
  }
  // Regen: kleine Einschlag-Ringe ueberall im Patch
  if(effectiveWeather()==1){
    for(int k=0;k<3;k++){
      double px=dwOx+partRand()*(DW_N-1)*DW_CELL;
      double pz=dwOz+partRand()*(DW_N-1)*DW_CELL;
      dwInject(px,pz,3.5,-0.05);
    }
  }
}
static bool isWaterAt(double x,double z){
  return !onRunway(x,z)&&!onApron(x,z)&&terrainH(x,z)<WATER_Y-1.0;
}
// Hoehe der Flugzeug-Mitte ueber der Wasseroberflaeche im Schwimmzustand
static double floatHeight(){
  if(isSeaplane())return ac().gearH;          // Schwimmer tragen
  if(isHeli())return ac().gearH*0.82;         // Kufen/Rumpf
  return ac().bellyH*0.62;                    // Rumpf taucht ein
}
// Auftriebspunkte in Flugzeug-Koordinaten (fwd = Richtung Nase,
// right = rechter Fluegel, w = Volumen-Anteil). Wasserflugzeug:
// je Bug/Heck an beiden Schwimmern + Stufe in der Mitte. Heli:
// Kufen-Ecken + Rumpf. Sonst Rumpf Bug/Mitte/Heck + Seitenpunkte
// (Motoren/Fluegelwurzeln tauchen bei Schlagseite mit ein).
struct BuoyPt{double fwd,right,w;};
static int buoyPoints(BuoyPt*pts){ // pts muss Platz fuer 6 haben
  double lenW=ac().len*ac().scale,spanW=ac().span*ac().scale;
  if(isSeaplane()){
    double fx=std::max(1.6,ac().bellyH*1.47); // Schwimmer-Position
    pts[0]={ lenW*0.24,-fx,1.0};pts[1]={ lenW*0.24, fx,1.0};
    pts[2]={-lenW*0.26,-fx,1.0};pts[3]={-lenW*0.26, fx,1.0};
    pts[4]={-lenW*0.02,0,0.55}; // Stufe (Step) traegt beim Gleiten
    return 5;
  }
  if(isHeli()){
    double fx=std::max(1.2,spanW*0.07); // Kufen
    pts[0]={ lenW*0.20,-fx,1.0};pts[1]={ lenW*0.20, fx,1.0};
    pts[2]={-lenW*0.20,-fx,1.0};pts[3]={-lenW*0.20, fx,1.0};
    pts[4]={0,0,0.7};
    return 5;
  }
  double fx=std::max(1.4,spanW*0.055); // Rumpfseiten / Motoren
  pts[0]={ lenW*0.32,0,0.85};                    // Bug
  pts[1]={ lenW*0.02,-fx,1.0};pts[2]={ lenW*0.02,fx,1.0};
  pts[3]={-lenW*0.20,-fx,0.55};pts[4]={-lenW*0.20,fx,0.55};
  pts[5]={-lenW*0.34,0,0.8};                     // Heck
  return 6;
}
static double startAnimStart=-100; // Kamera-Schwenk beim Spielstart
// ---------- Einstellungen speichern (neben der .exe) ----------
// Winter an/aus, Wetter, Flugzeug, Startort/Map, Mission, Coins,
// Musik/Sound/Tageszeit bleiben beim naechsten Start erhalten.
// Launcher-Argumente (--winter/--wetter/--welt/--edition) gewinnen.
// Einstellungen pro Instanz: instanzen/<name>/inflight-settings.txt
// (Launcher ueberschreibt nur config.txt, diese Datei bleibt).
// Direktstart ohne Launcher = Instanz "standard". Alte Datei neben
// der .exe wird einmalig als Rueckfall gelesen (Migration).
static std::string settingsPath(){
  return exeDirPath()+"\\instanzen\\"+instanceName+
         "\\inflight-settings.txt";}
static void saveSettings(){
  CreateDirectoryA((exeDirPath()+"\\instanzen").c_str(),NULL);
  CreateDirectoryA((exeDirPath()+"\\instanzen\\"+instanceName).c_str(),
                   NULL);
  FILE*f=fopen(settingsPath().c_str(),"w");
  if(!f)return;
  fprintf(f,"winter=%d\nwetter=%d\nflugzeug=%d\nstartort=%d\n"
            "mission=%d\ncoins=%d\nmusik=%d\nsound=%d\ntag=%d\n"
            "volle_kontrolle=%d\nstall=%d\ntraegheit=%d\n"
            "trick_punkte=%d\nshader=%d\nmp=%d\n",
          winterEvent?1:0,weatherMode,aircraft,spawnIdx,missionIdx,
          coins808,musicOn?1:0,soundOn?1:0,dayMode,
          fullControl?1:0,stallOn?1:0,inertiaOn?1:0,trickScore,
          shaderPreset,mpMode);
  fprintf(f,"mp_raum=%s\nmp_ip=%s\nmp_name=%s\n",
          mpRoom.c_str(),mpIp.c_str(),mpName.c_str());
  fclose(f);
}
static void loadSettings(){
  FILE*f=fopen(settingsPath().c_str(),"r");
  if(!f)f=fopen((exeDirPath()+"\\inflight-settings.txt").c_str(),"r");
  if(!f)return;
  char line[192];
  while(fgets(line,sizeof(line),f)){
    char key[32];int val=0;
    // String-Werte (Multiplayer) zuerst
    char sval[96]={0};
    if(sscanf(line,"%31[^=]=%95[^\r\n]",key,sval)==2){
      std::string kk=key;
      if(kk=="mp_raum")mpRoom=mpSanitize(sval,16,true);
      else if(kk=="mp_ip")mpIp=mpSanitize(sval,45,false);
      else if(kk=="mp_name"){
        std::string nm=mpSanitize(sval,16,true);
        if(!nm.empty())mpName=nm;}
      if(kk=="mp_raum"||kk=="mp_ip"||kk=="mp_name")continue;
    }
    if(sscanf(line,"%31[^=]=%d",key,&val)!=2)continue;
    std::string k=key;
    if(k=="winter")winterEvent=val!=0;
    else if(k=="wetter")weatherMode=(val>=0&&val<=3)?val:0;
    else if(k=="flugzeug")aircraft=(val>=0&&val<AIRCRAFT_N)?val:0;
    else if(k=="startort")spawnIdx=(val>=0&&val<SPAWN_N)?val:0;
    else if(k=="mission")missionIdx=(val>=0&&val<MISSION_N)?val:0;
    else if(k=="coins")coins808=val<0?0:(val>999999?999999:val);
    else if(k=="musik")musicOn=val!=0;
    else if(k=="sound")soundOn=val!=0;
    else if(k=="tag")dayMode=(val>=0&&val<=2)?val:0;
    else if(k=="volle_kontrolle")fullControl=val!=0;
    else if(k=="stall")stallOn=val!=0;
    else if(k=="traegheit")inertiaOn=val!=0;
    else if(k=="trick_punkte")
      trickScore=val<0?0:(val>9999999?9999999:val);
    else if(k=="shader")shaderPreset=(val>=0&&val<SHADER_N)?val:0;
    else if(k=="mp")mpMode=(val>=0&&val<=2)?val:0;
  }
  fclose(f);
  resetMissionState();
}
static void setShaderPreset(int idx,bool announce){
  shaderPreset=((idx%SHADER_N)+SHADER_N)%SHADER_N;
  if(announce){
    snprintf(P.msg,sizeof(P.msg),"SHADER: %s (O = wechseln, Menue auch)",
             SHADER_NAMES[shaderPreset]);
    P.msgT=4;
  }
  saveSettings();
}
static void resetPlane(){
  // Biom der gewaehlten Map aktivieren (Terrain/Farben neu bauen)
  int wantBiome=(spawnIdx>=0&&spawnIdx<SPAWN_N)?SPAWN_BIOME[spawnIdx]:0;
  if(wantBiome!=biomeIdx){biomeIdx=wantBiome;
    worldDirty=true;worldColorsDirty=true;chunkInit=false;}
  P=Plane();particles.clear();inP=inR=inY=0;inPv=inRv=inYv=0;
  DMG=DmgZones();debris.clear(); // Neustart = repariert
  resetTrickState();
  P.y=ac().gearH;
  if(spawnIdx==1){ // Anflug auf Bahn 09 (von Sueden, Richtung Norden)
    P.x=0;P.z=3000;P.y=330;P.heading=PI;
    P.speed=isHeli()?25:std::max(78.0,stallSpeed(true)*1.3);
    P.throttle=0.45;P.engine=0.45;P.flaps=true;P.airborne=true;P.pitch=-0.02;
    snprintf(P.msg,sizeof(P.msg),"Anflug Bahn 09 - Fahrwerk unten, sanft sinken!");
  }else if(spawnIdx==2){ // ueber der Stadt, Kurs zum Flughafen
    P.x=2300;P.z=900;P.y=520;P.heading=-PI/2;P.speed=isHeli()?30:95;
    P.throttle=0.55;P.engine=0.55;P.gear=false;P.airborne=true;
    snprintf(P.msg,sizeof(P.msg),"Ueber der Stadt - Flughafen liegt westlich!");
  }else if(spawnIdx==3){ // in den Bergen im Nordwesten
    P.x=-3400;P.z=-3400;P.y=1150;P.heading=PI/4;P.speed=isHeli()?35:110;
    P.throttle=0.6;P.engine=0.6;P.gear=false;P.airborne=true;
    snprintf(P.msg,sizeof(P.msg),"In den Bergen - Tal und Flughafen voraus!");
  }else if(spawnIdx==5){ // Stratosphaere: dunkler Himmel, duenne Luft
    P.x=0;P.z=6000;P.heading=PI;P.gear=false;P.airborne=true;
    if(isHeli()){P.y=5500;P.speed=32;P.throttle=0.62;P.engine=0.62;
      snprintf(P.msg,sizeof(P.msg),
        "Hoch oben! Heli traegt hier kaum - sanft sinken (Alt)");
    }else{
      P.y=isMachJet()?17500:(isStealthBomber()?15500:14500);
      // Tempo ueber der (hohen) Stall-Geschwindigkeit der duennen
      // Luft - auch langsame Flugzeuge starten hier flugfaehig.
      P.speed=clampd(std::max(stallSpeedEff(false,P.y)*1.35,
                              ac().maxSpeed*0.55),
                     40,ac().maxSpeed*0.92);
      P.throttle=isMachJet()?0.85:0.80;P.engine=P.throttle;
      snprintf(P.msg,sizeof(P.msg),isMachJet()?
        "STRATOSPHAERE! Shift = Mach 9-10, B = Luftbremse":
        "STRATOSPHAERE - dunkler Himmel, Sterne, duenne Luft!");
    }
  }else if(spawnIdx==6){ // Unendlich fern: vor einer prozeduralen Stadt
    if(!worldMode){worldMode=1;worldColorsDirty=true;}
    worldDirty=true;chunkInit=false;
    double tx=26000,tz=-18000,tbase=terrainH(tx,tz),bestDh=1e18;
    for(long long cz=-8;cz<=8;cz++)
    for(long long cx=-8;cx<=8;cx++){
      const CityInfo&ci=cityInfo(cx,cz);
      if(!ci.exists)continue;
      double dh=sqrt(ci.x*ci.x+ci.z*ci.z);
      if(dh<17000||dh>48000||dh>=bestDh)continue;
      bestDh=dh;tx=ci.x-3400;tz=ci.z;tbase=ci.baseH;
    }
    P.x=tx;P.z=tz;P.y=tbase+(isHeli()?420:820);P.heading=PI/2; // Ost
    P.speed=isHeli()?30:clampd(ac().maxSpeed*0.42,55,240);
    P.throttle=0.58;P.engine=0.58;P.gear=false;P.airborne=true;
    snprintf(P.msg,sizeof(P.msg),
      "UNENDLICHE WELT - Stadt voraus, dahinter geht es endlos weiter!");
  }else if(spawnIdx>=7){ // neue Maps: sicher ueber dem Gelaende starten
    const MapSpawn&ms=MAP_SPAWNS[spawnIdx-7];
    P.x=ms.x;P.z=ms.z;P.heading=ms.heading;
    double ground=std::max(terrainH(P.x,P.z),WATER_Y);
    P.y=ground+ms.alt*(isHeli()?0.55:1.0);
    P.speed=isHeli()?30:clampd(ac().maxSpeed*0.40,58,230);
    if(isSeaplane()&&spawnIdx==11){ // Tropen: auf dem Wasser starten
      P.y=waterY(P.x,P.z)+floatHeight();P.inWater=true;P.speed=0;
      P.throttle=0;P.engine=0;P.gear=true;
    }else{
      P.throttle=0.58;P.engine=0.58;P.gear=isHeli()||isSeaplane();
      P.airborne=true;
    }
    snprintf(P.msg,sizeof(P.msg),"%s",ms.msg);
  }else if(spawnIdx==4){ // auf dem See im Suedosten (Wasserstart)
    P.x=3000;P.z=7300;P.heading=PI;P.speed=0;
    P.y=waterY(P.x,P.z)+floatHeight();P.inWater=true;P.gear=true;
    snprintf(P.msg,sizeof(P.msg),isSeaplane()?
      "Auf dem See - Shift = Schub, bei Tempo S = abheben!":
      "Im Wasser! Wasserflugzeug (TAB) startet hier am besten");
  }else{
    snprintf(P.msg,sizeof(P.msg),isHeli()?
      "Bereit! Shift = Collective hoch/steigen, Alt = runter/sinken (Hover 52%)":
      "Bereit auf Bahn 09 - Shift = Schub, Alt = Schub weg!");
  }
  // Volle Kontrolle: Lage/Vektor aus dem Spawn uebernehmen
  initQuatFromEuler();
  P.collective=P.throttle; // Heli: Collective = Schubhebel-Position
  P.rotor01=isHeli()?heliRotorTarget(P.collective):P.engine;
  attitudeMode=(fullControl&&P.airborne&&!isHeli())?1:0;
  P.msgT=7;camSnap=true;
}
static void setAircraft(int idx,bool announce=true){
  aircraft=((idx%AIRCRAFT_N)+AIRCRAFT_N)%AIRCRAFT_N;
  DMG=DmgZones();debris.clear();P.damage=0; // neues Flugzeug = heil
  resetTrickState();
  if(isHeli()&&attitudeMode!=0){ // Heli: Lage klassisch klemmen
    syncEulerFromQuat();
    P.pitch=clampd(P.pitch,-0.45,0.45);
    P.roll=clampd(P.roll,-0.6,0.6);attitudeMode=0;}
  camDist=ac().camDist;camYaw=0;camPitch=0.22;camSnap=true;
  if(!P.airborne&&!P.crashed){P.y=ac().gearH;P.vy=0;}
  if(isHeli()||isSeaplane())P.gear=true; // Kufen/Schwimmer bleiben draussen
  P.collective=P.throttle;
  if(isHeli()&&P.rotor01<0.3)P.rotor01=heliRotorTarget(P.collective);
  if(P.inWater)P.y=waterY(P.x,P.z)+floatHeight();
  else if(!P.airborne&&!P.crashed)P.y=ac().gearH;
  if(announce){
    if(isStealthBomber())
      snprintf(P.msg,sizeof(P.msg),
        "%d/%d STEALTH-BOMBER - Pixel-Unterseite, schnell + hoch!",
        aircraft+1,AIRCRAFT_N);
    else if(isMachJet())
      snprintf(P.msg,sizeof(P.msg),
        "%d/%d MACH-JET - hoch steigen, dann Mach 9-10 (B bremst)",
        aircraft+1,AIRCRAFT_N);
    else
      snprintf(P.msg,sizeof(P.msg),"Flugzeug %d/%d: %s [%s] (TAB)",
               aircraft+1,AIRCRAFT_N,ac().name,
               CAT_NAMES[categoryOf(aircraft)]);
    P.msgT=4.5;
  }
  sfxClick();
}

static void updateMission(double dt); // definiert nach stepPhysics
static void stepPhysics(double dt){
  updateDynamicWater(dt); // Wellen-Gitter + Quellen (Kielwasser etc.)
  updateParticles(dt);
  updateCrashFx(dt); // Truemmer, Feuer, Rauch, Funken
  // Fahrwerk/Klappen fahren sichtbar (ca. 2 s), auch nach Crash zu Ende.
  // Kollabiertes Fahrwerk faehrt nicht mehr aus (Bauchlandung).
  P.gearAnim=clampd(P.gearAnim+(((P.gear||isHeli()||isSeaplane())
                    &&!DMG.gearCollapsed)?dt*0.5:-dt*0.5),0,1);
  P.flapAnim=clampd(P.flapAnim+(P.flaps?dt*0.8:-dt*0.8),0,1);
  if(P.crashed){P.speed=std::max(0.0,P.speed-(14+P.speed*0.35)*dt);
    if(!P.inWater){ // Wrack setzt sich schief (abgerissener Fluegel)
      double settle=(DMG.wingLoff?0.34:0)-(DMG.wingRoff?0.34:0)
                   +(DMG.gearCollapsed?0.10:0);
      if(attitudeMode==0)P.roll=dampTo(P.roll,settle,dt,0.7);
      P.pitch=dampTo(P.pitch,DMG.tailOff?-0.10:0.02,dt,0.7);
    }
    if(P.inWater){ // Wrack sinkt langsam mit Schlagseite weg
      double wyC=waterY(P.x,P.z);
      if(P.y>wyC-6.5)P.y-=dt*0.38;
      P.roll=dampTo(P.roll,0.52,dt,0.25);
      P.pitch=dampTo(P.pitch,-0.22,dt,0.25);
    }
    if(P.msgT>0)P.msgT-=dt;return;}
  // Fahrwerk federt in der Luft wieder aus (Bereit fuers Aufsetzen)
  if(P.airborne){
    P.gearSuspVel+=(-70.0*P.gearSusp-10.0*P.gearSuspVel)*dt;
    P.gearSusp=clampd(P.gearSusp+P.gearSuspVel*dt,0,0.6);
  }
  // Traegheit AUS (V2 Beta): ca. 4x direkter ueberall, aber mit
  // Anti-Zitter-Restglättung (Federn/Daempfungen bleiben, nur
  // schneller + gedeckelt). Schub-Spool dann fast sofort.
  double inertiaK=inertiaOn?1.0:4.0;
  // Jet-Spool als exp-Daempfung (dt-unabhaengig, kein Sprung)
  P.engine=dampTo(P.engine,P.throttle,dt,inertiaOn?
                  (P.throttle>P.engine?0.70:0.55):
                  (P.throttle>P.engine?7.0:6.0));
  double stall=stallSpeed(P.flaps);
  double pT=0,rT=0,yT=0;
  if(keys['S']||keys[VK_DOWN])pT+=1;   // ziehen = Nase hoch
  if(keys['W']||keys[VK_UP])pT-=1;
  if(keys['A']||keys[VK_LEFT])rT+=1;   // links banken (positiver Roll = links)
  if(keys['D']||keys[VK_RIGHT])rT-=1;
  if(keys['Q'])yT+=1; if(keys['E'])yT-=1; // Q = Nase nach links
  // Eingaben als kritisch gedaempfte Federn glaetten: kein Ruck
  // beim Antippen/Loslassen, kein Ueberschwingen, gleich bei jeder
  // Bildrate. Arcade-Mod = direkter (hoehere Eigenfrequenz).
  // Steuerung leichter (19.12.2026, Manuel: "Steuerung schwer"):
  // Eingabe-Feder schneller, Raten hoeher, Autoritaet frueher da.
  double inOmega=std::min((modArcade?16.0:13.0)*inertiaK,34.0);
  springStep(inP,inPv,pT,inOmega,dt);
  springStep(inR,inRv,rT,inOmega,dt);
  springStep(inY,inYv,yT,inOmega*0.9,dt);
  inP=clampd(inP,-1,1);inR=clampd(inR,-1,1);inY=clampd(inY,-1,1);
  double pIn=clampd(inP+dmgPitchBias(DMG),-1,1);
  double rIn=clampd(inR+dmgRollBias(DMG),-1,1);
  double yIn=inY;
  if(P.airborne&&dmgDragK(DMG)>0) // zerfetzte Zelle bremst
    P.speed=std::max(0.0,P.speed-P.speed*dmgDragK(DMG)*dt);
  // Shift = Gas geben, Alt = Gas weg (Strg geht weiter auch).
  // GetAsyncKeyState als Rueckfall, falls ein KeyUp verloren ging.
  bool shiftDown=keys[VK_SHIFT]||keys[VK_LSHIFT]||keys[VK_RSHIFT]||
                 (GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
  bool altDown=keys[VK_MENU]||keys[VK_LMENU]||keys[VK_RMENU]||
               (GetAsyncKeyState(VK_MENU)&0x8000)!=0;
  bool ctrlDown=keys[VK_CONTROL]||keys[VK_LCONTROL]||keys[VK_RCONTROL];
  // Shift/Alt-Schub bleibt, aber die Schub-RATE wird geglaettet
  // (kein harter Start/Stopp des Schubhebels bei Tastenwechsel).
  double thrRateT=(shiftDown&&!altDown)?0.95:
                  ((altDown||ctrlDown)?-1.0:0.0);
  P.thrVel=dampTo(P.thrVel,thrRateT,dt,std::min(11.0*inertiaK,36.0));
  P.throttle=clampd(P.throttle+P.thrVel*dt,0,1);
  if((P.throttle>=1&&P.thrVel>0)||(P.throttle<=0&&P.thrVel<0))
    P.thrVel=0;
  // Heli-Collective: Shift = Collective hoch (Rotor schneller =
  // steigen), Alt = Collective runter (Rotor langsamer = sinken).
  // Der Schubhebel IST der Collective; Rotor-Drehzahl folgt ihm
  // mit Spool-Traegheit und wird integriert (sichtbar + hoerbar).
  P.collective=P.throttle;
  {
    double rotorT=isHeli()?heliRotorTarget(P.collective):P.engine;
    double spool=isHeli()?(inertiaOn?1.7:6.0):7.0;
    P.rotor01=dampTo(P.rotor01,rotorT,dt,spool);
    rotorAngle+=P.rotor01*38.0*dt;       // Hauptrotor (sichtbar)
    tailRotorAngle+=P.rotor01*155.0*dt;  // Heckrotor ~4x schneller
    if(rotorAngle>1e6)rotorAngle-=1e6;
    if(tailRotorAngle>1e6)tailRotorAngle-=1e6;
  }
  bool brakeNow=P.brake||keys['B']; // B halten bremst auch
  double rate=modArcade?1.75:1.35; // leichtere Steuerung als Standard
  bool fullAir=false; // Quaternion-/Vektor-Physik aktiv (nur Luft)
  // Modus-Uebergaenge: am Boden immer klassisch (Rotation/Landung
  // wie gewohnt), beim Abheben mit voller Kontrolle Quaternion aus
  // der aktuellen Lage uebernehmen - nahtlos, ohne Sprung.
  if(!isHeli()){
    if(!P.airborne&&attitudeMode!=0){
      syncEulerFromQuat();
      P.pitch=clampd(P.pitch,-0.7,0.75);
      P.roll=clampd(P.roll,-1.25,1.25);
      attitudeMode=0;P.pitchVel=P.rollVel=P.yawVel=0;}
    else if(P.airborne&&attitudeMode==0&&fullControl){
      initQuatFromEuler();attitudeMode=1;}
  }
  if(isHeli()){
    // Heli: Schub steuert Steigen/Sinken (Mitte ~ Schweben), die
    // Neigung steuert die Fahrt. Kein Stall, Drehen geht immer.
    double auth=P.airborne?1.0:clampd(P.throttle*1.6,0,1);
    double pVelT=pIn*ac().pitchRate*rate*auth
      +(fabs(pT)<0.01?clampd(-P.pitch*1.6,-0.4,0.4):0.0);
    double rVelT=rIn*ac().rollRate*rate*auth
      +(fabs(rT)<0.01?clampd(-P.roll*2.0,-0.6,0.6):0.0);
    P.pitchVel=dampTo(P.pitchVel,pVelT,dt,9.5*inertiaK);
    P.rollVel=dampTo(P.rollVel,rVelT,dt,10.0*inertiaK);
    // Im Wasser fuehrt der Auftrieb die Lage, Rotor wirkt nur
    // abgeschwaecht mit (sonst kaempfen zwei Systeme um Pitch/Roll).
    double heliAttF=P.inWater?0.35:1.0;
    P.pitch=clampd(P.pitch+P.pitchVel*dt*heliAttF,-0.45,0.45);
    P.roll=clampd(P.roll+P.rollVel*dt*heliAttF,-0.6,0.6);
    if(P.airborne||P.collective>0.50)
      P.heading+=(sin(P.roll)*1.0+yIn*0.95)*dt;
    P.speed+=(-sin(P.pitch)*44-P.speed*0.32)*dt;
    P.speed=clampd(P.speed,-16,ac().maxSpeed*(modTurbo?1.25:1.0));
    double densH=airDensity(P.y);
    // Collective gegen Hover-Punkt: Shift = Collective hoch +
    // Rotor schneller = steigen, Alt = runter + langsamer =
    // sinken, bei 52% Collective (Schweben) bleibt er stehen.
    // Fahrt senkt den Hover-Punkt (Translational Lift), duenne
    // Luft hebt ihn, Bodeneffekt hilft tief unten (heliClimbRate).
    double aglH=P.y-std::max(terrainH(P.x,P.z),WATER_Y);
    double tVy=heliClimbRate(P.collective,P.rotor01,P.speed,densH,
                             P.airborne?aglH:999.0)
              *dmgThrustFactor(DMG);
    // Wirbelring (Vortex Ring State): schnelles Sinken ohne Fahrt
    // mit hohem Collective = Rotor saugt seinen eigenen Abwind
    // wieder ein, Auftrieb bricht ein - vorwaerts fliegen hilft.
    if(P.airborne&&P.vy<-6.5&&fabs(P.speed)<9&&P.collective>0.55)
      tVy-=clampd((-P.vy-6.5)*0.55,0,7.0);
    // Rotor-Decke: ueber ca. 6,5 km traegt die duenne Luft den Heli
    // nicht mehr, er sinkt trotz Vollgas sanft zurueck.
    if(P.y>6500)tVy-=(P.y-6500)*0.0042;
    if(!P.airborne&&P.collective<
       heliHoverCollective(P.speed,densH)+0.04)tVy=std::min(tVy,0.0);
    // Im Wasser gehoert vy der Auftriebsphysik (Rotor-Lift wird
    // dort als Kraft addiert, sonst wuerde der Heli versinken).
    if(!P.inWater)P.vy=dampTo(P.vy,tVy,dt,1.9*inertiaK);
  }else{
    double dens=airDensity(P.y);
    double stallEff=stallSpeedEff(P.flaps,P.y);
    // Auftrieb waechst quadratisch: liftRatio=1 heisst "traegt".
    double liftRatio=clampd((P.speed/stallEff)*(P.speed/stallEff),0,2.6);
    // Stall AUS: Auftrieb reisst nie ab (kein Absacken/Buffeting).
    // Boden-Rollreibung/Abhebe-Tempo nutzen weiter liftRatio echt,
    // damit Start/Landung unveraendert bleiben.
    double liftEff=stallOn?liftRatio:std::max(liftRatio,1.0);
    double thrust=P.engine*ac().thrust*(modTurbo?1.45:1.0)
                 *dmgThrustFactor(DMG);
    if(ac().model==7)thrust*=1.8; // Segler: Windenstart-Hilfe
    // Schub laesst in duenner Luft nach (Stealth/Mach-Jet sind fuer
    // die Stratosphaere gebaut und verlieren weniger, brauchen aber
    // erst Tempo, bevor der Ramjet-/Einlauf-Schub voll da ist).
    if(isMachJet())thrust*=(0.42+0.58*pow(dens,0.55))
                            *clampd(0.25+P.speed/1600,0.25,1);
    else if(isStealthBomber())
      thrust*=(0.55+0.45*pow(dens,0.6))*clampd(0.45+P.speed/500,0.45,1);
    else thrust*=(0.30+0.70*pow(dens,0.72));
    // Widerstand sinkt mit der Dichte - darum geht Mach 10 nur hoch
    // oben. Wellenwiderstand (Mach > 0,85) + Hitze-Limit bremsen den
    // Mach-Jet tief unten auf ca. Mach 4,2; oben ist die Luft duenn
    // genug fuer Mach 9-10. Fahrwerk/Klappen bremsen quadratisch,
    // B ist in der Luft eine echte Luftbremse.
    double v2=P.speed*P.speed;
    double machNow=machOf(P.speed,P.y);
    double waveK=isMachJet()?0.052:(isStealthBomber()?0.010:
                 (ac().model==1?0.006:0.004));
    double waveEx=std::max(0.0,std::min(machNow,3.0)-0.85);
    double drag=ac().dragK*v2*(0.03+0.97*dens)
      +waveK*dens*waveEx*waveEx*P.speed
      +(P.gearAnim>0.5?1.2+0.000012*v2:0)
      +(P.flapAnim>0.5?1.6+0.000016*v2:0)
      +(P.airborne&&brakeNow? // Luftbremse im Sturzflug staerker
          std::min((P.pitch<-0.4?0.00016:0.00009)*v2,
                   P.pitch<-0.4?220.0:150.0)+(P.speed>40?5.0:0):0);
    fullAir=(attitudeMode!=0&&P.airborne);
    if(!fullAir){
      // Klassisch: Schwerkraft beschleunigt im Sink-/Sturzflug
      // staerker als sie im Steigflug bremst (Energie-Gefuehl),
      // hartes Abfangen kostet Tempo (G-Bleed).
      P.speed+=(thrust-drag-sin(P.pitch)*(P.pitch<0?24.5:21.6))*dt;
      if(P.pitchVel>0.15&&P.vy<-12)
        P.speed-=P.pitchVel*clampd(-P.vy,0,60)*0.10*dt;
    }
    if(!P.airborne&&brakeNow&&!P.inWater)P.speed-=18*dt;
    if(!P.airborne&&!P.inWater) // Rollreibung sinkt mit dem Auftrieb
      P.speed-=(0.55+P.speed*0.004)*(1.0-clampd(liftRatio,0,1)*0.85)*dt;
    if(!fullAir)
      P.speed=clampd(P.speed,0,ac().maxSpeed*(modTurbo?1.3:1.0));
    // Steuer-Autoritaet waechst mit Tempo, bei hohem Tempo etwas
    // ruhiger, in duenner Luft traege (Stratosphaere fuehlt sich
    // schwerelos-traege an, nicht wie ein Arcade-Jet).
    // Kontinuierlich statt Stufe bei 240 m/s (die Stufe war als
    // Steuer-Sprung bei schnellem Flug spuerbar).
    double auth=clampd(P.speed/55,0.35,1)
               *(1.0-0.18*sstep(240,950,P.speed))
               *(0.55+0.45*sqrt(dens));
    if(attitudeMode==1&&P.airborne){
      // Schubvektor-Steuerung bei ~0 Tempo (Hover/Cobra/Tailslide):
      // Autoritaet aus dem Schub statt aus der Fahrt. Ohne Schub
      // bleibt ein Rest, damit die Nase am Tailslide-Top kippen kann.
      double lowSpd=1.0-sstep(stallEff*0.55,stallEff*1.15,P.speed);
      double tvAuth=lowSpd*(0.30+0.70*P.engine)*
                    (thrustWeightRatio()>1.0?1.0:0.75)*
                    (0.45+0.55*sqrt(dens));
      if(tvAuth>auth)auth=std::min(tvAuth,1.10);
    }
    if(fullAir){
      // ---- Volle Kontrolle: Quaternion + Vektor-Physik ----
      if(attitudeMode==2){ // Ausrichten: Slerp zur Normallage
        QuatD tg=quatFromEuler(P.heading,0,0);
        double dot=P.qw*tg.w+P.qx*tg.x+P.qy*tg.y+P.qz*tg.z;
        if(dot<0){tg.w=-tg.w;tg.x=-tg.x;tg.y=-tg.y;tg.z=-tg.z;dot=-dot;}
        double t=1.0-exp(-dt*1.9);
        P.qw+=(tg.w-P.qw)*t;P.qx+=(tg.x-P.qx)*t;
        P.qy+=(tg.y-P.qy)*t;P.qz+=(tg.z-P.qz)*t;
        P.pitchVel=dampTo(P.pitchVel,0,dt,6.0);
        P.rollVel=dampTo(P.rollVel,0,dt,6.0);
        P.yawVel=dampTo(P.yawVel,0,dt,6.0);
        if(!quatFiniteNorm())initQuatFromEuler();
        if(dot>0.99955){attitudeMode=0;syncEulerFromQuat();
          P.pitch=clampd(P.pitch,-0.7,0.75);
          P.roll=clampd(P.roll,-1.25,1.25);
          // Nur Vorwaerts-Anteil uebernehmen: aus Hover/Tailslide
          // wird kein Vorwaerts-Sprung, Sinken bleibt in vy.
          P.speed=clampd(P.vx*sin(P.heading)+P.vz*cos(P.heading),
                         0,ac().maxSpeed);}
      }else{
        // Keine Klemmen, kein Auto-Level: Raten direkt aus Eingabe
        double pVelT=clampd(pIn*(ac().pitchRate*1.45+0.25)*rate*auth,
                            -2.4,2.4);
        double rVelT=clampd(rIn*ac().rollRate*1.35*rate*auth,
                            -4.8,4.8);
        double yVelT=yIn*0.70*auth; // Seitenruder um die Hochachse
        P.pitchVel=dampTo(P.pitchVel,pVelT,dt,9.0*inertiaK);
        P.rollVel=dampTo(P.rollVel,rVelT,dt,10.0*inertiaK);
        P.yawVel=dampTo(P.yawVel,yVelT,dt,6.0*inertiaK);
        if(stallOn&&liftRatio<1.0&&!hoverRegime())
          // Stall-Buffeting, klein + gefiltert (nie im Hover)
          P.rollVel+=sin(simT*8.0)*dt*0.10*(1.0-liftRatio);
        // q' = 0.5 * q (x) (0, omega_lokal); omega = (Pitch um
        // Rechts, Gier um Oben, Roll um Hinten=-Nase). Substeps
        // der Physik sind <=1/120 s, danach normieren.
        QuatD q{P.qw,P.qx,P.qy,P.qz};
        QuatD om{0,P.pitchVel,P.yawVel,P.rollVel};
        QuatD dq=quatMul(q,om);
        P.qw+=0.5*dq.w*dt;P.qx+=0.5*dq.x*dt;
        P.qy+=0.5*dq.y*dt;P.qz+=0.5*dq.z*dt;
        if(!quatFiniteNorm())initQuatFromEuler();
      }
      syncEulerFromQuat();
      // Flugweg-Vektor: Schub entlang Nase, Widerstand entgegen
      // Flugweg, Auftrieb dreht den Flugweg zur Nase (Looping/
      // Abfangen), Schwerkraft beschleunigt im Sturzflug und
      // bremst im Steigflug. Ruecken-/Messerflug traegt bei Tempo,
      // sinkt aber spuerbar - wie echt, nur verzeihender.
      double vx=P.vx,vy=P.vy,vz=P.vz;
      double spd=sqrt(vx*vx+vy*vy+vz*vz);
      // V2 Beta: KEIN Tempo-Reset mehr bei ~0. Stillstand in der
      // Luft, Cobra und Tailslide (rueckwaerts) sind echte
      // Vektor-Zustaende. Bei spd~0 zeigt d auf die Nase, Wider-
      // stand/Ausrichtung sind dann 0 (siehe Faktoren unten).
      double dx,dy,dz;
      if(spd>0.01){dx=vx/spd;dy=vy/spd;dz=vz/spd;}
      else{dx=basisF[0];dy=basisF[1];dz=basisF[2];}
      double along=basisF[0]*dx+basisF[1]*dy+basisF[2]*dz;
      double px=basisF[0]-dx*along,py=basisF[1]-dy*along,
             pz=basisF[2]-dz*along; // Nase senkrecht zum Flugweg
      double kAlign=0.9+1.5*clampd(liftEff,0,1);
      if(attitudeMode==1){
        if(pIn>0)kAlign*=1.0+0.55*pIn;       // Ziehen = enger
        else if(pIn<0)kAlign*=1.0+0.35*(-pIn); // Druecken auch
      }else kAlign*=1.25; // Ausrichten zieht den Weg gerade
      if(stallOn&&liftRatio<0.6&&!hoverRegime())
        kAlign*=0.45+liftRatio; // Stall: traegt nicht (nie im Hover)
      // Ausrichtung braucht Fahrt: bei ~0 Tempo dreht der
      // Flugweg nicht zur Nase (Hover/Tailslide bleiben ehrlich).
      kAlign*=sstep(2.0,stallEff*0.55,spd);
      if(kAlign>3.4)kAlign=3.4;
      double perp=sqrt(px*px+py*py+pz*pz); // sin(Anstellwinkel)
      // Grosser Anstellwinkel (Cobra): Flugweg folgt der Nase
      // nur noch schwach und der Widerstand bremst hart - sonst
      // waere die Cobra nur ein steiler Steigflug ohne Tempoverlust.
      kAlign/=1.0+2.2*perp*perp;
      // Flugweg-Drehbeschleunigung deckeln (Auftrieb ist endlich):
      // bei hohem Tempo folgt der Flugweg der Nase nur begrenzt,
      // dadurch entsteht echter Anstellwinkel statt 48g-Drehung.
      double kCap=280.0/std::max(spd,20.0);
      if(kAlign>kCap)kAlign=kCap;
      double aoaDrag=std::min(0.65*perp*perp*spd*
                              (0.35+0.65*dens),140.0);
      double gBleed=kAlign*perp*spd*0.012; // harte Kurve kostet Tempo
      // Schub entlang Nase gegen echte Schwerkraft: bei ~0 Tempo
      // zaehlt Schub/Gewicht (Jet Vollschub hovert, Prop/Halb-
      // schub sinken), mit Fahrt blendet der bisherige Schub ein.
      double thrustLow=P.engine*thrustWeightRatio()*9.81*
                       (modTurbo?1.25:1.0)*(0.35+0.65*pow(dens,0.6));
      double thrustBlend=sstep(stallEff*0.35,stallEff*1.05,spd)*
                         (1.0-0.75*sstep(0.35,0.85,perp));
      double thrustEff=lerpd(thrustLow,thrust,thrustBlend);
      // Widerstand nur mit Fahrt (Konstanten wuerden sonst im
      // Stillstand rueckwaerts schieben).
      double dragEff=drag*clampd(spd/8.0,0,1)+aoaDrag;
      double ax=basisF[0]*thrustEff-dx*(dragEff+gBleed)+px*spd*kAlign;
      double ay=basisF[1]*thrustEff-dy*(dragEff+gBleed)+py*spd*kAlign-9.81;
      double az=basisF[2]*thrustEff-dz*(dragEff+gBleed)+pz*spd*kAlign;
      if(P.y>30000)ay-=clampd((P.y-30000)*0.01,0,30); // Gipfel-Decke
      vx+=ax*dt;vy+=ay*dt;vz+=az*dt;
      spd=sqrt(vx*vx+vy*vy+vz*vz);
      double cap=ac().maxSpeed*(modTurbo?1.3:1.0);
      if(spd>cap){double f=cap/spd;vx*=f;vy*=f;vz*=f;spd=cap;}
      if(!std::isfinite(spd)){initQuatFromEuler();spd=P.speed;
        vx=P.vx;vy=P.vy;vz=P.vz;}
      P.vx=vx;P.vy=vy;P.vz=vz;P.speed=spd;
    }else{
    // Drehung ueber geglaettete Drehgeschwindigkeiten statt direkter
    // Winkel-Integration: Eingabe -> Ziel-Rate -> Rate daempfen ->
    // Winkel. Kein Ruck, kein Nachschwingen, dt-unabhaengig.
    if(P.airborne){
      // Kein Pitch-Trim Richtung Level: loslassen = Lage halten
      // (sonst wuerde Nur-Shift-Start in die Berge fliegen).
      // Sturzflug: Druecken wirkt staerker, Abfangen bei Sinkrate
      // hat mehr Autoritaet (Nase kommt schneller hoch).
      double pBoost=(pIn<0?1.30:(P.vy<-15?1.25:1.0));
      double pVelT=pIn*ac().pitchRate*rate*auth*pBoost;
      double rVelT=rIn*ac().rollRate*rate*auth;
      if(fabs(rT)<0.01) // sanft ausleiten (koordiniert, kein Pendeln)
        rVelT+=clampd(-P.roll*0.85,-0.45,0.45);
      // Seitenruder leitet koordiniert Bank ein statt nur zu schieben
      if(fabs(rT)<0.5)rVelT+=yIn*0.20*auth;
      P.pitchVel=dampTo(P.pitchVel,pVelT,dt,9.0*inertiaK);
      P.rollVel=dampTo(P.rollVel,rVelT,dt,10.0*inertiaK);
      P.pitch+=P.pitchVel*dt;
      P.roll+=P.rollVel*dt;
    }else if(!P.inWater&&P.speed>stall*0.45){
      // Rotation schon ab 45% Stall moeglich (vorher erst ab 80% -
      // Jets rollten gefuehlt ewig ohne Nase-hoch ueber die Bahn).
      double rotAuth=clampd((P.speed-stall*0.45)/(stall*0.55),0,1);
      double pVelT=pIn*ac().pitchRate*1.25*rate*rotAuth;
      // Auto-Rotation bei Vr: Wer nur Shift haelt, hebt trotzdem ab
      // (Fluegel-Einstellwinkel + Auftrieb). Nase-runter (W) stoppt sie.
      if(P.speed>stallEff*1.03&&P.throttle>0.5&&pIn>-0.25)
        pVelT+=clampd((0.11-P.pitch)*1.5,-0.35,0.35);
      P.pitchVel=dampTo(P.pitchVel,pVelT,dt,9.5*inertiaK);
      P.pitch+=P.pitchVel*dt;
      P.rollVel=dampTo(P.rollVel,0,dt,8.0);
    }else{
      P.pitchVel=dampTo(P.pitchVel,0,dt,8.0);
      P.rollVel=dampTo(P.rollVel,0,dt,8.0);
      // Im Wasser bestimmt der Auftrieb die Lage (Schaukeln/List),
      // nicht die Boden-Trimmdämpfung.
      if(!P.airborne&&!P.inWater&&P.speed<stall*0.7)
        P.pitch=dampTo(P.pitch,0,dt,2.2);
    }
    // Kein Tailstrike + keine Rotation vor Vr (Segler wuerde sonst
    // mit Nase hoch auf der Bahn verhungern statt Tempo aufzubauen).
    // In der Luft geht es jetzt steiler runter (Sturzflug bis
    // ca. -68 Grad bei Tempo) und etwas steiler hoch (Abfangen).
    double pitchLim=P.airborne?0.85:(P.speed>stallEff?0.24:0.10);
    double pitchLo=P.airborne?(P.speed>stallEff?-1.18:-0.75):-0.7;
    P.pitch=clampd(P.pitch,pitchLo,pitchLim);
    if(P.pitch<=pitchLo||P.pitch>=pitchLim)P.pitchVel=0;
    P.roll=clampd(P.roll,-1.25,1.25);
    if(fabs(P.roll)>=1.25)P.rollVel=0;
    if(P.airborne){
      // Koordinierte Kurve: Drehrate ~ Bank/Tempo (schnell = weiter
      // Bogen statt unrealistisch eng), aber gedeckelt, damit auch
      // der Mach-Jet noch steuerbar bleibt. Seitenruder hilft sanft.
      double turnAuth=clampd(95.0/std::max(P.speed,95.0),0.30,1.0);
      double coord=sin(P.roll)*0.72*auth*turnAuth;
      P.heading+=(coord+yIn*0.20*auth*turnAuth)*dt;
    }else{ // am Boden/Wasser: Q/E lenkt, A/D hilft beim Rollen mit
      // Im Wasser lenkt das Wasserruder mit Fahrt, bei wenig Tempo
      // hilft der Propwash ueber dem Leitwerk (Schub = Lenkung,
      // wie echt beim Wasserflugzeug beim Abdocken).
      double steerSpd=P.inWater?
        std::max(P.speed,P.throttle*16.0*(isSeaplane()?1.0:0.55)):
        P.speed;
      double steer=clampd(steerSpd/14,0,1)*(P.inWater?0.78:0.58);
      P.heading+=(yIn+rIn*0.45)*steer*dt;
      if(!P.inWater)P.roll=dampTo(P.roll,0,dt,3.2);
    }
    // Vertikal: Flugweg aus Pitch + Einstellwinkel, skaliert mit
    // echtem Auftrieb. Unter Stall sinkt es + Nase faellt (Stall).
    double pitchEff=P.pitch+(P.airborne||P.speed>stallEff*0.9?0.035:0);
    double tVy=sin(pitchEff)*P.speed*0.94
               *std::min(sqrt(liftEff),1.15);
    // Abfangen: Ziehen bei Sinkrate gibt echten Zusatz-Auftrieb,
    // steiler Sturzflug sinkt extra (Flugweg folgt der Nase).
    if(P.airborne&&pIn>0.3&&P.vy<0)
      tVy+=pIn*clampd(-P.vy*0.35,0,26)*clampd(liftEff,0,1);
    if(P.airborne&&P.pitch<-0.5)
      tVy-=(-P.pitch-0.5)*P.speed*0.10;
    if(stallOn&&liftRatio<1.0&&P.airborne){ // Stall: sinken+Nase faellt
      tVy-=std::min(90.0,(1.0-liftRatio)*38.0);
      if(!modArcade)P.pitchVel-=dt*0.55*(1.0-sqrt(liftRatio)); // Nase faellt
      // Buffeting gedeckelt + ueber die Roll-Rate gefiltert statt
      // 13-Hz-Winkelzappeln direkt ins Modell/Kamera zu schreiben.
      P.rollVel+=sin(simT*8.0)*dt*0.16*(1.0-liftRatio);
      P.rollVel=clampd(P.rollVel,-1.6,1.6);
    }
    if(P.y>30000)tVy-=(P.y-30000)*0.006; // weiche Dienstgipfel-Decke
    // Bodeneffekt: unter ca. einer Spannweite Hoehe traegt es
    // besser (Luftkissen), staerker mit Auftrieb, und die Nase
    // will leicht runter (weniger Abwind am Leitwerk) - beim
    // Ausschweben ueber Bahn/Wasser spuerbar, Jumbo hoeher als Prop.
    double agl0=P.y-std::max(terrainH(P.x,P.z),WATER_Y);
    double spanW0=ac().span*ac().scale;
    if(P.airborne&&P.speed>stall*0.8){
      double geF=1.0-sstep(spanW0*0.12,spanW0*0.85,agl0);
      if(geF>0.01){
        tVy+=3.1*geF*clampd(liftRatio,0,1.2);
        P.pitchVel-=geF*dt*0.045*clampd(liftRatio,0,1);
      }
    }
    // Sinkrate folgt schneller (Sturzflug einleiten + abfangen
    // fuehlt sich direkt an statt traege hinterherzuhinken)
    double vyRate=(tVy<P.vy?3.2:(P.vy<0?2.8:2.2))*inertiaK;
    if(!P.inWater)P.vy=dampTo(P.vy,tVy,dt,vyRate); // Wasser: Auftrieb
    }
  }
  // Wind-Drift in der Luft: Flugweg ueber Grund = Fahrt durch die
  // Luft + Wind (Seitenwind versetzt, Gegenwind bremst ueber Grund,
  // Rueckenwind schiebt). Am Boden/Wasser greifen Reifen/Auftrieb,
  // darum blendet der Faktor mit der Hoehe ueber Grund ein.
  double windX=0,windZ=0,gust01=0.5;
  windVec(P.y,windX,windZ,gust01);
  double aglNow=P.y-std::max(terrainH(P.x,P.z),WATER_Y);
  double windF=P.airborne?0.92*sstep(2,60,aglNow):0;
  if(fullAir){P.x+=(P.vx+windX*windF)*dt;P.z+=(P.vz+windZ*windF)*dt;}
  else{
    P.x+=(sin(P.heading)*P.speed+windX*windF)*dt;
    P.z+=(cos(P.heading)*P.speed+windZ*windF)*dt;
    P.vx=sin(P.heading)*P.speed;P.vz=cos(P.heading)*P.speed;}
  P.y+=P.vy*dt;
  // Boeen-Turbulenz: tief unten + bei Regen/Schnee am staerksten,
  // dazu Klarluft-Turbulenz im Jetstream-Band. Gefilterte Sinus-
  // Mischung statt Zufalls-Zappeln, Heli spuert die Haelfte.
  if(P.airborne&&attitudeMode!=2&&!P.crashed){
    double wAmp=effectiveWeather()==1?0.20:
                effectiveWeather()==2?0.14:
                effectiveWeather()==3?0.04:0.08;
    double jy2=(P.y-10500.0)/1900.0;
    double amp=wAmp*(1.0-0.75*sstep(400,2500,aglNow))
              +0.07*exp(-jy2*jy2);
    if(isHeli())amp*=0.5;
    double ph=P.x*0.004+P.z*0.003;
    P.rollVel+=(sin(simT*1.7+ph)+0.6*sin(simT*3.1+ph*1.7))*amp*dt;
    P.pitchVel+=(sin(simT*1.3+ph*1.3+2.0)
                 +0.5*sin(simT*2.6+ph))*amp*0.62*dt;
    P.vy+=(sin(simT*1.9+ph*0.8+4.0))*amp*2.0*dt;
  }
  double fx=sin(P.heading),fz=cos(P.heading);
  double rx2=-fz,rz2=fx; // rechts vom Flugzeug
  bool waterArea=isWaterAt(P.x,P.z);
  double wy=waterY(P.x,P.z);
  double floatY=wy+floatHeight();
  if(waterArea&&(P.inWater||P.y<=floatY)){
    if(!P.inWater){ // ---- Eintauchen / Notwasserung ----
      double sink=-P.vy;
      // Volle Kontrolle: Ruecken-/Messerlage zaehlt, nicht Roll-Winkel
      bool hard=sink>(isSeaplane()?11:8)||
                (attitudeMode!=0?basisU[1]<0.72:fabs(P.roll)>0.55);
      bool fatal=sink>(modArcade?20:15)||
                 (attitudeMode!=0?basisU[1]<0.35:fabs(P.roll)>0.95)||
                 (!isSeaplane()&&P.speed>150&&sink>7);
      P.inWater=true;P.airborne=false;P.landed=true;
      // Eintauch-Impuls ins Wellen-Gitter: Delle + Ringwelle, die
      // sich ausbreitet, am Ufer reflektiert und das Flugzeug
      // danach echt schaukeln laesst (Auftrieb tastet sie ab).
      waterSplashImpulse(P.x,P.z,
        clampd(0.60+sink*0.28+P.speed*0.012,0.60,3.2),
        std::max(7.0,ac().span*ac().scale*0.22));
      P.waterTime=0;P.driftX=P.driftZ=0;
      P.buoyPitchVel=P.pitchVel*0.5;P.buoyRollVel=P.rollVel*0.5;
      // Spritzer-Burst an Rumpf/Schwimmern, Staerke aus Sinkrate+Tempo
      int nSplash=(int)clampd(30+sink*4+P.speed*0.15,30,80);
      for(int i=0;i<nSplash;i++){
        double side=(partRand()-0.5)*ac().span*ac().scale*0.55;
        spawnParticle(P.x+rx2*side,wy+0.4,P.z+rz2*side,
          rx2*(partRand()-0.5)*(10+sink)+fx*P.speed*0.22,
          3+partRand()*(6+sink*0.9),
          rz2*(partRand()-0.5)*(10+sink)+fz*P.speed*0.22,
          0.7+partRand()*0.9,1.6+partRand()*2.2,0.75f,0.9f,1,0.55f);
      }
      if(fatal){
        crashImpact(125,clampd(P.roll,-1,1),0.55,false);
        P.crashed=true;P.damage=100;
        snprintf(P.msg,sizeof(P.msg),"CRASH IM WASSER! Sinkrate %.0f m/s - R Neustart",sink);
      }else if(hard){
        crashImpact(isSeaplane()?30:58,clampd(P.roll,-1,1),0.35,false);
        snprintf(P.msg,sizeof(P.msg),"HARTE WASSERLANDUNG! Schaden %.0f%%",P.damage);
      }else{
        snprintf(P.msg,sizeof(P.msg),isSeaplane()?
          "Wasserlandung! Shift = wieder starten, Alt = Schub weg":
          "NOTWASSERUNG gelungen! Du schwimmst - R = Neustart");
      }
      // Eintauch-Plunge bleibt (Auftrieb+Daempfung fangen ihn ab),
      // nur extrem hartes Einschlagen wird gedeckelt.
      P.msgT=8;P.vy=std::max(P.vy,-6.0);
    }
    // ---- Schwimmen / Gleiten: Mehrpunkt-Auftrieb ----
    // Jeder Auftriebspunkt (Schwimmer Bug/Heck, Rumpf, Kufen) tastet
    // seine eigene Wellenhoehe ab. Eintauchtiefe -> verdrangtes
    // Volumen (gesaettigt bei voll eingetaucht / ganz draussen) ->
    // Auftrieb pro Punkt. Summe = Heave, Momente um CG = Pitch/Roll.
    // Daempfung gegen die Relativbewegung zur Wellenoberflaeche,
    // die sich selbst hebt/senkt (waterVelY). So schaukelt das
    // Flugzeug echt auf den sichtbaren Wellen statt Sinus-Deko.
    P.waterTime+=dt;
    // Fluten: ein notgewasserter Rumpf/Heli nimmt langsam Wasser
    // (Schaden waechst bis 92 = Schlagseite + Sinken, kein Crash).
    // Wasserflugzeug-Schwimmer sind dicht, da flutet nichts.
    if(!isSeaplane()&&P.waterTime>25&&P.damage<92&&!P.crashed)
      P.damage=std::min(92.0,P.damage+dt*(isHeli()?0.85:0.55));
    double planeF=clampd(P.speed/std::max(18.0,stall*1.15),0,1);
    // Schlagseite: ab ~62% Schaden sammelt sich Wasser auf einer
    // Seite, die Liste waechst langsam (nicht als Sprung).
    double listTarget=clampd((P.damage-62)/38,0,1)*0.40;
    P.waterList=dampTo(P.waterList,listTarget,dt,
                       P.damage>=80?0.10:0.05);
    // Schwerer Schaden = Auftrieb geht verloren (Leck): ab 78%
    // sinkt der Rumpf immer tiefer, bei 100% traegt er nicht mehr.
    double buoyFactor=1.0-clampd((P.damage-78)/22,0,1)*0.58;
    BuoyPt pts[6];int nPts=buoyPoints(pts);
    // Eintauch-Bereich ~ Schwimmer-/Rumpftiefe: voll eingetaucht
    // saettigt der Auftrieb, auf der Stufe ist der Kiel am Wasser.
    double draftRange=clampd(floatHeight()*0.42+0.35,0.85,1.9);
    double keelY=P.y-floatHeight();
    double sp=sin(P.pitch),sr=sin(P.roll);
    // Planing-Lift: dynamischer Auftrieb an Stufe/Rumpfboden traegt
    // mit Tempo immer mehr, der Rumpf steigt aus dem Wasser und
    // nur noch die Stufe/der Kiel beruehrt es (weniger Widerstand).
    double liftShare=(isSeaplane()?0.78:isHeli()?0.15:0.55)
                     *pow(planeF,1.6);
    double ptA[6]={0};
    double sumW=0,sumA=0,sumSub=0;
    for(int i=0;i<nPts;i++){
      double px=P.x+fx*pts[i].fwd+rx2*pts[i].right;
      double pz=P.z+fz*pts[i].fwd+rz2*pts[i].right;
      double ptY=keelY+pts[i].fwd*sp+pts[i].right*sr;
      double draft=waterY(px,pz)-ptY; // >0 = Punkt unter Wasser
      double sub=clampd(0.5+draft/draftRange,0,1);
      // sub=0.5 (Kiel an der Oberflaeche) traegt exakt das Gewicht,
      // voll eingetaucht doppelt, draussen nichts - Volumen-Logik.
      double a=9.81*(sub/0.5)*buoyFactor;
      double ptVel=P.vy+pts[i].fwd*P.buoyPitchVel
                      +pts[i].right*P.buoyRollVel;
      a-=(1.55+1.15*sub)*(ptVel-waterVelY(px,pz)); // Wasser-Daempfung
      // Tiefe Seite verliert Auftrieb (Wasser im Rumpf auf der Seite)
      if(pts[i].right>0.3)a*=1.0-clampd(P.waterList,0,0.4)*1.15;
      ptA[i]=a;
      sumW+=pts[i].w;sumA+=pts[i].w*a;sumSub+=pts[i].w*sub;
      // Spritzer pro Punkt: nur wo der Punkt wirklich eintaucht,
      // Staerke aus Eintauchung + Tempo (Bug spritzt mehr als Heck,
      // Heck wirft den Rooster-Tail nach hinten).
      if(P.speed>4&&draft>0.02){
        double rate=clampd(draft,0,1.6)*P.speed*0.50;
        if(partRand()<dt*rate){
          double side=pts[i].right>=0?1:-1;
          double out=2.0+P.speed*0.16*(0.6+partRand()*0.7);
          double back=pts[i].fwd<0?P.speed*0.30:P.speed*0.06;
          spawnParticle(px,waterY(px,pz)+0.30,pz,
            rx2*side*out-fx*back+fx*P.speed*0.55,
            1.6+P.speed*0.11*(0.5+partRand())+draft*1.8,
            rz2*side*out-fz*back+fz*P.speed*0.55,
            0.55+partRand()*0.75,1.2+partRand()*1.8,
            0.78f,0.92f,1,0.50f);
        }
      }
    }
    double avgSub=sumW>0?sumSub/sumW:0.5;
    double buoyAcc=sumW>0?sumA/sumW:9.81;
    double accY=buoyAcc+9.81*liftShare-9.81;
    if(isHeli()) // Rotor traegt mit: ueber Hover-Collective hebt er ab
      accY+=9.81*clampd(P.collective/
                        heliHoverCollective(P.speed,airDensity(P.y)),
                        0,1.35)*(0.5+0.5*P.rotor01);
    accY=clampd(accY,-13,26); // kein Katapult, kein Durchfallen
    P.vy=clampd(P.vy+accY*dt,-9,7);
    // Momente um den Schwerpunkt (Abweichung vom Mittel-Auftrieb)
    double momP=0,momR=0,denP=0,denR=0;
    for(int i=0;i<nPts;i++){
      double da=ptA[i]-buoyAcc;
      momP+=pts[i].w*da*pts[i].fwd;
      denP+=pts[i].w*pts[i].fwd*pts[i].fwd;
      momR+=pts[i].w*da*pts[i].right;
      denR+=pts[i].w*pts[i].right*pts[i].right;
    }
    double pitchAcc=denP>1?momP/denP*0.42:0;
    double rollAcc=denR>0.5?momR/denR*0.34:0;
    // Trim: Verdrangung fast level, auf der Stufe Nase leicht hoch,
    // bei schwerem Schaden trimmt der Bug nach unten (Wasser vorne).
    double trimPitch=0.02+planeF*0.085
                    -clampd((P.damage-80)/20,0,1)*0.10;
    // Trim-Autoritaet waechst stark auf der Stufe (hydrodynamischer
    // Druck + Schubachse), sonst drueckt der Heck-Auftrieb die Nase
    // runter und das Flugzeug hebt nie ab (Simulations-Fund).
    pitchAcc+=(trimPitch-P.pitch)*(0.55+4.2*planeF*planeF);
    pitchAcc+=liftShare*0.08; // Aufklettern auf die Stufe: Nase hoch
    // Schlagseite als CG-Verschiebung (Wasser schwappt zur tiefen
    // Seite) zusaetzlich zum Auftriebsverlust oben.
    rollAcc+=(-P.waterList*0.85-P.roll)*1.6;
    // Hoehen-/Querruder wirken auch auf dem Wasser (Fahrtwind +
    // Propwash), Autoritaet waechst mit dem Tempo.
    double authW=clampd(P.speed/std::max(stall,1.0),0,1.25);
    pitchAcc+=inP*0.50*authW;
    rollAcc+=inR*0.30*authW;
    // Dreh-Daempfung (zusaetzlich zur Punkt-Daempfung oben)
    pitchAcc-=P.buoyPitchVel*(0.85+1.5*planeF);
    rollAcc-=P.buoyRollVel*(0.95+0.8*planeF);
    P.buoyPitchVel=clampd(P.buoyPitchVel+pitchAcc*dt,-0.9,0.9);
    P.buoyRollVel=clampd(P.buoyRollVel+rollAcc*dt,-0.9,0.9);
    P.pitch=clampd(P.pitch+P.buoyPitchVel*dt,-0.55,0.65);
    P.roll=clampd(P.roll+P.buoyRollVel*dt,-1.1,1.1);
    P.pitchVel=P.buoyPitchVel;P.rollVel=P.buoyRollVel;
    // Wasserwiderstand: linear + quadratisch (benetzte Flaeche
    // schrumpft auf der Stufe) + Verdrangungs-Huegel (Hump) bei
    // ~52% Gleit-Tempo: erst schiebt man eine Bugwelle vor sich
    // her, dann bricht man durch und es wird spuerbar leicht.
    double humpX=(planeF-0.52)/0.20;
    double hump=exp(-humpX*humpX)*sstep(2,9,P.speed);
    double wetted=clampd(avgSub*2,0,1.6); // 1 = Schwimmen, <1 = Stufe
    double linK=isSeaplane()?lerpd(0.34,0.055,planeF)
               :isHeli()?0.80:lerpd(0.62,0.30,planeF);
    double quadK=(isSeaplane()?0.0040:isHeli()?0.010:0.0060)
                 *(1.0-planeF*0.82)*wetted;
    double sizeK=clampd(ac().len*ac().scale/22.0,0.55,1.3);
    double humpK=(isSeaplane()?6.0:isHeli()?2.0:9.0)*wetted*sizeK;
    double wAcc=linK*P.speed+quadK*P.speed*P.speed+hump*humpK;
    if(brakeNow)wAcc+=0.7*P.speed;
    wAcc+=fabs(yIn)*planeF*P.speed*0.10; // Kurven-Widerstand
    P.speed-=wAcc*dt;
    if(P.speed<0)P.speed=0;
    if(P.speed<0.05&&P.throttle<0.05)P.speed=0;
    // Stroemung + Wind-Drift: langsam treiben, auf der Stufe kaum.
    // Im Stand dreht sich die Nase langsam in den Wind
    // (Weathervaning, wie ein echtes Wasserflugzeug am Anker).
    double curDir=0.9+0.35*sin(simT*0.008);
    double windage=(isSeaplane()?0.055:isHeli()?0.045:0.032)
                   *(1.0-planeF*0.85);
    double surfWX=0,surfWZ=0,surfGust=0.5;
    windVec(0,surfWX,surfWZ,surfGust);
    P.driftX=dampTo(P.driftX,sin(curDir)*0.35+surfWX*windage,dt,0.22);
    P.driftZ=dampTo(P.driftZ,cos(curDir)*0.35+surfWZ*windage,dt,0.22);
    P.x+=P.driftX*dt*(1.0-planeF*0.7);
    P.z+=P.driftZ*dt*(1.0-planeF*0.7);
    if(P.speed<2.5&&P.throttle<0.15){
      double windSpd=sqrt(surfWX*surfWX+surfWZ*surfWZ);
      double intoWind=atan2(-surfWX,-surfWZ);
      P.heading+=angDiff(intoWind,P.heading)*dt*0.035
                 *clampd(windSpd/5,0,1.4);
    }
    // Bugwelle + V-Kielwasser: Schaum bleibt im Wasser liegen und
    // breitet sich seitlich aus (Kelvin-Wake), Churn hinter der Stufe.
    if(P.speed>6){
      double bowF=ac().len*ac().scale*0.30;
      for(int sd=-1;sd<=1;sd+=2){
        double rate=P.speed*0.55*clampd(avgSub*2,0.25,1.4);
        if(partRand()<dt*rate){
          double sideOff=sd*(1.2+ac().span*ac().scale*0.045);
          spawnParticle(P.x+fx*bowF+rx2*sideOff,wy+0.28,
                        P.z+fz*bowF+rz2*sideOff,
                        rx2*sd*P.speed*0.20-fx*P.speed*0.05,
                        0.5+partRand()*0.8,
                        rz2*sd*P.speed*0.20-fz*P.speed*0.05,
                        1.8+partRand()*1.2,2.4+partRand()*2.0,
                        0.92f,0.97f,1,0.32f);
        }
      }
      if(partRand()<dt*P.speed*0.8){
        double sternF=-ac().len*ac().scale*0.42;
        spawnParticle(P.x+fx*sternF+(partRand()-0.5)*3,wy+0.25,
                      P.z+fz*sternF+(partRand()-0.5)*3,
                      -fx*(2+P.speed*0.22),0.6+partRand(),
                      -fz*(2+P.speed*0.22),
                      1.5+partRand(),2.8+partRand()*2.2,
                      0.90f,0.96f,1,0.36f);
      }
    }
    // Propwash-Spray beim Gasgeben im Stand (Abdocken): Wasser
    // wird hinter den Schwimmern weggeblasen.
    if(P.throttle>0.35&&P.speed<14&&partRand()<dt*26*P.throttle){
      double sternF=-ac().len*ac().scale*0.45;
      spawnParticle(P.x+fx*sternF+(partRand()-0.5)*4,wy+0.5,
                    P.z+fz*sternF+(partRand()-0.5)*4,
                    -fx*(6+P.throttle*14)+(partRand()-0.5)*5,
                    2+partRand()*3.5,
                    -fz*(6+P.throttle*14)+(partRand()-0.5)*5,
                    0.6+partRand()*0.6,1.4+partRand()*1.6,
                    0.80f,0.92f,1,0.45f);
    }
    // ---- Wasserstart: auf der Stufe + Tempo + Nase hoch ----
    // Abheben, wenn der Auftrieb die Schwimmer fast losgelassen
    // hat (avgSub klein) statt hartem Hoehen-Sprung; Steigrate
    // blendet weich ein, danach tropft es noch vom Rumpf.
    bool canLift=!isHeli()&&P.throttle>0.5&&P.pitch>0.025&&
      ((isSeaplane()&&P.speed>stall*1.02&&avgSub<0.30)||
       (!isSeaplane()&&P.speed>stall*1.35)||
       (P.speed>stall*1.18&&avgSub<0.16));
    if(canLift){
      double climbT=3.0+(P.speed-stall)*0.07;
      P.vy=dampTo(P.vy,climbT,dt,3.2);
      P.y+=P.vy*dt;
      if(P.y>floatY+0.30){ // Schwimmer sichtbar frei = airborne
        P.inWater=false;P.airborne=true;P.landed=false;
        P.dripT=1.1;P.waterTime=0;P.driftX=P.driftZ=0;
        snprintf(P.msg,sizeof(P.msg),"Vom Wasser abgehoben! G = Fahrwerk");
        P.msgT=5;
        for(int i=0;i<18;i++){ // Abloese-Spray von den Schwimmern
          double side=(partRand()-0.5)*ac().span*ac().scale*0.3;
          spawnParticle(P.x+rx2*side-fx*3,wy+0.5,P.z+rz2*side-fz*3,
            rx2*(partRand()-0.5)*6-fx*P.speed*0.2,1+partRand()*2.5,
            rz2*(partRand()-0.5)*6-fz*P.speed*0.2,
            0.6+partRand()*0.6,1.3+partRand()*1.6,0.80f,0.92f,1,0.5f);
        }
      }
    }else if(isHeli()&&P.collective>0.58&&P.y>floatY+0.75){
      P.inWater=false;P.airborne=true;P.landed=false;
      P.dripT=1.1;P.waterTime=0;P.driftX=P.driftZ=0;
      snprintf(P.msg,sizeof(P.msg),"Vom Wasser abgehoben!");
      P.msgT=5;
    }
  }else{
    if(P.inWater&&!waterArea){ // Ufer erreicht / an Land gerollt
      P.inWater=false;P.waterTime=0;P.driftX=P.driftZ=0;
      P.buoyPitchVel=P.buoyRollVel=0;
    }
    double ground=(onRunway(P.x,P.z)||onApron(P.x,P.z))?0:terrainH(P.x,P.z);
    double gearH=((P.gearAnim>0.5&&!DMG.gearCollapsed)||isHeli()||isSeaplane())?ac().gearH:ac().bellyH;
    if(P.y<=ground+gearH){
      double sink=-P.vy;bool was=P.airborne;
      // Fahrwerk-Federung: Aufsetzen federt ein (Impuls aus der
      // Sinkrate), Bremsen nickt ein, Beschleunigen setzt sich
      // hinten, abseits der Bahn holpert es mit Tempo. Feder ist
      // leicht unterdaempft - ein sichtbares Nachfedern, kein Wippen.
      double suspCap=std::min(0.5,gearH*0.16);
      if(was&&P.gearAnim>0.5)
        P.gearSuspVel+=clampd(sink*0.16,0,1.6);
      double suspTarget=suspCap*0.35;
      if(brakeNow)suspTarget+=suspCap*0.30*clampd(P.speed/40,0,1);
      if(P.throttle>0.6&&P.speed<stall)
        suspTarget+=suspCap*0.18*P.throttle; // Anfahr-Hocken
      if(!onRunway(P.x,P.z)&&!onApron(P.x,P.z))
        suspTarget+=(sin(P.x*0.11)+sin(P.z*0.13+1.7))*0.5
                    *clampd(P.speed/30,0,1)*suspCap*0.45;
      P.gearSuspVel+=(68.0*(suspTarget-P.gearSusp)
                      -10.5*P.gearSuspVel)*dt;
      P.gearSusp=clampd(P.gearSusp+P.gearSuspVel*dt,0,suspCap*1.15);
      P.y=ground+gearH-P.gearSusp;
      if(was){
        double crashSpeed=isMachJet()?560:(isStealthBomber()?430:
                          ac().maxSpeed*0.58*(modTurbo?1.25:1.0));
        if(sink>(modArcade?18:14)||
           (attitudeMode!=0?basisU[1]<0.45:fabs(P.roll)>0.9)||
           P.speed>crashSpeed){
          crashImpact(118+sink*1.6,clampd(P.roll,-1,1),
                      clampd(-P.pitch*1.6,-1,1),P.gearAnim<0.5);
          P.crashed=true;P.damage=100;
          snprintf(P.msg,sizeof(P.msg),"CRASH! Sinkrate %.0f m/s - R fuer Neustart",sink);}
        else if(sink>7||(P.gearAnim<0.5&&!isHeli()&&!isSeaplane())||
                ((isMachJet()||isStealthBomber())&&
                 P.speed>stallSpeedEff(P.flaps,P.y)*2.4)){
          bool belly=P.gearAnim<0.5&&!isHeli()&&!isSeaplane();
          crashImpact((modArcade?30:44)+sink*3.2+(belly?26:0),
                      clampd(P.roll*1.4,-1,1),
                      clampd(-P.pitch*1.6,-1,1),belly);
          P.landed=true;
          snprintf(P.msg,sizeof(P.msg),P.gearAnim>=0.5?"HARTE LANDUNG! Schaden %.0f%%":
                   "BAUCHLANDUNG! Schaden %.0f%%",P.damage);}
        else{P.landed=true;
          snprintf(P.msg,sizeof(P.msg),onRunway(P.x,P.z)?
            "Butter-Landung auf Bahn 09!":"Notlandung gelungen!");}
        P.msgT=8;
        // Reifenrauch beim Aufsetzen (nasse Bahn: Spray statt Rauch,
        // Staerke aus Sinkrate + Tempo - Butter-Landung raucht kaum)
        bool wet=effectiveWeather()==1;
        int n=(int)clampd(6+sink*2.2+P.speed*0.08,6,34);
        for(int i=0;i<n;i++){
          double side=(partRand()-0.5)*7;
          if(wet)
            spawnParticle(P.x+rx2*side,ground+0.5,P.z+rz2*side,
              rx2*(partRand()-0.5)*8-fx*P.speed*0.30,
              2+partRand()*3.5,
              rz2*(partRand()-0.5)*8-fz*P.speed*0.30,
              0.6+partRand()*0.7,1.4+partRand()*1.8,
              0.75f,0.85f,0.95f,0.40f);
          else
            spawnParticle(P.x+rx2*side,ground+0.5,P.z+rz2*side,
              rx2*(partRand()-0.5)*7-fx*P.speed*0.12,1+partRand()*2.4,
              rz2*(partRand()-0.5)*7-fz*P.speed*0.12,
              0.8+partRand(),1.7+partRand()*2,0.82f,0.84f,0.88f,0.42f);
        }
      }
      // Abheben direkt aus dem Bodenkontakt: genug Auftrieb +
      // Rotation (oder Vr + Vollgas) = los, statt vy jeden Frame
      // auf 0 zu setzen und nie von der Bahn zu kommen.
      double stallEffG=stallSpeedEff(P.flaps,P.y);
      if(!isHeli()&&P.speed>stallEffG*1.02&&P.throttle>0.35&&
         (P.pitch>0.025||P.speed>stallEffG*1.12)&&(!was||sink<3)&&!P.crashed){
        P.airborne=true;P.landed=false;
        P.vy=std::max(P.vy,1.8+(P.speed-stallEffG)*0.06);
        P.y=ground+gearH+0.05;
        snprintf(P.msg,sizeof(P.msg),"Abgehoben! G = Fahrwerk einfahren");
        P.msgT=5;
      }else{P.vy=0;P.airborne=false;}
      // Bremsrauch (blockierende Reifen), Nass-/Schnee-Spray und
      // Staub abseits der Bahn - Raten pro Sekunde, Tempo-abhaengig.
      double gearSide=ac().span*ac().scale*0.09;
      if(brakeNow&&P.speed>18&&effectiveWeather()!=1&&
         partRand()<dt*P.speed*0.55){
        double sd=partRand()<0.5?-1:1;
        spawnParticle(P.x+rx2*sd*gearSide-fx*2,ground+0.6,
          P.z+rz2*sd*gearSide-fz*2,
          (partRand()-0.5)*4-fx*P.speed*0.10,1.2+partRand(),
          (partRand()-0.5)*4-fz*P.speed*0.10,
          0.7,1.8,0.8f,0.82f,0.86f,0.36f);
      }
      if(effectiveWeather()==1&&P.speed>14&&
         partRand()<dt*P.speed*0.70){ // Regen-Spray hinter den Raedern
        double sd=partRand()<0.5?-1:1;
        spawnParticle(P.x+rx2*sd*gearSide-fx*2.5,ground+0.5,
          P.z+rz2*sd*gearSide-fz*2.5,
          rx2*sd*2-fx*P.speed*0.34,2.2+partRand()*2.6,
          rz2*sd*2-fz*P.speed*0.34,
          0.55+partRand()*0.5,1.3+partRand()*1.5,
          0.75f,0.85f,0.95f,0.38f);
      }
      if((winterOn()||effectiveWeather()==2)&&P.speed>14&&
         partRand()<dt*P.speed*0.45){ // Schnee-Spray
        double sd=partRand()<0.5?-1:1;
        spawnParticle(P.x+rx2*sd*gearSide-fx*2.5,ground+0.5,
          P.z+rz2*sd*gearSide-fz*2.5,
          rx2*sd*2.5-fx*P.speed*0.28,1.8+partRand()*2.2,
          rz2*sd*2.5-fz*P.speed*0.28,
          0.7+partRand()*0.6,1.5+partRand()*1.6,
          0.96f,0.97f,1,0.42f);
      }
      if(!onRunway(P.x,P.z)&&!onApron(P.x,P.z)&&P.speed>12&&
         !winterOn()&&partRand()<dt*P.speed*0.40){ // Staub/Gras
        double sd=partRand()<0.5?-1:1;
        spawnParticle(P.x+rx2*sd*gearSide-fx*2.5,ground+0.6,
          P.z+rz2*sd*gearSide-fz*2.5,
          (partRand()-0.5)*5-fx*P.speed*0.16,1.4+partRand()*1.8,
          (partRand()-0.5)*5-fz*P.speed*0.16,
          0.9+partRand()*0.8,2.0+partRand()*2.0,
          0.62f,0.55f,0.40f,0.30f);
      }
    }else if(!P.airborne&&!isHeli()&&P.speed>stallSpeedEff(P.flaps,P.y)&&P.pitch>0.03){
      P.airborne=true;P.landed=false;
      snprintf(P.msg,sizeof(P.msg),"Abgehoben! G = Fahrwerk einfahren");P.msgT=5;
    }else if(P.y>ground+gearH+1.5){
      if(!P.airborne&&isHeli()){
        snprintf(P.msg,sizeof(P.msg),"Abgehoben! W = vorwaerts, A/D = drehen");
        P.msgT=5;
      }
      P.airborne=true;P.landed=false;
    }
  }
  // Wirbelschleppen an den Fluegelspitzen bei Last/Kurve
  if(P.airborne&&!isHeli()&&(fabs(P.roll)>0.42||fabs(inP)>0.65)&&P.speed>42){
    for(int sd=-1;sd<=1;sd+=2){
      Vec3 tip=planePoint(sd*ac().span*0.48,0,ac().len*0.08);
      spawnParticle(tip.x,tip.y,tip.z,-fx*P.speed*0.32,-1.2,-fz*P.speed*0.32,
                    1.15,1.15,0.95f,0.98f,1,0.30f);
    }
  }
  // Hitze: Mach 4,5+ in tiefer, dichter Luft grillt die Zelle.
  // In der Stratosphaere ist dieselbe Geschwindigkeit okay.
  double mach=machOf(P.speed,P.y);
  double heatI=heatIndex(P.speed,P.y);
  if(P.airborne&&heatI>1.0&&mach>3.0&&!P.crashed){
    DMG.engine=clampd(DMG.engine+dt*5.0*(heatI-1.0),0,100);
    DMG.nose=clampd(DMG.nose+dt*3.0*(heatI-1.0),0,100);
    if(DMG.engine>=64)DMG.fire=std::max(DMG.fire,0.45);
    P.damage=std::max(dmgTotal(DMG),
                      std::min(100.0,P.damage+dt*3.5*(heatI-1.0)));
    if(P.damage>=100){P.crashed=true;
      snprintf(P.msg,sizeof(P.msg),
        "HITZE-CRASH! Mach %.1f ist zu tief - R Neustart",mach);
      P.msgT=8;}
  }
  // Fluegel-Ueberlast: hart ziehen bei weit ueber Max-Tempo verbiegt
  // die Fluegel (sichtbar + Roll-Bias), extrem = abreissen.
  if(P.airborne&&!isHeli()&&!P.crashed
     &&P.speed>ac().maxSpeed*1.02&&fabs(inP)>0.82){
    double bend=dt*9.0*(P.speed/ac().maxSpeed-1.0)*10.0;
    DMG.wingL=clampd(DMG.wingL+bend,0,100);
    DMG.wingR=clampd(DMG.wingR+bend*0.92,0,100);
    if((DMG.wingL>=78&&!DMG.wingLoff)||(DMG.wingR>=78&&!DMG.wingRoff))
      crashImpact(6,DMG.wingL>=78?1:-1,0,false);
    P.damage=std::max(P.damage,dmgTotal(DMG));
    if(partRand()<dt*2){
      snprintf(P.msg,sizeof(P.msg),"FLUEGEL UEBERLAST! Langsamer / sanfter ziehen!");
      P.msgT=2.5;}
  }
  // Stratosphaeren-Grenze melden (nur beim Ueberqueren, nicht spammen)
  static bool wasStrato=false;
  bool nowStrato=P.y>11000;
  if(P.airborne&&nowStrato!=wasStrato&&!P.crashed){
    if(nowStrato)snprintf(P.msg,sizeof(P.msg),
      "STRATOSPHAERE - Luftdruck %.0f hPa, Stall steigt, Tempo halten!",
      airPressureHpa(P.y));
    else snprintf(P.msg,sizeof(P.msg),
      "Zurueck in der Troposphaere - Luft traegt wieder normal");
    P.msgT=5;
  }
  wasStrato=nowStrato;
  // Hitze-Funken / Kondensstreifen als Partikel (gedeckelt)
  if(P.airborne&&isMachJet()&&mach>2.6&&partRand()<dt*70){
    Vec3 tail=planePoint(0,-0.4,19);
    spawnParticle(tail.x,tail.y,tail.z,
      -fx*P.speed*0.10,-1.5,-fz*P.speed*0.10,
      0.45+partRand()*0.4,1.5+partRand()*1.6,1,0.48f,0.14f,0.50f);
  }
  if(P.airborne&&isStealthBomber()&&P.y>7500&&P.speed>260&&
     partRand()<dt*36){
    Vec3 tail=planePoint(0,0.4,11);
    spawnParticle(tail.x,tail.y,tail.z,-fx*24,-0.8,-fz*24,
      1.5,2.4,0.95f,0.98f,1,0.30f);
  }
  // Propwash / Abgas / Heli-Downwash / Tropf-Spray: Luft bzw.
  // Wasser, das der Antrieb wirklich bewegt - am staerksten im
  // Stand und bei wenig Tempo, mit Fahrt verwaescht es.
  {
    int mdl=ac().model;
    bool propPlane=(mdl==2||mdl==6||mdl==8||mdl==9||mdl==10);
    double washF=clampd(1.0-P.speed/70.0,0,1);
    if(propPlane&&P.engine>0.25&&washF>0.05&&
       partRand()<dt*30*P.engine*washF){
      // Luftstrom hinter dem Propeller, Staub/Spray wird mitgerissen
      Vec3 pp=planePoint(0,0,ac().len*0.30);
      double gnd=std::max(terrainH(P.x,P.z),WATER_Y);
      bool low=P.y-gnd<14;
      spawnParticle(pp.x+(partRand()-0.5)*5,
                    low?gnd+0.7:pp.y+(partRand()-0.5)*3,
                    pp.z+(partRand()-0.5)*5,
        -fx*(10+P.engine*26)+fx*P.speed*0.5+(partRand()-0.5)*6,
        low?1.2+partRand()*2.0:(partRand()-0.5)*2,
        -fz*(10+P.engine*26)+fz*P.speed*0.5+(partRand()-0.5)*6,
        0.7+partRand()*0.7,1.8+partRand()*2.2,
        P.inWater?0.80f:0.72f,P.inWater?0.92f:0.68f,
        P.inWater?1.0f:0.55f,0.26f);
    }
    if(!propPlane&&!isHeli()&&mdl!=7&&P.engine>0.45&&washF>0.05&&
       partRand()<dt*22*P.engine*washF){
      // Jet-Abgas: heisse, leicht blaeuliche Fahne hinter dem Heck
      Vec3 tp=planePoint(0,-0.3,ac().len*0.48);
      spawnParticle(tp.x+(partRand()-0.5)*3,tp.y,tp.z+(partRand()-0.5)*3,
        -fx*(16+P.engine*34)+fx*P.speed*0.55,
        (partRand()-0.5)*1.6,
        -fz*(16+P.engine*34)+fz*P.speed*0.55,
        0.55+partRand()*0.6,1.5+partRand()*1.8,
        0.62f,0.70f,0.82f,0.20f);
    }
    if(isHeli()&&P.airborne&&P.collective>0.35){
      // Downwash: Rotor drueckt Luft nach unten, am Boden/Wasser
      // breitet sie sich als Staub-/Spray-Ring aus.
      double gnd=std::max(terrainH(P.x,P.z),WATER_Y);
      double aglH=P.y-gnd;
      if(aglH<34&&partRand()<dt*44*P.collective*P.rotor01*(1.0-aglH/40.0)){
        double ang=partRand()*2*PI;
        double rad=ac().span*ac().scale*(0.22+partRand()*0.25);
        double ox=cos(ang),oz=sin(ang);
        bool onWater=isWaterAt(P.x,P.z);
        spawnParticle(P.x+ox*rad,gnd+0.6,P.z+oz*rad,
          ox*(9+P.collective*P.rotor01*16),1.0+partRand()*1.8,
          oz*(9+P.collective*P.rotor01*16),
          0.8+partRand()*0.7,2.2+partRand()*2.4,
          onWater?0.80f:0.70f,onWater?0.92f:0.66f,
          onWater?1.0f:0.52f,0.30f);
      }
    }
    if(P.dripT>0){ // Wasser tropft nach dem Wasserstart vom Rumpf
      P.dripT-=dt;
      if(partRand()<dt*36){
        Vec3 bp=planePoint((partRand()-0.5)*3,-ac().bellyH*0.8,
                           (partRand()-0.5)*ac().len*0.5);
        spawnParticle(bp.x,bp.y,bp.z,
          fx*P.speed*0.82,-2-partRand()*3,fz*P.speed*0.82,
          0.8+partRand()*0.6,0.9+partRand()*1.1,
          0.78f,0.90f,1,0.55f);
      }
    }
  }
  // Chunk-Streaming laeuft zeitgeschnitten im Renderer
  // (updateChunkStreaming): kein Welt-Neubau beim Chunk-Wechsel,
  // darum hier kein worldDirty mehr - das war der Lag-Spike.
  if(P.msgT>0)P.msgT-=dt;
  warnFlash+=dt*6;
  updateTricks(dt);
  updateMission(dt);
  // Absturz-Schutz: falls je NaN/Inf in die Physik geraet, sauber neu starten
  if(!std::isfinite(P.x)||!std::isfinite(P.y)||!std::isfinite(P.z)||
     !std::isfinite(P.speed)||!std::isfinite(P.heading)||
     !std::isfinite(P.vx)||!std::isfinite(P.vy)||!std::isfinite(P.vz)||
     !std::isfinite(P.qw)||!std::isfinite(P.qx)||
     !std::isfinite(P.qy)||!std::isfinite(P.qz))resetPlane();
}
static double headingDeg(){ // Kompass: 0=Nord(-Z), 90=Ost(+X)
  double d=atan2(sin(P.heading),-cos(P.heading))*180/PI;
  return fmod(d+360,360);
}
// ---------- Missionen auswerten ----------
static void completeMission(){
  if(missionDone||missionIdx<=0||missionIdx>=MISSION_N)return;
  missionDone=true;
  coins808+=MISSIONS[missionIdx].reward;
  snprintf(P.msg,sizeof(P.msg),"MISSION GESCHAFFT: %s +%d COINS (gesamt %d)",
           MISSIONS[missionIdx].name,MISSIONS[missionIdx].reward,coins808);
  P.msgT=9;sfxClick();saveSettings();
  logLine(std::string("Mission geschafft: ")+MISSIONS[missionIdx].name);
}
static void updateMission(double dt){
  if(missionIdx<=0||missionIdx>=MISSION_N||missionDone||P.crashed)return;
  const MissionInfo&m=MISSIONS[missionIdx];
  switch(m.type){
    case 1:{ // Ring/Punkt erreichen
      double dx=P.x-m.x,dy=P.y-m.y,dz=P.z-m.z;
      if(P.airborne&&sqrt(dx*dx+dy*dy+dz*dz)<m.radius)completeMission();
      break;}
    case 2:if(P.airborne&&P.y>=m.target)completeMission();break;
    case 3:if(P.airborne&&machOf(P.speed,P.y)>=m.target)completeMission();break;
    case 4: // sanft auf Wasser gestoppt (nicht gecrasht)
      if(P.inWater&&P.speed<4&&P.damage<60)completeMission();break;
    case 5: // auf Bahn 09 gelandet + ausgerollt
      if(P.landed&&!P.airborne&&onRunway(P.x,P.z)&&P.speed<12)
        completeMission();break;
    case 6:{ // Heli ruhig schweben
      double agl=P.y-std::max(terrainH(P.x,P.z),WATER_Y);
      if(isHeli()&&P.airborne&&agl>90&&agl<420&&fabs(P.speed)<9&&
         fabs(P.vy)<2.5){
        missionTimer+=dt;
        if(missionTimer>=m.target)completeMission();
      }else missionTimer=std::max(0.0,missionTimer-dt*1.5);
      break;}
    case 7:{ // Ring-Tour in Reihenfolge
      if(missionStep<0||missionStep>2)missionStep=0;
      double dx=P.x-TOUR_RINGS[missionStep][0];
      double dy=P.y-TOUR_RINGS[missionStep][1];
      double dz=P.z-TOUR_RINGS[missionStep][2];
      if(P.airborne&&sqrt(dx*dx+dy*dy+dz*dz)<m.radius){
        missionStep++;
        if(missionStep>=3)completeMission();
        else{snprintf(P.msg,sizeof(P.msg),
               "RING %d/3 GESCHAFFT - weiter zum naechsten!",missionStep);
             P.msgT=6;sfxClick();}
      }
      break;}
    case 8:
      if(dayMode==2&&P.landed&&!P.airborne&&onRunway(P.x,P.z)&&P.speed<12)
        completeMission();break;
    default:break;
  }
}
// Zielpunkt der aktiven Mission (fuer Ring + HUD-Entfernung)
static bool missionTarget(double&tx,double&ty,double&tz){
  if(missionIdx<=0||missionIdx>=MISSION_N||missionDone)return false;
  const MissionInfo&m=MISSIONS[missionIdx];
  if(m.type==1){tx=m.x;ty=m.y;tz=m.z;return true;}
  if(m.type==7&&missionStep>=0&&missionStep<3){
    tx=TOUR_RINGS[missionStep][0];ty=TOUR_RINGS[missionStep][1];
    tz=TOUR_RINGS[missionStep][2];return true;}
  return false;
}
static const char* warnText(){
  double ground=(onRunway(P.x,P.z)||onApron(P.x,P.z))?0:
                std::max(terrainH(P.x,P.z),WATER_Y);
  double agl=P.y-ground;
  if(P.crashed)return "CRASH - R NEUSTART";
  if(DMG.fire>0.35)return "FEUER! LANDEN!";
  if(DMG.wingLoff||DMG.wingRoff)return "FLUEGEL AB! NOTLANDUNG!";
  if(DMG.tailOff)return "LEITWERK AB!";
  if(DMG.engineOff)return "TRIEBWERK AUS!";
  if(isHeli()&&P.airborne&&P.vy<-7&&fabs(P.speed)<9&&P.collective>0.55)
    return "WIRBELRING - VORWAERTS!";
  if(P.inWater&&P.damage>=80)return "WASSER EINBRUCH - SINKT!";
  if(P.inWater&&!isSeaplane()&&!isHeli()&&P.speed>55)return "WASSER - LANGSAM!";
  if(P.airborne&&machOf(P.speed,P.y)>3.0&&heatIndex(P.speed,P.y)>0.75)
    return "HITZE! STEIGEN!";
  if(stallOn&&!isHeli()&&P.airborne&&P.y>9000&&
     P.speed<stallSpeedEff(P.flaps,P.y)*1.18)
    return "DUENNE LUFT - TEMPO!";
  if(stallOn&&!hoverRegime()&&!isHeli()&&P.airborne&&
     P.speed<stallSpeedEff(P.flaps,P.y))
    return "STALL!";
  // Sturzflug: Abfang-Hoehe aus Sinkrate schaetzen und frueh warnen
  if(P.airborne&&P.vy<-20){
    double pullAlt=(P.vy*P.vy)/(2*26.0)+P.speed*0.35;
    if(agl<pullAlt+60)return "STURZFLUG - ABFANGEN!";}
  if(P.airborne&&P.vy<-30&&agl<650)return "SINK RATE - PULL UP!";
  if(P.airborne&&P.vy<-12&&agl<220)return "SINK RATE - PULL UP!";
  if(!isHeli()&&P.airborne&&agl<160&&!P.gear&&P.vy<-2)return "TOO LOW - GEAR!";
  if(P.airborne&&attitudeMode==0&&fabs(P.roll)>1.0)
    return "BANK ANGLE!";
  if(P.speed>ac().maxSpeed*(modTurbo?1.32:1.03))return "OVERSPEED!";
  return NULL;
}

// ---------- Geometrie ----------
// Vertex mit echter Normale + Material (Rauheit/Metall) fuer PBR-
// Licht in HLSL UND GLSL. tri()/quad() rechnen die Flaechen-Normale
// selbst; triN/quadN/triCN nehmen glatte Normalen (Rumpf, Terrain,
// Wasser, Wolken) - dadurch keine Facetten mehr an runden Formen.
// Material kommt aus curRough/curMetal (MatScope setzt es fuer einen
// Bau-Abschnitt und stellt es danach automatisch wieder her).
struct Vertex{float x,y,z,r,g,b,a,nx,ny,nz,rough,metal;};
static std::vector<Vertex> skyVerts,worldVerts,planeVerts,hudVerts;
static std::vector<Vertex>* cur=&worldVerts;
static float curRough=0.65f,curMetal=0.0f;
struct MatScope{float r,m;
  MatScope(float rr,float mm):r(curRough),m(curMetal){
    curRough=rr;curMetal=mm;}
  ~MatScope(){curRough=r;curMetal=m;}};
static Vec3 faceNormal(Vec3 a,Vec3 b,Vec3 c){
  Vec3 n=vcross(vsub(b,a),vsub(c,a));
  float l=sqrtf(n.x*n.x+n.y*n.y+n.z*n.z);
  if(l<1e-9f)return{0,1,0};
  return{n.x/l,n.y/l,n.z/l};}
static void pushV(Vec3 p,float r,float g,float b,float al,Vec3 n){
  cur->push_back({p.x,p.y,p.z,r,g,b,al,n.x,n.y,n.z,
                  curRough,curMetal});}
static void tri(Vec3 a,Vec3 b,Vec3 c,float r,float g,float bl,float al=1){
  if(!cur||cur->size()>900000)return; // harte Obergrenze, nie Speicher sprengen
  Vec3 n=faceNormal(a,b,c);
  pushV(a,r,g,bl,al,n);pushV(b,r,g,bl,al,n);pushV(c,r,g,bl,al,n);
}
static void quad(Vec3 a,Vec3 b,Vec3 c,Vec3 d,float r,float g,float bl,float al=1){
  tri(a,b,c,r,g,bl,al);tri(a,c,d,r,g,bl,al);
}
// Dreieck mit eigener Farbe pro Ecke: Terrain-Farben verlaufen weich
// statt in flachen Bloecken (wichtig fuer die Endlos-Welt).
static void triC(Vec3 a,float ar,float ag,float ab,
                 Vec3 b,float br,float bg,float bb,
                 Vec3 c,float cr,float cg,float cb,float al=1){
  if(!cur||cur->size()>900000)return;
  Vec3 n=faceNormal(a,b,c);
  pushV(a,ar,ag,ab,al,n);pushV(b,br,bg,bb,al,n);pushV(c,cr,cg,cb,al,n);
}
// Quad mit eigener Farbe pro Ecke + Alpha (Erdkappe: Farbverlauf
// Kontinent/Ozean/Atmosphaere ohne harte Dreieck-Kanten).
static void quadC(Vec3 a,float ar,float ag,float ab,
                  Vec3 b,float br,float bg,float bb,
                  Vec3 c,float cr,float cg,float cb,
                  Vec3 d,float dr,float dg,float db,float al){
  if(!cur||cur->size()>900000)return;
  Vec3 n=faceNormal(a,b,c);
  pushV(a,ar,ag,ab,al,n);pushV(b,br,bg,bb,al,n);pushV(c,cr,cg,cb,al,n);
  pushV(a,ar,ag,ab,al,n);pushV(c,cr,cg,cb,al,n);pushV(d,dr,dg,db,al,n);
}
// Glatte Normalen pro Ecke (eine Farbe): Rumpf/Zylinder/Wasser.
static void triN(Vec3 a,Vec3 na,Vec3 b,Vec3 nb,Vec3 c,Vec3 nc,
                 float r,float g,float bl,float al=1){
  if(!cur||cur->size()>900000)return;
  pushV(a,r,g,bl,al,na);pushV(b,r,g,bl,al,nb);pushV(c,r,g,bl,al,nc);
}
static void quadN(Vec3 a,Vec3 na,Vec3 b,Vec3 nb,Vec3 c,Vec3 nc,
                  Vec3 d,Vec3 nd,float r,float g,float bl,float al=1){
  triN(a,na,b,nb,c,nc,r,g,bl,al);triN(a,na,c,nc,d,nd,r,g,bl,al);
}
// Farbe + glatte Normale pro Ecke: Terrain-Gitter, Wolken-Puffs.
static void triCN(Vec3 a,float ar,float ag,float ab,Vec3 na,
                  Vec3 b,float br,float bg,float bb,Vec3 nb,
                  Vec3 c,float cr,float cg,float cb,Vec3 nc,float al=1){
  if(!cur||cur->size()>900000)return;
  pushV(a,ar,ag,ab,al,na);pushV(b,br,bg,bb,al,nb);pushV(c,cr,cg,cb,al,nc);
}
static void quadCN(Vec3 a,float ar,float ag,float ab,Vec3 na,
                   Vec3 b,float br,float bg,float bb,Vec3 nb,
                   Vec3 c,float cr,float cg,float cb,Vec3 nc,
                   Vec3 d,float dr,float dg,float db,Vec3 nd,float al=1){
  triCN(a,ar,ag,ab,na,b,br,bg,bb,nb,c,cr,cg,cb,nc,al);
  triCN(a,ar,ag,ab,na,c,cr,cg,cb,nc,d,dr,dg,db,nd,al);
}
// Tageszeit-Faerbung; emissive = selbstleuchtend (Fenster, Lichter)
static void dayTint(float&r,float&g,float&b,bool emissive=false){
  if(emissive){if(dayMode==0){r*=0.55f;g*=0.6f;b*=0.7f;}return;}
  if(dayMode==2){r*=0.20f;g*=0.24f;b*=0.40f;}
  else if(dayMode==1){r*=1.10f;g*=0.70f;b*=0.50f;}
}
// Saettigung anheben (bunter, ohne Farbton zu drehen): mischen weg
// vom Grau-Mittelwert. amt 0..1, Ergebnis bleibt 0..1.
template<typename T>
static void vivid(T&r,T&g,T&b,double amt){
  double lum=0.299*r+0.587*g+0.114*b;
  r=(T)clampd(lum+(r-lum)*(1.0+amt),0,1);
  g=(T)clampd(lum+(g-lum)*(1.0+amt),0,1);
  b=(T)clampd(lum+(b-lum)*(1.0+amt),0,1);
}
// Farb-Thema pro Map/Biom (vor Winter- + Tageszeit-Toenung)
template<typename T>
static void biomeTint(T&r,T&g,T&b,double h){
  auto mixTo=[&](double tr,double tg,double tb,double t){
    r=(T)(r+(tr-r)*t);g=(T)(g+(tg-g)*t);b=(T)(b+(tb-b)*t);};
  switch(biomeIdx){
    case 1: // Alpen: Fels grau, Schnee schon ab 200 m
      mixTo(0.46,0.47,0.50,0.45);
      if(h>200)mixTo(0.95,0.97,1.0,sstep(200,520,h)*0.92);break;
    case 2: // Kueste: heller Sand, sattes Gruen
      if(h<6)mixTo(0.90,0.82,0.58,0.65);else mixTo(0.10,0.66,0.22,0.55);break;
    case 3: // Wueste: Sand/Orange ueberall
      mixTo(0.88,0.66,0.38,0.82);
      if(h>150)mixTo(0.72,0.48,0.30,0.5);break;
    case 4: // Grossstadt: urbanes Grau-Gruen
      mixTo(0.38,0.50,0.46,0.55);break;
    case 5: // Tropen: knalliges Gruen, weisser Strand
      if(h<4)mixTo(0.94,0.88,0.68,0.7);else mixTo(0.04,0.72,0.20,0.68);break;
    case 6: // Nord: fast alles weiss
      if(h>=-14)mixTo(0.94,0.96,1.0,0.82);break;
    case 7:{ // Canyon: rote Gesteinsschichten
      double band=0.5+0.5*sin(h*0.045);
      mixTo(0.62+0.22*band,0.30+0.12*band,0.18,0.85);break;}
    case 8: // Fjord: dunkles Gruen/Grau, Schnee oben
      mixTo(0.08,0.44,0.24,0.62);
      if(h>420)mixTo(0.94,0.96,1.0,sstep(420,750,h)*0.9);break;
    case 9: // Vulkan: dunkler Basalt, oben rotbraun
      mixTo(0.24,0.22,0.22,0.72);
      if(h>480)mixTo(0.45,0.20,0.14,sstep(480,820,h)*0.65);break;
    case 10: // Savanne: goldenes Gras
      mixTo(0.86,0.66,0.24,0.80);break;
    default:break;
  }
}
static void boxAt(double x,double y,double z,double sx,double sy,double sz,
                  float r,float g,float b,float al=1,bool emissive=false){
  float x0=(float)(x-sx/2),x1=(float)(x+sx/2),y0=(float)y,y1=(float)(y+sy),
        z0=(float)(z-sz/2),z1=(float)(z+sz/2);
  dayTint(r,g,b,emissive);
  // Keine eingebackene Seiten-Abdunklung mehr: echte Normalen +
  // Hemisphaerenlicht im Shader machen Dach/Wand/Boden von selbst.
  MatScope mat(0.74f,0.0f); // Gebaeude/Beton: matt, kein Metall
  quad({x0,y1,z0},{x1,y1,z0},{x1,y1,z1},{x0,y1,z1},r,g,b,al);
  quad({x0,y0,z1},{x1,y0,z1},{x1,y0,z0},{x0,y0,z0},r,g,b,al);
  quad({x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},r,g,b,al);
  quad({x1,y0,z0},{x0,y0,z0},{x0,y1,z0},{x1,y1,z0},r,g,b,al);
  quad({x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},r,g,b,al);
  quad({x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},r,g,b,al);
}

// Richtung ZUR Sonne (nachts: zum Mond) - gleiche Richtung fuer die
// Scheibe am Himmel und fuer das Licht im Shader.
static Vec3 sunDirection(){
  return dayMode==2?vnorm(Vec3{-0.45f,0.62f,-0.64f}):
         dayMode==1?vnorm(Vec3{-0.85f,0.10f,-0.35f}):
                    vnorm(Vec3{0.45f,0.72f,-0.35f});
}
// Horizont-Farbe (Nebel + Clear-Color): in der Stratosphaere wird
// der Horizont tiefblau, der Zenit fast schwarz - wie echt.
static void horizonColor(float&r,float&g,float&b){
  float hor[3][3]={{0.58f,0.82f,1.0f},{1.0f,0.58f,0.30f},{0.08f,0.14f,0.34f}};
  float hi[3][3]={{0.40f,0.54f,0.80f},{0.52f,0.36f,0.42f},{0.05f,0.08f,0.18f}};
  double t=stratoFactor(P.y)*0.85;
  r=(float)lerpd(hor[dayMode][0],hi[dayMode][0],t);
  g=(float)lerpd(hor[dayMode][1],hi[dayMode][1],t);
  b=(float)lerpd(hor[dayMode][2],hi[dayMode][2],t);
}
// Nebel-Skalierung fuer den Shader (misc.y): hoch oben + endlos
// sieht man viel weiter, sonst waere der Boden schwarz vernebelt.
static double fogScale(){
  // Oben viel weiter sehen: Erde/Horizont duerfen nicht vernebeln
  return 1.0+stratoFactor(P.y)*7.0+(worldMode?0.30:0.0);}
static float skyRadius(double y){ // Kuppel waechst mit der Hoehe,
  // damit Erdlimb + Atmosphaeren-Ring davor Platz haben
  return (worldMode?44000.0f:16500.0f)+
         (float)(stratoFactor(y)*105000.0);}
static float viewFar(){ // Boden + Erde aus 30 km muessen sichtbar sein
  float base=(worldMode?52000.0f:26000.0f)+
         (float)clampd(P.y-5000,0,45000)*1.5f+
         (float)(stratoFactor(P.y)*120000.0);
  float need=skyRadius(P.y)*1.10f;
  return base>need?base:need;}
static float viewNear(){ // weiter weg = mehr Tiefen-Praezision oben
  return 1.5f+(float)clampd((P.y-6000)/12000.0,0,1)*9.0f;}

// ---------- Erde aus der Stratosphaere (echtes 3D) ----------
// Kein 2D-Overlay: eine Kugelkappe (Sphaeren-Segment) unter dem
// Flugzeug. Der effektive Erdradius schrumpft mit der Hoehe
// (650 km -> 155 km, bewusst uebertrieben wie ISS-Blick), dadurch
// sinkt der Horizont graduell ab und kruemmt sich sichtbar.
// Kontinente/Ozeane/Eis/Wolken kommen aus Weltkoordinaten-Noise,
// ziehen also echt unter einem durch. Darueber eine Wolkenschicht
// als zweite Kappe und am Limb ein Atmosphaeren-Ring (hellblau ->
// Weltraum). Alpha=2 = kein Nebel im Shader, Farben sind fertig
// getoent. Einblenden graduell ueber Farb-Mix zur Horizontfarbe.
// Erd-Cache: Die Kappe wird NICHT mehr jeden Frame mit Noise neu
// gerechnet (das war bei hoeherer Aufloesung der Lag), sondern nur
// bei Positions-/Hoehen-/Tageszeit-Wechsel - dazwischen wird sie
// als fertige Geometrie uebernommen. Dadurch geht deutlich mehr
// Aufloesung + feineres Noise ohne Frame-Kosten.
static std::vector<Vertex> earthCache;
static long long earthKeyX=0,earthKeyZ=0,earthKeyY=0;
static int earthKeyDay=-1;static bool earthKeyEco=false;
static bool earthKeyUltra=false;
static void buildEarth(Vec3 eye,float horR,float horG,float horB){
  double fade=sstep(4500,11000,eye.y);
  if(fade<=0.01)return;
  bool eco=rendererId=="directx11-eco"||safeMode;
  long long kx=(long long)floor(eye.x/1200.0+0.5);
  long long kz=(long long)floor(eye.z/1200.0+0.5);
  long long ky=(long long)floor(eye.y/600.0+0.5);
  if(!earthCache.empty()&&kx==earthKeyX&&kz==earthKeyZ&&
     ky==earthKeyY&&dayMode==earthKeyDay&&eco==earthKeyEco&&
     gfxUltra==earthKeyUltra){
    skyVerts.insert(skyVerts.end(),earthCache.begin(),earthCache.end());
    return;
  }
  earthKeyX=kx;earthKeyZ=kz;earthKeyY=ky;earthKeyDay=dayMode;
  earthKeyEco=eco;earthKeyUltra=gfxUltra;
  earthCache.clear();
  std::vector<Vertex>*savedCur=cur;cur=&earthCache;
  double Re=lerpd(520000.0,170000.0,sstep(6500,20000,eye.y));
  double h=std::max((double)eye.y,0.0)+80.0; // Auge ueber Kappenmitte
  double D=Re+h;
  double Rh=Re*sqrt(std::max(0.0,1.0-(Re/D)*(Re/D))); // Limb-Abstand
  // Deutlich hoeher aufgeloest als vorher (96x26 -> 176x40,
  // Ultra 224x52, Eco 96x24) - dank Cache ohne Frame-Lag.
  const int SEG=eco?96:(gfxUltra?224:176);
  const int NR=eco?24:(gfxUltra?52:40);
  static std::vector<Vec3> pts;   // Scratch, keine Alloc pro Bau
  static std::vector<float> cols;
  pts.resize((NR+1)*(SEG+1));cols.resize((NR+1)*(SEG+1)*3);
  Vec3 sun=sunDirection();
  for(int j=0;j<=NR;j++){
    double fr=(double)j/NR;
    double r=Rh*pow(fr,1.15);
    double y=-80.0-Re+sqrt(std::max(Re*Re-r*r,0.0));
    for(int i=0;i<=SEG;i++){
      double th=2*PI*i/SEG;
      double wx=eye.x+r*sin(th),wz=eye.z+r*cos(th);
      int idx=j*(SEG+1)+i;
      pts[idx]=Vec3{(float)wx,(float)y,(float)wz};
      // Kontinente/Ozeane aus Welt-Noise (deterministisch),
      // mehr Oktaven + Feindetail = schaerfere Kuesten/Strukturen
      double c=fbm(wx/24000.0+13.1,wz/24000.0-7.7,5,
                   0x9E3779B97F4A7C15ULL);
      double det=fbm(wx/6500.0-4.2,wz/6500.0+9.8,4,
                     0xC2B2AE3D27D4EB4FULL);
      double fine=fbm(wx/2400.0+31.0,wz/2400.0-17.0,3,
                      0xA24BAED4963EE407ULL);
      c+=(fine-0.5)*0.055; // Kuestenlinie fein ausfransen
      double cr,cg,cb;
      // Ozean: tief -> flach/tuerkis, mit Tiefen-Baendern
      double ot=sstep(0.30,0.50,c);
      cr=lerpd(0.008,0.05,ot);cg=lerpd(0.10,0.38,ot);
      cb=lerpd(0.34,0.66,ot);
      double band=0.92+0.08*sin(c*46.0+fine*3.0);
      cr*=band;cg*=band;cb*=band;
      // Land: Gruen -> trocken/Tan -> Fels, oben Schnee,
      // Feindetail bricht die grossen Farbflaechen auf
      double lr=lerpd(0.10,0.62,det)+(fine-0.5)*0.10;
      double lg=lerpd(0.38,0.52,det)+(fine-0.5)*0.07;
      double lb=lerpd(0.14,0.27,det);
      double rock=sstep(0.64,0.78,c);
      lr=lerpd(lr,0.50,rock);lg=lerpd(lg,0.46,rock);
      lb=lerpd(lb,0.40,rock);
      double snow=sstep(0.79,0.87,c);
      lr=lerpd(lr,0.94,snow);lg=lerpd(lg,0.96,snow);
      lb=lerpd(lb,0.99,snow);
      double lt=sstep(0.498,0.528,c); // schmale Kueste = scharf
      cr=lerpd(cr,lr,lt);cg=lerpd(cg,lg,lt);cb=lerpd(cb,lb,lt);
      // Sonnen-Glitzer auf dem Ozean zur Sonnenseite hin
      double sunSide=clampd(sin(th)*sun.x+cos(th)*sun.z,0,1);
      double glint=(1.0-lt)*pow(sunSide,3.0)*pow(fr,2.0)*0.35;
      cr+=glint;cg+=glint*0.95;cb+=glint*0.85;
      // Eis-/Schneefelder (grosse Flecken, v. a. auf Land)
      double ice=sstep(0.72,0.84,
        fbm(wx/38000.0-3.0,wz/38000.0+9.0,3,0x165667919E3779F9ULL));
      cr=lerpd(cr,0.92,ice*0.75);cg=lerpd(cg,0.95,ice*0.75);
      cb=lerpd(cb,0.99,ice*0.75);
      // Eingebackene Wolkenschleier (die echte Schicht kommt extra)
      double cl=fbm(wx/11000.0+40.0,wz/11000.0-25.0,4,
                    0x27D4EB2F165667C5ULL);
      double cwt=sstep(0.58,0.74,cl)*0.50;
      cr=lerpd(cr,0.97,cwt);cg=lerpd(cg,0.98,cwt);cb=lerpd(cb,1.0,cwt);
      // Terminator: Tag/Nacht-Grenze aus der Kugel-Normalen zur
      // Sonne, nachts Stadtlichter-Sprenkel auf dem Land.
      {
        double nx=(wx-eye.x)/Re,ny=(y+80.0+Re)/Re,nz=(wz-eye.z)/Re;
        double ndl=nx*sun.x+ny*sun.y+nz*sun.z;
        double dayF=0.16+0.84*sstep(-0.14,0.30,ndl);
        cr*=dayF;cg*=dayF;cb*=dayF;
        if(ndl<0.08&&lt>0.5){
          double city=fbm(wx/1500.0+3.0,wz/1500.0-8.0,3,
                          0xC17A11ULL);
          double spark=sstep(0.66,0.80,city)*(1.0-sstep(-0.02,0.08,ndl));
          cr+=spark*0.85;cg+=spark*0.58;cb+=spark*0.24;
        }
        // Sonnen-Glitzerpfad schaerfer: nur wo Reflexion passt
        double gl2=(1.0-lt)*pow(clampd(ndl,0,1),6.0)*pow(fr,2.0)*0.30;
        cr+=gl2;cg+=gl2*0.95;cb+=gl2*0.85;
      }
      // Atmosphaeren-Schimmer zum Limb hin
      double rim=pow(fr,5.0);
      cr=lerpd(cr,0.30,rim*0.72);cg=lerpd(cg,0.58,rim*0.72);
      cb=lerpd(cb,1.00,rim*0.72);
      float r2=(float)cr,g2=(float)cg,b2=(float)cb;
      dayTint(r2,g2,b2);
      // Graduell einblenden: erst Horizontfarbe, dann echte Erde
      double mixT=1.0-fade;
      cols[idx*3]  =(float)lerpd(r2,horR,mixT*0.92);
      cols[idx*3+1]=(float)lerpd(g2,horG,mixT*0.92);
      cols[idx*3+2]=(float)lerpd(b2,horB,mixT*0.92);
    }
  }
  for(int j=0;j<NR;j++)for(int i=0;i<SEG;i++){
    int a=j*(SEG+1)+i,b=a+1,c2=a+SEG+1,d=c2+1;
    quadC(pts[a],cols[a*3],cols[a*3+1],cols[a*3+2],
          pts[b],cols[b*3],cols[b*3+1],cols[b*3+2],
          pts[d],cols[d*3],cols[d*3+1],cols[d*3+2],
          pts[c2],cols[c2*3],cols[c2*3+1],cols[c2*3+2],2.0f);
  }
  // Atmosphaeren-Ring am Limb: Streifen vom Erd-Limb (hellblau,
  // leuchtend) zum Atmosphaeren-Limb (duenn, Richtung Weltraum).
  double ReA=Re*1.02+900.0;
  if(ReA<D){
    double RhA=ReA*sqrt(std::max(0.0,1.0-(ReA/D)*(ReA/D)));
    double yLimb=-80.0-Re+sqrt(std::max(Re*Re-Rh*Rh,0.0));
    double yAtmo=-80.0-Re+sqrt(std::max(ReA*ReA-RhA*RhA,0.0));
    float ir=0.45f,ig=0.72f,ib=1.0f;dayTint(ir,ig,ib,true);
    ir=(float)lerpd(ir,horR,1.0-fade);
    ig=(float)lerpd(ig,horG,1.0-fade);
    ib=(float)lerpd(ib,horB,1.0-fade);
    for(int i=0;i<SEG;i++){
      double t0=2*PI*i/SEG,t1=2*PI*(i+1)/SEG;
      Vec3 e0={(float)(eye.x+Rh*sin(t0)),(float)yLimb,
               (float)(eye.z+Rh*cos(t0))};
      Vec3 e1={(float)(eye.x+Rh*sin(t1)),(float)yLimb,
               (float)(eye.z+Rh*cos(t1))};
      Vec3 a0={(float)(eye.x+RhA*sin(t0)),(float)yAtmo,
               (float)(eye.z+RhA*cos(t0))};
      Vec3 a1={(float)(eye.x+RhA*sin(t1)),(float)yAtmo,
               (float)(eye.z+RhA*cos(t1))};
      // innerer heller Saum + aeusserer Verlauf zur Horizontfarbe
      Vec3 m0=vadd(e0,vscale(vsub(a0,e0),0.38f));
      Vec3 m1=vadd(e1,vscale(vsub(a1,e1),0.38f));
      float mr=(float)lerpd(ir,horR,0.55),mg=(float)lerpd(ig,horG,0.55),
            mb=(float)lerpd(ib,horB,0.55);
      quadC(e0,ir,ig,ib,e1,ir,ig,ib,m1,mr,mg,mb,m0,mr,mg,mb,2.0f);
      quadC(m0,mr,mg,mb,m1,mr,mg,mb,
            a1,horR,horG,horB,a0,horR,horG,horB,2.0f);
    }
  }
  // Wolkenschicht als zweite Kappe ueber der Erde (echte 3D-Lage,
  // zieht mit Welt-Noise unter einem durch, halbtransparent),
  // jetzt feiner (96x18 statt 48x12) mit Detail-Alpha.
  const int CSEG=eco?48:96,CNR=eco?10:18;
  for(int j=0;j<CNR;j++){
    double fr0=pow((double)j/CNR,1.25),fr1=pow((double)(j+1)/CNR,1.25);
    double r0=Rh*0.92*fr0,r1=Rh*0.92*fr1;
    double y0=340.0-Re+sqrt(std::max(Re*Re-r0*r0,0.0));
    double y1=340.0-Re+sqrt(std::max(Re*Re-r1*r1,0.0));
    for(int i=0;i<CSEG;i++){
      double t0=2*PI*i/CSEG,t1=2*PI*(i+1)/CSEG,tm=(t0+t1)/2;
      double rm=(r0+r1)/2;
      double wx=eye.x+rm*sin(tm),wz=eye.z+rm*cos(tm);
      double cl=fbm(wx/11000.0+40.0,wz/11000.0-25.0,4,
                    0x27D4EB2F165667C5ULL);
      double cf=fbm(wx/3600.0-9.0,wz/3600.0+21.0,3,
                    0x9FB21C651E98DF25ULL);
      double cov=cl+(cf-0.5)*0.16;
      if(cov<0.60)continue;
      float a=(float)((0.16+0.46*sstep(0.60,0.82,cov))*fade);
      float wr=0.98f,wg=0.99f,wb=1.0f;dayTint(wr,wg,wb);
      quad({(float)(eye.x+r0*sin(t0)),(float)y0,
            (float)(eye.z+r0*cos(t0))},
           {(float)(eye.x+r0*sin(t1)),(float)y0,
            (float)(eye.z+r0*cos(t1))},
           {(float)(eye.x+r1*sin(t1)),(float)y1,
            (float)(eye.z+r1*cos(t1))},
           {(float)(eye.x+r1*sin(t0)),(float)y1,
            (float)(eye.z+r1*cos(t0))},wr,wg,wb,a);
    }
  }
  cur=savedCur;
  skyVerts.insert(skyVerts.end(),earthCache.begin(),earthCache.end());
}
// Himmelskuppel + Sonne/Mond + Sterne, um die Kamera zentriert.
// Alpha=2 ist der Marker "kein Nebel" im Pixel-Shader. In der
// Stratosphaere: Zenit fast schwarz, Sterne auch am Tag, Horizont
// sinkt sichtbar ab (Erdkruemmung), Sonne kleiner + schaerfer.
static void buildSky(Vec3 eye,Vec3 at){
  cur=&skyVerts;skyVerts.clear();
  double strato=stratoFactor(eye.y);
  float hor[3][3]={{0.58f,0.82f,1.0f},{1.0f,0.58f,0.30f},{0.08f,0.14f,0.34f}};
  float zen[3][3]={{0.10f,0.42f,0.98f},{0.28f,0.26f,0.68f},{0.01f,0.03f,0.12f}};
  float horHi[3][3]={{0.40f,0.54f,0.80f},{0.52f,0.36f,0.42f},{0.05f,0.08f,0.18f}};
  float zenHi[3][3]={{0.008f,0.02f,0.07f},{0.015f,0.02f,0.08f},{0.004f,0.008f,0.03f}};
  for(int k=0;k<3;k++){
    hor[dayMode][k]=(float)lerpd(hor[dayMode][k],horHi[dayMode][k],strato*0.9);
    zen[dayMode][k]=(float)lerpd(zen[dayMode][k],zenHi[dayMode][k],strato);
  }
  const int SEG=48,RING=12;
  const float R=skyRadius(eye.y); // waechst in der Stratosphaere
  auto skyCol=[&](double ang,float&r,float&g,float&b){
    // Verlauf ueber die Hoehe: Horizont hell, Zenit tief - pro
    // Ecke statt pro Flaeche, keine sichtbaren Baender mehr.
    double f=clampd((ang+0.17)/(PI/2+0.17),0,1);
    f=pow(f,0.62); // Horizont-Band schmal + hell wie echt
    r=(float)lerpd(hor[dayMode][0],zen[dayMode][0],f);
    g=(float)lerpd(hor[dayMode][1],zen[dayMode][1],f);
    b=(float)lerpd(hor[dayMode][2],zen[dayMode][2],f);};
  for(int j=0;j<RING;j++){
    // Kuppel reicht unter den Horizont, damit kein Loch zwischen
    // Erd-Limb/Atmosphaere und Himmel entsteht
    double a0=-0.17+(PI/2+0.17)*j/RING, a1=-0.17+(PI/2+0.17)*(j+1)/RING;
    float r0,g0,b0,r1,g1,b1;
    skyCol(a0,r0,g0,b0);skyCol(a1,r1,g1,b1);
    for(int i=0;i<SEG;i++){
      double t0=2*PI*i/SEG,t1=2*PI*(i+1)/SEG;
      auto pt=[&](double ang,double th){return Vec3{
        eye.x+(float)(R*cos(ang)*sin(th)),
        eye.y-150-(float)(R*0.028*strato*cos(ang)*cos(ang))+
          (float)(R*sin(ang)),
        eye.z+(float)(R*cos(ang)*cos(th))};};
      quadC(pt(a0,t0),r0,g0,b0,pt(a0,t1),r0,g0,b0,
            pt(a1,t1),r1,g1,b1,pt(a1,t0),r1,g1,b1,2.0f);
    }
  }
  // Erde als 3D-Kugelkappe (ab ca. 4,5 km graduell, Strato voll)
  buildEarth(eye,hor[dayMode][0],hor[dayMode][1],hor[dayMode][2]);
  // Sonne (Tag/Abend) bzw. Mond (Nacht) als Scheibe Richtung Kamera
  Vec3 fwd=vnorm(vsub(at,eye)),right=vnorm(vcross(fwd,{0,1,0})),up=vcross(right,fwd);
  Vec3 dir=sunDirection();
  Vec3 c=vadd(eye,vscale(dir,R*0.96f));
  float sr=(dayMode==2?420:650)*(R/16500.0f);
  float cr=dayMode==2?0.92f:1.0f,cg=dayMode==2?0.95f:(dayMode==1?0.55f:0.93f),
        cb=dayMode==2?1.0f:(dayMode==1?0.28f:0.72f);
  if(dayMode!=2){ // hoch oben weisser + schaerfer (weniger Luft davor)
    cg=(float)lerpd(cg,0.99,strato*0.7);cb=(float)lerpd(cb,0.97,strato*0.7);}
  double halo=lerpd(2.1,1.28,strato);
  for(int i=0;i<36;i++){
    double t0=2*PI*i/36,t1=2*PI*(i+1)/36;
    Vec3 p0=vadd(c,vadd(vscale(right,(float)(sr*cos(t0))),vscale(up,(float)(sr*sin(t0)))));
    Vec3 p1=vadd(c,vadd(vscale(right,(float)(sr*cos(t1))),vscale(up,(float)(sr*sin(t1)))));
    // Scheibe: Mitte heller, Rand weicher (Limb-Darkening wie echt,
    // Mond bekommt dadurch Volumen statt flacher Kreis)
    float rim=dayMode==2?0.72f:0.94f;
    triC(c,std::min(1.0f,cr*1.06f),std::min(1.0f,cg*1.06f),
         std::min(1.0f,cb*1.06f),
         p0,cr*rim,cg*rim,cb*rim,p1,cr*rim,cg*rim,cb*rim,2.0f);
    if(dayMode!=2){ // Halo mit Verlauf zur Himmelsfarbe
      Vec3 q0=vadd(c,vadd(vscale(right,(float)(sr*halo*cos(t0))),vscale(up,(float)(sr*halo*sin(t0)))));
      Vec3 q1=vadd(c,vadd(vscale(right,(float)(sr*halo*cos(t1))),vscale(up,(float)(sr*halo*sin(t1)))));
      float hr2=(float)lerpd(cr,hor[dayMode][0],0.82);
      float hg2=(float)lerpd(cg,hor[dayMode][1],0.82);
      float hb2=(float)lerpd(cb,hor[dayMode][2],0.82);
      quadC(p0,cr,cg,cb,p1,cr,cg,cb,q1,hr2,hg2,hb2,q0,hr2,hg2,hb2,2.0f);
    }
  }
  if(dayMode==2){ // Mond-Krater: dunkle Flecken auf der Scheibe
    const double craters[5][3]={{-0.35,0.30,0.34},{0.28,0.12,0.26},
      {-0.10,-0.38,0.30},{0.42,-0.34,0.20},{0.05,0.52,0.18}};
    for(int k=0;k<5;k++){
      Vec3 cc=vadd(c,vadd(vscale(right,(float)(sr*craters[k][0])),
                          vscale(up,(float)(sr*craters[k][1]))));
      cc=vadd(cc,vscale(dir,-sr*0.02f)); // knapp vor der Scheibe
      float crad=(float)(sr*craters[k][2]);
      for(int i=0;i<12;i++){
        double t0=2*PI*i/12,t1=2*PI*(i+1)/12;
        Vec3 p0=vadd(cc,vadd(vscale(right,(float)(crad*cos(t0))),
                             vscale(up,(float)(crad*sin(t0)))));
        Vec3 p1=vadd(cc,vadd(vscale(right,(float)(crad*cos(t1))),
                             vscale(up,(float)(crad*sin(t1)))));
        tri(cc,p0,p1,0.62f,0.66f,0.74f,2);
      }
    }
  }
  // Polarlicht: nur Map SCHNEE/NORD bei Nacht - gruene Baender
  if(biomeIdx==6&&dayMode==2){
    for(int band=0;band<3;band++){
      for(int i=0;i<24;i++){
        double t0=-1.1+2.2*i/24,t1=-1.1+2.2*(i+1)/24;
        auto ap=[&](double t,double lift){
          double el=0.42+band*0.10+0.10*sin(t*3.1+simT*0.25+band)+lift;
          Vec3 d={(float)(cos(el)*sin(t-0.6)),(float)sin(el),
                  (float)(cos(el)*cos(t-0.6))};
          return vadd(eye,vscale(d,R*0.95f));};
        float a=0.16f+0.05f*sin(simT*0.7+i*0.6+band*2);
        quad(ap(t0,0),ap(t1,0),ap(t1,0.16),ap(t0,0.16),
             0.25f,0.95f,0.55f,a);
      }
    }
  }
  // Regenbogen: leichter Regen am Tag/Abend, dezent gegenueber Sonne
  if(effectiveWeather()==1&&dayMode!=2){
    const float rb[5][3]={{1,0.35f,0.3f},{1,0.65f,0.25f},{1,0.9f,0.35f},
                          {0.4f,0.9f,0.45f},{0.4f,0.6f,1}};
    Vec3 away=vnorm(Vec3{-dir.x,0.18f,-dir.z});
    Vec3 side=vnorm(vcross(away,Vec3{0,1,0}));
    for(int band=0;band<5;band++){
      float rr=R*(0.34f+band*0.022f);
      for(int i=0;i<20;i++){
        double a0=PI*i/20,a1=PI*(i+1)/20;
        auto rp=[&](double a,float rad){
          return vadd(eye,vadd(vscale(away,R*0.55f),
            vadd(vscale(side,(float)(cos(a)*rad)),
                 Vec3{0,(float)(sin(a)*rad),0})));};
        quad(rp(a0,rr),rp(a1,rr),rp(a1,rr+R*0.02f),rp(a0,rr+R*0.02f),
             rb[band][0],rb[band][1],rb[band][2],0.20f);
      }
    }
  }
  // Sterne: nachts immer, in der Stratosphaere auch am Tag/Abend
  if(dayMode==2||strato>0.10){
    srand(7);
    int starN=(dayMode==2?(modStars?1200:420):0)+(int)(strato*1200);
    if(rendererId=="directx11-eco"||safeMode)starN/=2;
    float bright=dayMode==2?1.0f:(float)clampd(strato*1.2,0,1);
    for(int i=0;i<starN;i++){
      double th=(rand()%6283)/1000.0, el=0.12+(rand()%1300)/1000.0;
      Vec3 d={(float)(cos(el)*sin(th)),(float)sin(el),(float)(cos(el)*cos(th))};
      Vec3 p=vadd(eye,vscale(d,R*0.97f));
      float sz=(26+(rand()%40))*(R/16500.0f);
      quad(vadd(p,vscale(right,-sz)),vadd(p,vscale(right,sz)),
           vadd(vadd(p,vscale(right,sz)),vscale(up,sz*2)),
           vadd(vadd(p,vscale(right,-sz)),vscale(up,sz*2)),
           bright,bright,bright,2);
    }}
}

// Ellipsoid mit glatten Normalen + Farbverlauf (Baumkronen,
// Schneemaenner): rund statt Box, Licht vom Shader.
static void puffAt(double cx,double cy,double cz,
                   double rx,double ry,double rz,
                   float r,float g,float b,float alpha=1){
  int LON=10,LAT=7;
  for(int j=0;j<LAT;j++){
    double ph0=-PI/2+PI*j/LAT,ph1=-PI/2+PI*(j+1)/LAT;
    auto shade=[&](double ph){return (float)(0.78+0.22*(0.5+0.5*sin(ph)));};
    float s0=shade(ph0),s1=shade(ph1);
    for(int i=0;i<LON;i++){
      double t0=2*PI*i/LON,t1=2*PI*(i+1)/LON;
      auto pt=[&](double ph,double th,Vec3&pos,Vec3&n){
        double cp=cos(ph),sp=sin(ph);
        pos={(float)(cx+rx*cp*sin(th)),(float)(cy+ry*sp),
             (float)(cz+rz*cp*cos(th))};
        n=vnorm(Vec3{(float)(cp*sin(th)/rx),(float)(sp/ry),
                     (float)(cp*cos(th)/rz)});};
      Vec3 pa,pb,pc,pd,na,nb,nc,nd;
      pt(ph0,t0,pa,na);pt(ph0,t1,pb,nb);
      pt(ph1,t1,pc,nc);pt(ph1,t0,pd,nd);
      quadCN(pa,r*s0,g*s0,b*s0,na,pb,r*s0,g*s0,b*s0,nb,
             pc,r*s1,g*s1,b*s1,nc,pd,r*s1,g*s1,b*s1,nd,alpha);
    }
  }
}
// Puffige Wolken statt flacher Boxen: Cluster aus Ellipsoid-Puffs
// mit glatten Normalen + Farbverlauf (oben weiss, unten blau-grau).
// Der Shader gibt Wrap-Licht + Silberrand zur Sonne dazu, dadurch
// wirken sie volumetrisch statt wie Pappschachteln.
static void cloudCluster(double cx,double cy,double cz,double scale,
                         float alpha,long long seed,bool eco){
  MatScope mat(1.0f,0.0f);
  int puffs=eco?4:6;
  int LON=eco?7:9,LAT=eco?5:6;
  for(int k=0;k<puffs;k++){
    double h1=hash01(seed,k*3+1,0xC10DULL);
    double h2=hash01(seed,k*3+2,0xC10DULL);
    double h3=hash01(seed,k*3+3,0xC10DULL);
    double ox=(k==0?0:(h1-0.5)*scale*1.15);
    double oz=(k==0?0:(h2-0.5)*scale*0.55);
    double oy=(k==0?scale*0.05:(h3-0.62)*scale*0.16);
    double rx=scale*(k==0?0.52:0.30+h1*0.20);
    double ry=rx*0.42,rz=rx*0.72;
    double px=cx+ox,py=cy+oy,pz=cz+oz;
    for(int j=0;j<LAT;j++){
      double ph0=-PI/2+PI*j/LAT,ph1=-PI/2+PI*(j+1)/LAT;
      // Farbverlauf pro Ring: unten Schatten-Blau, oben Weiss
      auto ringCol=[&](double ph,float&r,float&g,float&b){
        double t=0.5+0.5*sin(ph);
        r=(float)lerpd(0.56,1.0,t);g=(float)lerpd(0.62,1.0,t);
        b=(float)lerpd(0.76,0.99,t);dayTint(r,g,b);};
      float r0,g0,b0,r1,g1,b1;
      ringCol(ph0,r0,g0,b0);ringCol(ph1,r1,g1,b1);
      float a0=(float)(alpha*(0.72+0.28*(0.5+0.5*sin(ph0))));
      float a1=(float)(alpha*(0.72+0.28*(0.5+0.5*sin(ph1))));
      for(int i=0;i<LON;i++){
        double t0=2*PI*i/LON,t1=2*PI*(i+1)/LON;
        auto pt=[&](double ph,double th,Vec3&pos,Vec3&n){
          double cp=cos(ph),sp=sin(ph);
          pos={(float)(px+rx*cp*sin(th)),(float)(py+ry*sp),
               (float)(pz+rz*cp*cos(th))};
          n=vnorm(Vec3{(float)(cp*sin(th)/rx),(float)(sp/ry),
                       (float)(cp*cos(th)/rz)});};
        Vec3 pa,pb,pc,pd,na,nb,nc,nd;
        pt(ph0,t0,pa,na);pt(ph0,t1,pb,nb);
        pt(ph1,t1,pc,nc);pt(ph1,t0,pd,nd);
        // Alpha pro Ecke geht nicht in quadCN (ein Alpha) ->
        // Ring-Mittelwert, Verlauf entsteht ueber die Ringe.
        quadCN(pa,r0,g0,b0,na,pb,r0,g0,b0,nb,pc,r1,g1,b1,nc,
               pd,r1,g1,b1,nd,(a0+a1)*0.5f);
      }
    }
  }
}
// Baum: Stamm + zwei Kegel-Etagen (8 Segmente, glatte Normalen),
// im Winter Schneekappe. Farbe kommt tageszeit-getoent vom Aufrufer.
static void treeAt(double x,double h,double z,float th,float rad,
                   float gr,float gg,float gb){
  boxAt(x,h,z,1.4,4,1.4,0.36f,0.24f,0.14f);
  MatScope mat(0.95f,0.0f);
  auto tier=[&](double y0,double y1,double r0,float cr,float cg,float cb){
    const int SEG=8;
    for(int s2=0;s2<SEG;s2++){
      double a0=2*PI*s2/SEG,a1=2*PI*(s2+1)/SEG,am=(a0+a1)/2;
      double tilt=r0/std::max(1.0,y1-y0);
      Vec3 na=vnorm(Vec3{(float)sin(a0),(float)tilt,(float)cos(a0)});
      Vec3 nb=vnorm(Vec3{(float)sin(a1),(float)tilt,(float)cos(a1)});
      Vec3 nm=vnorm(Vec3{(float)sin(am),(float)(tilt+0.55),
                         (float)cos(am)});
      triN({(float)(x+r0*sin(a0)),(float)y0,(float)(z+r0*cos(a0))},na,
           {(float)(x+r0*sin(a1)),(float)y0,(float)(z+r0*cos(a1))},nb,
           {(float)x,(float)y1,(float)z},nm,cr,cg,cb);
    }};
  tier(h+2.5,h+3+th*0.62,rad,gr,gg,gb);
  tier(h+3+th*0.42,h+3+th,rad*0.66,
       std::min(1.0f,gr*1.12f),std::min(1.0f,gg*1.10f),gb);
  if(winterOn()){
    float wr=0.94f,wg=0.96f,wb=1.0f;dayTint(wr,wg,wb);
    tier(h+3+th*0.58,h+3.3+th,rad*0.42,wr,wg,wb);
  }
}
// Heimat-Basis: Flughafen Bahn 09, Terminal, Tower, Strasse und
// Heimat-Stadt. Klassische Welt und Endlos-Welt (nahe der Mitte)
// nutzen dieselbe Basis, damit der Start immer gleich aussieht.
static void buildHomeBase(bool eco){
  // --- Flughafen ---
  auto flat=[&](float x0,float z0,float x1,float z1,float y,
                float r,float g,float b,float al=1){
    // Asphalt/Beton (dunkel) bekommt leichten Glanz (nasse Bahn-
    // Reflexion in der Sonne), Gras/Markierung bleibt matt.
    float lum=0.299f*r+0.587f*g+0.114f*b;
    MatScope mat(lum<0.32f?0.46f:0.92f,lum<0.32f?0.06f:0.0f);
    dayTint(r,g,b);quad({x0,y,z0},{x1,y,z0},{x1,y,z1},{x0,y,z1},r,g,b,al);};
  flat(-150,-980,150,980,0.06f,0.34f,0.58f,0.30f);                  // Gras-Schulter
  flat(-150,-980,-58,980,0.10f,0.26f,0.62f,0.32f);
  flat(58,-980,150,980,0.10f,0.26f,0.62f,0.32f);
  flat(-58,-920,58,920,0.15f,0.13f,0.15f,0.22f);                    // Bahn 09/27 Asphalt blau-grau
  // Aufsetz-Zonen + Blast-Pads mit gelben Chevrons
  for(int sd=-1;sd<=1;sd+=2){
    flat(-40,sd*700,40,sd*920,0.20f,0.16f,0.17f,0.24f);
    for(int k=0;k<4;k++)
      flat(-44+k*24.0f,sd*880,-28+k*24.0f,sd*760,0.26f,0.98f,0.76f,0.10f);
    for(int k=0;k<3;k++) // Touchdown-Markierungen (weiss)
      flat(-34,sd*(560-k*70),-18,sd*(600-k*70),0.26f,1,1,1),
      flat(18,sd*(560-k*70),34,sd*(600-k*70),0.26f,1,1,1);
  }
  flat(-58,-920,-54,920,0.25f,0.95f,0.95f,0.95f);                   // Randlinien
  flat(54,-920,58,920,0.25f,0.95f,0.95f,0.95f);
  for(double z=-850;z<850;z+=62)flat(-1.7f,(float)z,1.7f,(float)z+32,0.3f,1,1,1);
  for(int s=-1;s<=1;s+=2)for(int i=0;i<6;i++){float x=-45+i*18.0f; // Schwellen
    flat(x,s*845,x+9,s*760,0.3f,1,1,1);}
  flat(58,-26,480,26,0.18f,0.26f,0.28f,0.34f);                      // Taxiway
  flat(58,-1.2f,480,1.2f,0.3f,0.95f,0.78f,0.15f);                  // gelbe Linie
  flat(70,-400,480,400,0.12f,0.44f,0.47f,0.52f);                    // Apron Beton hell
  for(int i=0;i<6;i++)flat(120+i*58.0f,-380,126+i*58.0f,380,0.20f,0.98f,0.72f,0.12f); // Parklinien gelb
  flat(70,-400,480,-388,0.20f,0.95f,0.30f,0.18f);                   // rote Sicherheitslinie
  flat(70,388,480,400,0.20f,0.95f,0.30f,0.18f);
  for(int i=0;i<5;i++)flat(120,-300+i*150.0f,470,-296+i*150.0f,0.22f,0.9f,0.9f,0.9f);
  // Bahnrand-/Schwellen-/Anfluglichter + PAPI
  for(double z=-900;z<=900;z+=150)for(int s=-1;s<=1;s+=2)
    boxAt(s*63,0,z,1.6,1.6,1.6,1,0.95f,0.75f,1,true);
  for(int i=0;i<8;i++){float x=-49+i*14.0f;
    boxAt(x,0,925,2,2,2,0.2f,1,0.35f,1,true);
    boxAt(x,0,-925,2,2,2,1,0.2f,0.2f,1,true);}
  for(double z=980;z<=1500;z+=110)boxAt(0,0,z,2.4,5,2.4,1,1,1,1,true);
  for(int i=0;i<4;i++)boxAt(-72-i*7,0,640,3,2.4,3,i<2?1:1,i<2?1:0.15f,i<2?1:0.15f,1,true);
  // Terminal mit Glasfront, Jetways, Tower, Hangars, Tanks
  boxAt(370,0,0,70,32,350,0.92f,0.88f,0.80f);
  boxAt(370,32,0,76,4,356,0.02f,0.55f,0.98f);
  boxAt(370,36,0,76,2.5,356,0.98f,0.55f,0.08f); // orange Dachkante
  {float r=0.10f,g=0.72f,b=1.0f;dayTint(r,g,b,true);
   quad({334,4,-165},{334,4,165},{334,27,165},{334,27,-165},r,g,b,0.92f);}
  for(int i=0;i<12;i++)boxAt(333,3,-160+i*29.0,1.2,25,2,0.25f,0.28f,0.34f);
  for(int i=0;i<3;i++){boxAt(300,7,-110+i*110.0,68,4.5,6,0.85f,0.86f,0.88f);
                       boxAt(268,0,-110+i*110.0,8,9,9,0.7f,0.72f,0.76f);}
  boxAt(215,0,-500,18,62,18,0.95f,0.95f,0.96f);
  boxAt(215,18,-500,19,7,19,0.92f,0.16f,0.16f); // Tower rot-weiss
  boxAt(215,38,-500,19,7,19,0.92f,0.16f,0.16f);
  boxAt(215,62,-500,30,12,30,0.16f,0.45f,0.72f,1,true);
  boxAt(215,74,-500,33,3,33,0.3f,0.32f,0.36f);
  boxAt(215,77,-500,1.2,14,1.2,0.9f,0.2f,0.2f,1,true);
  boxAt(330,0,560,110,26,85,0.20f,0.68f,0.72f);
  boxAt(330,26,560,116,5,91,0.98f,0.55f,0.10f);
  boxAt(330,0,-640,110,26,85,0.85f,0.45f,0.25f);
  boxAt(330,26,-640,116,5,91,0.10f,0.45f,0.95f);
  for(int i=0;i<3;i++)boxAt(520,0,300+i*55.0,34,18,34,0.96f,0.96f,0.97f),
    boxAt(520,18,300+i*55.0,35,2.5,35,i==0?0.95f:0.10f,i==0?0.30f:0.60f,0.85f);
  // geparktes Flugzeug am Terminal
  boxAt(255,3,-110,4,4,34,0.95f,0.96f,0.98f);
  boxAt(255,4.5,-108,34,0.6,5,0.88f,0.9f,0.93f);
  boxAt(255,7,6,0.6,7,4,0.12f,0.45f,0.95f);
  // Strasse zur Stadt
  flat(480,190,2800,222,0.4f,0.22f,0.22f,0.25f);
  for(double x=520;x<2760;x+=70)flat((float)x,204.5f,(float)x+34,207.5f,0.55f,1,1,1);
  // Stadt mit Fenstern
  srand(808);
  int cityN=eco?80:140;
  for(int i=0;i<cityN;i++){
    double x=1000+rand()%1800,z=-1600+rand()%3200,h=26+rand()%110;
    double gy=terrainH(x,z); if(gy<-4)continue;
    static const float CITYPAL[8][3]={
      {0.84f,0.72f,0.58f},{0.58f,0.70f,0.82f},{0.80f,0.56f,0.47f},
      {0.62f,0.76f,0.66f},{0.87f,0.80f,0.64f},{0.68f,0.64f,0.80f},
      {0.52f,0.66f,0.80f},{0.84f,0.66f,0.68f}};
    const float*cp=CITYPAL[rand()%8];
    float v=0.82f+(rand()%30)/100.0f;
    boxAt(x,gy,z,48,h,48,cp[0]*v,cp[1]*v,cp[2]*v);
    boxAt(x,gy+h,z,52,3.5,52,cp[0]*0.45f,cp[1]*0.45f,cp[2]*0.55f); // Dach
    if(i%3==0){ // Dach-Antenne + rotes Warnlicht (Stadt-Silhouette)
      boxAt(x+12,gy+h+3.5,z-10,1.1,17,1.1,0.35f,0.38f,0.44f);
      boxAt(x+12,gy+h+20.5,z-10,2.0,2.0,2.0,1,0.2f,0.2f,1,true);
      boxAt(x-14,gy+h+3.5,z+12,15,5,11,0.55f,0.58f,0.64f); // Dach-Technik
    }
    int rows=std::max(2,(int)(h/16));
    for(int k=0;k<rows;k++)
      boxAt(x-24.6,gy+7+k*15,z,1.2,5,38,
            (k+i)%3?1.0f:0.55f,(k+i)%3?0.85f:0.85f,(k+i)%3?0.45f:1.0f,1,true);
  }
}

// Winter-/Weihnachts-Deko am Flughafen. Nur wenn winterOn() -
// ausgeschaltet ist davon NICHTS zu sehen (Manuels Regel).
static void buildChristmas(){
  if(!winterOn())return;
  // Grosser Weihnachtsbaum am Terminal (3 Etagen + Stamm + Stern)
  double tx=250,tz=445;
  boxAt(tx,0,tz,3.2,7,3.2,0.36f,0.24f,0.14f);
  for(int layer=0;layer<3;layer++){
    double by=6+layer*9,rad=15-layer*3.6,hh=15-layer*2;
    float gr=0.08f,gg=0.42f,gb=0.18f;dayTint(gr,gg,gb);
    float wr=0.94f,wg=0.96f,wb=1.0f;dayTint(wr,wg,wb);
    for(int sd=0;sd<10;sd++){
      double a0=2*PI*sd/10,a1=2*PI*(sd+1)/10;
      tri({(float)(tx+rad*sin(a0)),(float)by,(float)(tz+rad*cos(a0))},
          {(float)(tx+rad*sin(a1)),(float)by,(float)(tz+rad*cos(a1))},
          {(float)tx,(float)(by+hh),(float)tz},gr,gg,gb);
      // Schneekappe oben auf jeder Etage
      tri({(float)(tx+rad*0.42*sin(a0)),(float)(by+hh*0.58),
           (float)(tz+rad*0.42*cos(a0))},
          {(float)(tx+rad*0.42*sin(a1)),(float)(by+hh*0.58),
           (float)(tz+rad*0.42*cos(a1))},
          {(float)tx,(float)(by+hh+0.4),(float)tz},wr,wg,wb);
    }
    // Kugeln/Lichter an der Etage (bunt, selbstleuchtend)
    for(int k=0;k<10;k++){
      double a=2*PI*k/10+layer*0.5;
      float cr=(k%3==0)?1:(k%3==1)?0.2f:1.0f;
      float cg=(k%3==0)?0.2f:(k%3==1)?0.9f:0.8f;
      float cb=(k%3==2)?0.2f:0.25f;
      boxAt(tx+rad*0.82*sin(a),by+2.2,tz+rad*0.82*cos(a),
            1.5,1.5,1.5,cr,cg,cb,1,true);
    }
  }
  boxAt(tx,38,tz,3.4,3.4,3.4,1,0.85f,0.25f,1,true); // Stern
  // Geschenke unter dem Baum
  const float gift[5][3]={{0.9f,0.15f,0.2f},{0.15f,0.5f,0.95f},
    {0.2f,0.8f,0.3f},{0.95f,0.75f,0.15f},{0.7f,0.25f,0.85f}};
  for(int i=0;i<5;i++){
    double gx=tx-12+i*6,gz=tz+13+(i%2)*5;
    boxAt(gx,0,gz,4.4,3.4,4.4,gift[i][0],gift[i][1],gift[i][2]);
    boxAt(gx,3.4,gz,4.8,0.8,1.2,1,1,1);
    boxAt(gx,3.4,gz,1.2,0.8,4.8,1,1,1);
  }
  // Schneemaenner am Apron (Kugel = gestapelte Boxen, Karotte, Schal)
  for(int m=0;m<3;m++){
    double mx=150+m*70,mz=-330+m*40;
    {float wr=0.96f,wg=0.97f,wb=1.0f;dayTint(wr,wg,wb);
     MatScope mat(0.85f,0.0f);
     puffAt(mx,2.6,mz,3.1,2.7,3.1,wr,wg,wb);
     puffAt(mx,6.9,mz,2.3,2.1,2.3,wr,wg,wb);
     puffAt(mx,10.4,mz,1.7,1.6,1.7,wr,wg,wb);}
    boxAt(mx-2.2,10.2,mz,2.6,0.8,0.8,0.95f,0.5f,0.12f); // Karotte
    boxAt(mx,8.6,mz,3.8,1.1,3.8,0.9f,0.15f,0.2f);      // Schal
    boxAt(mx,12,mz,3.6,0.7,3.6,0.12f,0.12f,0.16f);     // Hut
    boxAt(mx,12.7,mz,2.4,2.2,2.4,0.12f,0.12f,0.16f);
  }
  // Lichterkette am Terminal-Dach + Tower (rot/gruen/gold)
  for(int i=0;i<26;i++){
    float cr=(i%3==0)?1:(i%3==1)?0.2f:1.0f;
    float cg=(i%3==0)?0.25f:(i%3==1)?0.95f:0.8f;
    float cb=0.2f;
    boxAt(334,31,-168+i*13.4,1.6,1.6,1.6,cr,cg,cb,1,true);
  }
  for(int i=0;i<8;i++)
    boxAt(215+(i%2?16:-16),70,-500+(i%4-1.5)*8,1.6,1.6,1.6,
          i%2?0.2f:1.0f,i%2?0.95f:0.25f,0.2f,1,true);
}
// Deko pro neuer Map (gedeckelt, Iris-Xe-freundlich)
static void buildMapDeco(bool eco){
  if(biomeIdx==4){ // GROSSSTADT: Haeuser-Meer oestlich vom Flughafen
    int cap=eco?90:170,placed=0;
    for(double gx=950;gx<6800&&placed<cap;gx+=430)
    for(double gz=-4400;gz<4400&&placed<cap;gz+=430){
      double jx=sin(gx*0.013+gz*0.007)*90,jz=cos(gz*0.011-gx*0.005)*90;
      double x=gx+jx,z=gz+jz;
      if(x<900&&fabs(z)<1900)continue;          // Heimat-Stadt frei
      double h=46+90*fabs(sin(gx*0.021+gz*0.017));
      double gy=terrainH(x,z);if(gy<-4)continue;
      static const float GPAL[6][3]={
        {0.82f,0.70f,0.56f},{0.56f,0.70f,0.84f},{0.78f,0.56f,0.47f},
        {0.60f,0.76f,0.64f},{0.86f,0.79f,0.62f},{0.67f,0.63f,0.81f}};
      int gi=((int)(fabs(sin(gx*0.03+gz*0.02))*97))%6;
      float v=0.80f+0.30f*(float)fabs(sin(gx*0.021+gz*0.013));
      boxAt(x,gy-2,z,74,h+2,74,GPAL[gi][0]*v,GPAL[gi][1]*v,GPAL[gi][2]*v);
      boxAt(x,gy+h,z,78,4,78,GPAL[gi][0]*0.42f,GPAL[gi][1]*0.42f,GPAL[gi][2]*0.52f);
      int rows=std::max(2,(int)(h/22));
      for(int k=0;k<rows;k++)
        boxAt(x-37.6,gy+10+k*20,z,1.4,7,56,1.0f,0.85f,0.45f,1,true);
      placed++;
    }
  }else if(biomeIdx==9){ // VULKAN: Lava im Krater + Lavastrom
    double cy=terrainH(4200,-3800);
    for(int i=0;i<14;i++){
      double a0=2*PI*i/14,a1=2*PI*(i+1)/14;
      float lr=1.0f,lg=0.38f+0.2f*(i%2),lb=0.08f;
      tri({4200,(float)(cy+7),-3800},
          {(float)(4200+330*sin(a0)),(float)(cy+26+40*sin(a0*3)),
           (float)(-3800+330*cos(a0))},
          {(float)(4200+330*sin(a1)),(float)(cy+26+40*sin(a1*3)),
           (float)(-3800+330*cos(a1))},lr,lg,lb,2);
    }
    for(int k=0;k<9;k++){ // Strom den Hang runter (Suedost)
      double t=k/8.0,x=4200+1500*t,z=-3800+1250*t;
      boxAt(x,terrainH(x,z)+2,z,120-70*t,7,64-30*t,
            1.0f,0.42f,0.10f,1,true);
    }
  }else if(biomeIdx==10){ // SAVANNE: Akazien (flache Krone)
    srand(555);int n=eco?45:85,placed=0,guard=0;
    while(placed<n&&guard++<n*24){
      double x=-6800+rand()%13600,z=-6800+rand()%13600;
      double h=terrainH(x,z),d=sqrt(x*x+z*z);
      if(h<1||d<1150)continue;
      boxAt(x,h,z,1.8,11,1.8,0.40f,0.28f,0.16f);
      {float cr=0.36f,cg=0.52f,cb=0.20f;dayTint(cr,cg,cb);
       MatScope mat(0.95f,0.0f);
       puffAt(x,h+12.5,z,9.5,2.2,9.5,cr,cg,cb);
       puffAt(x+4,h+14.5,z+3,6.5,1.9,6.5,cr*1.15f,cg*1.12f,cb);}
      placed++;
    }
  }else if(biomeIdx==5){ // TROPEN: Palmen an den Inseln
    srand(777);int n=eco?40:75,placed=0,guard=0;
    while(placed<n&&guard++<n*30){
      double cx=(placed%2)?3600:-4300,cz=(placed%2)?3600:5400;
      double a=(rand()%628)/100.0,rr=500+rand()%1500;
      double x=cx+sin(a)*rr,z=cz+cos(a)*rr,h=terrainH(x,z);
      if(h<-8||h>90)continue;
      boxAt(x,h,z,1.3,13,1.3,0.48f,0.36f,0.22f);
      float gr=0.12f,gg=0.62f,gb=0.24f;dayTint(gr,gg,gb);
      {MatScope mat(0.95f,0.0f);puffAt(x,h+13.4,z,3.4,1.7,3.4,gr,gg,gb);}
      for(int sd=0;sd<6;sd++){
        double a0=2*PI*sd/6;
        tri({(float)x,(float)h+13,(float)z},
            {(float)(x+9*sin(a0)),(float)(h+10.5),(float)(z+9*cos(a0))},
            {(float)(x+9*sin(a0+0.5)),(float)(h+10.5),(float)(z+9*cos(a0+0.5))},
            gr,gg,gb);
      }
      placed++;
    }
  }else if(biomeIdx==3){ // WUESTE: Kakteen + Felsen
    srand(999);int n=eco?40:80,placed=0,guard=0;
    while(placed<n&&guard++<n*24){
      double x=-6800+rand()%13600,z=-6800+rand()%13600;
      double h=terrainH(x,z),d=sqrt(x*x+z*z);
      if(h<-6||d<1150)continue;
      if(placed%3==2)boxAt(x,h,z,9,5,7,0.62f,0.44f,0.32f);
      else{boxAt(x,h,z,2.2,10,2.2,0.16f,0.52f,0.26f);
           boxAt(x+2.6,h+5,z,1.6,4.5,1.6,0.16f,0.52f,0.26f);
           boxAt(x-2.6,h+6.5,z,1.6,3.6,1.6,0.18f,0.56f,0.28f);}
      placed++;
    }
  }
}
static void terrainColor(double h,double slope,double x,double z,
                         float&r,float&g,float&b); // unten definiert
static void buildWorldClassic(){
  cur=&worldVerts;worldVerts.clear();worldVerts.reserve(220000);
  bool eco=rendererId=="directx11-eco"||safeMode;
  const int N=eco?90:(gfxUltra?160:120);const double S=18000;
  std::vector<double> H((N+1)*(N+1));
  std::vector<float> C((N+1)*(N+1)*3);
  double step=S/N;
  for(int j=0;j<=N;j++)for(int i=0;i<=N;i++)
    H[j*(N+1)+i]=terrainH(-S/2+S*i/N,-S/2+S*j/N);
  for(int j=0;j<=N;j++)for(int i=0;i<=N;i++){
    int i0=std::max(i-1,0),i1=std::min(i+1,N);
    int j0=std::max(j-1,0),j1=std::min(j+1,N);
    double sx=(H[j*(N+1)+i1]-H[j*(N+1)+i0])/((i1-i0)*step);
    double sz=(H[j1*(N+1)+i]-H[j0*(N+1)+i])/((j1-j0)*step);
    terrainColor(H[j*(N+1)+i],sqrt(sx*sx+sz*sz),
                 -S/2+S*i/N,-S/2+S*j/N,
                 C[(j*(N+1)+i)*3],C[(j*(N+1)+i)*3+1],C[(j*(N+1)+i)*3+2]);
  }
  {MatScope mat(0.93f,0.0f); // Terrain matt
  auto nAt=[&](int i,int j){
    int i0=std::max(i-1,0),i1=std::min(i+1,N);
    int j0=std::max(j-1,0),j1=std::min(j+1,N);
    double sx=(H[j*(N+1)+i1]-H[j*(N+1)+i0])/((i1-i0)*step);
    double sz=(H[j1*(N+1)+i]-H[j0*(N+1)+i])/((j1-j0)*step);
    return vnorm(Vec3{(float)-sx,1.0f,(float)-sz});};
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){
    double x0=-S/2+S*i/N,x1=-S/2+S*(i+1)/N,z0=-S/2+S*j/N,z1=-S/2+S*(j+1)/N;
    int a=j*(N+1)+i,b2=a+1,c2=a+N+1,d2=c2+1;
    triCN({(float)x0,(float)H[a],(float)z0},C[a*3],C[a*3+1],C[a*3+2],nAt(i,j),
          {(float)x1,(float)H[b2],(float)z0},C[b2*3],C[b2*3+1],C[b2*3+2],nAt(i+1,j),
          {(float)x0,(float)H[c2],(float)z1},C[c2*3],C[c2*3+1],C[c2*3+2],nAt(i,j+1));
    triCN({(float)x1,(float)H[b2],(float)z0},C[b2*3],C[b2*3+1],C[b2*3+2],nAt(i+1,j),
          {(float)x1,(float)H[d2],(float)z1},C[d2*3],C[d2*3+1],C[d2*3+2],nAt(i+1,j+1),
          {(float)x0,(float)H[c2],(float)z1},C[c2*3],C[c2*3+1],C[c2*3+2],nAt(i,j+1));
  }}
  // Wasser als feines Gitter: der Vertex-Shader hebt die Punkte mit
  // derselben Wellenformel wie die Physik (waterY) - echte 3D-Wellen
  // statt nur Normalen-Trick. Alpha 0.86 = Wasser-Marker im Shader.
  {float r=winterOn()?0.62f:0.015f,g=winterOn()?0.80f:0.30f,b=winterOn()?0.96f:0.82f;dayTint(r,g,b);
   const int WN=eco?72:(gfxUltra?150:112);const double WS=18000;
   for(int j=0;j<WN;j++)for(int i=0;i<WN;i++){
     double x0=-WS/2+WS*i/WN,x1=-WS/2+WS*(i+1)/WN;
     double z0=-WS/2+WS*j/WN,z1=-WS/2+WS*(j+1)/WN;
     // Nur zeichnen, wo Gelaende unter Wasser liegt (spart Vertices
     // und verhindert Z-Fighting unter Land)
     double hc=terrainH((x0+x1)/2,(z0+z1)/2);
     if(hc>WATER_Y+26)continue;
     quad({(float)x0,(float)WATER_Y,(float)z0},{(float)x1,(float)WATER_Y,(float)z0},
          {(float)x1,(float)WATER_Y,(float)z1},{(float)x0,(float)WATER_Y,(float)z1},
          r,g,b,0.86f);
   }
   // Schaumkante am Ufer: helle Flecken, wo Gelaende die Wasserlinie kreuzt
   srand(99);
   for(int i=0;i<(eco?220:520);i++){
     double x=-8500+rand()%17000,z=-8500+rand()%17000;
     double h=terrainH(x,z);
     if(h<WATER_Y-7||h>WATER_Y+3)continue;
     float a=dayMode==2?0.20f:0.42f;
     float fr=0.94f,fg=0.98f,fb=1.0f;dayTint(fr,fg,fb);
     double sz=26+rand()%46;
     quad({(float)(x-sz),(float)WATER_Y+0.35f,(float)(z-sz*0.4)},
          {(float)(x+sz),(float)WATER_Y+0.35f,(float)(z-sz*0.4)},
          {(float)(x+sz),(float)WATER_Y+0.35f,(float)(z+sz*0.4)},
          {(float)(x-sz),(float)WATER_Y+0.35f,(float)(z+sz*0.4)},fr,fg,fb,a);
   }}
  buildHomeBase(eco);
  buildChristmas();
  buildMapDeco(eco);
  // Baeume (Kegel + Stamm)
  srand(1234);
  int trees=eco?320:(gfxUltra?950:600),placed=0,guard=0;
  while(placed<trees&&guard++<trees*30){
    double x=-6500+rand()%13000,z=-6500+rand()%13000;
    double h=terrainH(x,z),d=sqrt(x*x+z*z);
    if(h<1||h>260||d<1050)continue;
    if(x>850&&x<3000&&fabs(z)<1750)continue;      // Stadt
    if(fabs(z-206)<60&&x>400&&x<2900)continue;    // Strasse
    float th=13+rand()%15,rad=4.5f+rand()%4;
    float gr=0.14f+(rand()%10)/100.0f,gg=0.44f+(rand()%18)/100.0f,gb=0.20f;
    int autumn=rand()%7; // ca. jeder 7. Baum orange/rot/gelb
    if(!winterOn()&&autumn==0){gr=0.82f;gg=0.52f;gb=0.24f;}
    else if(!winterOn()&&autumn==1){gr=0.76f;gg=0.36f;gb=0.28f;}
    else if(!winterOn()&&autumn==2){gr=0.86f;gg=0.72f;gb=0.34f;}
    dayTint(gr,gg,gb);
    treeAt(x,h,z,th,rad,gr,gg,gb);
    placed++;
  }
  // Wolken als Puff-Cluster (glatte Ellipsoide statt Boxen)
  srand(42);
  int clouds=(eco?24:(gfxUltra?48:40))*(modClouds?2:1);
  for(int i=0;i<clouds;i++){
    float x=-7000+rand()%14000,z=-7000+rand()%14000,y=680+rand()%520;
    float a=dayMode==2?0.20f:0.50f;
    cloudCluster(x,y,z,300+rand()%340,a,4200+i,eco);
  }
  worldDirty=false;
}

// ---------- Endlos-Welt: Chunk-Streaming ----------
// 5x5 Chunks a 3 km um das Flugzeug (Sichtweite ca. 7,5 km) plus
// grobes Fern-Terrain bis 26 km. Toroidaler Cache: Beim Weiterfliegen
// wird nur die neue Chunk-Reihe generiert, der Rest kommt aus dem
// Cache - kein Ruckeln bei jedem Chunk-Wechsel, auch nicht bei
// Mach 10 (Chunk alle ~1 s). Alles deterministisch aus Hashes:
// kein Speicher, keine Dateien, Welt endet nie. Vertex-Budget bleibt
// unter dem DirectX-Welt-Buffer (560k): Basis zuerst, Deko (Baeume/
// Wolken) nur nahe der Mitte und nur, wenn noch Platz ist.
// Eigener GPU-Buffer pro Chunk: Upload nur, wenn sich der Chunk
// geaendert hat (dirty) - nie die ganze Welt pro Frame/Wechsel.
struct GpuBuf{ID3D11Buffer*buf=NULL;UINT cap=0,count=0;bool dirty=true;};
struct ChunkSlot{bool valid=false;long long cx=0,cz=0;int lod=2;
  std::vector<Vertex> base,deco;GpuBuf gpuBase,gpuDeco;
  bool decoBuilt=false;
  // Bau-Zustand fuer Scheiben-Bau (alter Chunk bleibt sichtbar)
  bool building=false;long long bcx=0,bcz=0;
  int blod=2,bphase=0,brow=0;bool bdeco=false;
  bool bdecoOnly=false; // nur Deko nachbauen, Basis bleibt
  int bcount=0;         // Haeuser/Baeume ueber Scheiben zaehlen
  uint64_t brng=0;      // Deko-Zufall ueber Scheiben fortsetzen
  std::vector<Vertex> buildBase,buildDeco;
  std::vector<double> buildH;std::vector<float> buildC;};
// 7x7 toroidaler Cache: Platz fuer 5x5 um den (vorausgeschauten)
// Ziel-Mittelpunkt, ohne dass sich Slots gegenseitig verdraengen.
static ChunkSlot chunkSlots[49];
static std::vector<Vertex> farVerts; // Fern-Terrain-Cache
static GpuBuf farGpu;
static long long farCx=0,farCz=0;static bool farValid=false;
static std::vector<Vertex> homeVerts; // Heimat-Basis (eigener Cache)
static GpuBuf homeGpu;static bool homeValid=false;
static long long streamPcx=0,streamPcz=0,streamDcx=0,streamDcz=0;
static ChunkSlot& chunkSlotFor(long long cx,long long cz){
  int ix=(int)(((cx%7)+7)%7),iz=(int)(((cz%7)+7)%7);
  return chunkSlots[ix+7*iz];}
struct ChunkRng{uint64_t s;
  double next(){s=hash64(s+0x9E3779B97F4A7C15ULL);
    return (double)(s>>11)*(1.0/9007199254740992.0);}
  double range(double a,double b){return a+(b-a)*next();}};
// Terrain-Farbe pro Vertex: weiche Uebergaenge Sand/Gras/Wald/Fels/
// Schnee nach Hoehe, Hangneigung und Feuchtigkeit - keine Bloecke.
static void terrainColor(double h,double slope,double x,double z,
                         float&r,float&g,float&b){
  double moist=moistureAt(x,z);
  double det=vnoise(x/850.0+4.7,z/850.0-2.2,0xB5297A4D3C2B2AE3ULL);
  double cr,cg,cb;
  // Seegrund -> Strand
  double t=sstep(-70,-14,h);
  cr=lerpd(0.20,0.92,t);cg=lerpd(0.42,0.78,t);cb=lerpd(0.38,0.48,t);
  // Strand -> Gras (trocken gelbgruen bis feucht sattgruen)
  double gr=lerpd(0.62,0.12,moist),gg=lerpd(0.66,0.62,moist),
         gb=lerpd(0.22,0.16,moist);
  t=sstep(-13,7,h);cr=lerpd(cr,gr,t);cg=lerpd(cg,gg,t);cb=lerpd(cb,gb,t);
  // Wald: hoeher + feucht = dunkleres Gruen
  t=sstep(50,240,h)*sstep(0.38,0.72,moist)*0.75;
  cr=lerpd(cr,0.05,t);cg=lerpd(cg,0.42,t);cb=lerpd(cb,0.14,t);
  // Fels: steil oder hoch
  t=std::max(sstep(0.42,0.95,slope),sstep(330,640,h)*0.55);
  cr=lerpd(cr,0.58,t);cg=lerpd(cg,0.50,t);cb=lerpd(cb,0.44,t);
  // Schnee: hoch und nicht zu steil
  t=sstep(860,1120,h)*(1.0-sstep(0.65,1.15,slope));
  cr=lerpd(cr,0.94,t);cg=lerpd(cg,0.96,t);cb=lerpd(cb,0.99,t);
  biomeTint(cr,cg,cb,h);
  if(winterOn()&&h>=WATER_Y){ // Winter gilt auch endlos
    cr=lerpd(cr,0.94,0.72);cg=lerpd(cg,0.96,0.72);cb=lerpd(cb,1.0,0.72);}
  // Blumen-/Wiesen-Flecken: gelb/lila Tupfer im Gras (Noise-Zellen)
  double flower=vnoise(x/260.0-7.3,z/260.0+3.1,0xF10EULL);
  double grassy=sstep(-8,20,h)*(1.0-sstep(180,420,h));
  if(flower>0.78&&grassy>0.3){
    double ft=(flower-0.78)*2.2*grassy;
    if(flower>0.88){cr=lerpd(cr,0.56,ft);cg=lerpd(cg,0.42,ft);cb=lerpd(cb,0.66,ft);}
    else{cr=lerpd(cr,0.84,ft);cg=lerpd(cg,0.74,ft);cb=lerpd(cb,0.40,ft);}
  }
  vivid(cr,cg,cb,0.08); // Detail statt Bunt
  double v=0.90+det*0.20;
  r=(float)(cr*v);g=(float)(cg*v);b=(float)(cb*v);
  dayTint(r,g,b);
}
// ---------- Chunk-Bau in Scheiben (Lag-Fix 7. Runde) ----------
// Frueher war ein LOD0-Chunk EIN Job (1089 Terrain-Hoehen + Farben
// + Stadt + Deko in einem Frame) - das war der Spike bei schnellem
// Flug in neue Chunks, egal wie klein das Frame-Budget war. Jetzt
// wird jeder Chunk in Zeilen-Scheiben gebaut (Hoehen, Farben,
// Dreiecke/Wasser, Stadt, Deko = je ein Arbeitsschritt), in
// getrennte Bau-Vektoren: Der alte Chunk im Slot bleibt sichtbar,
// bis der neue fertig ist, dann wird per swap() getauscht (keine
// Kopie) und nur dieser Buffer als dirty markiert (GPU-Upload nur
// fuer geaenderte Chunks). Gleiches fuer das Fern-Terrain.
static int chunkGridN(int lod,bool eco){
  return lod==0?(eco?18:(gfxUltra?32:24)):(lod==1?(eco?10:14):7);}
static void beginChunkBuild(ChunkSlot&slot,long long cx,long long cz,
                            bool eco,int lod,bool decoWanted,
                            bool decoOnly=false){
  slot.building=true;slot.bcx=cx;slot.bcz=cz;slot.blod=lod;
  slot.bdecoOnly=decoOnly&&slot.valid&&slot.cx==cx&&slot.cz==cz;
  slot.bphase=slot.bdecoOnly?4:0;slot.brow=0;slot.bcount=0;
  slot.bdeco=(decoWanted&&lod==0)||slot.bdecoOnly;
  slot.brng=hash64((uint64_t)cx*0x9E3779B97F4A7C15ULL^
                   (uint64_t)cz*0xC2B2AE3D27D4EB4FULL^
                   0xD1B54A32D192ED03ULL);
  if(!slot.bdecoOnly)slot.buildBase.clear();
  slot.buildDeco.clear();
  int N=chunkGridN(lod,eco);
  slot.buildH.resize((N+1)*(N+1));
  slot.buildC.resize((N+1)*(N+1)*3);
}
// Ein Arbeitsschritt; true = Chunk fertig + in den Slot getauscht.
static bool stepChunkBuild(ChunkSlot&slot,bool eco){
  long long cx=slot.bcx,cz=slot.bcz;int lod=slot.blod;
  double x0=cx*CHUNK_SIZE,z0=cz*CHUNK_SIZE;
  const int N=chunkGridN(lod,eco);
  std::vector<double>&H=slot.buildH;
  std::vector<float>&C=slot.buildC;
  if(slot.bphase==0){ // Hoehen, zeilenweise
    int rows=lod==0?6:(lod==1?8:N+1);
    int jEnd=std::min(N,slot.brow+rows-1);
    for(int j=slot.brow;j<=jEnd;j++)for(int i=0;i<=N;i++)
      H[j*(N+1)+i]=terrainH(x0+CHUNK_SIZE*i/N,z0+CHUNK_SIZE*j/N);
    slot.brow=jEnd+1;
    if(slot.brow>N){slot.bphase=1;slot.brow=0;}
    return false;
  }
  if(slot.bphase==1){ // Farben, zeilenweise
    int rows=lod==0?6:(lod==1?8:N+1);
    int jEnd=std::min(N,slot.brow+rows-1);
    double step=CHUNK_SIZE/N;
    for(int j=slot.brow;j<=jEnd;j++)for(int i=0;i<=N;i++){
      int i0=std::max(i-1,0),i1=std::min(i+1,N);
      int j0=std::max(j-1,0),j1=std::min(j+1,N);
      double sx=(H[j*(N+1)+i1]-H[j*(N+1)+i0])/((i1-i0)*step);
      double sz=(H[j1*(N+1)+i]-H[j0*(N+1)+i])/((j1-j0)*step);
      double slope=sqrt(sx*sx+sz*sz);
      terrainColor(H[j*(N+1)+i],slope,x0+CHUNK_SIZE*i/N,
                   z0+CHUNK_SIZE*j/N,C[(j*(N+1)+i)*3],
                   C[(j*(N+1)+i)*3+1],C[(j*(N+1)+i)*3+2]);
    }
    slot.brow=jEnd+1;
    if(slot.brow>N){slot.bphase=2;slot.brow=0;}
    return false;
  }
  if(slot.bphase==2){ // Terrain-Dreiecke zeilenweise + Wasser
    cur=&slot.buildBase;
    int jEnd=std::min(N-1,slot.brow+(lod==0?4:8)-1);
    {MatScope mat(0.93f,0.0f);
    double step=CHUNK_SIZE/N;
    auto nAt=[&](int i,int j){
      int i0=std::max(i-1,0),i1=std::min(i+1,N);
      int j0=std::max(j-1,0),j1=std::min(j+1,N);
      double sx=(H[j*(N+1)+i1]-H[j*(N+1)+i0])/((i1-i0)*step);
      double sz=(H[j1*(N+1)+i]-H[j0*(N+1)+i])/((j1-j0)*step);
      return vnorm(Vec3{(float)-sx,1.0f,(float)-sz});};
    for(int j=slot.brow;j<=jEnd;j++)for(int i=0;i<N;i++){
      double xa=x0+CHUNK_SIZE*i/N,xb=x0+CHUNK_SIZE*(i+1)/N;
      double za=z0+CHUNK_SIZE*j/N,zb=z0+CHUNK_SIZE*(j+1)/N;
      int a=j*(N+1)+i,b2=a+1,c2=a+N+1,d2=c2+1;
      triCN({(float)xa,(float)H[a],(float)za},C[a*3],C[a*3+1],C[a*3+2],nAt(i,j),
            {(float)xb,(float)H[b2],(float)za},C[b2*3],C[b2*3+1],C[b2*3+2],nAt(i+1,j),
            {(float)xa,(float)H[c2],(float)zb},C[c2*3],C[c2*3+1],C[c2*3+2],nAt(i,j+1));
      triCN({(float)xb,(float)H[b2],(float)za},C[b2*3],C[b2*3+1],C[b2*3+2],nAt(i+1,j),
            {(float)xb,(float)H[d2],(float)zb},C[d2*3],C[d2*3+1],C[d2*3+2],nAt(i+1,j+1),
            {(float)xa,(float)H[c2],(float)zb},C[c2*3],C[c2*3+1],C[c2*3+2],nAt(i,j+1));
    }}
    slot.brow=jEnd+1;
    if(slot.brow<N){cur=&worldVerts;return false;}
    {float r=winterOn()?0.62f:0.015f,g=winterOn()?0.80f:0.30f,
           b=winterOn()?0.96f:0.82f;dayTint(r,g,b);
     const int WN=lod==0?(eco?10:12):(lod==1?8:5);
     for(int j=0;j<WN;j++)for(int i=0;i<WN;i++){
       double xa=x0+CHUNK_SIZE*i/WN,xb=x0+CHUNK_SIZE*(i+1)/WN;
       double za=z0+CHUNK_SIZE*j/WN,zb=z0+CHUNK_SIZE*(j+1)/WN;
       if(terrainH((xa+xb)/2,(za+zb)/2)>WATER_Y+24)continue;
       quad({(float)xa,(float)WATER_Y,(float)za},
            {(float)xb,(float)WATER_Y,(float)za},
            {(float)xb,(float)WATER_Y,(float)zb},
            {(float)xa,(float)WATER_Y,(float)zb},r,g,b,0.86f);
     }}
    cur=&worldVerts;
    slot.bphase=3;slot.brow=0;slot.bcount=0;
    return false;
  }
  if(slot.bphase==3){ // Stadt (nur LOD0): eine Zell-Reihe pro Scheibe
    if(lod==0){
      cur=&slot.buildBase;
      long long cellX0=(long long)floor((x0-1500)/CITY_CELL);
      long long cellX1=(long long)floor((x0+CHUNK_SIZE+1500)/CITY_CELL);
      long long cellZ0=(long long)floor((z0-1500)/CITY_CELL);
      long long cellZ1=(long long)floor((z0+CHUNK_SIZE+1500)/CITY_CELL);
      int buildingCap=eco?36:60;
      int&buildings=slot.bcount;
      long long cz2=cellZ0+slot.brow;
      if(cz2<=cellZ1)
      for(long long cx2=cellX0;cx2<=cellX1;cx2++){
        const CityInfo&ci=cityInfo(cx2,cz2);
        if(!ci.exists)continue;
        for(int axis=0;axis<2;axis++)
        for(double t=-ci.radius-420;t<ci.radius+420;t+=160){
          double mx=axis?ci.x:ci.x+t+80,mz=axis?ci.z+t+80:ci.z;
          if(mx<x0||mx>=x0+CHUNK_SIZE||mz<z0||mz>=z0+CHUNK_SIZE)continue;
          double ax=axis?ci.x-13:ci.x+t,az=axis?ci.z+t:ci.z-13;
          double bx=axis?ci.x+13:ci.x+t+160,bz=axis?ci.z+t:ci.z+13;
          double cx3=axis?ci.x+13:ci.x+t+160,cz3=axis?ci.z+t+160:ci.z+13;
          double dx3=axis?ci.x-13:ci.x+t,dz3=axis?ci.z+t+160:ci.z+13;
          float r=0.20f,g=0.20f,b=0.23f;dayTint(r,g,b);
          quad({(float)ax,(float)(terrainH(ax,az)+0.4),(float)az},
               {(float)bx,(float)(terrainH(bx,bz)+0.4),(float)bz},
               {(float)cx3,(float)(terrainH(cx3,cz3)+0.4),(float)cz3},
               {(float)dx3,(float)(terrainH(dx3,dz3)+0.4),(float)dz3},
               r,g,b);
          double lx=axis?ci.x-1.4:ci.x+t+30,lz=axis?ci.z+t+30:ci.z-1.4;
          double lx2=axis?ci.x+1.4:ci.x+t+130,lz2=axis?ci.z+t+130:ci.z+1.4;
          float lr=0.92f,lg=0.90f,lb=0.82f;dayTint(lr,lg,lb);
          quad({(float)lx,(float)(terrainH(lx,lz)+0.55),(float)lz},
               {(float)lx2,(float)(terrainH(lx,lz)+0.55),(float)lz},
               {(float)lx2,(float)(terrainH(lx2,lz2)+0.55),(float)lz2},
               {(float)lx,(float)(terrainH(lx2,lz2)+0.55),(float)lz2},
               lr,lg,lb);
          if(((int)(t/160)%2)==0)
            boxAt(mx+(axis?16:0),terrainH(mx,mz),mz+(axis?0:16),
                  1.1,11,1.1,1,0.82f,0.45f,1,true);
        }
        int grid=(int)(ci.radius/105)+1;
        for(int bj=-grid;bj<=grid&&buildings<buildingCap;bj++)
        for(int bi=-grid;bi<=grid&&buildings<buildingCap;bi++){
          double jx=(hash01(cx2*131+bi,cz2*137+bj,0x5555ULL)-0.5)*46;
          double jz=(hash01(cx2*139+bi,cz2*149+bj,0x6666ULL)-0.5)*46;
          double bx=ci.x+bi*105+jx,bz=ci.z+bj*105+jz;
          if(bx<x0||bx>=x0+CHUNK_SIZE||bz<z0||bz>=z0+CHUNK_SIZE)continue;
          double dist=sqrt((bx-ci.x)*(bx-ci.x)+(bz-ci.z)*(bz-ci.z));
          if(dist>ci.radius)continue;
          if(fabs(bx-ci.x)<36||fabs(bz-ci.z)<36)continue;
          double keep=hash01(cx2*151+bi,cz2*157+bj,0x7777ULL);
          if(keep>1.08-dist/ci.radius)continue;
          double gy=terrainH(bx,bz);
          if(gy<WATER_Y+2)continue;
          double hh=(16+hash01(cx2*163+bi,cz2*167+bj,0x8888ULL)*64)*
                    (1.65-dist/ci.radius);
          double fp=32+hash01(cx2*173+bi,cz2*179+bj,0x9999ULL)*26;
          static const float CPAL[8][3]={
            {0.84f,0.72f,0.58f},{0.56f,0.70f,0.84f},{0.80f,0.56f,0.47f},
            {0.60f,0.76f,0.64f},{0.87f,0.80f,0.62f},{0.68f,0.64f,0.82f},
            {0.50f,0.66f,0.82f},{0.84f,0.66f,0.68f}};
          int ci2=(int)(hash01(cx2*181+bi,cz2*191+bj,0xAAAAULL)*8)%8;
          float v=0.80f+(float)hash01(cx2*193+bi,cz2*197+bj,0xBBBBULL)*0.30f;
          boxAt(bx,gy-3,bz,fp,hh+3,fp,CPAL[ci2][0]*v,CPAL[ci2][1]*v,
                CPAL[ci2][2]*v);
          boxAt(bx,gy+hh,bz,fp+4,3.5,fp+4,CPAL[ci2][0]*0.42f,
                CPAL[ci2][1]*0.42f,CPAL[ci2][2]*0.52f);
          if(hash01(cx2*199+bi,cz2*211+bj,0xCCCCULL)>0.68){
            boxAt(bx+fp*0.25,gy+hh+3.5,bz-fp*0.2,1.1,15,1.1,
                  0.35f,0.38f,0.44f);
            boxAt(bx+fp*0.25,gy+hh+18.5,bz-fp*0.2,2,2,2,
                  1,0.2f,0.2f,1,true);
          }
          float wr=1.0f,wg=0.82f,wb=0.40f;dayTint(wr,wg,wb,true);
          for(double wy=gy+9;wy<gy+hh-5;wy+=17){
            quad({(float)(bx-fp/2-0.7),(float)wy,(float)(bz-fp*0.36)},
                 {(float)(bx-fp/2-0.7),(float)wy,(float)(bz+fp*0.36)},
                 {(float)(bx-fp/2-0.7),(float)(wy+5),(float)(bz+fp*0.36)},
                 {(float)(bx-fp/2-0.7),(float)(wy+5),(float)(bz-fp*0.36)},
                 wr,wg,wb);
            if(!eco)
            quad({(float)(bx-fp*0.36),(float)wy,(float)(bz+fp/2+0.7)},
                 {(float)(bx+fp*0.36),(float)wy,(float)(bz+fp/2+0.7)},
                 {(float)(bx+fp*0.36),(float)(wy+5),(float)(bz+fp/2+0.7)},
                 {(float)(bx-fp*0.36),(float)(wy+5),(float)(bz+fp/2+0.7)},
                 wr,wg,wb);
          }
          buildings++;
        }
      }
      cur=&worldVerts;
      slot.brow++;
      if(cellZ0+slot.brow<=cellZ1)return false; // naechste Reihe
    }
    slot.bphase=4;slot.brow=0;slot.bcount=0;
    return false;
  }
  // Phase 4: Deko (Baeume/Wolken, nur LOD0 + nicht zu schnell),
  // danach atomar in den Slot tauschen.
  if(slot.bdeco){
    cur=&slot.buildDeco;
    ChunkRng rng{slot.brng}; // Zufall ueber Scheiben fortsetzen
    int treeCap=eco?28:(gfxUltra?64:44);
    int&trees=slot.bcount;
    int tries=eco?120:200;
    int iEnd=std::min(tries,slot.brow+50);
    for(int i=slot.brow;i<iEnd&&trees<treeCap;i++){
      double x=x0+rng.next()*CHUNK_SIZE,z=z0+rng.next()*CHUNK_SIZE;
      double h=terrainH(x,z);
      if(h<2||h>430)continue;
      if(sqrt(x*x+z*z)<1500)continue;
      if(rng.next()>0.22+moistureAt(x,z)*0.78)continue;
      bool inCity=false;
      long long ccx=(long long)floor(x/CITY_CELL);
      long long ccz=(long long)floor(z/CITY_CELL);
      for(long long j=ccz-1;j<=ccz+1&&!inCity;j++)
      for(long long k=ccx-1;k<=ccx+1&&!inCity;k++){
        const CityInfo&ci=cityInfo(k,j);
        if(ci.exists&&sqrt((x-ci.x)*(x-ci.x)+(z-ci.z)*(z-ci.z))<ci.radius+70)
          inCity=true;
      }
      if(inCity)continue;
      float th=(float)rng.range(12,27),rad=(float)rng.range(4.2,8.2);
      float gr=0.07f+(float)rng.next()*0.12f;
      float gg=0.48f+(float)rng.next()*0.24f,gb=0.13f;
      double aut=rng.next();
      if(!winterOn()&&aut<0.10){gr=0.96f;gg=0.52f;gb=0.10f;}
      else if(!winterOn()&&aut<0.18){gr=0.92f;gg=0.24f;gb=0.16f;}
      else if(!winterOn()&&aut<0.26){gr=0.98f;gg=0.80f;gb=0.18f;}
      dayTint(gr,gg,gb);
      treeAt(x,h,z,th,rad,gr,gg,gb);
      trees++;
    }
    slot.brng=rng.s;slot.brow=iEnd;
    if(slot.brow<tries&&trees<treeCap){
      cur=&worldVerts;return false;} // naechste Deko-Scheibe
    for(int i=0;i<3;i++){ // Wolken-Puffs pro Chunk
      double x=x0+rng.next()*CHUNK_SIZE,z=z0+rng.next()*CHUNK_SIZE;
      double y=rng.range(680,1320);
      float a=dayMode==2?0.20f:0.50f;
      cloudCluster(x,y,z,rng.range(300,620),a,
                   (long long)(cx*131+cz*137+i),eco);
    }
    cur=&worldVerts;
  }
  if(slot.bdecoOnly){ // Basis + ihr GPU-Buffer bleiben unberuehrt
    slot.deco.swap(slot.buildDeco);
    slot.decoBuilt=true;slot.gpuDeco.dirty=true;
    slot.building=false;slot.bdecoOnly=false;
    return true;}
  slot.base.swap(slot.buildBase);
  slot.deco.swap(slot.buildDeco);
  slot.cx=cx;slot.cz=cz;slot.lod=lod;slot.valid=true;
  slot.decoBuilt=slot.bdeco;
  slot.gpuBase.dirty=true;slot.gpuDeco.dirty=true;
  slot.building=false;
  return true;
}
// Fern-Terrain in Scheiben: grobes Gitter bis 26 km, 4 m unter den
// Chunks. Altes Fern-Terrain bleibt sichtbar, bis das neue fertig
// ist (swap, kein Loch, keine Kopie).
static bool farBuilding=false;
static long long farPendCx=0,farPendCz=0;
static int farPhase=0,farRow=0;
static std::vector<Vertex> farBuildVerts;
static std::vector<double> farH;
static std::vector<float> farC;
static void beginFarBuild(long long dcx,long long dcz,bool eco){
  farBuilding=true;farPendCx=dcx&~1LL;farPendCz=dcz&~1LL;
  farPhase=0;farRow=0;farBuildVerts.clear();
  int FN=eco?26:32;
  farH.resize((FN+1)*(FN+1));farC.resize((FN+1)*(FN+1)*3);
}
static bool stepFarBuild(bool eco){
  const int FN=eco?26:32;const double FS=52000;
  double fcx=(farPendCx+1)*CHUNK_SIZE,fcz=(farPendCz+1)*CHUNK_SIZE;
  if(farPhase==0){
    int jEnd=std::min(FN,farRow+6);
    for(int j=farRow;j<=jEnd;j++)for(int i=0;i<=FN;i++)
      farH[j*(FN+1)+i]=terrainH(fcx-FS/2+FS*i/FN,fcz-FS/2+FS*j/FN);
    farRow=jEnd+1;
    if(farRow>FN){farPhase=1;farRow=0;}
    return false;
  }
  if(farPhase==1){
    int jEnd=std::min(FN,farRow+6);
    for(int j=farRow;j<=jEnd;j++)for(int i=0;i<=FN;i++){
      int i0=std::max(i-1,0),i1=std::min(i+1,FN);
      int j0=std::max(j-1,0),j1=std::min(j+1,FN);
      double sx=(farH[j*(FN+1)+i1]-farH[j*(FN+1)+i0])/((i1-i0)*FS/FN);
      double sz=(farH[j1*(FN+1)+i]-farH[j0*(FN+1)+i])/((j1-j0)*FS/FN);
      terrainColor(farH[j*(FN+1)+i],sqrt(sx*sx+sz*sz),
                   fcx-FS/2+FS*i/FN,fcz-FS/2+FS*j/FN,
                   farC[(j*(FN+1)+i)*3],farC[(j*(FN+1)+i)*3+1],
                   farC[(j*(FN+1)+i)*3+2]);
    }
    farRow=jEnd+1;
    if(farRow>FN){farPhase=2;farRow=0;}
    return false;
  }
  cur=&farBuildVerts;
  int fjEnd=std::min(FN-1,farRow+7);
  {MatScope mat(0.93f,0.0f);
  double step=FS/FN;
  auto nAt=[&](int i,int j){
    int i0=std::max(i-1,0),i1=std::min(i+1,FN);
    int j0=std::max(j-1,0),j1=std::min(j+1,FN);
    double sx=(farH[j*(FN+1)+i1]-farH[j*(FN+1)+i0])/((i1-i0)*step);
    double sz=(farH[j1*(FN+1)+i]-farH[j0*(FN+1)+i])/((j1-j0)*step);
    return vnorm(Vec3{(float)-sx,1.0f,(float)-sz});};
  for(int j=farRow;j<=fjEnd;j++)for(int i=0;i<FN;i++){
    double xa=fcx-FS/2+FS*i/FN,xb=fcx-FS/2+FS*(i+1)/FN;
    double za=fcz-FS/2+FS*j/FN,zb=fcz-FS/2+FS*(j+1)/FN;
    int a=j*(FN+1)+i,b2=a+1,c2=a+FN+1,d2=c2+1;
    triCN({(float)xa,(float)(farH[a]-4),(float)za},
          farC[a*3],farC[a*3+1],farC[a*3+2],nAt(i,j),
          {(float)xb,(float)(farH[b2]-4),(float)za},
          farC[b2*3],farC[b2*3+1],farC[b2*3+2],nAt(i+1,j),
          {(float)xa,(float)(farH[c2]-4),(float)zb},
          farC[c2*3],farC[c2*3+1],farC[c2*3+2],nAt(i,j+1));
    triCN({(float)xb,(float)(farH[b2]-4),(float)za},
          farC[b2*3],farC[b2*3+1],farC[b2*3+2],nAt(i+1,j),
          {(float)xb,(float)(farH[d2]-4),(float)zb},
          farC[d2*3],farC[d2*3+1],farC[d2*3+2],nAt(i+1,j+1),
          {(float)xa,(float)(farH[c2]-4),(float)zb},
          farC[c2*3],farC[c2*3+1],farC[c2*3+2],nAt(i,j+1));
  }}
  farRow=fjEnd+1;
  if(farRow<FN){cur=&worldVerts;return false;}
  float r=winterOn()?0.72f:0.10f,g=winterOn()?0.82f:0.38f,
        b=winterOn()?0.94f:0.68f;dayTint(r,g,b);
  quad({(float)(fcx-FS/2),(float)WATER_Y,(float)(fcz-FS/2)},
       {(float)(fcx+FS/2),(float)WATER_Y,(float)(fcz-FS/2)},
       {(float)(fcx+FS/2),(float)WATER_Y,(float)(fcz+FS/2)},
       {(float)(fcx-FS/2),(float)WATER_Y,(float)(fcz+FS/2)},
       r,g,b,0.86f);
  cur=&worldVerts;
  farVerts.swap(farBuildVerts);
  farValid=true;farCx=farPendCx;farCz=farPendCz;farGpu.dirty=true;
  farBuilding=false;
  return true;
}
// Zeitgeschnittenes Chunk-Streaming: Pro Frame nur wenige Bau-
// Scheiben (adaptives Budget nach echter Frame-Zeit: laeuft das
// Spiel schon langsam, wird das Budget auf 1-2 Scheiben gesenkt,
// statt den Frame noch laenger zu machen). Ziel-Mittelpunkt schaut
// in Flugrichtung voraus (Prefetch bis 6 km), LOD haengt am Tempo
// (sehr schnell = grober + keine Deko, dafuer kein Lag; beim
// Abbremsen wird fein nachgebaut). Alte Welt bleibt sichtbar.
static int chunkWorkLastFrame=0;   // Diagnose/Test
static int chunkBudgetLastFrame=0; // Diagnose/Test
static void updateChunkStreaming(){
  bool eco=rendererId=="directx11-eco"||safeMode;
  if(worldColorsDirty){ // Tageszeit/Welt/Map gewechselt: Farben neu
    for(auto&slot:chunkSlots){slot.valid=false;slot.building=false;}
    farValid=false;farBuilding=false;homeValid=false;
    worldColorsDirty=false;
  }
  worldDirty=false;
  long long pcx=chunkCoord(P.x),pcz=chunkCoord(P.z);
  // Prefetch entlang des echten Flugwegs (nicht nur Nase: im
  // Sturzflug/Looping zeigt die Nase woanders hin als die Bahn),
  // weiter voraus bei Tempo, Ziel aber max. 2 Chunks entfernt,
  // sonst verdraengen sich Slots im 7x7-Cache gegenseitig.
  double lookT=2.0+clampd(P.speed/1400.0,0,1.6);
  double look=P.airborne?std::min(P.speed*lookT,5200.0):0.0;
  double dirx=sin(P.heading),dirz=cos(P.heading);
  double hspd=sqrt(P.vx*P.vx+P.vz*P.vz);
  if(P.airborne&&hspd>20){dirx=P.vx/hspd;dirz=P.vz/hspd;}
  long long dcx=chunkCoord(P.x+dirx*look);
  long long dcz=chunkCoord(P.z+dirz*look);
  if(dcx>pcx+2)dcx=pcx+2;if(dcx<pcx-2)dcx=pcx-2;
  if(dcz>pcz+2)dcz=pcz+2;if(dcz<pcz-2)dcz=pcz-2;
  streamPcx=pcx;streamPcz=pcz;streamDcx=dcx;streamDcz=dcz;
  lastChunkX=pcx;lastChunkZ=pcz;chunkInit=true;
  struct Job{long long cx,cz;int lod,kind;bool deco,done;double prio;
             bool decoOnly;};
  Job jobs[40];int nj=0;
  // Fern-Terrain-Job (weiterbauen oder neu beginnen)
  if(farBuilding&&(farPendCx!=(dcx&~1LL)||farPendCz!=(dcz&~1LL)))
    farBuilding=false; // Ziel veraltet: abbrechen statt fertig bauen
  if(!farValid||farCx!=(dcx&~1LL)||farCz!=(dcz&~1LL)||farBuilding)
    jobs[nj++]={dcx,dcz,2,1,false,false,2.5,false};
  if(llabs(pcx)<=2&&llabs(pcz)<=2&&!homeValid)
    jobs[nj++]={0,0,0,2,false,false,1.5,false};
  for(long long dz=-2;dz<=2;dz++)
  for(long long dx=-2;dx<=2;dx++){
    long long cx=dcx+dx,cz=dcz+dz;
    long long adx=llabs(cx-pcx),adz=llabs(cz-pcz);
    long long cheby=adx>adz?adx:adz;
    int lod=cheby<=1?0:(cheby==2?1:2);
    if(P.speed>650&&cheby==1)lod=1;          // Speed-LOD
    if(P.speed>650&&cheby>=2)lod=2;
    if(P.airborne&&P.speed>1100&&lod<1)lod=1; // Mach: grob reicht
    bool decoWanted=lod==0&&P.speed<380;
    ChunkSlot&slot=chunkSlotFor(cx,cz);
    bool satisfied=slot.valid&&slot.cx==cx&&slot.cz==cz&&
                   slot.lod<=lod&&(!decoWanted||slot.decoBuilt);
    if(satisfied&&!slot.building)continue;
    // Prioritaet: Naehe zur Position in ca. 1,2 s (Flugweg),
    // eigener Chunk zuerst, Deko-Nachbau ganz hinten.
    double predx=(P.x+dirx*std::min(P.speed*1.2,3600.0))/CHUNK_SIZE;
    double predz=(P.z+dirz*std::min(P.speed*1.2,3600.0))/CHUNK_SIZE;
    double prio=sqrt((cx+0.5-predx)*(cx+0.5-predx)+
                     (cz+0.5-predz)*(cz+0.5-predz))+0.30*(double)cheby;
    if(cheby==0)prio-=1.0;
    bool decoOnly=slot.valid&&slot.cx==cx&&slot.cz==cz&&
                  slot.lod<=lod&&decoWanted&&!slot.decoBuilt;
    if(decoOnly)prio+=3.0;
    if(slot.building){
      if(slot.bcx==cx&&slot.bcz==cz&&slot.blod<=lod){
        jobs[nj++]={cx,cz,lod,0,decoWanted,false,prio-0.5,
                    slot.bdecoOnly}; // fertig bauen
        continue;
      }
      // Slot baut etwas anderes: wenn das noch gewuenscht ist,
      // nicht verdraengen; sonst Bau abbrechen (Ziel veraltet).
      long long bdx=llabs(slot.bcx-dcx),bdz=llabs(slot.bcz-dcz);
      if(bdx<=2&&bdz<=2&&!satisfied)continue;
      slot.building=false;
      if(satisfied)continue;
    }
    jobs[nj++]={cx,cz,lod,0,decoWanted,false,prio,decoOnly};
  }
  for(int i=1;i<nj;i++){Job t=jobs[i];int j=i-1; // Insertion-Sort
    while(j>=0&&jobs[j].prio>t.prio){jobs[j+1]=jobs[j];j--;}jobs[j+1]=t;}
  // Adaptives Budget: Scheiben-Deckel UND echte Bauzeit pro Frame
  // (QueryPerformanceCounter). Laeuft das Spiel schon langsam,
  // baut es fast nichts mehr statt den Frame zu verlaengern;
  // laeuft es schnell, wird das Prefetch-Fenster zuegig gefuellt.
  // Mindestens eine Scheibe pro Frame (Fortschritt garantiert).
  int budget;double budgetMs;
  if(gFrameMs>26.0){budget=2;budgetMs=1.0;}
  else if(gFrameMs>20.0){budget=4;budgetMs=1.8;}
  else if(gFrameMs>15.5){budget=eco?4:6;budgetMs=2.6;}
  else{budget=eco?5:(gfxUltra?10:8);budgetMs=eco?2.6:4.2;}
  chunkBudgetLastFrame=budget;
  static LARGE_INTEGER qpcFreq={0};
  if(qpcFreq.QuadPart==0)QueryPerformanceFrequency(&qpcFreq);
  LARGE_INTEGER qpcStart;QueryPerformanceCounter(&qpcStart);
  auto buildMs=[&](){LARGE_INTEGER n;QueryPerformanceCounter(&n);
    return qpcFreq.QuadPart>0?
      (double)(n.QuadPart-qpcStart.QuadPart)*1000.0/qpcFreq.QuadPart:0;};
  int spent=0;
  bool progress=true;
  while(spent<budget&&progress&&(spent==0||buildMs()<budgetMs)){
    progress=false;
    for(int i=0;i<nj&&spent<budget;i++){
      if(jobs[i].done)continue;
      progress=true;spent++;
      if(jobs[i].kind==1){
        if(!farBuilding)beginFarBuild(dcx,dcz,eco);
        if(stepFarBuild(eco))jobs[i].done=true;
      }else if(jobs[i].kind==2){
        homeVerts.clear();cur=&homeVerts;
        buildHomeBase(eco);buildChristmas();cur=&worldVerts;
        homeValid=true;homeGpu.dirty=true;jobs[i].done=true;
        spent=budget; // Heimat-Basis ist ein grosser Job: Frame voll
      }else{
        ChunkSlot&slot=chunkSlotFor(jobs[i].cx,jobs[i].cz);
        if(!slot.building)
          beginChunkBuild(slot,jobs[i].cx,jobs[i].cz,eco,
                          jobs[i].lod,jobs[i].deco,jobs[i].decoOnly);
        if(stepChunkBuild(slot,eco))jobs[i].done=true;
      }
    }
  }
  chunkWorkLastFrame=spent;
}
// Sichtbar = nah am Flugzeug oder im Prefetch-Zielgebiet.
static bool chunkVisible(const ChunkSlot&slot){
  if(!slot.valid)return false;
  long long adx=llabs(slot.cx-streamPcx),adz=llabs(slot.cz-streamPcz);
  long long bdx=llabs(slot.cx-streamDcx),bdz=llabs(slot.cz-streamDcz);
  return (adx<=2&&adz<=2)||(bdx<=2&&bdz<=2);
}
// Rueckgabe: true, wenn die klassische Welt neu gebaut wurde
// (Renderer muss sie dann hochladen). Endlos-Welt streamt selbst.
static bool buildWorld(){
  if(worldMode){updateChunkStreaming();return false;}
  if(worldDirty){buildWorldClassic();return true;}
  return false;
}

// ---------- Flugzeug-Modell (lokal: Nase = -Z) ----------
static Vec3 planePoint(double lx,double ly,double lz){
  // Crash-Verformung (Dellen/Stummel): abgerissene Teile werden
  // zum Stummel gestaucht + haengen runter, Nase eingedrueckt,
  // Fluegel verbogen, Heck verdreht. Wirkt auf jedes Modell.
  if(DMG.nose>1||DMG.wingL>1||DMG.wingR>1||DMG.tail>1){
    double span=ac().span,len=ac().len;
    if(DMG.wingRoff&&lx>span*0.16){
      double ex=lx-span*0.16;lx=span*0.16+ex*0.16;ly-=ex*0.30;}
    if(DMG.wingLoff&&lx<-span*0.16){
      double ex=-lx-span*0.16;lx=-span*0.16-ex*0.16;ly-=ex*0.30;}
    if(DMG.tailOff&&lz>len*0.30){
      double ex=lz-len*0.30;lz=len*0.30+ex*0.22;ly-=ex*0.28;}
    if(lz<-len*0.30){ // Nase eingedrueckt + haengt
      double f=clampd((-lz-len*0.30)/(len*0.22),0,1);
      lz+=DMG.nose*0.0011*len*f;ly-=DMG.nose*0.012*f;}
    double wingDmg=lx>0?DMG.wingR:DMG.wingL;
    ly-=wingDmg*0.0022*fabs(lx);            // Fluegel biegt runter
    lz+=wingDmg*0.0011*lx;                  // Fluegel verdreht (Twist)
    if(lz>0)lx+=DMG.tail*0.0016*lz;         // Heck verdreht sich
    // Dellen/Knautschzonen: lokale Eindruecke an festen Stellen
    // pro Zone (deterministisch, kein Flackern), Tiefe aus Schaden.
    // Rumpf wird zur Mitte eingedrueckt, Oberflaeche wellig.
    {
      double dmgAll=std::max(DMG.nose,std::max(DMG.tail,DMG.engine));
      if(dmgAll>6&&fabs(lx)<span*0.14){
        double dent=0;
        const double centers[4]={-0.34,-0.08,0.16,0.36};
        for(int i=0;i<4;i++){
          double dz=(lz/len-centers[i])*4.2;
          dent+=exp(-dz*dz)*(0.45+0.55*((i*37)%3)/2.0);
        }
        double inward=clampd(dmgAll/100.0,0,1)*1.15*dent;
        lx-= (lx>0?1:-1)*inward*fabs(lx)/(span*0.14+1);
        ly-=inward*0.55*(ly>0?1:-0.4);
        ly+=sin(lz*1.7+lx*2.3)*0.10*clampd(dmgAll/100.0,0,1);
      }
      // Fluegel-Dellen: Beulen entlang der Spannweite
      if(wingDmg>8&&fabs(lx)>span*0.10){
        double w=clampd(wingDmg/100.0,0,1);
        ly+=sin(fabs(lx)*0.85+(lx>0?0:2.1))*0.34*w;
        lz+=cos(fabs(lx)*0.62)*0.22*w;
      }
      // Ausgefranste Abrisskanten statt glattem Stummel
      if((DMG.wingLoff&&lx<-span*0.15)||(DMG.wingRoff&&lx>span*0.15))
        ly+=sin(lz*3.1+ly*2.0)*0.30;
      if(DMG.tailOff&&lz>len*0.29)lx+=sin(ly*2.6+lz*1.8)*0.26;
    }
  }
  // Lokal: Nase = -Z, rechter Fluegel = +X, oben = +Y.
  // Welt: Flugrichtung f=(sin h, cos h) in XZ, rechts r=(-cos h, sin h).
  // FRUEHER stand hier P-(x2*ch-z1*sh, ..., x2*sh+z1*ch): das spiegelt
  // die Nase in X - bei Kurs Ost zeigte das Modell nach West und beim
  // Kurven drehte es optisch GEGEN die Flugrichtung (Manuels Bug).
  // Jetzt echte Drehung: Nase zeigt exakt in Flugrichtung.
  double ps=planeScale()*ac().scale;lx*=ps;ly*=ps;lz*=ps;
  if(attitudeMode!=0){ // volle Kontrolle: echte 3D-Lage, kein Euler
    double wx=lx*basisR[0]+ly*basisU[0]-lz*basisF[0];
    double wy=lx*basisR[1]+ly*basisU[1]-lz*basisF[1];
    double wz=lx*basisR[2]+ly*basisU[2]-lz*basisF[2];
    return{(float)(P.x+wx),(float)(P.y+wy),(float)(P.z+wz)};}
  double cp=cos(P.pitch),sp=sin(P.pitch),cr=cos(P.roll),sr=sin(P.roll);
  double y1=ly*cp-lz*sp, z1=ly*sp+lz*cp;          // Pitch: Nase hoch = +pitch
  double x2=lx*cr-y1*sr, y2=lx*sr+y1*cr;          // Roll: + = links banken
  double fx=sin(P.heading),fz=cos(P.heading);     // vorwaerts
  double rx=-fz,rz=fx;                            // rechts
  double wx=x2*rx+(-z1)*fx;
  double wz=x2*rz+(-z1)*fz;
  return{(float)(P.x+wx),(float)(P.y+y2),(float)(P.z+wz)};
}
// Lokale Normale -> Welt (gleiche Drehung wie planePoint, ohne
// Verschiebung/Skalierung): glatte Rumpf-/Zylinder-Normalen drehen
// exakt mit dem Flugzeug, auch in voller Kontrolle (Quaternion).
static Vec3 planeNormal(double lx,double ly,double lz){
  double wx,wy,wz;
  if(attitudeMode!=0){
    wx=lx*basisR[0]+ly*basisU[0]-lz*basisF[0];
    wy=lx*basisR[1]+ly*basisU[1]-lz*basisF[1];
    wz=lx*basisR[2]+ly*basisU[2]-lz*basisF[2];
  }else{
    double cp=cos(P.pitch),sp=sin(P.pitch),cr=cos(P.roll),sr=sin(P.roll);
    double y1=ly*cp-lz*sp, z1=ly*sp+lz*cp;
    double x2=lx*cr-y1*sr, y2=lx*sr+y1*cr;
    double fx=sin(P.heading),fz=cos(P.heading);
    double rx=-fz,rz=fx;
    wx=x2*rx+(-z1)*fx; wy=y2; wz=x2*rz+(-z1)*fz;
  }
  double l=sqrt(wx*wx+wy*wy+wz*wz);if(l<1e-9)l=1;
  return{(float)(wx/l),(float)(wy/l),(float)(wz/l)};
}
// Animations-Zustaende fuer die Modellbauer
static double pBoxLift=0;   // Fahrwerk faehrt in den Rumpf (y-Offset)
static double wingFlex=0;   // Fluegel biegt sich unter Last nach oben
// Material aus der Modellfarbe: Glas (dunkelblau) glatt+spiegelnd,
// Reifen/Schwarz matt, Grau-Metall halbmetallisch, sonst Lack.
// Dadurch bekommen alle 92 Flugzeuge PBR-Material ohne dass jeder
// Modellbauer einzeln angefasst werden muss.
static void planeMat(float r,float g,float b,float al,
                     float&rough,float&metal){
  float mx=std::max(r,std::max(g,b));
  float mn=std::min(r,std::min(g,b));
  if(al>1.5f){rough=1;metal=0;return;}            // Lichter: unbeleuchtet
  if(b>r*1.7f&&r<0.28f){rough=0.07f;metal=0.15f;return;} // Cockpit-Glas
  if(mx<0.15f){rough=0.95f;metal=0;return;}       // Reifen/Gummi
  if(modGold&&r>0.8f&&g>0.55f&&b<0.4f){rough=0.24f;metal=0.9f;return;}
  if(mx-mn<0.14f&&mx>0.45f&&mx<0.88f){rough=0.32f;metal=0.55f;return;}
  rough=0.36f;metal=0.18f;                        // Flugzeug-Lack
}
static void pTint(float&r,float&g,float&b,float al,double mx,double mz){
  if(al<=1.5f&&P.damage>4){ // Russ/Schrammen an Schadenszonen
    double zone=DMG.engine*0.55;
    if(mz<-ac().len*0.22)zone=std::max(zone,DMG.nose);
    if(mz>ac().len*0.22)zone=std::max(zone,DMG.tail);
    if(fabs(mx)>ac().span*0.14)
      zone=std::max(zone,mx>0?DMG.wingR:DMG.wingL);
    double sc=clampd(zone/100.0,0,1)*0.72;
    r=(float)(r*(1-sc)+0.07*sc);g=(float)(g*(1-sc)+0.06*sc);
    b=(float)(b*(1-sc)+0.06*sc);
    if(DMG.fire>0.1&&fabs(mx)<ac().span*0.24&&mz<0){
      r=(float)std::min(1.0,r+DMG.fire*0.35);g+=(float)(DMG.fire*0.10);}
  }
  dayTint(r,g,b,al>1.5f);
}
static void pQuad(double ax,double ay,double az,double bx,double by,double bz,
                  double cx,double cy,double cz,double dx,double dy,double dz,
                  float r,float g,float b,float al=1){
  float rough,metal;planeMat(r,g,b,al,rough,metal);
  pTint(r,g,b,al,(ax+bx+cx+dx)/4,(az+bz+cz+dz)/4);
  MatScope mat(rough,metal);
  quad(planePoint(ax,ay,az),planePoint(bx,by,bz),
       planePoint(cx,cy,cz),planePoint(dx,dy,dz),r,g,b,al);
}
// Wie pQuad, aber mit glatten lokalen Normalen pro Ecke (Rumpf,
// Triebwerk): die Flaeche wird rund statt facettiert beleuchtet.
static void pQuadN(double ax,double ay,double az,double nax,double nay,double naz,
                   double bx,double by,double bz,double nbx,double nby,double nbz,
                   double cx,double cy,double cz,double ncx,double ncy,double ncz,
                   double dx,double dy,double dz,double ndx,double ndy,double ndz,
                   float r,float g,float b,float al=1){
  float rough,metal;planeMat(r,g,b,al,rough,metal);
  pTint(r,g,b,al,(ax+bx+cx+dx)/4,(az+bz+cz+dz)/4);
  MatScope mat(rough,metal);
  quadN(planePoint(ax,ay,az),planeNormal(nax,nay,naz),
        planePoint(bx,by,bz),planeNormal(nbx,nby,nbz),
        planePoint(cx,cy,cz),planeNormal(ncx,ncy,ncz),
        planePoint(dx,dy,dz),planeNormal(ndx,ndy,ndz),r,g,b,al);
}
static void pBox(double x,double y,double z,double sx,double sy,double sz,
                 float r,float g,float b,float al=1){
  y+=pBoxLift;
  double x0=x-sx/2,x1=x+sx/2,y0=y,y1=y+sy,z0=z-sz/2,z1=z+sz/2;
  // Echte Normalen statt eingebackener Seiten-Faktoren
  pQuad(x0,y1,z0,x1,y1,z0,x1,y1,z1,x0,y1,z1,r,g,b,al);
  pQuad(x0,y0,z1,x1,y0,z1,x1,y0,z0,x0,y0,z0,r,g,b,al);
  pQuad(x0,y0,z1,x1,y0,z1,x1,y1,z1,x0,y1,z1,r,g,b,al);
  pQuad(x1,y0,z0,x0,y0,z0,x0,y1,z0,x1,y1,z0,r,g,b,al);
  pQuad(x1,y0,z1,x1,y0,z0,x1,y1,z0,x1,y1,z1,r,g,b,al);
  pQuad(x0,y0,z0,x0,y0,z1,x0,y1,z1,x0,y1,z0,r,g,b,al);
}
// Zylinder entlang Z (Triebwerk): 24 Segmente + glatte Normalen,
// Einlass-Lippe (Metallring), dunkler Einlass mit Fan, Auslass-Konus.
static void pCyl(double cx,double cy,double z0,double z1,double rad,
                 float r,float g,float b){
  const int NS=24;
  for(int s2=0;s2<NS;s2++){
    double a0=2*PI*s2/NS,a1=2*PI*(s2+1)/NS;
    // nur noch dezente Bauch-AO, Licht macht der Shader
    float sh=0.93f+0.07f*(float)std::max(0.0,cos((a0+a1)/2));
    pQuadN(cx+rad*sin(a0),cy+rad*cos(a0),z0,sin(a0),cos(a0),0,
           cx+rad*sin(a1),cy+rad*cos(a1),z0,sin(a1),cos(a1),0,
           cx+rad*sin(a1),cy+rad*cos(a1),z1,sin(a1),cos(a1),0,
           cx+rad*sin(a0),cy+rad*cos(a0),z1,sin(a0),cos(a0),0,
           r*sh,g*sh,b*sh);
    // Einlass-Lippe: kurzer, leicht groesserer Metallring vorne
    double lr=rad*1.045;
    pQuadN(cx+lr*sin(a0),cy+lr*cos(a0),z0-0.34,sin(a0),cos(a0),-0.35,
           cx+lr*sin(a1),cy+lr*cos(a1),z0-0.34,sin(a1),cos(a1),-0.35,
           cx+rad*sin(a1),cy+rad*cos(a1),z0+0.10,sin(a1),cos(a1),0,
           cx+rad*sin(a0),cy+rad*cos(a0),z0+0.10,sin(a0),cos(a0),0,
           0.72f,0.75f,0.80f);
    // Auslass: dunkler Konus hinten (verjuengt sich)
    pQuadN(cx+rad*0.92*sin(a0),cy+rad*0.92*cos(a0),z1,sin(a0),cos(a0),0.3,
           cx+rad*0.92*sin(a1),cy+rad*0.92*cos(a1),z1,sin(a1),cos(a1),0.3,
           cx+rad*0.62*sin(a1),cy+rad*0.62*cos(a1),z1+0.85,sin(a1),cos(a1),0.3,
           cx+rad*0.62*sin(a0),cy+rad*0.62*cos(a0),z1+0.85,sin(a0),cos(a0),0.3,
           0.30f,0.31f,0.34f);
  }
  // Einlass (dunkel) + Fan-Nabe, Normale zeigt nach vorne
  for(int s2=0;s2<NS;s2++){
    double a0=2*PI*s2/NS,a1=2*PI*(s2+1)/NS;
    MatScope mat(0.55f,0.35f);
    float dr=0.05f,dg=0.06f,db=0.09f;dayTint(dr,dg,db);
    triN(planePoint(cx,cy,z0+0.05),planeNormal(0,0,-1),
         planePoint(cx+rad*0.96*sin(a1),cy+rad*0.96*cos(a1),z0+0.05),
         planeNormal(0,0,-1),
         planePoint(cx+rad*0.96*sin(a0),cy+rad*0.96*cos(a0),z0+0.05),
         planeNormal(0,0,-1),dr,dg,db);
  }
  pBox(cx,cy-0.35,z0-0.4,0.7,0.7,0.8,0.75f,0.78f,0.82f);
  // Drehende Fan-Schaufeln im Einlass (Tempo folgt dem Triebwerk)
  double fang=simT*(4+P.engine*46);
  for(int k=0;k<9;k++){
    double a=fang+k*2*PI/9;
    pQuad(cx+rad*0.16*sin(a),cy+rad*0.16*cos(a),z0-0.12,
          cx+rad*0.30*sin(a+0.5),cy+rad*0.30*cos(a+0.5),z0-0.12,
          cx+rad*0.88*sin(a+0.85),cy+rad*0.88*cos(a+0.85),z0-0.12,
          cx+rad*0.88*sin(a+0.35),cy+rad*0.88*cos(a+0.35),z0-0.12,
          0.62f,0.66f,0.72f);
  }
}
// Bodenschatten (wird mit Hoehe blasser) - hilft beim Landen
static void buildShadow(){
  // Silhouetten-Schatten statt Rechteck: Rumpf (gestreckte
  // Ellipse aus Streifen) + Tragflaechen + Leitwerk, in drei
  // weichen Schichten (Kern dunkel, Penumbra groesser + blasser).
  // Versatz folgt der Sonne (abends lang, mittags kurz), Hoehe
  // macht ihn groesser + blasser, nachts nur Mondlicht-Rest.
  // Jede Ecke tastet die echte Gelaende-/Wasserhoehe ab, der
  // Schatten legt sich also ueber Hang und Wellen.
  double g=(onRunway(P.x,P.z)||onApron(P.x,P.z))?0:
           std::max(terrainH(P.x,P.z),waterY(P.x,P.z));
  double agl=P.y-g;
  if(agl>=460)return;
  Vec3 sd=sunDirection();
  double sunH=std::max(0.12,(double)sd.y);
  double off=clampd(agl*0.85/sunH,0,280);
  double shX=P.x-sd.x/sunH*agl*0.85,shZ=P.z-sd.z/sunH*agl*0.85;
  double shLen=sqrt((shX-P.x)*(shX-P.x)+(shZ-P.z)*(shZ-P.z));
  if(shLen>off&&shLen>0.01){
    shX=P.x+(shX-P.x)*off/shLen;shZ=P.z+(shZ-P.z)*off/shLen;}
  float aBase=(float)(clampd(0.42-agl/1250,0.03,0.42)
                  *(dayMode==2?0.22:dayMode==1?0.78:1.0));
  double fx=sin(P.heading),fz=cos(P.heading),rx2=-fz,rz2=fx;
  double grow=1.0+clampd(agl,0,460)*0.0018; // Penumbra waechst
  double hl=ac().len*ac().scale*0.48, hw=ac().span*ac().scale*0.48;
  auto shPt=[&](double f,double r){
    double wx=shX+fx*f+rx2*r, wz=shZ+fz*f+rz2*r;
    double wy=(onRunway(wx,wz)||onApron(wx,wz))?0.35:
      std::max(terrainH(wx,wz),waterY(wx,wz))+0.35;
    return Vec3{(float)wx,(float)wy,(float)wz};};
  for(int layer=2;layer>=0;layer--){
    double sc=grow*(1.0+layer*0.16);
    float a=aBase*(layer==0?1.0f:layer==1?0.42f:0.20f);
    if(a<0.008f)continue;
    // Rumpf: 7 Streifen, Breite folgt der Ellipsen-Form
    const int SEG=11;
    for(int k=0;k<SEG;k++){
      double f0=-hl*sc+2*hl*sc*k/SEG, f1=-hl*sc+2*hl*sc*(k+1)/SEG;
      double w0=hw*0.16*sc*sqrt(std::max(0.0,1.0-(f0/(hl*sc))*(f0/(hl*sc))));
      double w1=hw*0.16*sc*sqrt(std::max(0.0,1.0-(f1/(hl*sc))*(f1/(hl*sc))));
      quad(shPt(f0,-w0),shPt(f0,w0),shPt(f1,w1),shPt(f1,-w1),0,0,0,a);
    }
    if(isHeli()){
      // Rotor-Scheibe als Schatten (Kreis aus Streifen)
      for(int k=0;k<SEG;k++){
        double f0=-hw*sc+2*hw*sc*k/SEG, f1=-hw*sc+2*hw*sc*(k+1)/SEG;
        double w0=hw*sc*sqrt(std::max(0.0,1.0-(f0/(hw*sc))*(f0/(hw*sc))));
        double w1=hw*sc*sqrt(std::max(0.0,1.0-(f1/(hw*sc))*(f1/(hw*sc))));
        quad(shPt(f0,-w0),shPt(f0,w0),shPt(f1,w1),shPt(f1,-w1),0,0,0,a*0.55f);
      }
    }else{
      // Tragflaeche (leicht gepfeilt) + Hoehenleitwerk
      double wf=hl*0.10*sc, wb=hl*0.34*sc;
      quad(shPt(wf,-hw*0.16*sc),shPt(wf+hl*0.22*sc,-hw*sc),
           shPt(wb+hl*0.22*sc,-hw*sc),shPt(wb,-hw*0.16*sc),0,0,0,a);
      quad(shPt(wf,hw*0.16*sc),shPt(wb,hw*0.16*sc),
           shPt(wb+hl*0.22*sc,hw*sc),shPt(wf+hl*0.22*sc,hw*sc),0,0,0,a);
      double tf=hl*0.72*sc, tb=hl*0.98*sc;
      quad(shPt(tf,-hw*0.05*sc),shPt(tf+hl*0.10*sc,-hw*0.36*sc),
           shPt(tb,-hw*0.36*sc),shPt(tb,-hw*0.05*sc),0,0,0,a);
      quad(shPt(tf,hw*0.05*sc),shPt(tb,hw*0.05*sc),
           shPt(tb,hw*0.36*sc),shPt(tf+hl*0.10*sc,hw*0.36*sc),0,0,0,a);
    }
  }
}
static void accentCol(float&r,float&g,float&b);
// Steuerflaechen bewegen sich mit den geglaetteten Eingaben:
// A = linkes Querruder hoch / rechtes runter, S = Hoehenruder hoch,
// Q = Seitenruder nach links. So sieht man die Steuerung am Modell.
static void ctrlAilerons(double x0,double x1,double y,double z0,double z1){
  for(int sd=-1;sd<=1;sd+=2){
    double dy=-sd*inR*0.72;
    pQuad(sd*x0,y,z0,sd*x1,y+wingFlex*0.7,z0,
          sd*x1,y+wingFlex*0.7+dy,z1,sd*x0,y+dy,z1,0.80f,0.83f,0.88f);
    pQuad(sd*x0,y-0.22,z1,sd*x1,y+wingFlex*0.7-0.22+dy,z1,
          sd*x1,y+wingFlex*0.7+dy,z1,sd*x0,y+dy,z1,0.62f,0.65f,0.70f);
  }
}
static void ctrlElevator(double halfSpan,double y,double z0,double z1){
  double dy=inP*0.72;
  for(int sd=-1;sd<=1;sd+=2)
    pQuad(sd*0.4,y,z0,sd*halfSpan,y+0.25,z0,
          sd*halfSpan,y+0.25+dy,z1,sd*0.4,y+dy,z1,0.80f,0.83f,0.88f);
}
static void ctrlRudder(double y0,double y1,double z0,double z1){
  double dx=-inY*0.62;
  pQuad(-0.16,y0,z0,0.16,y0,z0,0.16+dx,y1,z1,-0.16+dx,y1,z1,
        0.78f,0.81f,0.86f);
  pQuad(-0.16+dx,y0+0.4,z1,0.16+dx,y0+0.4,z1,0.16+dx,y1,z1,-0.16+dx,y1,z1,
        0.66f,0.69f,0.74f);
}
struct FuseSec{double z,rad,y;};
static void pFuselage(const FuseSec*secs,int n,float br,float bg,float bb);
static void buildAirliner(){
  cur=&planeVerts; // clear + Cockpit-Check macht buildPlane()
  // Akzent-Prioritaet: Gold > 808-Blau > Rot > Neon > Standard
  float accentR,accentG,accentB;accentCol(accentR,accentG,accentB);
  // Rumpf: glatte Sektionen mit echten Normalen (pFuselage)
  FuseSec secs[]={{-22.5,0.25,-0.4},{-21,1.35,-0.25},{-18,2.05,0},{-13,2.25,0},
              {10,2.25,0},{15,1.95,0.45},{19,1.25,1.15},{21.5,0.45,1.8}};
  pFuselage(secs,8,0.96f,0.97f,0.99f);
  // Cockpit-Fenster + Fensterband + Zierstreifen
  pQuad(-1.55,0.75,-19.6,1.55,0.75,-19.6,1.15,1.65,-17.2,-1.15,1.65,-17.2,
        0.07f,0.16f,0.32f);
  for(int s=-1;s<=1;s+=2){
    pQuad(s*2.27,-0.75,-14,s*2.27,-0.75,12,s*2.27,-0.05,12,s*2.27,-0.05,-14,
          accentR,accentG,accentB);
    for(double z=-13;z<11.5;z+=2.1)
      pQuad(s*2.28,0.55,z,s*2.28,0.55,z+1.15,s*2.28,1.25,z+1.15,s*2.28,1.25,z,
            0.10f,0.22f,0.42f);
    // Tueren
    pQuad(s*2.28,-1.5,-15.4,s*2.28,-1.5,-13.9,s*2.28,1.3,-13.9,s*2.28,1.3,-15.4,
          0.86f,0.88f,0.92f);
    pQuad(s*2.28,-1.5,11.6,s*2.28,-1.5,13.1,s*2.28,1.3,13.1,s*2.28,1.3,11.6,
          0.86f,0.88f,0.92f);
  }
  // Tragflaechen (verjuengt, leichte V-Stellung) + Winglets + Klappen
  for(int s=-1;s<=1;s+=2){
    double rx=s*1.6,tx=s*19.5,ry=-1.35,ty=-0.05+wingFlex;
    pQuad(rx,ry,-3.2,tx,ty,-0.2,tx,ty,3.4,rx,ry,4.2,0.90f,0.92f,0.95f);      // oben
    pQuad(rx,ry-0.5,4.2,tx,ty-0.42,3.4,tx,ty-0.42,-0.2,rx,ry-0.5,-3.2,
          0.68f,0.70f,0.74f);                                                // unten
    pQuad(rx,ry,-3.2,tx,ty,-0.2,tx,ty-0.42,-0.2,rx,ry-0.5,-3.2,
          0.78f,0.80f,0.84f);                                                // Vorderkante
    pQuad(tx,ty-0.42,-0.2,tx,ty+2.6,1.6,tx,ty+2.6,3.2,tx,ty,3.4,
          accentR,accentG,accentB);                                          // Winglet
    if(P.flapAnim>0.03){double fd=(1-P.flapAnim)*0.55;
      pQuad(s*3,ry-0.95+fd,4.3,s*16,ty-0.95+fd,3.6,s*16,ty-0.55+fd,3.45,
            s*3,ry-0.55+fd,4.15,0.72f,0.74f,0.78f);}
    // Triebwerk + Pylon
    pBox(s*8.4,-1.9,-1.2,0.55,1.5,3.4,0.8f,0.82f,0.86f);
    pCyl(s*8.4,-3.1,-5.2,1.6,1.55,0.88f,0.90f,0.93f);
    pBox(s*8.4,-4.75,-4.6,2.2,0.28,2.6,accentR,accentG,accentB);
  }
  // Leitwerk
  pQuad(-0.28,1.4,15.5,0.28,1.4,15.5,0.28,8.6,19.6,-0.28,8.6,19.6,
        accentR,accentG,accentB);
  pQuad(-0.28,8.6,19.6,0.28,8.6,19.6,0.28,1.6,21.3,-0.28,1.6,21.3,
        accentR*0.8f,accentG*0.8f,accentB*0.8f);
  for(int s=-1;s<=1;s+=2)
    pQuad(s*0.6,1.55,16.8,s*7.2,2.15,18.6,s*7.2,2.15,20.6,s*0.6,1.55,20.4,
          0.90f,0.92f,0.95f);
  ctrlAilerons(9,18.6,-0.55,3.55,4.75);
  ctrlElevator(6.8,1.85,20.2,21.4);
  ctrlRudder(2.2,8.2,19.9,21.5);
  // Fahrwerk mit Raedern (faehrt sichtbar ein/aus)
  if(P.gearAnim>0.04){pBoxLift=(1-P.gearAnim)*4.4;
    pBox(0,-4.6,-15,0.45,2.5,0.45,0.55f,0.57f,0.6f);
    pBox(0,-5.15,-15,0.85,1.15,1.15,0.08f,0.08f,0.09f);
    for(int s=-1;s<=1;s+=2){
      pBox(s*3.6,-4.6,1.8,0.55,2.6,0.55,0.55f,0.57f,0.6f);
      pBox(s*3.6,-5.3,0.9,1.05,1.45,1.45,0.08f,0.08f,0.09f);
      pBox(s*3.6,-5.3,2.8,1.05,1.45,1.45,0.08f,0.08f,0.09f);
    }
    pBoxLift=0;
  }
  // Navigationslichter: links (-X) rot, rechts (+X) gruen, Beacon blinkt
  pBox(-19.7,-0.35,1.2,0.7,0.7,0.7,1,0.12f,0.12f,2);
  pBox(19.7,-0.35,1.2,0.7,0.7,0.7,0.15f,1,0.3f,2);
  if(fmod(simT,1.1)<0.14)pBox(0,2.25,0,0.8,0.6,0.8,1,0.15f,0.15f,2);
  {double st=fmod(simT,1.4);
   if(st<0.05||(st>0.13&&st<0.18)){ // Doppel-Strobe weiss
     pBox(-19.7,-0.1+wingFlex,3.2,0.85,0.85,0.85,1,1,1,2);
     pBox(19.7,-0.1+wingFlex,3.2,0.85,0.85,0.85,1,1,1,2);}}
  if(dayMode==2){ // Landelichter-Kegel-Andeutung an den Fluegelwurzeln
    pQuad(-2.4,-1.6,-3.4,-2.4,-0.6,-3.4,-2.4,-0.6,-3.0,-2.4,-1.6,-3.0,1,0.97f,0.8f,2);
    pQuad(2.4,-1.6,-3.4,2.4,-0.6,-3.4,2.4,-0.6,-3.0,2.4,-1.6,-3.0,1,0.97f,0.8f,2);
  }
  // Kondensstreifen nur in kalter Hoehenluft (Band + Schub)
  if(contrailAlpha(0.40f)>0.01f){
    float a=contrailAlpha(0.40f);
    for(int s=-1;s<=1;s+=2)
      pQuad(s*8.4-1.1,-3.1,2,s*8.4+1.1,-3.1,2,s*8.4+3.4,-2.2,95,s*8.4-3.4,-2.2,95,
            1,1,1,a);
  }
  buildShadow();
}


// ---------- Weitere Flugzeug-Modelle (lokal: Nase = -Z) ----------
// Gemeinsamer Rumpf: Catmull-Rom-unterteilte Sektionen (Nase/Heck
// fliessen rund statt kantig), 28 Segmente, glatte Normalen aus der
// Rotationsflaeche (inkl. Radius-Steigung) - Specular laeuft als
// durchgehender Lichtstreifen ueber den Rumpf wie bei echtem Lack.
static void pFuselage(const FuseSec*secs,int n,float br,float bg,float bb){
  if(n<2)return;
  const int NS=28;
  const int SUB=(rendererId=="directx11-eco"||safeMode)?2:3;
  auto sample=[&](double t,double&z,double&rad,double&y){
    // t in [0,n-1], Catmull-Rom ueber rad/y, z linear
    int k=(int)floor(t);if(k>n-2)k=n-2;if(k<0)k=0;
    double f=t-k;
    const FuseSec&s0=secs[std::max(k-1,0)];
    const FuseSec&s1=secs[k];
    const FuseSec&s2=secs[k+1];
    const FuseSec&s3=secs[std::min(k+2,n-1)];
    auto cr=[&](double p0,double p1,double p2,double p3){
      double f2=f*f,f3=f2*f;
      return 0.5*((2*p1)+(-p0+p2)*f+(2*p0-5*p1+4*p2-p3)*f2
                  +(-p0+3*p1-3*p2+p3)*f3);};
    z=lerpd(s1.z,s2.z,f);
    rad=std::max(0.04,cr(s0.rad,s1.rad,s2.rad,s3.rad));
    y=cr(s0.y,s1.y,s2.y,s3.y);
  };
  int rows=(n-1)*SUB;
  for(int row=0;row<rows;row++){
    double t0=(double)row/SUB,t1=(double)(row+1)/SUB;
    double z0,r0,y0,z1,r1,y1;
    sample(t0,z0,r0,y0);sample(t1,z1,r1,y1);
    double drdz=(r1-r0)/std::max(0.001,z1-z0);
    double dydz=(y1-y0)/std::max(0.001,z1-z0);
    for(int s2=0;s2<NS;s2++){
      double a0=2*PI*s2/NS,a1=2*PI*(s2+1)/NS;
      double am=(a0+a1)/2;
      float sh=0.93f+0.07f*(float)std::max(0.0,cos(am)); // dezente Bauch-AO
      float r=br*sh,g=bg*sh,b=bb*sh;
      if(cos(am)<-0.75){r*=0.90f;g*=0.92f;b*=0.95f;} // Bauch leicht dunkler
      // Normale der Rotationsflaeche: radial gekippt um Radius-/
      // Achsen-Steigung, damit Nase/Heck korrekt beleuchtet sind.
      auto nrm=[&](double a,double&nx,double&ny,double&nz){
        nx=sin(a);ny=cos(a);nz=-drdz-dydz*cos(a);
        double l=sqrt(nx*nx+ny*ny+nz*nz);if(l<1e-9)l=1;
        nx/=l;ny/=l;nz/=l;};
      double nax,nay,naz,nbx,nby,nbz;
      nrm(a0,nax,nay,naz);nrm(a1,nbx,nby,nbz);
      pQuadN(r0*sin(a0),y0+r0*cos(a0),z0,nax,nay,naz,
             r0*sin(a1),y0+r0*cos(a1),z0,nbx,nby,nbz,
             r1*sin(a1),y1+r1*cos(a1),z1,nbx,nby,nbz,
             r1*sin(a0),y1+r1*cos(a0),z1,nax,nay,naz,r,g,b);
    }
  }
}
static void navLights(double span,double y,double z){
  pBox(-span,y-0.3,z,0.6,0.6,0.6,1,0.12f,0.12f,2);      // links rot
  pBox(span,y-0.3,z,0.6,0.6,0.6,0.15f,1,0.3f,2);       // rechts gruen
  if(fmod(simT,1.1)<0.14)pBox(0,y+2.4,0,0.7,0.55,0.7,1,0.15f,0.15f,2);
}
static void accentCol(float&r,float&g,float&b){
  if(modGold){r=0.98f;g=0.76f;b=0.18f;return;}
  if(mod808){r=0.05f;g=0.65f;b=1.00f;return;}
  if(modRot){r=0.92f;g=0.14f;b=0.16f;return;}
  if(modNeon){r=0.15f;g=0.95f;b=0.85f;return;}
  // 56 Lackierungen, damit sich die 92 Flugzeuge farblich trennen
  static const float PAL[56][3]={
    {0.10f,0.45f,0.95f},{0.95f,0.45f,0.10f},{0.55f,0.20f,0.85f},
    {0.08f,0.75f,0.55f},{0.85f,0.65f,0.10f},{0.15f,0.70f,0.90f},
    {0.30f,0.85f,0.30f},{0.95f,0.25f,0.45f},{0.70f,0.15f,0.15f},
    {0.95f,0.80f,0.10f},{0.95f,0.20f,0.15f},{0.35f,0.42f,0.30f},
    {0.20f,0.35f,0.75f},{0.16f,0.18f,0.24f},{0.98f,0.55f,0.75f},
    {0.10f,0.60f,0.75f},{0.98f,0.35f,0.08f},{0.12f,0.30f,0.85f},
    {0.45f,0.30f,0.18f},{0.25f,0.65f,0.35f},{0.55f,0.75f,0.20f},
    {0.90f,0.90f,0.92f},{0.65f,0.10f,0.75f},{0.08f,0.50f,0.65f},
    {0.85f,0.25f,0.65f},{0.20f,0.80f,0.85f},{0.75f,0.45f,0.15f},
    {0.30f,0.55f,0.95f},
    {0.95f,0.62f,0.20f},{0.25f,0.90f,0.65f},{0.85f,0.30f,0.85f},
    {0.40f,0.75f,0.95f},{0.98f,0.85f,0.35f},{0.30f,0.45f,0.30f},
    {0.90f,0.45f,0.65f},{0.15f,0.85f,0.45f},{0.65f,0.35f,0.95f},
    {0.95f,0.35f,0.25f},{0.35f,0.65f,0.85f},{0.55f,0.85f,0.25f},
    {0.80f,0.55f,0.35f},{0.25f,0.35f,0.95f},{0.95f,0.75f,0.85f},
    {0.20f,0.70f,0.40f},{0.85f,0.65f,0.95f},{0.45f,0.90f,0.90f},
    {0.98f,0.50f,0.30f},{0.50f,0.30f,0.70f},{0.30f,0.80f,0.55f},
    {0.90f,0.90f,0.40f},{0.60f,0.20f,0.40f},{0.35f,0.50f,0.90f},
    {0.75f,0.85f,0.30f},{0.95f,0.40f,0.75f},{0.20f,0.60f,0.90f},
    {0.88f,0.58f,0.18f}};
  int i=((ac().livery%56)+56)%56;
  r=PAL[i][0];g=PAL[i][1];b=PAL[i][2];
}
static void buildJet(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  FuseSec secs[]={{-16,0.18,0},{-13.5,1.05,0.1},{-8,1.7,0.25},{4,1.85,0.3},
                  {10,1.55,0.55},{13.2,0.85,0.8}};
  pFuselage(secs,6,0.62f,0.66f,0.72f); // Tarn-Grau
  // Cockpit-Kanzel (Tropfenform aus zwei Flaechen)
  pQuad(-0.95,1.15,-11.5,0.95,1.15,-11.5,0.8,2.15,-7.5,-0.8,2.15,-7.5,
        0.10f,0.30f,0.55f);
  pQuad(-0.8,2.15,-7.5,0.8,2.15,-7.5,0.85,1.5,-4.2,-0.85,1.5,-4.2,
        0.10f,0.30f,0.55f);
  pBox(0,1.9,-5.6,0.28,0.5,3.6,0.35f,0.38f,0.44f); // Kanzel-Rahmen
  for(int s2=-1;s2<=1;s2+=2){
    // Delta-Fluegel
    pQuad(s2*1.2,-0.5,-2.5,s2*11,0.15,5.8,s2*11,0.15,7.6,s2*1.4,-0.5,8.6,
          0.55f,0.59f,0.66f);
    pQuad(s2*1.4,-0.95,8.6,s2*11,-0.25,7.6,s2*11,-0.25,5.8,s2*1.2,-0.95,-2.5,
          0.42f,0.46f,0.53f);
    pQuad(s2*11,-0.25,5.8,s2*11,0.15,5.8,s2*11,0.15,7.6,s2*11,-0.25,7.6,
          ar,ag,ab); // Fluegelspitze in Akzentfarbe
    // Canards vorne
    pQuad(s2*1.1,0.7,-9.5,s2*4.6,0.95,-6.8,s2*4.6,0.95,-5.6,s2*1.2,0.7,-6.2,
          0.55f,0.59f,0.66f);
    // Lufteinlauf + Raketen-Attrappen unter dem Fluegel
    pBox(s2*2.1,-1.15,1.5,1.1,1.5,6.5,0.40f,0.44f,0.51f);
    pCyl(s2*6.4,-1.35,1.2,6.4,0.34,0.85f,0.86f,0.88f);
    pBox(s2*6.4,-1.75,5.6,0.12,0.9,1.1,ar,ag,ab);
    // Doppel-Seitenleitwerk
    pQuad(s2*2.0,1.2,7.5,s2*2.35,1.2,7.5,s2*2.35,5.6,11.6,s2*2.0,5.6,11.6,
          ar,ag,ab);
    pQuad(s2*2.0,5.6,11.6,s2*2.35,5.6,11.6,s2*2.35,1.4,13.0,s2*2.0,1.4,13.0,
          ar*0.8f,ag*0.8f,ab*0.8f);
    // Hoehenleitwerk
    pQuad(s2*0.9,0.9,10.2,s2*5.4,1.25,11.8,s2*5.4,1.25,13.2,s2*0.9,0.9,12.8,
          0.55f,0.59f,0.66f);
    // Triebwerks-Duese
    pCyl(s2*0.95,0.55,9.5,13.4,0.82,0.30f,0.32f,0.37f);
  }
  // Nachbrenner-Flamme bei viel Schub (flackert, selbstleuchtend)
  if(P.engine>0.72){
    double len=7+9*(P.engine-0.72)/0.28+sin(simT*47)*1.3;
    for(int s2=-1;s2<=1;s2+=2)for(int k=0;k<4;k++){
      double a=k*PI/2+0.4;
      pQuad(s2*0.95+0.75*sin(a),0.55+0.75*cos(a),13.4,
            s2*0.95+0.75*sin(a+PI/2),0.55+0.75*cos(a+PI/2),13.4,
            s2*0.95,0.55,13.4+len,s2*0.95,0.55,13.4+len,
            1.0f,0.55f,0.15f,2);
      pQuad(s2*0.95+0.4*sin(a),0.55+0.4*cos(a),13.4,
            s2*0.95+0.4*sin(a+PI/2),0.55+0.4*cos(a+PI/2),13.4,
            s2*0.95,0.55,13.4+len*0.55,s2*0.95,0.55,13.4+len*0.55,
            0.45f,0.75f,1.0f,2);
    }
  }
  // Elevons: Querruder + Hoehenruder in einer Flaeche
  for(int sd=-1;sd<=1;sd+=2){
    double dy=inP*0.62-sd*inR*0.62;
    pQuad(sd*4.5,-0.35,8.35,sd*10.7,0.05,7.55,
          sd*10.7,0.05+dy,8.75,sd*4.5,-0.35+dy,9.35,0.48f,0.52f,0.60f);
  }
  {double glow=heatGlowOf(P.speed,P.y);
   if(glow>0.05){float gr=(float)clampd(0.35+glow,0,1),
       gg=(float)(0.16+0.42*glow),gb=(float)(0.05+0.30*glow*glow);
     pBox(0,-0.32,-15.2,0.62,0.62,2.2,gr,gg,gb,2); // gluehende Nase
     for(int s2=-1;s2<=1;s2+=2)
       pQuad(s2*1.2,-0.42,-2.5,s2*11,0.23,5.8,s2*11,0.23,6.7,
             s2*1.2,-0.42,-1.6,gr,gg,gb,2);}} // Vorderkanten
  ctrlRudder(1.8,5.3,12.2,13.3);
  if(P.gearAnim>0.04){pBoxLift=(1-P.gearAnim)*3.6;
    pBox(0,-2.6,-10.5,0.4,1.7,0.4,0.55f,0.57f,0.6f);
    pBox(0,-3.25,-10.5,0.75,0.95,0.95,0.08f,0.08f,0.09f);
    for(int s2=-1;s2<=1;s2+=2){
      pBox(s2*2.6,-2.5,4.5,0.45,1.9,0.45,0.55f,0.57f,0.6f);
      pBox(s2*2.6,-3.3,4.5,0.95,1.25,1.25,0.08f,0.08f,0.09f);
    }
    pBoxLift=0;
  }
  navLights(11.1,0.15,6.6);
  if(contrailAlpha(0.35f)>0.01f){ // Kondensstreifen (Hoehen-Band)
    float a=contrailAlpha(0.35f);
    for(int s2=-1;s2<=1;s2+=2)
      pQuad(s2*11-0.8,0.1,7.6,s2*11+0.8,0.1,7.6,s2*11+2.6,0.9,80,
            s2*11-2.6,0.9,80,1,1,1,a);
  }
  buildShadow();
}
static void buildProp(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  FuseSec secs[]={{-8.2,0.55,0},{-7.4,1.35,0},{-4,1.55,0.15},{3.5,1.5,0.2},
                  {6.5,1.05,0.55},{8.6,0.4,0.95}};
  pFuselage(secs,6,0.97f,0.96f,0.93f);
  // Motorhaube + Kabinenfenster + Zierstreifen
  pBox(0,-0.15,-7.6,2.5,2.2,1.6,ar,ag,ab);
  pQuad(-1.25,0.85,-5.6,1.25,0.85,-5.6,1.05,1.95,-3.4,-1.05,1.95,-3.4,
        0.10f,0.28f,0.48f);
  for(int s2=-1;s2<=1;s2+=2){
    pQuad(s2*1.57,-0.55,-6.5,s2*1.57,-0.55,6.2,s2*1.57,0.05,6.2,
          s2*1.57,0.05,-6.5,ar,ag,ab);
    pQuad(s2*1.58,0.75,-3.2,s2*1.58,0.75,1.6,s2*1.58,1.55,1.6,
          s2*1.58,1.55,-3.2,0.10f,0.28f,0.48f);
    // Hochdecker-Fluegel mit leichter V-Stellung + Streben
    pQuad(s2*0.8,2.05,-3.1,s2*11.5,2.75,-2.6,s2*11.5,2.75,-0.2,
          s2*0.8,2.05,0.1,0.95f,0.94f,0.91f);
    pQuad(s2*0.8,1.8,0.1,s2*11.5,2.52,-0.2,s2*11.5,2.52,-2.6,
          s2*0.8,1.8,-3.1,0.74f,0.73f,0.70f);
    pQuad(s2*1.2,-1.1,-1.4,s2*5.6,1.95,-1.5,s2*5.6,1.95,-1.15,
          s2*1.2,-1.1,-1.15,0.6f,0.62f,0.66f);
    // Festes Fahrwerk mit Radverkleidung
    pBox(s2*2.3,-2.15,0.2,0.42,1.6,0.42,0.55f,0.57f,0.6f);
    pBox(s2*2.3,-2.55,0.2,0.8,1.15,2.0,ar,ag,ab);
  }
  pBox(0,-2.2,-5.8,0.4,1.3,0.4,0.55f,0.57f,0.6f);
  pBox(0,-2.6,-5.8,0.7,0.95,1.5,0.85f,0.86f,0.88f);
  // Leitwerk
  pQuad(-0.16,1.1,6.4,0.16,1.1,6.4,0.16,4.3,8.2,-0.16,4.3,8.2,ar,ag,ab);
  pQuad(-0.16,4.3,8.2,0.16,4.3,8.2,0.16,1.3,8.8,-0.16,1.3,8.8,
        ar*0.8f,ag*0.8f,ab*0.8f);
  for(int s2=-1;s2<=1;s2+=2)
    pQuad(s2*0.3,1.15,6.8,s2*4.2,1.45,7.6,s2*4.2,1.45,8.8,s2*0.3,1.15,8.6,
          0.95f,0.94f,0.91f);
  // Propeller: Spinner + 2 Blaetter, dreht mit dem Motor
  double ang=simT*(5+P.engine*58);
  pBox(0,-0.15,-8.75,0.85,0.85,0.9,0.25f,0.27f,0.32f);
  for(int k=0;k<2;k++){
    double a=ang+k*PI;
    double dx=sin(a),dy=cos(a);
    pQuad(-dy*0.22,0.0-0.15+dx*0.22,-8.85,dy*0.22,-0.15-dx*0.22,-8.85,
          dx*3.1+dy*0.34,-0.15+dy*3.1-dx*0.34,-8.85,
          dx*3.1-dy*0.34,-0.15+dy*3.1+dx*0.34,-8.85,0.16f,0.16f,0.18f);
    pQuad(dx*2.65-dy*0.35,-0.15+dy*2.65+dx*0.35,-8.87,
          dx*2.65+dy*0.35,-0.15+dy*2.65-dx*0.35,-8.87,
          dx*3.1+dy*0.34,-0.15+dy*3.1-dx*0.34,-8.87,
          dx*3.1-dy*0.34,-0.15+dy*3.1+dx*0.34,-8.87,1,0.8f,0.2f);
  }
  if(P.engine>0.12){ // durchscheinende Propeller-Scheibe
    for(int k=0;k<10;k++){
      double a0=2*PI*k/10,a1=2*PI*(k+1)/10;
      float rr=0.8f,gg=0.85f,bb=0.9f;dayTint(rr,gg,bb);
      tri(planePoint(0,-0.15,-8.8),
          planePoint(3.15*sin(a0),-0.15+3.15*cos(a0),-8.8),
          planePoint(3.15*sin(a1),-0.15+3.15*cos(a1),-8.8),
          rr,gg,bb,0.13f);
    }
  }
  ctrlAilerons(5.5,11.2,2.55,-0.25,0.75);
  ctrlElevator(4.0,1.35,8.55,9.45);
  ctrlRudder(1.6,4.1,8.35,9.3);
  navLights(11.6,2.75,-1.4);
  buildShadow();
}
static void buildJumbo(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  FuseSec secs[]={{-27,0.3,-0.5},{-25,1.9,-0.3},{-21,2.9,0},{-15,3.15,0},
                  {13,3.15,0},{19,2.7,0.6},{24,1.7,1.6},{26.5,0.6,2.5}};
  pFuselage(secs,8,0.96f,0.97f,0.99f);
  // Oberdeck-Buckel vorne (Jumbo-Erkennungszeichen)
  pBox(0,2.35,-17.5,4.7,2.1,15,0.96f,0.97f,0.99f);
  pQuad(-1.9,3.1,-24.6,1.9,3.1,-24.6,1.5,4.35,-21.8,-1.5,4.35,-21.8,
        0.07f,0.16f,0.32f);
  pQuad(-2.05,0.9,-23.8,2.05,0.9,-23.8,1.6,2.1,-21.2,-1.6,2.1,-21.2,
        0.07f,0.16f,0.32f);
  for(int s2=-1;s2<=1;s2+=2){
    pQuad(s2*3.18,-1.0,-17,s2*3.18,-1.0,15,s2*3.18,-0.2,15,s2*3.18,-0.2,-17,
          ar,ag,ab);
    for(double z=-16;z<14.5;z+=2.2) // Hauptdeck-Fenster
      pQuad(s2*3.19,0.75,z,s2*3.19,0.75,z+1.2,s2*3.19,1.5,z+1.2,
            s2*3.19,1.5,z,0.10f,0.22f,0.42f);
    for(double z=-22.5;z<-11;z+=2.2) // Oberdeck-Fenster
      pQuad(s2*2.38,3.35,z,s2*2.38,3.35,z+1.1,s2*2.38,4.0,z+1.1,
            s2*2.38,4.0,z,0.10f,0.22f,0.42f);
    // Grosser Fluegel + Winglet
    double rx=s2*2.2,tx=s2*27.5;
    double ty2=-0.1+wingFlex*1.35;
    pQuad(rx,-1.9,-4.5,tx,ty2,0.5,tx,ty2,4.6,rx,-1.9,5.6,0.90f,0.92f,0.95f);
    pQuad(rx,-2.5,5.6,tx,ty2-0.52,4.6,tx,ty2-0.52,0.5,rx,-2.5,-4.5,
          0.68f,0.70f,0.74f);
    pQuad(tx,ty2-0.52,0.5,tx,ty2+3.0,2.6,tx,ty2+3.0,4.4,tx,ty2,4.6,ar,ag,ab);
    if(P.flapAnim>0.03){double fd=(1-P.flapAnim)*0.7;
      pQuad(s2*4,-2.75+fd,5.7,s2*22,-1.45+wingFlex+fd,4.9,
            s2*22,-1.05+wingFlex+fd,4.7,s2*4,-2.35+fd,5.5,0.72f,0.74f,0.78f);}
    // Vier Triebwerke (2 pro Seite)
    const double ex[2]={9.5,18.5};
    for(int e=0;e<2;e++){
      double ey=(e==0?-3.9:-3.15)+wingFlex*(e==0?0.35:0.8),ez=e==0?-3.4:-1.6;
      pBox(s2*ex[e],ey+1.55,ez+2.2,0.6,1.7,3.6,0.8f,0.82f,0.86f);
      pCyl(s2*ex[e],ey,ez-2.6,ez+3.4,1.75,0.88f,0.90f,0.93f);
      pBox(s2*ex[e],ey-1.85,ez-1.8,2.5,0.3,2.8,ar,ag,ab);
    }
  }
  // Leitwerk
  pQuad(-0.35,2.0,19,0.35,2.0,19,0.35,11.5,24.5,-0.35,11.5,24.5,ar,ag,ab);
  pQuad(-0.35,11.5,24.5,0.35,11.5,24.5,0.35,2.6,26.4,-0.35,2.6,26.4,
        ar*0.8f,ag*0.8f,ab*0.8f);
  for(int s2=-1;s2<=1;s2+=2)
    pQuad(s2*0.8,2.2,20.5,s2*10,3.1,23,s2*10,3.1,25.6,s2*0.8,2.2,25.2,
          0.90f,0.92f,0.95f);
  ctrlAilerons(13,26.6,-0.85,4.65,5.95);
  ctrlElevator(9.6,2.55,25.2,26.6);
  ctrlRudder(3.2,11.0,24.9,26.7);
  if(P.gearAnim>0.04){pBoxLift=(1-P.gearAnim)*5.2; // viele Raeder wie beim echten Jumbo
    pBox(0,-5.2,-19,0.5,2.2,0.5,0.55f,0.57f,0.6f);
    pBox(0,-6.05,-19,1.0,1.3,1.3,0.08f,0.08f,0.09f);
    for(int s2=-1;s2<=1;s2+=2)for(int k=0;k<2;k++){
      double gx=s2*(3.2+k*2.6);
      pBox(gx,-5.2,2.2,0.55,2.4,0.55,0.55f,0.57f,0.6f);
      pBox(gx,-6.05,1.1,1.1,1.55,1.55,0.08f,0.08f,0.09f);
      pBox(gx,-6.05,3.4,1.1,1.55,1.55,0.08f,0.08f,0.09f);
    }
    pBoxLift=0;
  }
  navLights(27.7,-0.1+wingFlex*1.35,2.4);
  if(P.airborne&&(P.y>900||P.speed>190)){
    float a=(float)clampd((P.y-700)/1600,0.08,0.4);
    for(int s2=-1;s2<=1;s2+=2)
      pQuad(s2*9.5-1.2,-3.9,0.4,s2*9.5+1.2,-3.9,0.4,s2*9.5+3.6,-2.8,110,
            s2*9.5-3.6,-2.8,110,1,1,1,a);
  }
  buildShadow();
}
static void buildHeli(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  FuseSec secs[]={{-7.2,0.5,-0.2},{-6.2,1.7,0},{-3.5,2.25,0.2},{2.5,2.2,0.3},
                  {5,1.4,0.7},{6.2,0.7,0.95}};
  pFuselage(secs,6,0.94f,0.95f,0.97f);
  // Grosse Glas-Kanzel vorne
  pQuad(-1.55,0.1,-6.6,1.55,0.1,-6.6,1.25,1.9,-4.6,-1.25,1.9,-4.6,
        0.10f,0.32f,0.55f);
  for(int s2=-1;s2<=1;s2+=2){
    pQuad(s2*2.27,-0.7,-4.5,s2*2.27,-0.7,3.6,s2*2.27,0.05,3.6,
          s2*2.27,0.05,-4.5,ar,ag,ab);
    pQuad(s2*2.28,0.7,-3.4,s2*2.28,0.7,1.8,s2*2.28,1.7,1.8,s2*2.28,1.7,-3.4,
          0.10f,0.32f,0.55f);
    // Kufen + Streben
    pBox(s2*2.15,-2.2,-0.6,0.32,0.32,8.6,0.30f,0.32f,0.37f);
    pQuad(s2*1.5,-1.9,-3.4,s2*2.15,-2.05,-3.4,s2*2.15,-2.05,-3.1,
          s2*1.5,-1.9,-3.1,0.5f,0.52f,0.57f);
    pQuad(s2*1.5,-1.9,2.4,s2*2.15,-2.05,2.4,s2*2.15,-2.05,2.7,
          s2*1.5,-1.9,2.7,0.5f,0.52f,0.57f);
    // Auspuff / Turbinen-Verkleidung oben
    pBox(s2*1.15,2.25,1.8,1.15,0.95,3.4,0.45f,0.48f,0.54f);
  }
  // Heckrohr + Leitwerk + Heckrotor
  pCyl(0,0.95,4.5,15.5,0.52,0.88f,0.89f,0.92f);
  pQuad(-0.14,0.9,13.4,0.14,0.9,13.4,0.14,4.0,15.4,-0.14,4.0,15.4,ar,ag,ab);
  pQuad(-0.14,0.9,13.8,0.14,0.9,13.8,0.14,-0.7,15.2,-0.14,-0.7,15.2,
        ar*0.8f,ag*0.8f,ab*0.8f);
  for(int s2=-1;s2<=1;s2+=2)
    pQuad(s2*0.3,1.15,10.5,s2*3.4,1.45,11.4,s2*3.4,1.45,12.6,s2*0.3,1.15,12.2,
          0.90f,0.92f,0.95f);
  double tang=tailRotorAngle; // integriert, folgt Rotor-Drehzahl
  for(int k=0;k<2;k++){
    double a=tang+k*PI,dy=cos(a),dz=sin(a);
    pQuad(0.42,2.1,14.6,0.42,2.1,14.6,0.42,2.1+dy*1.9,14.6+dz*1.9,
          0.42,2.1+dy*1.9,14.6+dz*1.9,0.16f,0.16f,0.18f);
    pQuad(0.30,2.1-dz*0.16,14.6+dy*0.16,0.54,2.1-dz*0.16,14.6+dy*0.16,
          0.54,2.1+dy*1.9-dz*0.16,14.6+dz*1.9+dy*0.16,
          0.30,2.1+dy*1.9-dz*0.16,14.6+dz*1.9+dy*0.16,0.16f,0.16f,0.18f);
  }
  pBox(0.42,1.85,14.35,0.5,0.5,0.5,0.3f,0.32f,0.37f);
  // Hauptrotor: Mast + 2 Blaetter + durchscheinende Scheibe
  pBox(0,2.55,-0.4,0.55,1.15,0.55,0.35f,0.38f,0.44f);
  double rang=rotorAngle; // Shift=Collective hoch -> sichtbar schneller
  for(int k=0;k<2;k++){
    double a=rang+k*PI,dx=sin(a),dz=cos(a);
    double tipY=3.55+(-inP*dz+inR*dx)*1.15; // Rotorscheibe kippt mit
    pQuad(-dz*0.34,3.75,-0.4+dx*0.34,dz*0.34,3.75,-0.4-dx*0.34,
          dx*13+dz*0.34,tipY,-0.4+dz*13-dx*0.34,
          dx*13-dz*0.34,tipY,-0.4+dz*13+dx*0.34,0.18f,0.19f,0.22f);
    pQuad(dx*11.9-dz*0.35,tipY+0.03,-0.4+dz*11.9+dx*0.35,
          dx*11.9+dz*0.35,tipY+0.03,-0.4+dz*11.9-dx*0.35,
          dx*13+dz*0.34,tipY,-0.4+dz*13-dx*0.34,
          dx*13-dz*0.34,tipY,-0.4+dz*13+dx*0.34,1,0.8f,0.2f);
  }
  if(P.rotor01>0.10){ // Rotorscheibe: dichter bei mehr Drehzahl,
    // Coning (Blattspitzen hoch) waechst mit Collective/Auftrieb
    double cone=3.62+clampd(P.collective,0,1)*P.rotor01*0.85;
    float discA=(float)(0.04+0.13*clampd(P.rotor01,0,1.1));
    for(int k=0;k<14;k++){
      double a0=2*PI*k/14,a1=2*PI*(k+1)/14;
      float rr=0.85f,gg=0.9f,bb=0.95f;dayTint(rr,gg,bb);
      tri(planePoint(0,3.62,-0.4),
          planePoint(13.1*sin(a0),cone,-0.4+13.1*cos(a0)),
          planePoint(13.1*sin(a1),cone,-0.4+13.1*cos(a1)),
          rr,gg,bb,discA);
    }
  }
  navLights(2.35,0.2,-1);
  buildShadow();
}

// ---------- Generischer Modellbauer (Archetypen 5-10) ----------
// Aus Laenge/Spannweite/Motoren/Lackierung entsteht je Variante ein
// eigenes Flugzeug: Tiefdecker-Jet, Turboprop, Segler, Wasserflugzeug
// mit Schwimmern, Doppeldecker, Hochdecker/Cargo. Steuerflaechen,
// Fahrwerk-Animation, Fan/Propeller-Drehung und Lichter wie bei den
// handgebauten Modellen.
static void pPropeller(double cx,double cy,double cz,double rad){
  double ang=simT*(5+P.engine*58);
  pBox(cx,cy-0.32,cz-0.35,0.64,0.64,0.7,0.25f,0.27f,0.32f);
  for(int k=0;k<2;k++){
    double a=ang+k*PI,dx=sin(a),dy=cos(a);
    pQuad(cx-dy*0.18,cy+dx*0.18,cz,cx+dy*0.18,cy-dx*0.18,cz,
          cx+dx*rad+dy*0.27,cy+dy*rad-dx*0.27,cz,
          cx+dx*rad-dy*0.27,cy+dy*rad+dx*0.27,cz,0.16f,0.16f,0.18f);
    pQuad(cx+dx*rad*0.85-dy*0.28,cy+dy*rad*0.85+dx*0.28,cz-0.02,
          cx+dx*rad*0.85+dy*0.28,cy+dy*rad*0.85-dx*0.28,cz-0.02,
          cx+dx*rad+dy*0.27,cy+dy*rad-dx*0.27,cz-0.02,
          cx+dx*rad-dy*0.27,cy+dy*rad+dx*0.27,cz-0.02,1,0.8f,0.2f);
  }
  if(P.engine>0.12)for(int k=0;k<10;k++){
    double a0=2*PI*k/10,a1=2*PI*(k+1)/10;
    float rr=0.8f,gg=0.85f,bb=0.9f;dayTint(rr,gg,bb);
    tri(planePoint(cx,cy,cz),
        planePoint(cx+rad*sin(a0),cy+rad*cos(a0),cz),
        planePoint(cx+rad*sin(a1),cy+rad*cos(a1),cz),rr,gg,bb,0.12f);
  }
}
// Balken/Strebe zwischen zwei Punkten (zwei gekreuzte Quads, von
// allen Seiten sichtbar - flache Einzel-Quads verschwinden seitlich).
static void pBeam(double ax,double ay,double az,double bx,double by,double bz,
                  double thick,float r,float g,float b){
  double dx=bx-ax,dy=by-ay,dz=bz-az;
  double len=sqrt(dx*dx+dy*dy+dz*dz);if(len<1e-6)return;
  dx/=len;dy/=len;dz/=len;
  double ux=dy,uy=-dx,uz=0; // senkrecht in der XY-Ebene
  double ul=sqrt(ux*ux+uy*uy);
  if(ul<0.2){ux=1;uy=0;uz=0;ul=1;}
  ux/=ul;uy/=ul;
  double vx=dy*uz-dz*uy,vy=dz*ux-dx*uz,vz=dx*uy-dy*ux;
  double t=thick/2;
  pQuad(ax+ux*t,ay+uy*t,az+uz*t,ax-ux*t,ay-uy*t,az-uz*t,
        bx-ux*t,by-uy*t,bz-uz*t,bx+ux*t,by+uy*t,bz+uz*t,r,g,b);
  pQuad(ax+vx*t,ay+vy*t,az+vz*t,ax-vx*t,ay-vy*t,az-vz*t,
        bx-vx*t,by-vy*t,bz-vz*t,bx+vx*t,by+vy*t,bz+vz*t,
        r*0.82f,g*0.82f,b*0.82f);
}
static void buildGeneric(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  int model=ac().model;
  double L=ac().len,S=ac().span;
  double R=std::max(0.85,ac().bellyH/ac().scale*0.95); // Rumpfradius
  double bottom=-ac().gearH/ac().scale;               // lokaler Boden
  bool highWing=(model==6||model==8||model==10); // Doppeldecker extra unten
  bool glider=(model==7),seaplane=(model==8),biplane=(model==9);
  float bodyR=0.96f,bodyG=0.97f,bodyB=0.99f;
  if(model==10){bodyR=0.82f;bodyG=0.85f;bodyB=0.88f;} // Cargo-Grau
  if(model==9){bodyR=0.98f;bodyG=0.94f;bodyB=0.86f;}  // Doppeldecker-Creme
  FuseSec secs[8]={
    {-L/2,R*0.14,-R*0.18},{-L/2+L*0.07,R*0.62,-R*0.08},
    {-L/2+L*0.20,R*0.95,0},{-L*0.12,R,0},
    {L*0.24,R,0},{L*0.38,R*0.82,R*0.28},
    {L/2-L*0.05,R*0.48,R*0.62},{L/2,R*0.18,R*0.85}};
  pFuselage(secs,8,bodyR,bodyG,bodyB);
  // Cockpit + Fensterband + Zierstreifen
  pQuad(-R*0.72,R*0.34,-L/2+L*0.10,R*0.72,R*0.34,-L/2+L*0.10,
        R*0.55,R*0.82,-L/2+L*0.22,-R*0.55,R*0.82,-L/2+L*0.22,
        0.07f,0.20f,0.40f);
  for(int sd=-1;sd<=1;sd+=2){
    pQuad(sd*(R+0.03),-R*0.34,-L*0.34,sd*(R+0.03),-R*0.34,L*0.30,
          sd*(R+0.03),-R*0.02,L*0.30,sd*(R+0.03),-R*0.02,-L*0.34,ar,ag,ab);
    if(!glider&&!biplane)
      for(double z=-L*0.30;z<L*0.26;z+=L*0.055)
        pQuad(sd*(R+0.04),R*0.28,z,sd*(R+0.04),R*0.28,z+L*0.032,
              sd*(R+0.04),R*0.58,z+L*0.032,sd*(R+0.04),R*0.58,z,
              0.10f,0.24f,0.44f);
  }
  // Tragflaechen
  bool concorde=(model==5&&L>48); // Delta + lange Nase statt Tiefdecker
  double wingY=biplane?-R*0.55:(highWing?R*0.78:
               (glider?R*0.35:(model==5&&ac().engines==1?0:-R*0.42)));
  double rootChord=L*(glider?0.11:(concorde?0.34:0.19));
  double tipChord=rootChord*(glider?0.45:(concorde?0.16:0.58));
  double wingZ=-L*0.06,sweep=L*(concorde?0.22:(model==5?0.10:0.03));
  auto wing=[&](double wy,double chordScale,double spanScale=1.0,
                double zOff=0.0){
    for(int sd=-1;sd<=1;sd+=2){
      double rx=sd*R*0.65,tx=sd*S/2*spanScale;
      double ty=wy+(highWing?-0.25:0.55)+wingFlex*(biplane?0.35:1.0);
      double rz0=wingZ+zOff-rootChord*chordScale/2;
      double rz1=wingZ+zOff+rootChord*chordScale/2;
      double tz0=wingZ+zOff+sweep-tipChord*chordScale/2;
      double tz1=wingZ+zOff+sweep+tipChord*chordScale/2;
      pQuad(rx,wy,rz0,tx,ty,tz0,tx,ty,tz1,rx,wy,rz1,bodyR*0.94f,bodyG*0.94f,bodyB*0.95f);
      pQuad(rx,wy-0.34,rz1,tx,ty-0.30,tz1,tx,ty-0.30,tz0,rx,wy-0.34,rz0,
            bodyR*0.70f,bodyG*0.70f,bodyB*0.72f);
      if(biplane){ // keine Winglets am Doppeldecker: Akzent-Spitze
        pQuad(sd*(fabs(tx)-1.7),ty-0.04,tz0+0.12,tx,ty,tz0,
              tx,ty,tz1,sd*(fabs(tx)-1.7),ty-0.04,tz1-0.12,ar,ag,ab);
      }else // Winglet / Fluegelspitze in Akzentfarbe
        pQuad(tx,ty-0.30,tz0,tx,ty+(glider?1.5:1.9),tz0+tipChord*0.55,
              tx,ty+(glider?1.5:1.9),tz1,tx,ty,tz1,ar,ag,ab);
      if(P.flapAnim>0.03&&!glider&&!biplane){
        double fd=(1-P.flapAnim)*0.5;
        pQuad(sd*R*1.2,wy-0.62+fd,rz1+0.12,sd*S*0.34,wy+wingFlex*0.5-0.62+fd,tz1+0.4,
              sd*S*0.34,wy+wingFlex*0.5-0.30+fd,tz1+0.25,sd*R*1.2,wy-0.30+fd,rz1,
              0.72f,0.74f,0.78f);
      }
    }
  };
  wing(wingY,1.0); // untere Flaeche (Doppeldecker: am Rumpfbauch)
  double upperY=wingY,upperZ=wingZ;
  if(biplane){
    // Obere Flaeche ueber dem Rumpf, leicht nach vorne gestaffelt
    // und etwas laenger - so erkennt man den Doppeldecker sofort.
    upperY=R+1.55;upperZ=wingZ-0.95;
    wing(upperY,0.94,1.06,-0.95);
    float sr2=0.42f,sg2=0.34f,sb2=0.26f; // Holz-Streben
    for(int sd=-1;sd<=1;sd+=2){
      // Cabane: Rumpf-Oberseite -> obere Flaeche (Mitte)
      pBeam(sd*R*0.55,R*0.72,wingZ-1.0,sd*0.60,upperY,upperZ-1.0,
            0.30,sr2,sg2,sb2);
      pBeam(sd*R*0.55,R*0.72,wingZ+1.1,sd*0.60,upperY,upperZ+1.05,
            0.30,sr2,sg2,sb2);
      // N-Streben in zwei Feldern + Diagonalen
      const double bx[2]={S*0.19,S*0.37};
      for(int k=0;k<2;k++){
        double x=sd*bx[k];
        double ly=wingY+0.55*(bx[k]/(S/2)),uy=upperY+0.55*(bx[k]/(S/2));
        pBeam(x,ly,wingZ-1.05,x,uy,upperZ-1.0,0.34,sr2,sg2,sb2);
        pBeam(x,ly,wingZ+1.15,x,uy,upperZ+1.05,0.34,sr2,sg2,sb2);
        pBeam(x,ly,wingZ+1.15,x,uy,upperZ-1.0,0.20,sr2,sg2,sb2);
      }
      // Verspannung: X-Draehte zwischen den Strebenfeldern
      double x1=sd*S*0.19,x2=sd*S*0.37;
      double ly1=wingY+0.21,ly2=wingY+0.41,uy1=upperY+0.21,uy2=upperY+0.41;
      pBeam(x1,ly1,wingZ-1.05,x2,uy2,upperZ-1.0,0.09,0.16f,0.16f,0.18f);
      pBeam(x1,uy1,upperZ-1.0,x2,ly2,wingZ-1.05,0.09,0.16f,0.16f,0.18f);
      pBeam(x1,ly1,wingZ+1.15,x2,uy2,upperZ+1.05,0.09,0.16f,0.16f,0.18f);
      pBeam(x1,uy1,upperZ+1.05,x2,ly2,wingZ+1.15,0.09,0.16f,0.16f,0.18f);
    }
    // Offenes Cockpit hinter der Flaeche + Windschutz + Kopfstuetze
    pBox(0,R*0.82,wingZ+2.6,1.35,0.55,2.3,0.10f,0.10f,0.12f);
    pQuad(-0.62,R*0.95,wingZ+1.55,0.62,R*0.95,wingZ+1.55,
          0.55,R*0.95+0.85,wingZ+1.95,-0.55,R*0.95+0.85,wingZ+1.95,
          0.45f,0.75f,0.95f,0.55f);
    pBox(0,R*0.95,wingZ+3.9,0.75,0.95,0.7,ar,ag,ab);
  }
  ctrlAilerons(S*0.30,S*0.47,wingY+(highWing?-0.1:0.4),
               wingZ+sweep+tipChord/2-0.15,wingZ+sweep+tipChord/2+1.05);
  if(biplane)ctrlAilerons(S*0.32,S*0.50,upperY+0.4,
               upperZ+sweep+tipChord*0.47-0.15,upperZ+sweep+tipChord*0.47+1.0);
  // Motoren
  if(model==5&&ac().engines==1){ // Kunstflug: Nase-Propeller
    pBox(0,-R*0.55,-L/2-0.4,R*1.5,R*1.1,1.4,ar,ag,ab);
    pPropeller(0,0,-L/2-1.25,R*1.55);
  }else if(model==5&&ac().scale<0.80){ // Bizjet: Heck-Triebwerke
    for(int sd=-1;sd<=1;sd+=2){
      pBox(sd*(R+0.55),R*0.55,L*0.20,0.5,0.9,2.6,0.8f,0.82f,0.86f);
      pCyl(sd*(R+1.05),R*0.75,L*0.13,L*0.40,R*0.52,0.88f,0.90f,0.93f);
    }
  }else if(model==5||model==10){ // Jet-Pods / Cargo-Turboprops unterm Fluegel
    int perSide=std::max(1,ac().engines/2);
    for(int sd=-1;sd<=1;sd+=2)for(int e=0;e<perSide;e++){
      double ex=sd*S*(perSide==1?0.24:(e==0?0.20:0.36));
      double ey=wingY-1.55+wingFlex*(e==0?0.3:0.7);
      double ez=wingZ-rootChord*0.28+e*1.3;
      pBox(ex,ey+0.75,ez+1.6,0.5,1.35,3.0,0.8f,0.82f,0.86f);
      if(model==10){ // Turboprop-Gondel + Propeller
        pCyl(ex,ey,ez-1.7,ez+3.2,R*0.42,0.86f,0.88f,0.90f);
        pPropeller(ex,ey,ez-2.15,R*1.45);
      }else{
        pCyl(ex,ey,ez-2.4,ez+2.8,R*0.55,0.88f,0.90f,0.93f);
        pBox(ex,ey-R*0.62,ez-1.7,R*0.95,0.26,2.2,ar,ag,ab);
      }
    }
  }else if(model==6||model==8){ // Turboprop / Wasserflugzeug: Props am Fluegel
    int perSide=std::max(1,ac().engines/2);
    for(int sd=-1;sd<=1;sd+=2)for(int e=0;e<perSide;e++){
      double ex=sd*S*(perSide==1?0.0:(e==0?0.22:0.38));
      if(perSide==1&&sd>0)continue;
      double ey=wingY-0.55+wingFlex*0.4;
      double ez=wingZ-rootChord*0.42+e*1.1;
      pCyl(ex,ey,ez-0.6,ez+3.6,R*0.44,0.88f,0.90f,0.93f);
      pPropeller(ex,ey,ez-1.05,R*1.5);
    }
  }else if(biplane){
    pBox(0,-R*0.55,-L/2-0.35,R*1.6,R*1.15,1.3,ar,ag,ab);
    pPropeller(0,0,-L/2-1.2,R*1.55);
  }
  // Leitwerk (T-Leitwerk bei Segler/Cargo, sonst normal)
  double tailZ=L/2-L*0.13;
  pQuad(-0.20,R*0.45,tailZ-1.6,0.20,R*0.45,tailZ-1.6,
        0.20,R*0.45+L*0.16,tailZ+L*0.05,-0.20,R*0.45+L*0.16,tailZ+L*0.05,
        ar,ag,ab);
  pQuad(-0.20,R*0.45+L*0.16,tailZ+L*0.05,0.20,R*0.45+L*0.16,tailZ+L*0.05,
        0.20,R*0.75,tailZ+L*0.13,-0.20,R*0.75,tailZ+L*0.13,
        ar*0.8f,ag*0.8f,ab*0.8f);
  double stabY=(glider||model==10)?R*0.45+L*0.16:R*0.72;
  for(int sd=-1;sd<=1;sd+=2)
    pQuad(sd*0.35,stabY,tailZ,sd*S*0.19,stabY+0.35,tailZ+L*0.045,
          sd*S*0.19,stabY+0.35,tailZ+L*0.115,sd*0.35,stabY,tailZ+L*0.11,
          bodyR*0.94f,bodyG*0.94f,bodyB*0.95f);
  ctrlElevator(S*0.18,stabY+0.15,tailZ+L*0.10,tailZ+L*0.155);
  ctrlRudder(R*0.75,R*0.45+L*0.15,tailZ+L*0.085,tailZ+L*0.15);
  // Fahrwerk / Schwimmer / Kufen
  if(seaplane){
    for(int sd=-1;sd<=1;sd+=2){
      double fx2=sd*R*1.55;
      // Schwimmer mit Stufe + spitzer Nase
      pBox(fx2,bottom,L*0.02,1.05,1.05,L*0.52,ar,ag,ab);
      pQuad(fx2-0.52,bottom,-L*0.24,fx2+0.52,bottom,-L*0.24,
            fx2+0.52,bottom+1.05,-L*0.24,fx2-0.52,bottom+1.05,-L*0.24,
            ar*0.85f,ag*0.85f,ab*0.85f);
      pQuad(fx2-0.52,bottom+0.25,-L*0.24,fx2+0.52,bottom+0.25,-L*0.24,
            fx2,bottom+0.95,-L*0.36,fx2,bottom+0.95,-L*0.36,ar,ag,ab);
      // Streben zum Rumpf
      pQuad(sd*R*0.7,-R*0.75,-L*0.13,fx2,bottom+1.0,-L*0.13,
            fx2,bottom+1.0,-L*0.10,sd*R*0.7,-R*0.75,-L*0.10,0.5f,0.52f,0.57f);
      pQuad(sd*R*0.7,-R*0.75,L*0.15,fx2,bottom+1.0,L*0.15,
            fx2,bottom+1.0,L*0.18,sd*R*0.7,-R*0.75,L*0.18,0.5f,0.52f,0.57f);
    }
  }else if(biplane||glider){ // festes Fahrwerk
    for(int sd=-1;sd<=1;sd+=2){
      pBox(sd*R*1.15,bottom+0.75,wingZ+0.6,0.4,(-R*0.6)-(bottom+0.75),0.4,
           0.55f,0.57f,0.6f);
      pBox(sd*R*1.15,bottom,wingZ+0.6,0.72,1.5,1.5,0.08f,0.08f,0.09f);
    }
    pBox(0,bottom+0.5,L*0.40,0.5,1.0,0.5,0.08f,0.08f,0.09f); // Spornrad
  }else if(P.gearAnim>0.04){ // Einziehfahrwerk faehrt sichtbar
    pBoxLift=(1-P.gearAnim)*(ac().gearH/ac().scale)*0.85;
    double legTop=-R*0.55;
    pBox(0,bottom+0.95,-L*0.34,0.42,legTop-(bottom+0.95),0.42,0.55f,0.57f,0.6f);
    pBox(0,bottom,-L*0.34,0.8,1.1,1.1,0.08f,0.08f,0.09f);
    for(int sd=-1;sd<=1;sd+=2){
      pBox(sd*R*1.35,bottom+1.15,L*0.05,0.5,legTop-(bottom+1.15),0.5,
           0.55f,0.57f,0.6f);
      pBox(sd*R*1.35,bottom,L*0.05-0.85,0.95,1.35,1.35,0.08f,0.08f,0.09f);
      pBox(sd*R*1.35,bottom,L*0.05+0.95,0.95,1.35,1.35,0.08f,0.08f,0.09f);
    }
    pBoxLift=0;
  }
  navLights(S/2*(biplane?1.06:1.0)+0.15,(biplane?upperY:wingY)+0.45,
            (biplane?upperZ:wingZ)+sweep);
  {double st=fmod(simT,1.4);
   if(st<0.05||(st>0.13&&st<0.18)){
     pBox(-S/2-0.15,wingY+0.7+wingFlex,wingZ+sweep+tipChord/2,0.8,0.8,0.8,1,1,1,2);
     pBox(S/2+0.15,wingY+0.7+wingFlex,wingZ+sweep+tipChord/2,0.8,0.8,0.8,1,1,1,2);}}
  {double glow=heatGlowOf(P.speed,P.y); // Hitze-Gluehen Nase/Kanten
   if(glow>0.05&&model==5){
     float gr=(float)clampd(0.35+glow,0,1),gg=(float)(0.16+0.42*glow),
           gb=(float)(0.05+0.30*glow*glow);
     pBox(0,-0.30,-L/2+0.4,R*0.85,R*0.85,1.7,gr,gg,gb,2);
     for(int sd=-1;sd<=1;sd+=2)
       pQuad(sd*R*0.7,wingY+0.06,wingZ-rootChord/2,
             sd*S/2,wingY+0.61+wingFlex,wingZ+sweep-tipChord/2,
             sd*S/2,wingY+0.61+wingFlex,wingZ+sweep-tipChord/2+0.85,
             sd*R*0.7,wingY+0.06,wingZ-rootChord/2+0.85,gr,gg,gb,2);
   }}
  if(model==5&&contrailAlpha(0.36f)>0.01f){ // Kondensstreifen Jets
    float a=contrailAlpha(0.36f);
    for(int sd=-1;sd<=1;sd+=2)
      pQuad(sd*S*0.24-1.0,wingY-1.5,wingZ+3,sd*S*0.24+1.0,wingY-1.5,wingZ+3,
            sd*S*0.24+3.2,wingY-0.6,wingZ+85,sd*S*0.24-3.2,wingY-0.6,wingZ+85,
            1,1,1,a);
  }
  buildShadow();
}

// ---------- Stealth-Bomber + Mach-Jet (Archetypen 11/12) ----------
// Hitze-Gluehen des Mach-Jets: 0 = kalt, 1 = weiss-orange. Waechst
// mit Mach, in duenner Luft darf er schneller, glueht dann aber
// durch die Reibung an Nase/Kanten sichtbar.
static double heatGlow(){return heatGlowOf(P.speed,P.y);}
static void glowColor(double t,float&r,float&g,float&b){
  if(t<0.45){double k=t/0.45;r=lerpd(0.16,0.95,k);g=lerpd(0.05,0.25,k);
             b=lerpd(0.03,0.05,k);}
  else if(t<0.8){double k=(t-0.45)/0.35;r=1;g=lerpd(0.25,0.55,k);
                 b=lerpd(0.05,0.12,k);}
  else{double k=(t-0.8)/0.2;r=1;g=lerpd(0.55,0.88,k);b=lerpd(0.12,0.58,k);}
}
// Stealth-Bomber B-808: Nurfluegler wie ein B-2, fast schwarz.
// Von unten sieht er aus wie fehlende Pixel: Die Unterseite ist ein
// Pixel-Muster aus Schwarz/Grau und hellen, fast durchsichtigen
// "Loch"-Pixeln, das die Silhouette zerreisst. Schnell (Mach ~2,4)
// und hoch (Stratosphaere geht), kein Seitenleitwerk.
static void buildStealthBomber(){
  // Planform-Stuetzpunkte: x, Vorderkante-z, Hinterkante-z (W-Form),
  // Ober-/Unterseiten-Hoehe. Nase z=-15, Spannweite 52.
  struct Pt{double x,lead,trail,top,bot;};
  Pt pts[]={{-26,8,8.6,0.18,-0.05},{-18,0.5,7,0.55,-0.38},
            {-9,-7.5,12.5,0.85,-0.62},{0,-15,5.5,1.05,-0.78},
            {9,-7.5,12.5,0.85,-0.62},{18,0.5,7,0.55,-0.38},
            {26,8,8.6,0.18,-0.05}};
  auto interp=[&](double x,int field){ // field: 0 lead 1 trail 2 bot
    for(int i=0;i<6;i++){
      if(x>=pts[i].x&&x<=pts[i+1].x){
        double t=(x-pts[i].x)/(pts[i+1].x-pts[i].x);
        double a=field==0?pts[i].lead:(field==1?pts[i].trail:pts[i].bot);
        double b=field==0?pts[i+1].lead:
                 (field==1?pts[i+1].trail:pts[i+1].bot);
        return lerpd(a,b,t);
      }
    }
    return field==0?8.0:(field==1?8.6:-0.05);
  };
  for(int i=0;i<6;i++){
    Pt&A=pts[i];Pt&B=pts[i+1];
    // Oberseite (mattes Anthrazit) + Unterseite (noch dunkler)
    pQuad(A.x,A.top,A.lead,B.x,B.top,B.lead,B.x,B.top,B.trail,
          A.x,A.top,A.trail,0.10f,0.11f,0.14f);
    pQuad(A.x,A.bot,A.trail,B.x,B.bot,B.trail,B.x,B.bot,B.lead,
          A.x,A.bot,A.lead,0.05f,0.055f,0.07f);
    // Kanten (Dicke)
    pQuad(A.x,A.bot,A.lead,B.x,B.bot,B.lead,B.x,B.top,B.lead,
          A.x,A.top,A.lead,0.16f,0.17f,0.21f);
    pQuad(A.x,A.top,A.trail,B.x,B.top,B.trail,B.x,B.bot,B.trail,
          A.x,A.bot,A.trail,0.13f,0.14f,0.17f);
  }
  // Pixel-Unterseite: "fehlende Pixel" von unten
  for(int ix=0;ix<17;ix++){
    double x=-24+ix*3.0;
    double lead=interp(x,0),trail=interp(x,1),bot=interp(x,2);
    if(trail-lead<3)continue;
    for(int iz=0;iz<7;iz++){
      double zc=lead+(trail-lead)*(iz+0.5)/7;
      double dz=(trail-lead)/7*0.92;
      double h=hash01(ix,iz,0x57EA17BULL);
      float r,g,b,al;
      if(h<0.52){r=0.03f;g=0.035f;b=0.05f;al=1;}          // schwarz
      else if(h<0.72){r=0.13f;g=0.15f;b=0.20f;al=1;}     // dunkelgrau
      else if(h<0.88){r=0.62f;g=0.74f;b=0.88f;al=0.92f;} // Himmels-Pixel
      else{r=0.92f;g=0.96f;b=1.0f;al=0.34f;}              // "Loch"
      pQuad(x-1.38,bot-0.07,zc-dz/2,x+1.38,bot-0.07,zc-dz/2,
            x+1.38,bot-0.07,zc+dz/2,x-1.38,bot-0.07,zc+dz/2,r,g,b,al);
    }
  }
  // Mittel-Buckel + Cockpit + Lufteinlaesse oben (Stealth-Style)
  FuseSec secs[]={{-14.5,0.35,0.1},{-11,1.7,0.35},{-5,2.55,0.45},
                  {3,2.45,0.4},{8.5,1.55,0.35},{11,0.6,0.3}};
  pFuselage(secs,6,0.11f,0.12f,0.15f);
  pQuad(-1.5,1.65,-11.8,1.5,1.65,-11.8,1.25,2.55,-8.6,-1.25,2.55,-8.6,
        0.08f,0.20f,0.34f);
  for(int sd=-1;sd<=1;sd+=2){
    pBox(sd*6.8,0.62,-2.5,3.6,0.85,6.5,0.07f,0.08f,0.10f); // Einlass
    pQuad(sd*5.2,1.52,-5.4,sd*8.4,1.52,-5.4,sd*8.4,1.52,-4.4,
          sd*5.2,1.52,-4.4,0.02f,0.02f,0.03f);             // Einlass-Loch
    // Auslass-Schlitze an der Hinterkante (flach = wenig Hitze-Spur)
    pQuad(sd*3.4,0.72,9.8,sd*7.6,0.72,11.6,sd*7.6,0.45,12.4,
          sd*3.4,0.45,10.6,0.03f,0.03f,0.04f);
    // Elevons aussen: bewegen sich mit Hoehe + Rollen
    double dy=inP*0.55-sd*inR*0.55;
    pQuad(sd*13,0.42,7.6,sd*22,0.30,8.2,sd*22,0.30+dy,9.6,
          sd*13,0.42+dy,9.3,0.14f,0.15f,0.19f);
  }
  // Fahrwerk (faehrt sichtbar ein/aus)
  if(P.gearAnim>0.04){pBoxLift=(1-P.gearAnim)*4.0;
    pBox(0,-3.9,-10.5,0.45,3.1,0.45,0.5f,0.52f,0.56f);
    pBox(0,-4.25,-10.5,0.85,1.1,1.1,0.07f,0.07f,0.08f);
    for(int sd=-1;sd<=1;sd+=2){
      pBox(sd*5.4,-3.9,3.5,0.55,3.2,0.55,0.5f,0.52f,0.56f);
      pBox(sd*5.4,-4.3,2.6,1.0,1.35,1.35,0.07f,0.07f,0.08f);
      pBox(sd*5.4,-4.3,4.4,1.0,1.35,1.35,0.07f,0.07f,0.08f);
    }
    pBoxLift=0;
  }
  // Nur winzige, gedimmte Lichter - Stealth eben
  pBox(-25.8,0.05,8.4,0.45,0.45,0.45,0.55f,0.08f,0.08f,2);
  pBox(25.8,0.05,8.4,0.45,0.45,0.45,0.08f,0.55f,0.18f,2);
  if(P.speed>260&&contrailAlpha(0.32f)>0.01f){ // Kondensstreifen
    float a=contrailAlpha(0.32f);
    for(int sd=-1;sd<=1;sd+=2)
      pQuad(sd*5.5-1.2,0.55,12,sd*5.5+1.2,0.55,12,
            sd*5.5+3.4,1.3,105,sd*5.5-3.4,1.3,105,1,1,1,a);
  }
  buildShadow();
}
// Mach-Jet X-8080: Hyperschall-Nadel, Mach 9-10 in der Strato-
// sphaere. Nase, Fluegelkanten und Unterseite gluehen orange-weiss,
// wenn es schnell wird (Hitze-Gluehen), Dampf-Kegel bei Mach 1,
// langer blauer Abgasstrahl mit Schock-Diamanten.
static void buildMachJet(){
  float ar,ag,ab;accentCol(ar,ag,ab);
  double glow=heatGlow();
  float gr,gg,gb;glowColor(glow,gr,gg,gb);
  FuseSec secs[]={{-19,0.12,-0.1},{-15.5,0.72,0},{-9,1.28,0.12},
                  {2,1.58,0.2},{12,1.38,0.35},{18,0.88,0.5}};
  pFuselage(secs,6,0.34f,0.38f,0.46f); // Titan-Grau-Blau
  // Cockpit (klein, verglast) + Akzentstreifen
  pQuad(-0.8,1.05,-13.8,0.8,1.05,-13.8,0.72,1.85,-10.6,-0.72,1.85,-10.6,
        0.07f,0.24f,0.48f);
  for(int sd=-1;sd<=1;sd+=2)
    pQuad(sd*1.60,-0.35,-8,sd*1.60,-0.35,11,sd*1.60,0.28,11,
          sd*1.60,0.28,-8,ar,ag,ab);
  // Keil-Delta-Fluegel
  for(int sd=-1;sd<=1;sd+=2){
    pQuad(sd*1.1,-0.25,-4.5,sd*12,0.30,9,sd*12,0.30,13,sd*1.3,-0.25,14.5,
          0.30f,0.34f,0.42f);
    pQuad(sd*1.3,-0.72,14.5,sd*12,-0.12,13,sd*12,-0.12,9,sd*1.1,-0.72,-4.5,
          0.20f,0.23f,0.30f);
    // Gluehende Vorderkante (Hitze!)
    if(glow>0.03)
      pQuad(sd*1.15,-0.10,-4.5,sd*12,0.38,9,sd*12,0.38,10.1,
            sd*1.15,-0.10,-3.3,gr,gg,gb,2);
    // Canards vorne + Doppelleitwerk (leicht nach aussen geneigt)
    pQuad(sd*1.0,0.55,-11.5,sd*4.4,0.80,-8.8,sd*4.4,0.80,-7.6,
          sd*1.1,0.55,-8.4,0.30f,0.34f,0.42f);
    pQuad(sd*1.9,0.9,9.5,sd*2.25,0.9,9.5,sd*3.1,4.9,14.6,sd*2.75,4.9,14.6,
          ar,ag,ab);
    pQuad(sd*2.75,4.9,14.6,sd*3.1,4.9,14.6,sd*2.25,1.1,16.4,
          sd*1.9,1.1,16.4,ar*0.8f,ag*0.8f,ab*0.8f);
    // Elevons
    double dy=inP*0.6-sd*inR*0.6;
    pQuad(sd*4.2,-0.35,14.2,sd*11.6,0.05,12.9,sd*11.6,0.05+dy,14.3,
          sd*4.2,-0.35+dy,15.6,0.26f,0.30f,0.38f);
  }
  // Scramjet-Einlass unterm Rumpf + gluehende Lippe + Unterseite
  pBox(0,-2.15,2.5,3.5,1.15,12.5,0.16f,0.18f,0.23f);
  pQuad(-1.75,-1.55,-3.8,1.75,-1.55,-3.8,1.75,-2.75,-3.8,
        -1.75,-2.75,-3.8,0.02f,0.02f,0.03f);
  if(glow>0.03){
    pQuad(-1.8,-2.78,-3.9,1.8,-2.78,-3.9,1.8,-2.78,8.6,-1.8,-2.78,8.6,
          gr,gg,gb,2); // gluehende Unterseite
    pBox(0,-0.32,-17.6,0.66,0.66,3.0,gr,gg,gb,2); // gluehende Nase
  }
  // Duese + Abgasstrahl mit Schock-Diamanten
  pCyl(0,0.45,12.5,18.6,1.02,0.22f,0.24f,0.29f);
  if(P.engine>0.5){
    double len=9+30*(P.engine-0.5)*2+glow*16+sin(simT*43)*1.6;
    for(int k=0;k<4;k++){
      double a=k*PI/2+0.4;
      pQuad(0.92*sin(a),0.45+0.92*cos(a),18.6,
            0.92*sin(a+PI/2),0.45+0.92*cos(a+PI/2),18.6,
            0,0.45,18.6+len,0,0.45,18.6+len,1.0f,0.52f,0.14f,2);
      pQuad(0.5*sin(a),0.45+0.5*cos(a),18.6,
            0.5*sin(a+PI/2),0.45+0.5*cos(a+PI/2),18.6,
            0,0.45,18.6+len*0.62,0,0.45,18.6+len*0.62,
            0.45f,0.78f,1.0f,2);
    }
    for(int k=1;k<=3;k++){ // helle Diamanten im Strahl
      double z=18.6+len*0.16*k,rr=0.55-0.11*k;
      pBox(0,0.45-rr,z,rr*2,rr*2,0.8,0.85f,0.94f,1.0f,2);
    }
  }
  // Dampf-Kegel beim Durchbrechen der Schallmauer
  double mach=machOf(P.speed,P.y);
  if(P.airborne&&mach>0.92&&mach<1.18){
    float a=(float)(0.30*(1-fabs(mach-1.05)/0.13));
    for(int k=0;k<10;k++){
      double a0=2*PI*k/10,a1=2*PI*(k+1)/10;
      pQuad(4.6*sin(a0),0.2+4.6*cos(a0),-2.5,4.6*sin(a1),0.2+4.6*cos(a1),-2.5,
            6.4*sin(a1),0.2+6.4*cos(a1),4.5,6.4*sin(a0),0.2+6.4*cos(a0),4.5,
            0.96f,0.98f,1.0f,a);
    }
  }
  if(P.gearAnim>0.04){pBoxLift=(1-P.gearAnim)*3.4;
    pBox(0,-3.1,-12.5,0.4,2.1,0.4,0.55f,0.57f,0.6f);
    pBox(0,-3.55,-12.5,0.75,0.95,0.95,0.08f,0.08f,0.09f);
    for(int sd=-1;sd<=1;sd+=2){
      pBox(sd*2.7,-3.0,6.5,0.45,2.2,0.45,0.55f,0.57f,0.6f);
      pBox(sd*2.7,-3.55,6.5,0.95,1.2,1.2,0.08f,0.08f,0.09f);
    }
    pBoxLift=0;
  }
  navLights(12.1,0.30,11);
  buildShadow();
}


static Vec3 camRight={1,0,0},camUpVec={0,1,0}; // Kamera-Achsen (Billboards)
// ---------- Multiplayer-Netzwerk + Darstellung ----------
// UDP Peer-to-Peer, nicht blockierend, 10 Pakete/s. Andere Spieler
// werden als echte 3D-Flugzeuge mit Namen (Pixel-Schrift als
// Billboard am Flugzeug, kein Effekt-Overlay) gezeichnet.
static const char* glyph(char c); // Pixel-Schrift, definiert beim HUD
static SOCKET mpSock=INVALID_SOCKET;
static bool mpWsaReady=false;
static unsigned mpMyId=0;
static double mpSendT=0;
static int mpMyChat=0;static double mpMyChatT=0;
struct MpPeer{
  unsigned id=0;char name[20]={0};
  double x=0,y=0,z=0,heading=0,pitch=0,roll=0,speed=0,damage=0;
  double tx=0,ty=0,tz=0; // Ziel (letztes Paket), Anzeige wird geglaettet
  int aircraft=0,chat=0;double chatT=0,lastSeen=0;
};
static std::vector<MpPeer> mpPeers;
struct MpLog{std::string text;double t=0;};
static std::vector<MpLog> mpLog;
static void mpAddLog(const std::string&t){
  mpLog.push_back({t,simT});
  if(mpLog.size()>4)mpLog.erase(mpLog.begin());
}
static int mpPeerCount(){return (int)mpPeers.size();}
static void mpCloseSocket(){
  if(mpSock!=INVALID_SOCKET){closesocket(mpSock);mpSock=INVALID_SOCKET;}
  mpPeers.clear();
}
static void mpShutdown(){
  mpCloseSocket();
  if(mpWsaReady){WSACleanup();mpWsaReady=false;}
}
static bool mpOpenSocket(){
  mpCloseSocket();
  if(!mpWsaReady){
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){
      mpStatus="FEHLER: Winsock startet nicht";return false;}
    mpWsaReady=true;
  }
  if(!mpMyId)
    mpMyId=(unsigned)(GetTickCount()*2654435761u)
          ^(unsigned)GetCurrentProcessId()*97u^0x808u;
  mpSock=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
  if(mpSock==INVALID_SOCKET){
    mpStatus="FEHLER: UDP-Socket geht nicht";return false;}
  BOOL yes=TRUE;
  setsockopt(mpSock,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));
  setsockopt(mpSock,SOL_SOCKET,SO_BROADCAST,(const char*)&yes,sizeof(yes));
  sockaddr_in addr={};addr.sin_family=AF_INET;
  addr.sin_addr.s_addr=htonl(INADDR_ANY);
  addr.sin_port=htons((unsigned short)mpBindPort);
  if(bind(mpSock,(sockaddr*)&addr,sizeof(addr))!=0){
    // Port belegt (2. Instanz?): ephemerer Port, Senden geht trotzdem,
    // Empfang dann nur als Antwort auf eigene Pakete (Direkt-IP).
    addr.sin_port=0;
    if(bind(mpSock,(sockaddr*)&addr,sizeof(addr))!=0){
      mpStatus="FEHLER: UDP-Port belegt";mpCloseSocket();return false;}
    logLine("Multiplayer: Port 7777 belegt, ephemerer Port benutzt");
  }
  u_long nb=1;ioctlsocket(mpSock,FIONBIO,&nb); // nie blockieren
  return true;
}
static void mpSetMode(int mode,bool announce){
  mpMode=((mode%3)+3)%3;
  if(mpRoom.empty())mpRoom="808";
  if(mpMode==0){
    mpCloseSocket();mpStatus="AUS";
    if(announce){snprintf(P.msg,sizeof(P.msg),"MULTIPLAYER AUS");
                 P.msgT=3.5;}
  }else if(mpMode==2&&mpIp.empty()){
    mpStatus="IP FEHLT (Launcher)";
    if(announce){snprintf(P.msg,sizeof(P.msg),
      "MULTIPLAYER: IP im Launcher eintragen oder LAN (L) nutzen");
      P.msgT=6;}
    mpMode=0;mpCloseSocket();
  }else if(mpOpenSocket()){
    char buf[160];
    if(mpMode==1){
      snprintf(buf,sizeof(buf),"LAN RAUM %s - warte auf Spieler...",
               mpRoom.c_str());
      mpStatus=buf;
      if(announce){snprintf(P.msg,sizeof(P.msg),
        "MULTIPLAYER LAN RAUM %s: Freunde im selben WLAN + Raumcode %s (F5-F8 Chat)",
        mpRoom.c_str(),mpRoom.c_str());P.msgT=7;}
    }else{
      snprintf(buf,sizeof(buf),"DIREKT %s:%d RAUM %s",
               mpIp.c_str(),mpTargetPort,mpRoom.c_str());
      mpStatus=buf;
      if(announce){snprintf(P.msg,sizeof(P.msg),
        "MULTIPLAYER DIREKT AN %s (Internet: Host braucht UDP %d frei)",
        mpIp.c_str(),mpTargetPort);P.msgT=7;}
    }
    logLine(std::string("Multiplayer: ")+mpStatus);
  }else if(announce){
    snprintf(P.msg,sizeof(P.msg),"MULTIPLAYER %s",mpStatus.c_str());
    P.msgT=6;mpMode=0;
  }
  saveSettings();
}
static void mpSendNow(){
  if(mpSock==INVALID_SOCKET||mpMode==0)return;
  MpPacket q;
  q.room=mpRoomHash(mpRoom);q.id=mpMyId;
  snprintf(q.name,sizeof(q.name),"%s",mpName.c_str());
  q.x=P.x;q.y=P.y;q.z=P.z;q.heading=P.heading;
  q.pitch=P.pitch;q.roll=P.roll;q.speed=P.speed;
  q.aircraft=aircraft;q.damage=P.damage;
  q.chat=(simT-mpMyChatT<4.0)?mpMyChat:0;
  char buf[256];int n=mpFormatPacket(buf,sizeof(buf),q);
  if(n<=0)return;
  sockaddr_in dst={};dst.sin_family=AF_INET;
  if(mpMode==1){ // LAN-Broadcast (+ eigener Port fuer 2 Instanzen)
    dst.sin_addr.s_addr=htonl(INADDR_BROADCAST);
    dst.sin_port=htons((unsigned short)MP_PORT);
    sendto(mpSock,buf,n,0,(sockaddr*)&dst,sizeof(dst));
    if(mpBindPort!=MP_PORT){
      dst.sin_port=htons((unsigned short)mpBindPort);
      sendto(mpSock,buf,n,0,(sockaddr*)&dst,sizeof(dst));
    }
  }else{ // Direkt-IP
    dst.sin_addr.s_addr=inet_addr(mpIp.c_str());
    if(dst.sin_addr.s_addr==INADDR_NONE)return;
    dst.sin_port=htons((unsigned short)mpTargetPort);
    sendto(mpSock,buf,n,0,(sockaddr*)&dst,sizeof(dst));
  }
}
static void mpSendChat(int code){
  if(code<1||code>4)return;
  mpMyChat=code;mpMyChatT=simT;
  mpAddLog(mpName+": "+MP_CHAT[code]);
  if(mpMode!=0)mpSendNow();
  else{snprintf(P.msg,sizeof(P.msg),
    "Chat %s - erst Multiplayer an (L = LAN)",MP_CHAT[code]);P.msgT=3.5;}
}
static void mpUpdate(double dt){
  // Aus den Einstellungen wiederhergestellt -> einmal starten
  static bool mpAutoTried=false;
  if(mpMode!=0&&mpSock==INVALID_SOCKET&&!mpAutoTried){
    mpAutoTried=true;mpSetMode(mpMode,false);
  }
  if(mpMode==0||mpSock==INVALID_SOCKET)return;
  mpSendT-=dt;
  if(mpSendT<=0){mpSendT=0.10;mpSendNow();} // 10 Hz reicht + sparsam
  char buf[512];
  for(int i=0;i<40;i++){ // Empfang leeren, nie blockieren
    sockaddr_in from={};int flen=sizeof(from);
    int n=recvfrom(mpSock,buf,sizeof(buf)-1,0,(sockaddr*)&from,&flen);
    if(n<=0)break;
    buf[n]=0;
    MpPacket q;
    if(!mpParsePacket(buf,q))continue;
    if(q.room!=mpRoomHash(mpRoom)||q.id==mpMyId)continue;
    MpPeer*peer=NULL;
    for(auto&pr:mpPeers)if(pr.id==q.id)peer=&pr;
    if(!peer){
      if(mpPeers.size()>=15)continue;
      mpPeers.push_back(MpPeer());
      peer=&mpPeers.back();
      peer->id=q.id;peer->x=q.x;peer->y=q.y;peer->z=q.z;
      mpAddLog(std::string(q.name)+" ist da!");
      snprintf(P.msg,sizeof(P.msg),"MULTIPLAYER: %s ist da!",q.name);
      P.msgT=4;
    }
    snprintf(peer->name,sizeof(peer->name),"%s",q.name);
    peer->tx=q.x;peer->ty=q.y;peer->tz=q.z;
    peer->heading=q.heading;peer->pitch=q.pitch;peer->roll=q.roll;
    peer->speed=q.speed;peer->damage=q.damage;
    peer->aircraft=q.aircraft;peer->lastSeen=simT;
    if(q.chat!=0&&(peer->chat!=q.chat||simT-peer->chatT>4)){
      peer->chat=q.chat;peer->chatT=simT;
      mpAddLog(std::string(q.name)+": "+MP_CHAT[q.chat]);
    }
    if(q.chat==0)peer->chat=0;
  }
  // Anzeige: Ziel extrapolieren (Kurs x Tempo) + weich nachziehen,
  // Timeout nach 6 s ohne Paket.
  for(size_t i=0;i<mpPeers.size();){
    MpPeer&pr=mpPeers[i];
    if(simT-pr.lastSeen>6.0){
      mpAddLog(std::string(pr.name)+" ist weg");
      mpPeers.erase(mpPeers.begin()+i);continue;
    }
    double ex=pr.tx+sin(pr.heading)*pr.speed
             *std::min(simT-pr.lastSeen,0.35);
    double ez=pr.tz+cos(pr.heading)*pr.speed
             *std::min(simT-pr.lastSeen,0.35);
    double k=1.0-exp(-dt*7.0);
    pr.x+=(ex-pr.x)*k;pr.y+=(pr.ty-pr.y)*k;pr.z+=(ez-pr.z)*k;
    i++;
  }
  char st[160];
  snprintf(st,sizeof(st),"%s RAUM %s - %d SPIELER",
           mpMode==1?"LAN":"DIREKT",mpRoom.c_str(),mpPeerCount()+1);
  mpStatus=st;
}
// Anderes Flugzeug als 3D-Modell + Name/Chat darueber
static void buildRemotePlanes(){
  if(mpPeers.empty())return;
  cur=&planeVerts;
  static const float PAL[8][3]={
    {0.05f,0.60f,1.0f},{0.98f,0.50f,0.08f},{0.65f,0.25f,0.95f},
    {0.10f,0.85f,0.45f},{0.98f,0.80f,0.10f},{0.98f,0.25f,0.50f},
    {0.15f,0.85f,0.90f},{0.55f,0.90f,0.20f}};
  for(auto&pr:mpPeers){
    double dx=pr.x-P.x,dy=pr.y-P.y,dz=pr.z-P.z;
    double dist=sqrt(dx*dx+dy*dy+dz*dz);
    if(dist>45000)continue;
    const AircraftInfo&ai=AIRCRAFT[((pr.aircraft%AIRCRAFT_N)+AIRCRAFT_N)
                                   %AIRCRAFT_N];
    double sc=ai.scale*planeScale();
    double span=ai.span*sc,len=ai.len*sc;
    double cp=cos(pr.pitch),sp=sin(pr.pitch);
    Vec3 f={(float)(sin(pr.heading)*cp),(float)sp,
            (float)(cos(pr.heading)*cp)};
    Vec3 r0={(float)-cos(pr.heading),0,(float)sin(pr.heading)};
    Vec3 back=vscale(f,-1);
    Vec3 u0=vnorm(vcross(back,r0));
    double cr=cos(pr.roll),sr=sin(pr.roll);
    Vec3 r=vadd(vscale(r0,(float)cr),vscale(u0,(float)sr));
    Vec3 u=vadd(vscale(u0,(float)cr),vscale(r0,(float)-sr));
    Vec3 c{(float)pr.x,(float)pr.y,(float)pr.z};
    auto pt=[&](double lx,double ly,double lz){
      return vadd(c,vadd(vadd(vscale(r,(float)lx),vscale(u,(float)ly)),
                         vscale(back,(float)lz)));};
    auto rBox=[&](double x,double y,double z,double sx,double sy,
                  double sz,float rr,float gg,float bb,float al=1){
      Vec3 v[8];
      for(int i=0;i<8;i++)
        v[i]=pt(x+(i&1?0.5:-0.5)*sx,y+(i&2?0.5:-0.5)*sy,
                z+(i&4?0.5:-0.5)*sz);
      float tr=rr,tg=gg,tb=bb;dayTint(tr,tg,tb,al>1.5f);
      float rough,metal;planeMat(rr,gg,bb,al,rough,metal);
      MatScope mat(rough,metal); // Lack/Glas wie eigenes Flugzeug
      quad(v[2],v[3],v[7],v[6],tr,tg,tb,al);
      quad(v[1],v[0],v[4],v[5],tr,tg,tb,al);
      quad(v[0],v[2],v[6],v[4],tr,tg,tb,al);
      quad(v[3],v[1],v[5],v[7],tr,tg,tb,al);
      quad(v[4],v[6],v[7],v[5],tr,tg,tb,al);
      quad(v[0],v[1],v[3],v[2],tr,tg,tb,al);
    };
    const float*ac2=PAL[((pr.aircraft%8)+8)%8];
    double fr=len*0.055; // Rumpf-Radius grob
    rBox(0,0,0,fr*1.7,fr*1.9,len,0.94f,0.95f,0.97f);          // Rumpf
    rBox(0,fr*0.55,-len*0.40,fr*1.3,fr*0.8,len*0.16,
         0.08f,0.22f,0.42f);                                   // Cockpit
    rBox(0,-fr*0.25,len*0.02,span,0.45,len*0.15,
         ac2[0],ac2[1],ac2[2]);                                // Fluegel
    rBox(0,fr*0.9,len*0.44,span*0.34,0.4,len*0.10,
         ac2[0],ac2[1],ac2[2]);                                // Hoehenleitwerk
    rBox(0,fr*1.7,len*0.44,0.45,fr*2.6,len*0.12,
         ac2[0],ac2[1],ac2[2]);                                // Seitenleitwerk
    for(int sd=-1;sd<=1;sd+=2){ // Triebwerke + Nav-Lichter am Fluegel
      rBox(sd*span*0.20,-fr*1.15,-len*0.04,fr*0.95,fr*0.95,len*0.17,
           0.30f,0.33f,0.40f);
      rBox(sd*span*0.50,-fr*0.25,len*0.02,0.8,0.8,0.8,
           sd<0?1:0.15f,sd<0?0.12f:1,sd<0?0.12f:0.3f,2);
    }
    if(fmod(simT,1.1)<0.14) // Strobe oben
      rBox(0,fr*1.25,0,0.8,0.7,0.8,1,0.2f,0.2f,2);
    if(pr.damage>45){ // Rauch bei stark beschaedigtem Mitspieler
      Vec3 ep=pt(span*0.1,0,0);
      quad(vadd(ep,vscale(camRight,-3)),vadd(ep,vscale(camRight,3)),
           vadd(vadd(ep,vscale(camRight,3)),vscale(camUpVec,7)),
           vadd(vadd(ep,vscale(camRight,-3)),vscale(camUpVec,7)),
           0.18f,0.18f,0.20f,0.35f);
    }
    // Name (+ Chat) als Billboard ueber dem Flugzeug
    char label[64];
    if(pr.chat&&simT-pr.chatT<4)
      snprintf(label,sizeof(label),"%s: %s",pr.name,MP_CHAT[pr.chat]);
    else snprintf(label,sizeof(label),"%s",pr.name);
    double charH=clampd(dist*0.030,2.4,30.0);
    double charW=charH*0.72;
    double totalW=charW*strlen(label);
    Vec3 base=vadd(c,Vec3{0,(float)(fr*2.6+charH*0.9),0});
    for(size_t ci=0;label[ci];ci++){
      const char*gl=glyph(label[ci]);
      double ox=-totalW/2+ci*charW;
      for(int row=0;row<7;row++)for(int col=0;col<5;col++){
        if(gl[row*5+col]!='1')continue;
        double px=ox+col*(charW/6.0),py=charH-row*(charH/7.0);
        double pw=charW/6.0*0.92,ph=charH/7.0*0.92;
        Vec3 a=vadd(base,vadd(vscale(camRight,(float)px),
                              vscale(camUpVec,(float)py)));
        quad(a,vadd(a,vscale(camRight,(float)pw)),
             vadd(vadd(a,vscale(camRight,(float)pw)),
                  vscale(camUpVec,(float)-ph)),
             vadd(a,vscale(camUpVec,(float)-ph)),
             0.55f,0.92f,1.0f,0.96f);
      }
    }
  }
}

// ---------- Lebendige Welt: Autos, Boot, Voegel, Windsack, Radar ----------
// Wird jeden Frame in die dynamischen Vertices gebaut (wie das
// Flugzeug), darum bewegt sich alles fluessig mit simT.
// Nahfeld-Wasser: Gitter mit exakt waterY() (Ambient + dynamische
// Wellen aus Kielwasser/Downwash/Ufer-Reflexion), horizontale
// Gerstner-Verschiebung der Punkte. Alpha 0.87 = Shader laesst die
// Hoehe in Ruhe (CPU hat sie schon gerechnet) und blendet den
// Patch-Rand ins Fernwasser aus (wat2-Uniform). Landzellen werden
// ausgespart, damit kein Wasser ueber dem Ufer liegt.
static void buildNearWater(){
  if(!dwActive||P.y>WATER_Y+260)return; // hoch oben reicht Fernwasser
  bool eco=rendererId=="directx11-eco"||safeMode;
  int stride=eco?2:1;
  float r=winterOn()?0.62f:0.015f,g=winterOn()?0.80f:0.30f,
        b=winterOn()?0.96f:0.82f;
  dayTint(r,g,b);
  MatScope mat(0.06f,0.0f); // Wasser: glatt (Shader verfeinert)
  // Eckpunkte einmal rechnen (Hoehe + Gerstner-XZ), dann Quads.
  // Normale aus der Hoehen-Gitter-Steigung: Kielwasser/Bugwelle
  // bekommen dadurch echte Lichtkanten statt flacher Flecken.
  static float vx[DW_N*DW_N],vy[DW_N*DW_N],vz[DW_N*DW_N];
  for(int j=0;j<DW_N;j+=stride)for(int i=0;i<DW_N;i+=stride){
    double wx=dwOx+i*DW_CELL,wz=dwOz+j*DW_CELL;
    double dx,dz,wy;waterNearPoint(wx,wz,wy,dx,dz);
    int id=j*DW_N+i;
    vx[id]=(float)(wx+dx);vz[id]=(float)(wz+dz);
    vy[id]=(float)(wy+0.07);
  }
  auto nAt=[&](int i,int j){
    int i0=std::max(i-stride,0),i1=std::min(i+stride,DW_N-1);
    int j0=std::max(j-stride,0),j1=std::min(j+stride,DW_N-1);
    double sx=(vy[j*DW_N+i1]-vy[j*DW_N+i0])/((i1-i0)*DW_CELL);
    double sz=(vy[j1*DW_N+i]-vy[j0*DW_N+i])/((j1-j0)*DW_CELL);
    return vnorm(Vec3{(float)-sx,1.0f,(float)-sz});};
  for(int j=0;j+stride<DW_N;j+=stride)
  for(int i=0;i+stride<DW_N;i+=stride){
    int id=j*DW_N+i;
    // Zelle ganz an Land (alle Ecken fest) = kein Wasser zeichnen
    if(dwSolid[id]&&dwSolid[id+stride]&&
       dwSolid[id+stride*DW_N]&&dwSolid[id+stride*DW_N+stride])
      continue;
    quadN({vx[id],vy[id],vz[id]},nAt(i,j),
          {vx[id+stride],vy[id+stride],vz[id+stride]},nAt(i+stride,j),
          {vx[id+stride*DW_N+stride],vy[id+stride*DW_N+stride],
           vz[id+stride*DW_N+stride]},nAt(i+stride,j+stride),
          {vx[id+stride*DW_N],vy[id+stride*DW_N],vz[id+stride*DW_N]},
          nAt(i,j+stride),r,g,b,0.87f);
  }
}
static void buildDynamicWorld(){
  cur=&planeVerts;
  buildNearWater();
  // Autos auf der Strasse zur Stadt (beide Richtungen, Scheinwerfer)
  for(int i=0;i<7;i++){
    double dir=(i%2)?1:-1;
    double x=560+fmod(simT*(26+i*4)+i*430.0,2150.0);
    if(dir<0)x=2710-(x-560);
    double z=dir>0?198:214;
    float cr=(i%3==0)?0.9f:(i%3==1?0.15f:0.95f);
    float cg=(i%3==0)?0.2f:(i%3==1?0.5f:0.8f);
    float cb=(i%3==0)?0.2f:(i%3==1?0.95f:0.25f);
    boxAt(x,0.55,z,7.5,1.9,3.4,cr,cg,cb);
    boxAt(x,2.45,z,4.2,1.7,3.0,0.12f,0.22f,0.38f);
    boxAt(x+dir*3.85,1.0,z-1.0,0.35,0.7,0.8,1,0.95f,0.7f,1,true);
    boxAt(x+dir*3.85,1.0,z+1.0,0.35,0.7,0.8,1,0.95f,0.7f,1,true);
    boxAt(x-dir*3.85,1.0,z,0.35,0.7,2.4,1,0.15f,0.15f,1,true);
  }
  // Segelboot auf dem See (Kreis fahren, schaukelt auf den Wellen)
  {
    double bx,bz,fx,fz;boatPos(bx,bz,fx,fz); // wie Physik-Quelle
    double by=waterY(bx,bz); // inkl. dynamischer Wellen (Kielwasser)
    double rx=-fz,rz=fx;
    // Boot schaukelt echt auf den Wellen: Steigung an Bug/Heck und
    // beiden Seiten aus derselben Wellenformel wie die Physik.
    double wsx=0,wsz=0;waterSlope(bx,bz,wsx,wsz);
    double boatPitch=(wsx*fx+wsz*fz)*0.85;   // Bug hoch/runter
    double boatRoll=(wsx*rx+wsz*rz)*0.85;    // Seite hoch/runter
    auto bp=[&](double f,double r,double y){
      return Vec3{(float)(bx+fx*f+rx*r),
                  (float)(by+y+f*boatPitch+r*boatRoll),
                  (float)(bz+fz*f+rz*r)};};
    float hr=0.92f,hg=0.94f,hb=0.97f;dayTint(hr,hg,hb);
    quad(bp(9,0,0.6),bp(-8,3.2,0.6),bp(-8,-3.2,0.6),bp(9,0,0.6),hr,hg,hb);
    quad(bp(9,0,2.2),bp(-8,3.2,2.2),bp(-8,3.2,0.6),bp(9,0,0.6),0.15f,0.45f,0.9f);
    quad(bp(9,0,0.6),bp(-8,-3.2,0.6),bp(-8,-3.2,2.2),bp(9,0,2.2),0.15f,0.45f,0.9f);
    quad(bp(-8,3.2,0.6),bp(-8,-3.2,0.6),bp(-8,-3.2,2.2),bp(-8,3.2,2.2),hr,hg,hb);
    // Mast + Segel (weht leicht)
    double sway=sin(simT*1.3)*0.7;
    quad(bp(1,0,2.2),bp(1.35,0,2.2),bp(1.35+sway*0.2,0,17),bp(1+sway*0.2,0,17),
         0.45f,0.38f,0.30f);
    float sr2=0.98f,sg2=0.97f,sb2=0.94f;dayTint(sr2,sg2,sb2);
    tri(bp(1.2,0,16.6),bp(1.2,0,3.0),bp(-7.4,sway,3.2),sr2,sg2,sb2);
    tri(bp(1.2,0,15.8),bp(8.4,sway*0.6,3.0),bp(1.2,0,3.0),0.95f,0.55f,0.15f);
    // Kielwasser-Schaum
    quad(bp(-8,2.6,0.25),bp(-30,5.5,0.25),bp(-30,-5.5,0.25),bp(-8,-2.6,0.25),
         0.94f,0.98f,1,0.30f);
  }
  // Vogelschwarm kreist ueber dem Flughafen (Fluegel schlagen)
  {
    double ca=simT*0.055;
    double cx2=sin(ca)*760,cz2=cos(ca)*760,cy2=215+sin(simT*0.4)*26;
    double fx=cos(ca),fz=-sin(ca),rx=-fz,rz=fx;
    for(int i=0;i<9;i++){
      int row=(i+1)/2,side=(i%2)?1:-1;
      if(i==0){row=0;side=0;}
      double px=cx2-fx*row*17+rx*side*row*15;
      double pz=cz2-fz*row*17+rz*side*row*15;
      double py=cy2+row*1.6+sin(simT*2.1+i)*1.3;
      double flap=sin(simT*9.5+i*1.7)*2.6;
      float br=0.16f,bg=0.18f,bb=0.24f;dayTint(br,bg,bb);
      Vec3 nose{(float)(px+fx*3.4),(float)py,(float)(pz+fz*3.4)};
      Vec3 tail{(float)(px-fx*3.0),(float)py,(float)(pz-fz*3.0)};
      Vec3 wl{(float)(px-rx*6.4),(float)(py+flap),(float)(pz-rz*6.4)};
      Vec3 wr{(float)(px+rx*6.4),(float)(py+flap),(float)(pz+rz*6.4)};
      tri(nose,tail,wl,br,bg,bb);tri(nose,wr,tail,br,bg,bb);
    }
  }
  // Windsack an der Bahn (dreht + flattert im Wind)
  {
    double wx=96,wz=780;
    boxAt(wx,0,wz,0.7,13,0.7,0.85f,0.87f,0.9f);
    // Windsack zeigt denselben Wind wie die Physik: Richtung =
    // wohin der Wind weht, Sack haengt bei wenig Wind, steht bei
    // Boeen fast waagerecht und flattert staerker.
    double swx=0,swz=0,sgust=0.5;windVec(0,swx,swz,sgust);
    double windSpd=sqrt(swx*swx+swz*swz);
    double wa=atan2(swx,swz);
    double fx=sin(wa),fz=cos(wa),rx=-fz,rz=fx;
    double lift=clampd(windSpd/7.0,0.12,1.0); // 0=haengt,1=waagerecht
    for(int k=0;k<4;k++){
      double f0=k*2.6,f1=(k+1)*2.6;
      double r0=1.55-k*0.30,r1=1.55-(k+1)*0.30;
      double droop0=-k*k*0.55*(1.0-lift)
                    +sin(simT*(4+sgust*5)+k)*(0.06+sgust*0.20);
      double droop1=-(k+1)*(k+1)*0.55*(1.0-lift)
                    +sin(simT*(4+sgust*5)+k+1)*(0.06+sgust*0.20);
      float cr=(k%2)?0.96f:0.98f,cg=(k%2)?0.96f:0.48f,cb=(k%2)?0.96f:0.10f;
      dayTint(cr,cg,cb);
      quad({(float)(wx+fx*f0-rx*r0),(float)(12.4+droop0),(float)(wz+fz*f0-rz*r0)},
           {(float)(wx+fx*f0+rx*r0),(float)(12.4+droop0),(float)(wz+fz*f0+rz*r0)},
           {(float)(wx+fx*f1+rx*r1),(float)(12.4+droop1),(float)(wz+fz*f1+rz*r1)},
           {(float)(wx+fx*f1-rx*r1),(float)(12.4+droop1),(float)(wz+fz*f1-rz*r1)},
           cr,cg,cb);
    }
  }
  // Radar auf dem Tower dreht sich + Leuchtfeuer blinkt
  {
    double ra=simT*0.85;
    double fx=sin(ra),fz=cos(ra);
    quad({(float)(215-fx*9),79.5f,(float)(-500-fz*9)},
         {(float)(215+fx*9),79.5f,(float)(-500+fz*9)},
         {(float)(215+fx*9),82.5f,(float)(-500+fz*9)},
         {(float)(215-fx*9),82.5f,(float)(-500-fz*9)},0.9f,0.92f,0.95f);
    if(fmod(simT,2.0)<0.22)
      boxAt(215,84,-500,2.2,2.2,2.2,0.2f,1,0.4f,1,true);
    else if(fmod(simT,2.0)>1.0&&fmod(simT,2.0)<1.22)
      boxAt(215,84,-500,2.2,2.2,2.2,1,1,1,1,true);
  }
  // Missions-Ring: pulsierender Ring + Lichtsäule zum Ziel
  {
    double tx,ty,tz;
    if(missionTarget(tx,ty,tz)){
      double pulse=1+0.06*sin(simT*3.2);
      double rr=MISSIONS[missionIdx].radius*0.55*pulse;
      // Ring in der Ebene Richtung Heimat (gut sichtbar beim Anflug)
      double ang=atan2(tx,-tz);
      double rx=cos(ang),rz=sin(ang);
      for(int i=0;i<28;i++){
        double a0=2*PI*i/28,a1=2*PI*(i+1)/28;
        auto rp=[&](double a,double rad){
          return Vec3{(float)(tx+rx*cos(a)*rad),
                      (float)(ty+sin(a)*rad),
                      (float)(tz+rz*cos(a)*rad)};};
        float cr=1.0f,cg=0.78f+0.18f*sin(simT*4+i),cb=0.22f;
        quad(rp(a0,rr-14),rp(a1,rr-14),rp(a1,rr+14),rp(a0,rr+14),
             cr,cg,cb,0.92f);
      }
      // Lichtsäule vom Boden zum Ring (findet man von weitem)
      double gy=std::max(terrainH(tx,tz),WATER_Y);
      quad({(float)tx-16,(float)gy,(float)tz},
           {(float)tx+16,(float)gy,(float)tz},
           {(float)tx+16,(float)ty,(float)tz},
           {(float)tx-16,(float)ty,(float)tz},
           1.0f,0.82f,0.30f,0.16f);
      quad({(float)tx,(float)gy,(float)tz-16},
           {(float)tx,(float)gy,(float)tz+16},
           {(float)tx,(float)ty,(float)tz+16},
           {(float)tx,(float)ty,(float)tz-16},
           1.0f,0.82f,0.30f,0.16f);
    }
  }
  // Wetter-Partikel in 3D um das Flugzeug - bewusst MODERAT:
  // Regen 64 duenne Streifen, Schnee 72 Flocken, Sicht bleibt gut.
  {
    int wx=effectiveWeather();
    bool eco=rendererId=="directx11-eco"||safeMode;
    if(wx==1||wx==2){
      int n=eco?36:(wx==1?64:72);
      for(int i=0;i<n;i++){
        double hx=hash01(i,17,0xABCULL),hz=hash01(i,29,0xDEFULL);
        double hy=hash01(i,43,0x123ULL);
        double fall=wx==1?95.0:11.0;
        double yy=fmod(hy*260-simT*fall,260.0);if(yy<0)yy+=260;
        double px=P.x+(hx-0.5)*520+sin(simT*0.7+i)*6;
        double pz=P.z+(hz-0.5)*520;
        double py=P.y-90+yy;
        if(wx==1){ // Regenstreifen, leicht schraeg, halbtransparent
          Vec3 c{(float)px,(float)py,(float)pz};
          Vec3 r=vscale(camRight,0.35f);
          quad(vadd(c,r),vsub(c,r),
               vadd(vsub(c,r),Vec3{2.2f,-17,0}),
               vadd(vadd(c,r),Vec3{2.2f,-17,0}),
               0.70f,0.84f,1.0f,0.30f);
        }else{ // Schneeflocke als weiches Billboard, treibt sanft
          double sway=sin(simT*1.3+i*2.1)*7;
          Vec3 c{(float)(px+sway),(float)py,(float)pz};
          float sz=1.5f+(i%3)*0.7f;
          quad(vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,-sz))),
               vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,-sz))),
               vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,sz))),
               vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,sz))),
               0.97f,0.98f,1.0f,0.62f);
        }
      }
    }
  }
  // Vulkan-Rauch: steigt aus dem Krater, wenn Map VULKAN aktiv
  if(biomeIdx==9){
    double cy=terrainH(4200,-3800);
    for(int i=0;i<9;i++){
      double t=fmod(simT*0.055+i/9.0,1.0);
      double px=4200+sin(i*2.4+simT*0.3)*60+t*420;
      double pz=-3800+cos(i*1.9)*60+t*260;
      double py=cy+60+t*620;
      float sz=(float)(46+t*150);
      float a=(float)(0.34*(1-t));
      Vec3 c{(float)px,(float)py,(float)pz};
      quad(vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,-sz))),
           vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,-sz))),
           vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,sz))),
           vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,sz))),
           0.42f,0.40f,0.42f,a);
    }
    // Lava-Gluehen pulsiert im Krater
    float glow=0.75f+0.25f*sin(simT*2.6);
    boxAt(4200,cy+16,-3800,300,10,300,1.0f,0.45f*glow,0.10f,0.85f,true);
  }
  // Anflug-Blitzlichter laufen der Reihe nach zur Bahn ("Rabbit")
  for(int i=0;i<6;i++){
    double ph=fmod(simT*1.6-i*0.16,1.0);
    if(ph<0.09)boxAt(0,5.5,1500-i*104.0,3.2,3.2,3.2,1,1,1,1,true);
  }
}
// Partikel als weiche Billboards zur Kamera
static void buildParticles(){
  cur=&planeVerts;
  for(auto&q:particles){
    float fade=(float)clampd(q.life/q.maxLife,0,1);
    float a=q.a*fade;
    if(a<0.015f)continue;
    Vec3 c{(float)q.x,(float)q.y,(float)q.z};
    float sz=(float)q.size;
    quad(vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,-sz))),
         vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,-sz))),
         vadd(c,vadd(vscale(camRight,sz),vscale(camUpVec,sz))),
         vadd(c,vadd(vscale(camRight,-sz),vscale(camUpVec,sz))),
         q.r,q.g,q.b,a);
  }
}

static void buildDebris(){
  cur=&planeVerts;
  for(auto&d:debris){
    double fx=sin(d.yaw),fz=cos(d.yaw),rx2=-fz,rz2=fx;
    double ca=cos(d.ang),sa=sin(d.ang);
    // 8 Ecken eines rotierenden Kastens (Truemmerteil)
    Vec3 c[8];
    for(int i=0;i<8;i++){
      double lx=(i&1?0.5:-0.5)*d.sx,ly=(i&2?0.5:-0.5)*d.sy,
             lz=(i&4?0.5:-0.5)*d.sz;
      double y2=ly*ca-lz*sa,z2=ly*sa+lz*ca;
      c[i]={(float)(d.x+lx*rx2+z2*fx),(float)(d.y+y2),
            (float)(d.z+lx*rz2+z2*fz)};
    }
    float r=d.r,g=d.g,b=d.b;dayTint(r,g,b);
    quad(c[2],c[3],c[7],c[6],r,g,b);
    quad(c[1],c[0],c[4],c[5],r,g,b);
    quad(c[0],c[2],c[6],c[4],r,g,b);
    quad(c[3],c[1],c[5],c[7],r,g,b);
    quad(c[4],c[6],c[7],c[5],r,g,b);
    quad(c[0],c[1],c[3],c[2],r,g,b);
  }
}
// Fein-Details fuer jedes Modell: Pitot-Rohr, Antennen, APU-
// Auslass, Formationslichter, Panel-Linien am Rumpf. Sitzen am
// Modell und bewegen sich mit (kein 2D-Overlay).
static void buildModelDetails(){
  if(isHeli()||isStealthBomber())return; // eigene Silhouetten
  double L=ac().len,S=ac().span;
  float ar,ag,ab;accentCol(ar,ag,ab);
  // Pitot-Rohr an der Nase + AOA-Sonde seitlich
  pBox(0,-0.15,-L*0.50-1.1,0.16,0.16,2.4,0.75f,0.78f,0.82f);
  pBox(S*0.045,0.25,-L*0.38,0.14,0.14,1.1,0.75f,0.78f,0.82f);
  // Antennen: GPS-Dom + Blattantenne oben, Bauchantenne unten
  pBox(0,2.05,-L*0.05,1.5,0.55,2.6,0.92f,0.94f,0.97f);
  pQuad(-0.10,2.25,L*0.16,0.10,2.25,L*0.16,0.10,3.15,L*0.20,-0.10,3.15,L*0.20,
        0.30f,0.33f,0.38f);
  pQuad(-0.10,-2.15,-L*0.02,0.10,-2.15,-L*0.02,0.10,-2.85,L*0.02,-0.10,-2.85,L*0.02,
        0.30f,0.33f,0.38f);
  // APU-Auslass am Heck (dunkles Rohr) + Heckmast
  pBox(S*0.028,0.55,L*0.465,0.55,0.55,1.3,0.16f,0.17f,0.20f);
  // Panel-Linien: Ringe um den Rumpf als schmale dunkle Baender
  for(int k=0;k<5;k++){
    double z=-L*0.30+k*L*0.15;
    for(int sd=-1;sd<=1;sd+=2)
      pQuad(sd*2.02,-1.55,z,sd*2.02,-1.55,z+0.16,sd*2.02,1.55,z+0.16,
            sd*2.02,1.55,z,0.72f,0.75f,0.80f);
  }
  // Formationslichter an den Fluegelspitzen (nachts sichtbar)
  if(dayMode==2){
    pBox(-S*0.495,0.15,L*0.06,1.7,0.22,0.5,0.35f,0.95f,0.55f,2);
    pBox( S*0.495,0.15,L*0.06,1.7,0.22,0.5,0.35f,0.95f,0.55f,2);
  }
  // Akzentstreifen auf den Fluegel-Oberseiten (Lackierung lesbar)
  for(int sd=-1;sd<=1;sd+=2)
    pQuad(sd*S*0.14,0.62,L*0.02,sd*S*0.44,1.05+wingFlex,L*0.10,
          sd*S*0.44,1.05+wingFlex,L*0.16,sd*S*0.14,0.62,L*0.08,ar,ag,ab);
}
static void buildPlane(){
  cur=&planeVerts;planeVerts.clear();
  // Fluegel-Flex aus Tempo + Last (ziehen/Kurve biegt nach oben)
  double load=P.airborne?(0.35+fabs(inP)*0.75+fabs(P.roll)*0.55):0.16;
  wingFlex=clampd(load*clampd(P.speed/170.0,0,1.25),0,1.7);
  // Cockpit-Kamera: eigenes Modell ausblenden (ausser im Hauptmenue,
  // dort kreist die Kamera ums Flugzeug und man will es sehen).
  // Lebendige Welt + Partikel sieht man auch aus dem Cockpit.
  if(!((camMode==1||camMode==4)&&menuState!=MS_MAIN)){
    switch(ac().model){
      case 1:buildJet();break;
      case 2:buildProp();break;
      case 3:buildJumbo();break;
      case 4:buildHeli();break;
      case 0:buildAirliner();break;
      case 11:buildStealthBomber();break;
      case 12:buildMachJet();break;
      default:buildGeneric();break;
    }
    buildModelDetails();
  }
  buildDynamicWorld();
  buildRemotePlanes();
  buildDebris();
  buildParticles();
}

// ---------- HUD mit echter Pixel-Schrift (5x7), gross und lesbar ----------
static const char* glyph(char c){
  switch(toupper((unsigned char)c)){
  case 'A':return "01110""10001""10001""11111""10001""10001""10001";
  case 'B':return "11110""10001""10001""11110""10001""10001""11110";
  case 'C':return "01110""10001""10000""10000""10000""10001""01110";
  case 'D':return "11100""10010""10001""10001""10001""10010""11100";
  case 'E':return "11111""10000""10000""11110""10000""10000""11111";
  case 'F':return "11111""10000""10000""11110""10000""10000""10000";
  case 'G':return "01110""10001""10000""10111""10001""10001""01111";
  case 'H':return "10001""10001""10001""11111""10001""10001""10001";
  case 'I':return "01110""00100""00100""00100""00100""00100""01110";
  case 'J':return "00111""00010""00010""00010""00010""10010""01100";
  case 'K':return "10001""10010""10100""11000""10100""10010""10001";
  case 'L':return "10000""10000""10000""10000""10000""10000""11111";
  case 'M':return "10001""11011""10101""10101""10001""10001""10001";
  case 'N':return "10001""11001""10101""10011""10001""10001""10001";
  case 'O':return "01110""10001""10001""10001""10001""10001""01110";
  case 'P':return "11110""10001""10001""11110""10000""10000""10000";
  case 'Q':return "01110""10001""10001""10001""10101""10010""01101";
  case 'R':return "11110""10001""10001""11110""10100""10010""10001";
  case 'S':return "01111""10000""10000""01110""00001""00001""11110";
  case 'T':return "11111""00100""00100""00100""00100""00100""00100";
  case 'U':return "10001""10001""10001""10001""10001""10001""01110";
  case 'V':return "10001""10001""10001""10001""10001""01010""00100";
  case 'W':return "10001""10001""10001""10101""10101""11011""10001";
  case 'X':return "10001""01010""00100""00100""00100""01010""10001";
  case 'Y':return "10001""10001""01010""00100""00100""00100""00100";
  case 'Z':return "11111""00001""00010""00100""01000""10000""11111";
  case '0':return "01110""10001""10011""10101""11001""10001""01110";
  case '1':return "00100""01100""00100""00100""00100""00100""01110";
  case '2':return "01110""10001""00001""00010""00100""01000""11111";
  case '3':return "11111""00010""00100""00010""00001""10001""01110";
  case '4':return "00010""00110""01010""10010""11111""00010""00010";
  case '5':return "11111""10000""11110""00001""00001""10001""01110";
  case '6':return "00110""01000""10000""11110""10001""10001""01110";
  case '7':return "11111""00001""00010""00100""01000""01000""01000";
  case '8':return "01110""10001""10001""01110""10001""10001""01110";
  case '9':return "01110""10001""10001""01111""00001""00010""01100";
  case '-':return "00000""00000""00000""11111""00000""00000""00000";
  case '+':return "00000""00100""00100""11111""00100""00100""00000";
  case '/':return "00001""00010""00010""00100""01000""01000""10000";
  case '.':return "00000""00000""00000""00000""00000""01100""01100";
  case ':':return "00000""01100""01100""00000""01100""01100""00000";
  case '%':return "11001""11010""00010""00100""01000""01011""10011";
  case '!':return "00100""00100""00100""00100""00100""00000""00100";
  case '?':return "01110""10001""00001""00110""00100""00000""00100";
  case '(':return "00010""00100""01000""01000""01000""00100""00010";
  case ')':return "01000""00100""00010""00010""00010""00100""01000";
  case '=':return "00000""00000""11111""00000""11111""00000""00000";
  case ',':return "00000""00000""00000""00000""01100""00100""01000";
  case '<':return "00010""00100""01000""10000""01000""00100""00010";
  case '>':return "01000""00100""00010""00001""00010""00100""01000";
  case '|':return "00100""00100""00100""00100""00100""00100""00100";
  case '_':return "00000""00000""00000""00000""00000""00000""11111";
  default: return "00000""00000""00000""00000""00000""00000""00000";
  }
}
static void hudQuad(float x,float y,float w,float h,float r,float g,float b,float a){
  if(hudVerts.size()>100000)return; // HUD bleibt im dynamischen Buffer
  if(winW<16||winH<16)return;
  float x0=x/winW*2-1,x1=(x+w)/winW*2-1,y0=1-y/winH*2,y1=1-(y+h)/winH*2;
  hudVerts.push_back({x0,y0,0,r,g,b,a,0,0,1,1,0});
  hudVerts.push_back({x1,y0,0,r,g,b,a,0,0,1,1,0});
  hudVerts.push_back({x0,y1,0,r,g,b,a,0,0,1,1,0});
  hudVerts.push_back({x1,y0,0,r,g,b,a,0,0,1,1,0});
  hudVerts.push_back({x1,y1,0,r,g,b,a,0,0,1,1,0});
  hudVerts.push_back({x0,y1,0,r,g,b,a,0,0,1,1,0});
}
static float textW(const char*s,float sc){return (float)strlen(s)*6*sc-sc;}
static void hudText(float x,float y,float sc,const char*s,
                    float r,float g,float b,float a=0.97f){
  if(!s)return;
  for(const char*p=s;*p;p++,x+=6*sc){
    const char*gl=glyph(*p);
    for(int row=0;row<7;row++)for(int col=0;col<5;col++)
      if(gl[row*5+col]=='1')
        hudQuad(x+col*sc,y+row*sc,sc*0.92f,sc*0.92f,r,g,b,a);
  }
}
static void hudTextC(float cx,float y,float sc,const char*s,
                     float r,float g,float b,float a=0.97f){
  hudText(cx-textW(s,sc)/2,y,sc,s,r,g,b,a);
}
// Liquid-Glass-Panel: dunkles Glas, helle Oberkante, Akzentlinie
static void hudPanel(float x,float y,float w,float h){
  hudQuad(x+3,y+4,w,h,0,0,0,0.35f);
  hudQuad(x,y,w,h,0.04f,0.09f,0.18f,0.78f);
  hudQuad(x,y,w,2,0.75f,0.92f,1,0.55f);
  hudQuad(x,y+h-3,w,3,0.15f,0.75f,1,0.85f);
  hudQuad(x,y,2,h,0.6f,0.85f,1,0.35f);
  hudQuad(x+w-2,y,2,h,0.6f,0.85f,1,0.35f);
}
static void hudLine(float x1,float y1,float x2,float y2,float w,
                    float r,float g,float b,float a){
  float dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy);if(l<1)return;
  float nx=-dy/l*w/2,ny=dx/l*w/2;
  auto ndc=[&](float x,float y){return Vec3{x/winW*2-1,1-y/winH*2,0};};
  Vec3 A=ndc(x1+nx,y1+ny),B=ndc(x2+nx,y2+ny),C=ndc(x2-nx,y2-ny),D=ndc(x1-nx,y1-ny);
  cur=&hudVerts;quad(A,B,C,D,r,g,b,a);
}

// ---------- Haupt-/Pause-Menue ----------
// Geometrie an EINER Stelle, damit Zeichnen und Maus-Klicks immer
// dieselben Zeilen treffen.
static const int MENU_ITEMS=19;
static void menuGeom(float u,float&px,float&py,float&pw,float&itemsY,float&rowH){
  pw=std::min(700*u,(float)winW-36);
  float ph=std::min(690*u,(float)winH-28);
  px=winW/2.0f-pw/2;py=winH/2.0f-ph/2;
  itemsY=py+120*u;rowH=26*u; // 19 Zeilen passen ueber die Fusszeile
}
static void menuItemText(int i,char*label,size_t ln,char*val,size_t vn){
  const char*dayNames[3]={"TAG","ABEND","NACHT"};
  val[0]=0;
  switch(i){
    case 0:snprintf(label,ln,"%s",menuState==MS_MAIN?"STARTEN":"WEITER FLIEGEN");break;
    case 1:snprintf(label,ln,"FLUGZEUG");
           snprintf(val,vn,"[ %d/%d %s ]",aircraft+1,AIRCRAFT_N,ac().name);break;
    case 2:snprintf(label,ln,"KATEGORIE");
           snprintf(val,vn,"< %s (%d) >",CAT_NAMES[categoryOf(aircraft)],
                    countCategory(categoryOf(aircraft)));break;
    case 3:snprintf(label,ln,"STARTORT / MAP");
           snprintf(val,vn,"< %d/%d %s >",spawnIdx+1,SPAWN_N,
                    SPAWN_NAMES[spawnIdx]);break;
    case 4:snprintf(label,ln,"MISSION");
           if(missionIdx>0)
             snprintf(val,vn,"< %s +%d >",MISSIONS[missionIdx].name,
                      MISSIONS[missionIdx].reward);
           else snprintf(val,vn,"< AUS (FREIER FLUG) >");break;
    case 5:snprintf(label,ln,"WETTER");
           snprintf(val,vn,"< %s >",weatherName());break;
    case 6:snprintf(label,ln,"WINTER/WEIHNACHTEN");
           snprintf(val,vn,"< %s >",winterOn()?"AN":"AUS");break;
    case 7:snprintf(label,ln,"WELT");
           snprintf(val,vn,"< %s >",worldMode?"UNENDLICH":"KLASSISCH");break;
    case 8:snprintf(label,ln,"TAGESZEIT");
           snprintf(val,vn,"< %s >",dayNames[dayMode]);break;
    case 9:snprintf(label,ln,"MUSIK");
           snprintf(val,vn,"< %s >",musicOn?"AN":"AUS");break;
    case 10:snprintf(label,ln,"SOUND");
           snprintf(val,vn,"< %s >",soundOn?"AN":"AUS");break;
    case 11:snprintf(label,ln,"VOLLE KONTROLLE (K)");
           snprintf(val,vn,"< %s >",fullControl?"AN":"AUS");break;
    case 12:snprintf(label,ln,"STALL (J)");
           snprintf(val,vn,"< %s >",stallOn?"AN":"AUS");break;
    case 13:snprintf(label,ln,"TRAEGHEIT (T)");
           snprintf(val,vn,"< %s >",inertiaOn?"AN":"AUS");break;
    case 14:snprintf(label,ln,"SHADER (O)");
           snprintf(val,vn,"< %s >",SHADER_NAMES[shaderPreset]);break;
    case 15:snprintf(label,ln,"MULTIPLAYER (L)");
           if(mpMode==0)snprintf(val,vn,"< AUS >");
           else snprintf(val,vn,"< %s RAUM %s %d SPIELER >",
                         mpMode==1?"LAN":"DIREKT",mpRoom.c_str(),
                         mpPeerCount()+1);
           break;
    case 16:snprintf(label,ln,"REPARATUR");
           snprintf(val,vn,P.damage>0?"< SCHADEN %.0f%% >":"< HEIL >",
                    P.damage);break;
    case 17:snprintf(label,ln,"NEUSTART");break;
    default:snprintf(label,ln,"BEENDEN");break;
  }
}
static void activateMenuItem(int i,int dir){
  if(dir==0)dir=1;
  sfxClick();
  switch(i){
    case 0:if(menuState==MS_MAIN)startAnimStart=simT;menuState=MS_PLAY;break;
    case 1:
      if(hangarOpenRequest){ // Karten-Grid oeffnen (MSFS/BeamNG-Stil)
        hangarReturn=menuState;menuState=MS_HANGAR;
        hangarCat=-1;hangarSel=aircraft; // ALLE: Position = Index
      }else setAircraft(aircraft+dir);
      break;
    case 2:{ // Kategorie wechseln: zum 1. Flugzeug der naechsten Kategorie
      int cat=((categoryOf(aircraft)+dir)%7+7)%7;
      for(int k=1;k<=AIRCRAFT_N;k++){
        int idx=(aircraft+k)%AIRCRAFT_N;
        if(categoryOf(idx)==cat){setAircraft(idx);break;}
      }
      break;}
    case 3:spawnIdx=((spawnIdx+dir)%SPAWN_N+SPAWN_N)%SPAWN_N;
           if(spawnIdx>=7)worldMode=0; // neue Maps = klassische Region
           worldDirty=true;worldColorsDirty=true;chunkInit=false;
           resetPlane();break;
    case 4:missionIdx=((missionIdx+dir)%MISSION_N+MISSION_N)%MISSION_N;
           resetMissionState();
           snprintf(P.msg,sizeof(P.msg),missionIdx>0?
             "MISSION: %s - %s (+%d Coins)":"MISSION AUS - freier Flug",
             MISSIONS[missionIdx].name,MISSIONS[missionIdx].goal,
             MISSIONS[missionIdx].reward);
           P.msgT=7;break;
    case 5:weatherMode=((weatherMode+dir)%4+4)%4;
           snprintf(P.msg,sizeof(P.msg),"Wetter: %s (Sicht bleibt gut)",
                    weatherName());P.msgT=4;break;
    case 6:winterEvent=!winterEvent;
           worldDirty=true;worldColorsDirty=true;chunkInit=false;
           snprintf(P.msg,sizeof(P.msg),winterOn()?
             "WINTER/WEIHNACHTEN AN - Schnee, Baum + Lichter!":
             "WINTER/WEIHNACHTEN AUS - Deko ist weg");
           P.msgT=5;break;
    case 7: // Welt wechseln: sicher am Startort neu beginnen, damit
           // man nicht ploetzlich in einem Berg der anderen Welt steckt
      worldMode=worldMode?0:1;worldColorsDirty=true;worldDirty=true;
      chunkInit=false;resetPlane();
      snprintf(P.msg,sizeof(P.msg),worldMode?
        "UNENDLICHE WELT - Chunk-Streaming, Heimat in der Mitte!":
        "KLASSISCHE WELT - 18 km wie immer");
      P.msgT=5;break;
    case 8:dayMode=((dayMode+dir)%3+3)%3;
           worldDirty=true;worldColorsDirty=true;break;
    case 9:musicOn=!musicOn;break;
    case 10:soundOn=!soundOn;break;
    case 11:setFullControl(!fullControl);break;
    case 12:setStallOn(!stallOn);break;
    case 13:setInertiaOn(!inertiaOn);break;
    case 14:setShaderPreset(shaderPreset+dir);break;
    case 15:mpSetMode(mpMode+dir);break;
    case 16:
      if(P.crashed){resetPlane();
        snprintf(P.msg,sizeof(P.msg),"REPARIERT + NEUSTART - wie neu!");
      }else{repairPlane();
        snprintf(P.msg,sizeof(P.msg),
          "REPARIERT! Zonen heil, Teile wieder dran.");}
      P.msgT=5;menuState=MS_PLAY;break;
    case 17:resetPlane();menuState=MS_PLAY;break;
    case 18:running=false;break;
  }
  saveSettings(); // jede Menue-Aenderung sofort speichern
}
// ---------- Flugzeug-Vorschau mit Bild (Menue) ----------
// Seiten-Silhouette pro Archetyp in Lackierungsfarbe vor Himmel/
// Bergen/Bahn, darunter Werte-Balken und eine Miniaturen-Leiste
// (2 davor, aktuell, 2 danach) - Auswahl wie in grossen Spielen,
// aber alles prozedural gezeichnet, keine Bilddateien noetig.
static void drawSilhouette(int idx,float x,float y,float w,float h,
                           float alpha){
  const AircraftInfo&ai=AIRCRAFT[((idx%AIRCRAFT_N)+AIRCRAFT_N)%AIRCRAFT_N];
  int save=aircraft;aircraft=((idx%AIRCRAFT_N)+AIRCRAFT_N)%AIRCRAFT_N;
  float ar,ag,ab;accentCol(ar,ag,ab);aircraft=save;
  float cx=x+w/2, cy=y+h*0.58f;
  float L=w*0.86f;                       // Laenge im Bild
  float th=h*(ai.model==4?0.20f:0.13f);  // Rumpf-Dicke
  auto ln=[&](float x1,float y1,float x2,float y2,float wd,
              float r,float g,float b){
    hudLine(cx+x1*L,cy+y1*h,cx+x2*L,cy+y2*h,wd,r,g,b,alpha);};
  // Rumpf (Nase links, Heck rechts) als dicke Linie + Bauch
  ln(-0.50f,0.02f,0.42f,-0.06f,th,0.93f,0.95f,0.98f);
  ln(-0.46f,0.10f,0.40f,0.03f,th*0.55f,ar,ag,ab);       // Lackierung
  ln(-0.50f,-0.03f,-0.34f,-0.10f,th*0.6f,0.10f,0.22f,0.42f); // Cockpit
  if(ai.model==4){ // Heli: Rotor + Heckausleger + Kufen
    float rot=(float)fmod(simT*2.2,1.0);
    ln(-0.52f,-0.34f,0.52f,-0.34f,3.2f,0.25f,0.28f,0.34f);
    ln(-0.52f*rot,-0.30f,0.52f*rot,-0.30f,2.0f,0.5f,0.55f,0.62f);
    ln(0, -0.34f,0,-0.12f,4,0.3f,0.33f,0.4f);
    ln(0.30f,-0.04f,0.52f,-0.16f,th*0.42f,0.85f,0.88f,0.92f);
    ln(0.52f,-0.30f,0.52f,-0.02f,3.5f,ar,ag,ab);
    ln(-0.34f,0.30f,0.30f,0.30f,3.5f,0.35f,0.38f,0.44f);
    ln(-0.22f,0.16f,-0.26f,0.30f,3,0.35f,0.38f,0.44f);
    ln(0.18f,0.16f,0.24f,0.30f,3,0.35f,0.38f,0.44f);
    return;
  }
  if(ai.model==11){ // Stealth-Bomber: Nurfluegler-Dreieck
    ln(-0.50f,0.10f,0.46f,-0.22f,th*0.8f,0.16f,0.18f,0.24f);
    ln(-0.50f,0.10f,0.46f,0.30f,th*0.8f,0.20f,0.22f,0.28f);
    ln(-0.18f,0.02f,0.20f,0.02f,th*0.5f,ar,ag,ab);
    return;
  }
  // Tragflaeche (Segler: sehr lang + schmal, Jet: Delta)
  float wingY=ai.model==7?-0.16f:(ai.model==9?-0.20f:0.10f);
  float wingLen=ai.model==7?0.34f:0.24f;
  ln(-0.06f,wingY,0.16f,wingY+wingLen,h*0.055f,0.80f,0.84f,0.90f);
  ln(0.16f,wingY+wingLen,0.20f,wingY+wingLen-0.10f,3.5f,ar,ag,ab);
  if(ai.model==9){ // Doppeldecker: zweite Flaeche + Streben
    ln(-0.06f,0.14f,0.14f,0.34f,h*0.05f,0.80f,0.84f,0.90f);
    ln(-0.02f,-0.18f,0.02f,0.16f,2.2f,0.4f,0.36f,0.3f);
    ln(0.10f,-0.02f,0.12f,0.28f,2.2f,0.4f,0.36f,0.3f);
  }
  // Leitwerk
  ln(0.40f,-0.08f,0.50f,-0.34f,h*0.06f,ar,ag,ab);
  ln(0.38f,0.02f,0.52f,0.14f,h*0.045f,0.85f,0.88f,0.92f);
  // Triebwerke / Propeller / Schwimmer
  if(ai.engines>0&&ai.model!=2&&ai.model!=9){
    for(int e=0;e<std::min(ai.engines,2);e++)
      ln(-0.16f+e*0.05f,0.20f+e*0.05f,0.02f+e*0.05f,0.20f+e*0.05f,
         th*0.62f,0.55f,0.59f,0.66f);
  }
  if(ai.model==2||ai.model==9||ai.model==6){ // Propeller-Scheibe
    float pa=(float)sin(simT*28)*0.30f;
    ln(-0.52f,-0.34f,-0.52f,0.34f,2.6f,0.45f,0.48f,0.54f);
    ln(-0.52f,pa,-0.52f,-pa,3.4f,0.2f,0.2f,0.24f);
  }
  if(ai.model==8){ // Schwimmer
    ln(-0.42f,0.32f,0.34f,0.32f,h*0.07f,ar,ag,ab);
    ln(-0.20f,0.14f,-0.24f,0.30f,3,0.4f,0.43f,0.5f);
    ln(0.16f,0.14f,0.20f,0.30f,3,0.4f,0.43f,0.5f);
  }
  // Fensterband
  for(int k=0;k<7;k++)
    hudQuad(cx+(-0.30f+k*0.085f)*L,cy-0.045f*h,4.5f,4.5f,
            0.12f,0.28f,0.5f,alpha);
}
static void buildAircraftPreview(float u,float px,float py,float pw,float ph){
  // Karte rechts neben dem Menue, wenn Platz ist; sonst unten
  // als breites Band ueber der Fusszeile.
  float cw=330*u, ch=ph;
  float cx2=px+pw+16*u, cy2=py;
  if(cx2+cw>winW-10){
    cw=std::min(pw,winW-36.0f);ch=210*u;
    cx2=winW/2.0f-cw/2;cy2=winH-ch-12*u;
  }
  hudPanel(cx2,cy2,cw,ch);
  float ix=cx2+16*u, iw=cw-32*u;
  // Bild: Himmel-Verlauf, Sonne, Wolken, Berge, Bahn
  float iy=cy2+14*u, ih=std::min(230*u,ch*0.42f);
  for(int k=0;k<10;k++){
    float t=k/10.0f;
    hudQuad(ix,iy+ih*t/1.0f*0.1f*10/10,iw,ih/10+1,
            0.16f+0.30f*t,0.42f+0.30f*t,0.85f-0.10f*t,0.95f);
  }
  hudQuad(ix+iw*0.78f,iy+ih*0.12f,26*u,26*u,1,0.88f,0.45f,0.95f); // Sonne
  for(int k=0;k<3;k++){
    float wx=ix+iw*(0.10f+k*0.30f)+sinf((float)simT*0.4f+k)*6*u;
    hudQuad(wx,iy+ih*(0.16f+k*0.10f),64*u,13*u,1,1,1,0.75f);
    hudQuad(wx+14*u,iy+ih*(0.16f+k*0.10f)-8*u,38*u,11*u,1,1,1,0.75f);
  }
  for(int k=0;k<5;k++){ // Berge
    float bx=ix+iw*k/5.0f, bh=ih*(0.34f+0.13f*((k*37)%3)/2.0f);
    hudLine(bx,iy+ih*0.86f,bx+iw*0.11f,iy+ih*0.86f-bh,iw*0.10f,
            0.30f,0.42f,0.52f,0.9f);
    hudLine(bx+iw*0.11f,iy+ih*0.86f-bh,bx+iw*0.22f,iy+ih*0.86f,
            iw*0.10f,0.24f,0.36f,0.46f,0.9f);
  }
  hudQuad(ix,iy+ih*0.86f,iw,ih*0.14f,0.20f,0.22f,0.26f,0.98f); // Bahn
  for(int k=0;k<6;k++)
    hudQuad(ix+iw*(0.06f+k*0.16f),iy+ih*0.925f,iw*0.07f,3.5f*u,
            1,1,1,0.9f);
  drawSilhouette(aircraft,ix,iy+ih*0.08f,iw,ih*0.78f,0.98f);
  float ty=iy+ih+16*u;
  char buf[96];
  float nsc=2.9f*u;
  if(textW(ac().name,nsc)>iw)nsc=iw/textW(ac().name,1);
  hudTextC(cx2+cw/2,ty,nsc,ac().name,1,1,1);
  snprintf(buf,sizeof(buf),"%s - %d/%d - %s",CAT_NAMES[categoryOf(aircraft)],
           aircraft+1,AIRCRAFT_N,
           ac().engines==0?"KEIN MOTOR":(ac().engines==1?"1 MOTOR":"MOTOREN"));
  if(ac().engines>1)snprintf(buf,sizeof(buf),"%s - %d/%d - %d MOTOREN",
                             CAT_NAMES[categoryOf(aircraft)],
                             aircraft+1,AIRCRAFT_N,ac().engines);
  hudTextC(cx2+cw/2,ty+34*u,1.9f*u,buf,0.55f,0.85f,1,0.95f);
  // Werte-Balken: Tempo / Schub / Wendigkeit / Langsamflug
  struct Bar{const char*label;double v;float r,g,b;};
  Bar bars[4]={{"TEMPO",clampd(ac().maxSpeed/620.0,0.05,1),0.35f,0.8f,1},
               {"SCHUB",clampd(ac().thrust/130.0,0.05,1),1,0.72f,0.25f},
               {"WENDIG",clampd(ac().rollRate/3.2,0.05,1),0.45f,1,0.6f},
               {"LANGSAM",ac().model==4?1.0:
                 clampd(1.0-ac().stall/80.0,0.05,1),0.85f,0.6f,1}};
  float by=ty+66*u;
  for(int i=0;i<4;i++){
    float y=by+i*30*u;
    if(y+24*u>cy2+ch-96*u)break;
    hudText(ix,y,1.9f*u,bars[i].label,0.75f,0.85f,0.95f);
    float bx2=ix+118*u,bw=iw-118*u;
    hudQuad(bx2,y+2*u,bw,12*u,0.16f,0.22f,0.34f,0.95f);
    hudQuad(bx2,y+2*u,(float)(bw*bars[i].v),12*u,
            bars[i].r,bars[i].g,bars[i].b,0.98f);
  }
  snprintf(buf,sizeof(buf),"SPANNW. %.0f M - LAENGE %.0f M - STALL %.0f KT",
           ac().span,ac().len,ac().stall*1.944);
  float ssc=1.8f*u;
  if(textW(buf,ssc)>iw)ssc=iw/textW(buf,1);
  hudTextC(cx2+cw/2,cy2+ch-88*u,ssc,buf,0.8f,0.9f,1,0.9f);
  // Miniaturen-Leiste: -2 -1 [aktuell] +1 +2
  float tw=(iw-4*8*u)/5.0f, th2=52*u, tx=ix, tyy=cy2+ch-th2-14*u;
  for(int k=-2;k<=2;k++){
    float x=tx+(k+2)*(tw+8*u);
    bool cur2=(k==0);
    hudQuad(x,tyy,tw,th2,cur2?0.10f:0.05f,cur2?0.35f:0.12f,
            cur2?0.70f:0.28f,cur2?0.95f:0.80f);
    if(cur2)hudQuad(x,tyy,tw,3*u,1,0.8f,0.3f,0.98f);
    drawSilhouette(aircraft+k,x+3*u,tyy+4*u,tw-6*u,th2-16*u,
                   cur2?0.98f:0.65f);
    const char*sn=AIRCRAFT[((aircraft+k)%AIRCRAFT_N+AIRCRAFT_N)
                           %AIRCRAFT_N].shortName;
    float tsc=1.25f*u;
    if(textW(sn,tsc)>tw-4*u)tsc=(tw-4*u)/textW(sn,1);
    hudTextC(x+tw/2,tyy+th2-13*u,tsc,sn,1,1,1,cur2?0.98f:0.7f);
  }
}

// ---------- Hangar: Flugzeug-Karten-Grid (MSFS/BeamNG-Stil) ----------
// Oben Kategorie-Tabs (ALLE + 7 Kategorien mit Anzahl), darunter
// Karten-Grid: jede Karte mit Bild (Himmel/Bahn/Silhouette in
// Lackierungsfarbe), Name, Kategorie und Werte-Mini-Balken
// (Tempo/Schub/Wendig). Unten Detail-Streifen zum markierten
// Flugzeug mit grossem Bild + allen Werten. Pfeile/WASD bewegen,
// Q/E oder Tabs wechseln Kategorie, Mausrad scrollt, Hover
// markiert, Klick/Enter waehlt aus und geht zurueck ins Menue,
// ESC geht ohne Wechsel zurueck. A/D im Menue blaettert weiter.
static std::vector<int> hangarList(){
  std::vector<int> v;
  for(int i=0;i<AIRCRAFT_N;i++)
    if(hangarCat<0||categoryOf(i)==hangarCat)v.push_back(i);
  return v;
}
static int hangarCols(){return winW>=1150?4:(winW>=820?3:2);}
static void hangarGeom(float u,float&gx,float&gy,float&gw,float&gh,
                       float&cw,float&ch,float&gap){
  gap=14*u;gx=28*u;gy=128*u;gw=winW-56*u;
  gh=winH-gy-196*u; // unten Detail-Streifen + Fusszeile
  int cols=hangarCols();
  cw=(gw-gap*(cols-1))/cols;
  ch=(gh-gap*2)/3.0f; // 3 Reihen sichtbar
}
static int hangarCardAt(int mx,int my){
  float u=(float)clampd(winH/720.0,0.75,1.5);
  float gx,gy,gw,gh,cw,ch,gap;hangarGeom(u,gx,gy,gw,gh,cw,ch,gap);
  int cols=hangarCols();
  std::vector<int> list=hangarList();
  int rows=(int)((list.size()+cols-1)/cols);
  int selRow=cols?hangarSel/cols:0;
  int firstRow=clampd(selRow-1,0,std::max(0,rows-3));
  for(int r=0;r<3;r++)for(int c=0;c<cols;c++){
    int pos=(firstRow+r)*cols+c;
    if(pos>=(int)list.size())continue;
    float x=gx+c*(cw+gap),y=gy+r*(ch+gap);
    if(mx>=x&&mx<x+cw&&my>=y&&my<y+ch)return pos;
  }
  return -1;
}
static int hangarTabAt(int mx,int my){
  float u=(float)clampd(winH/720.0,0.75,1.5);
  float tw=(winW-56*u-7*10*u)/8.0f;
  for(int i=0;i<8;i++){
    float x=28*u+i*(tw+10*u),y=76*u;
    if(mx>=x&&mx<x+tw&&my>=y&&my<y+38*u)return i-1; // -1=ALLE
  }
  return -99;
}
static void hangarSetCat(int cat){
  hangarCat=cat<-1?-1:(cat>6?6:cat);
  std::vector<int> list=hangarList();
  hangarSel=0;
  for(size_t i=0;i<list.size();i++)
    if(list[i]==aircraft){hangarSel=(int)i;break;}
  sfxClick();
}
static void hangarMove(int d){
  std::vector<int> list=hangarList();
  if(list.empty())return;
  hangarSel=((hangarSel+d)%(int)list.size()+(int)list.size())
            %(int)list.size();
  sfxClick();
}
static void hangarChoose(){
  std::vector<int> list=hangarList();
  if(list.empty())return;
  if(hangarSel<0)hangarSel=0;
  if(hangarSel>=(int)list.size())hangarSel=(int)list.size()-1;
  setAircraft(list[hangarSel]);
  saveSettings();
  menuState=hangarReturn;menuSel=1;
}
static void buildHangar(float u){
  hudQuad(0,0,(float)winW,(float)winH,0.02f,0.05f,0.12f,0.72f);
  hudPanel(14*u,14*u,winW-28*u,winH-28*u);
  hudText(28*u,26*u,4.2*u,"HANGAR - FLUGZEUG WAEHLEN",1,1,1);
  {
    char buf[96];
    std::vector<int> list=hangarList();
    snprintf(buf,sizeof(buf),"%d FLUGZEUGE - AKTIV: %s",
             (int)list.size(),ac().name);
    float sc=2.0*u;
    if(textW(buf,sc)>winW-560*u)sc=(winW-560*u)/textW(buf,1);
    hudText(winW-28*u-textW(buf,sc),34*u,sc,buf,0.55f,0.85f,1,0.95f);
  }
  // Kategorie-Tabs
  {
    float tw=(winW-56*u-7*10*u)/8.0f;
    for(int i=0;i<8;i++){
      int cat=i-1;bool sel=cat==hangarCat;
      float x=28*u+i*(tw+10*u),y=76*u;
      hudQuad(x,y,tw,38*u,sel?0.10f:0.05f,sel?0.45f:0.14f,
              sel?0.95f:0.30f,sel?0.95f:0.85f);
      if(sel)hudQuad(x,y,tw,3*u,1,0.8f,0.3f,0.98f);
      char buf[48];
      if(cat<0)snprintf(buf,sizeof(buf),"ALLE (%d)",AIRCRAFT_N);
      else snprintf(buf,sizeof(buf),"%s (%d)",CAT_NAMES[cat],
                    countCategory(cat));
      float sc=1.85*u;
      if(textW(buf,sc)>tw-10*u)sc=(tw-10*u)/textW(buf,1);
      hudTextC(x+tw/2,y+11*u,sc,buf,sel?1:0.75f,sel?1:0.88f,1,0.98f);
    }
  }
  // Karten-Grid (3 Reihen, scrollt mit der Auswahl)
  std::vector<int> list=hangarList();
  if(hangarSel>=(int)list.size())hangarSel=std::max(0,(int)list.size()-1);
  if(hangarSel<0)hangarSel=0;
  float gx,gy,gw,gh,cw,ch,gap;hangarGeom(u,gx,gy,gw,gh,cw,ch,gap);
  int cols=hangarCols();
  int rows=list.empty()?0:(int)((list.size()+cols-1)/cols);
  int firstRow=(int)clampd(hangarSel/cols-1,0,std::max(0,rows-3));
  for(int r=0;r<3;r++)for(int c=0;c<cols;c++){
    int pos=(firstRow+r)*cols+c;
    if(pos>=(int)list.size())continue;
    int idx=list[pos];
    const AircraftInfo&ai=AIRCRAFT[idx];
    float x=gx+c*(cw+gap),y=gy+r*(ch+gap);
    bool sel=pos==hangarSel,active=idx==aircraft;
    hudQuad(x+3,y+4,cw,ch,0,0,0,0.35f);
    hudQuad(x,y,cw,ch,sel?0.08f:0.04f,sel?0.22f:0.10f,
            sel?0.42f:0.22f,0.96f);
    if(sel){ // Auswahl-Rahmen
      hudQuad(x,y,cw,3*u,1,0.8f,0.3f,0.98f);
      hudQuad(x,y+ch-3*u,cw,3*u,1,0.8f,0.3f,0.98f);
      hudQuad(x,y,3*u,ch,1,0.8f,0.3f,0.98f);
      hudQuad(x+cw-3*u,y,3*u,ch,1,0.8f,0.3f,0.98f);
    }
    // Bild: Himmel-Verlauf + Bahn + Silhouette
    float ix=x+8*u,iy=y+8*u,iw=cw-16*u,ih=ch*0.52f;
    for(int k=0;k<6;k++){
      float t=k/6.0f;
      hudQuad(ix,iy+ih*t,iw,ih/6+1,0.16f+0.28f*t,0.42f+0.28f*t,
              0.85f-0.12f*t,0.95f);
    }
    hudQuad(ix+iw*0.80f,iy+ih*0.10f,18*u,18*u,1,0.88f,0.45f,0.95f);
    hudQuad(ix,iy+ih*0.86f,iw,ih*0.14f,0.20f,0.22f,0.26f,0.98f);
    for(int k=0;k<5;k++)
      hudQuad(ix+iw*(0.08f+k*0.19f),iy+ih*0.915f,iw*0.08f,3*u,1,1,1,0.9f);
    drawSilhouette(idx,ix,iy+ih*0.06f,iw,ih*0.82f,0.98f);
    if(active){
      hudQuad(x+cw-86*u,y+8*u,78*u,22*u,0.10f,0.65f,0.35f,0.97f);
      hudTextC(x+cw-47*u,y+13*u,1.6*u,"AKTIV",1,1,1,0.98f);
    }
    // Name + Kategorie/Nummer
    float nsc=2.15*u;
    if(textW(ai.name,nsc)>cw-20*u)nsc=(cw-20*u)/textW(ai.name,1);
    hudText(x+10*u,iy+ih+8*u,nsc,ai.name,1,1,1,0.98f);
    char buf[80];
    snprintf(buf,sizeof(buf),"%s - %d/%d - MAX %.0f KT",
             CAT_NAMES[categoryOf(idx)],idx+1,AIRCRAFT_N,
             ai.maxSpeed*1.944);
    float csc=1.6*u;
    if(textW(buf,csc)>cw-20*u)csc=(cw-20*u)/textW(buf,1);
    hudText(x+10*u,iy+ih+34*u,csc,buf,0.55f,0.85f,1,0.95f);
    // Werte-Mini-Balken
    struct MB{const char*t;double v;float r,g,b;};
    MB mbs[3]={{"TEMPO",clampd(ai.maxSpeed/620.0,0.05,1),0.35f,0.8f,1},
               {"SCHUB",clampd(ai.thrust/130.0,0.05,1),1,0.72f,0.25f},
               {"WENDIG",clampd(ai.rollRate/3.2,0.05,1),0.45f,1,0.6f}};
    float by=iy+ih+56*u;
    for(int i=0;i<3;i++){
      float yy=by+i*17*u;
      if(yy+12*u>y+ch-4*u)break;
      hudText(x+10*u,yy,1.45*u,mbs[i].t,0.75f,0.85f,0.95f,0.95f);
      float bx=x+82*u,bw=cw-94*u;
      hudQuad(bx,yy+1*u,bw,9*u,0.16f,0.22f,0.34f,0.95f);
      hudQuad(bx,yy+1*u,(float)(bw*mbs[i].v),9*u,
              mbs[i].r,mbs[i].g,mbs[i].b,0.98f);
    }
  }
  // Scroll-Hinweis rechts
  if(rows>3){
    char buf[48];
    snprintf(buf,sizeof(buf),"REIHE %d-%d / %d (MAUSRAD)",
             firstRow+1,std::min(rows,firstRow+3),rows);
    hudTextC(winW/2.0f,gy+gh+6*u,1.7*u,buf,0.65f,0.82f,1,0.9f);
  }
  // Detail-Streifen unten: grosses Bild + Werte des Markierten
  if(!list.empty()){
    int idx=list[hangarSel];
    const AircraftInfo&ai=AIRCRAFT[idx];
    float dy=winH-158*u,dh=112*u;
    hudPanel(28*u,dy,winW-56*u,dh);
    float ix=44*u,iw=330*u,ih=dh-24*u;
    for(int k=0;k<6;k++){
      float t=k/6.0f;
      hudQuad(ix,dy+12*u+ih*t,iw,ih/6+1,0.16f+0.28f*t,0.42f+0.28f*t,
              0.85f-0.12f*t,0.95f);
    }
    hudQuad(ix,dy+12*u+ih*0.86f,iw,ih*0.14f,0.20f,0.22f,0.26f,0.98f);
    drawSilhouette(idx,ix,dy+16*u,iw,ih*0.80f,0.98f);
    float tx=ix+iw+26*u;
    hudText(tx,dy+14*u,3.0*u,ai.name,1,1,1,0.98f);
    char buf[160];
    snprintf(buf,sizeof(buf),"%s - %s - SPANNW. %.0f M - LAENGE %.0f M",
             CAT_NAMES[categoryOf(idx)],
             ai.engines==0?"KEIN MOTOR":(ai.engines==1?"1 MOTOR":"MOTOREN"),
             ai.span,ai.len);
    if(ai.engines>1)
      snprintf(buf,sizeof(buf),"%s - %d MOTOREN - SPANNW. %.0f M - LAENGE %.0f M",
               CAT_NAMES[categoryOf(idx)],ai.engines,ai.span,ai.len);
    float sc=1.9*u;
    if(textW(buf,sc)>winW-tx-40*u)sc=(winW-tx-40*u)/textW(buf,1);
    hudText(tx,dy+50*u,sc,buf,0.55f,0.85f,1,0.95f);
    snprintf(buf,sizeof(buf),"MAX %.0f KT - STALL %.0f KT - SCHUB %.0f - WENDIG %.1f",
             ai.maxSpeed*1.944,ai.stall*1.944,ai.thrust,ai.rollRate);
    hudText(tx,dy+76*u,1.9*u,buf,0.85f,0.92f,1,0.95f);
  }
  hudTextC(winW/2.0f,winH-36*u,1.9*u,
    "PFEILE/WASD = KARTE - Q/E = KATEGORIE - ENTER/KLICK = AUSWAEHLEN - ESC = ZURUECK",
    0.75f,0.92f,1,0.97f);
}

// Erklaerzeile pro Menue-Zeile (Einstellungen klarer)
static const char* menuHelpText(int i){
  switch(i){
    case 0:return "ENTER = LOSFLIEGEN";
    case 1:return "ENTER/KLICK = KARTEN-GRID (HANGAR) - A/D BLAETTERN - TAB AUCH";
    case 2:return "KATEGORIE WECHSELN: LINIE / KAMPF / PROP / HELI / WASSER / SEGLER / CARGO";
    case 3:return "STARTORT + MAP WAELEN - NEUE MAPS = KLASSISCHE REGION";
    case 4:return "MISSION MIT BELOHNUNG IN 808-COINS ODER FREIER FLUG";
    case 5:return "WETTER: KLAR / REGEN / SCHNEE / NEBEL - SICHT BLEIBT GUT";
    case 6:return "SCHNEE + WEIHNACHTS-DEKO AN ODER AUS";
    case 7:return "KLASSISCH = 18 KM WELT - UNENDLICH = CHUNKS OHNE ENDE";
    case 8:return "TAG / ABEND / NACHT - LICHT + STADT-FENSTER AENDERN SICH";
    case 9:return "PROZEDURALE MUSIK AN ODER AUS";
    case 10:return "TRIEBWERK / WIND / WARNTOENE AN ODER AUS (M = STUMM)";
    case 11:return "VOLLE KONTROLLE (K): LOOPING + RUECKENFLUG OHNE LIMIT";
    case 12:return "STALL (J): STROEMUNGSABRISS AN = ECHT, AUS = NIE ABSACKEN";
    case 13:return "TRAEGHEIT (T): AN = SCHWER + REAL, AUS = DIREKT + SCHNELL";
    case 14:return "SHADER (O): STANDARD / REALISTISCH / ULTRA / BUNT / NACHT-NEON / ECO";
    case 15:return "LAN = GLEICHES WLAN + RAUMCODE - DIREKT = IP IM LAUNCHER";
    case 16:return "SCHADEN REPARIEREN - ZONEN + TEILE WIEDER HEIL";
    case 17:return "ZURUECK AUF DIE STARTBAHN";
    default:return "SPIEL BEENDEN - EINSTELLUNGEN BLEIBEN GESPEICHERT";
  }
}
static int menuGroupOf(int i){ // 0 Flug,1 Welt,2 Sound,3 Steuerung,4 Grafik/Netz,5 System
  if(i<=4)return 0; if(i<=8)return 1; if(i<=10)return 2;
  if(i<=13)return 3; if(i<=15)return 4; return 5;
}

static void buildMenu(float u){
  // Hintergrund abdunkeln, Szene bleibt sichtbar
  hudQuad(0,0,(float)winW,(float)winH,0.02f,0.05f,0.12f,
          menuState==MS_MAIN?0.42f:0.58f);
  float px,py,pw,itemsY,rowH;menuGeom(u,px,py,pw,itemsY,rowH);
  float ph=std::min(690*u,(float)winH-28);
  hudPanel(px,py,pw,ph);
  float cx=winW/2.0f;
  if(menuState==MS_MAIN){
    hudTextC(cx,py+26*u,5.2f*u,"IN-FLIGHT",1,1,1);
    hudTextC(cx+textW("IN-FLIGHT ",5.2f*u)/2+34*u,py+26*u,5.2f*u,"808",
             1,0.8f,0.3f);
    char sub[96];
    snprintf(sub,sizeof(sub),"%s EDITION - V2 BETA - %s",
             editionId.empty()?"STANDARD":editionId.c_str(),
             rendererActual.c_str());
    // Edition kleinschreibung -> Schrift kann nur gross, toupper macht glyph()
    hudTextC(cx,py+82*u,2.1f*u,sub,0.55f,0.85f,1,0.9f);
    hudTextC(cx,py+112*u,2.1f*u,"VON INFORMER808 - 808 FORGE",
             0.75f,0.85f,1,0.75f);
  }else{
    hudTextC(cx,py+30*u,5.2f*u,"PAUSE",1,1,1);
    char sub[96];
    snprintf(sub,sizeof(sub),"%s - %.0f KT - MACH %.2f - %s",ac().name,
             P.speed*1.944,machOf(P.speed,P.y),
             worldMode?"UNENDLICH":"KLASSISCH");
    hudTextC(cx,py+88*u,2.3f*u,sub,0.55f,0.85f,1,0.9f);
  }
  // Gruppen-Farbpunkte: Flug/Welt/Sound/Steuerung/Grafik/System
  static const float GRP[6][3]={{0.35f,0.8f,1},{0.45f,1,0.6f},
    {1,0.85f,0.35f},{0.85f,0.6f,1},{1,0.55f,0.75f},{0.75f,0.8f,0.9f}};
  for(int i=0;i<MENU_ITEMS;i++){
    float y=itemsY+i*rowH;
    bool sel=(i==menuSel);
    const float*gc=GRP[menuGroupOf(i)];
    hudQuad(px+44*u,y+7*u,7*u,7*u,gc[0],gc[1],gc[2],sel?0.98f:0.55f);
    if(sel){
      hudQuad(px+18*u,y-6*u,pw-36*u,rowH-6*u,0.10f,0.45f,0.95f,0.85f);
      hudQuad(px+18*u,y-6*u,5*u,rowH-6*u,1,0.8f,0.3f,0.95f);
      hudText(px+34*u,y+2*u,2.7f*u,">",1,0.85f,0.35f);
    }
    char label[48],val[64];menuItemText(i,label,sizeof(label),val,sizeof(val));
    hudText(px+58*u,y,2.7f*u,label,sel?1:0.82f,sel?1:0.90f,sel?1:1);
    if(val[0]){
      float vsc=2.7f*u;
      float maxVw=pw-250*u; // Platz neben der Beschriftung
      if(textW(val,vsc)>maxVw)vsc=maxVw/textW(val,1);
      float vw=textW(val,vsc);
      hudText(px+pw-44*u-vw,y+(2.7f*u-vsc)*3.2f,vsc,val,
              sel?1:0.55f,sel?0.88f:0.85f,sel?0.45f:1);
    }
  }
  { // Erklaerzeile zur ausgewaehlten Einstellung (immer sichtbar)
    const char*help=menuHelpText(menuSel);
    float hsc=1.9f*u;
    if(textW(help,hsc)>pw-48*u)hsc=(pw-48*u)/textW(help,1);
    hudQuad(px+18*u,py+ph-52*u,pw-36*u,30*u,0.05f,0.16f,0.32f,0.85f);
    hudTextC(cx,py+ph-44*u,hsc,help,0.75f,0.92f,1,0.97f);
  }
  if(menuSel==1||menuSel==2)buildAircraftPreview(u,px,py,pw,ph);
  if(menuSel==4&&missionIdx>0) // Missions-Ziel unter dem Menue
    hudTextC(cx,py+ph-64*u,1.9f*u,MISSIONS[missionIdx].goal,
             1,0.88f,0.5f,0.95f);
}
// ---------- Hochwertiges Cockpit-Panel (Cockpit-Kamera) ----------
// Glareshield, drei Glas-Displays (PFD mit kuenstlichem Horizont,
// ND mit Kursrose, EICAS mit Triebwerk/Schaden), Warnlichter,
// bewegliches Steuerhorn (folgt inP/inR) und Gashebel (folgt
// P.throttle). Alle Werte live aus der Physik, kein Fake-Bild.
static void buildCockpitPanel(float u){
  float cx=winW/2.0f;
  float ph=212*u, py=winH-ph;
  // Panel-Koerper mit Tiefe: Leder-/Kunststoff-Verlauf (oben vom
  // Glareshield beschattet, Mitte heller, unten dunkler), feine
  // Nahtlinie + Schrauben = echtes Panel statt flache Flaeche.
  for(int k=0;k<14;k++){
    float t=k/14.0f;
    float shade=0.055f+0.05f*sinf(t*3.14159f)-0.02f*t;
    hudQuad(0,py+ph*t,(float)winW,ph/14+1,shade,shade*1.25f,
            shade*1.8f,0.97f);
  }
  hudQuad(0,py,(float)winW,12*u,0.13f,0.16f,0.22f,0.98f); // Glareshield
  hudQuad(0,py+12*u,(float)winW,4*u,0.02f,0.03f,0.05f,0.85f); // Schattenkante
  hudQuad(0,py+16*u,(float)winW,2*u,0.35f,0.75f,1,0.55f);
  for(int x=36;x<winW-20;x+=72){ // Panel-Schrauben
    hudQuad(x*u,py+ph-14*u,5*u,5*u,0.42f,0.48f,0.58f,0.95f);
    hudQuad(x*u+1*u,py+ph-13*u,3*u,1.6f*u,0.16f,0.20f,0.28f,0.95f);
  }
  for(int sd=-1;sd<=1;sd+=2){ // Luftduesen links/rechts aussen
    float vx=sd<0?66*u:winW-126*u;
    hudQuad(vx,py+164*u,60*u,34*u,0.07f,0.09f,0.13f,0.97f);
    for(int i=0;i<4;i++)
      hudQuad(vx+6*u,py+(170+i*7)*u,48*u,3*u,0.30f,0.38f,0.50f,0.95f);
    // Sonnenblende oben in der Ecke (halbtransparent)
    float sx2=sd<0?70*u:winW-330*u;
    hudQuad(sx2,py-118*u,260*u,44*u,0.10f,0.13f,0.18f,0.55f);
    hudQuad(sx2,py-118*u,260*u,4*u,0.35f,0.42f,0.55f,0.7f);
  }
  for(int sd=-1;sd<=1;sd+=2){
    float x=sd<0?0:winW-54*u;
    hudQuad(x,py-150*u,54*u,150*u,0.045f,0.06f,0.09f,0.92f);
    hudLine(sd<0?54*u:winW-54*u,py-150*u,sd<0?120*u:winW-120*u,py,
            10*u,0.06f,0.08f,0.12f,0.92f);
  }
  // Kompassband oben in der Mitte
  {
    float bw=340*u,bx=cx-bw/2,by=py+18*u;
    hudQuad(bx,by,bw,30*u,0.02f,0.05f,0.10f,0.95f);
    hudQuad(bx,by,bw,2*u,0.4f,0.8f,1,0.7f);
    double hd=headingDeg();
    for(int k=-6;k<=6;k++){
      double deg=floor(hd/10)*10+k*10;
      double off=(deg-hd)*4.2*u;
      double d360=fmod(deg+360,360);
      float x=(float)(cx+off);
      if(x<bx+8*u||x>bx+bw-8*u)continue;
      hudQuad(x,by+18*u,2*u,9*u,0.8f,0.9f,1,0.9f);
      if(((int)d360)%30==0){
        char db[8];snprintf(db,sizeof(db),"%03.0f",d360);
        hudTextC(x,by+4*u,1.5f*u,db,0.8f,0.92f,1,0.95f);
      }
    }
    hudQuad(cx-1.5f*u,by,3*u,30*u,1,0.8f,0.3f,0.98f);
  }
  // Warnlichter-Reihe links/rechts vom Kompass
  struct Lamp{const char*t;bool on;float r,g,b;};
  const char*w=warnText();
  Lamp lamps[6]={
    {"STALL",w&&strstr(w,"STALL"),1,0.25f,0.2f},
    {"GEAR",!P.gearAnim||P.gearAnim<0.5,1,0.75f,0.25f},
    {"FLAPS",P.flaps,0.4f,1,0.55f},
    {"BRAKE",P.brake||keys['B'],1,0.55f,0.25f},
    {"FIRE",DMG.fire>0.1,1,0.2f,0.15f},
    {"WATER",P.inWater,0.35f,0.8f,1}};
  for(int i=0;i<6;i++){
    float x=cx+(i<3?-1:1)*(210*u+(i%3)*92*u)-(i<3?84*u:0);
    float y=py+18*u;
    hudQuad(x,y,84*u,30*u,lamps[i].on?lamps[i].r*0.85f:0.10f,
            lamps[i].on?lamps[i].g*0.85f:0.13f,
            lamps[i].on?lamps[i].b*0.85f:0.18f,0.97f);
    hudTextC(x+42*u,y+8*u,1.7f*u,lamps[i].t,
             lamps[i].on?0.05f:0.55f,lamps[i].on?0.05f:0.65f,
             lamps[i].on?0.05f:0.75f,0.98f);
  }
  // Drei Displays
  float dw=252*u, dh=118*u, dy=py+58*u;
  float dxs[3]={cx-dw*1.62f,cx-dw/2,cx+dw*0.62f};
  for(int d=0;d<3;d++){
    hudQuad(dxs[d]-5*u,dy-5*u,dw+10*u,dh+10*u,0.16f,0.19f,0.25f,0.98f);
    hudQuad(dxs[d],dy,dw,dh,0.015f,0.04f,0.09f,0.98f);
    hudQuad(dxs[d],dy,dw,2*u,0.4f,0.8f,1,0.75f);
  }
  char buf[64];
  // PFD: Horizont (Pitch/Roll echt), Speed-/Hoehenband
  {
    float x=dxs[0],mx=x+dw/2,my=dy+dh/2;
    float pitchPx=(float)clampd(P.pitch*150,-52,52)*u;
    float ca=cosf((float)P.roll),sa=sinf((float)P.roll);
    // Himmel/Boden als gedrehte Baender (Zeilen-weise)
    for(int k=-5;k<=5;k++){
      float off=k*11*u+pitchPx;
      float x1=mx-78*u*ca-off*sa, y1=my-78*u*sa+off*ca;
      float x2=mx+78*u*ca-off*sa, y2=my+78*u*sa+off*ca;
      bool sky=k<0;
      hudLine(x1,y1,x2,y2,11*u,sky?0.10f:0.42f,sky?0.38f:0.30f,
              sky?0.85f:0.16f,0.92f);
    }
    hudLine(mx-70*u*ca+pitchPx*sa,my-70*u*sa-pitchPx*ca,
            mx+70*u*ca+pitchPx*sa,my+70*u*sa-pitchPx*ca,
            3*u,1,1,1,0.98f); // Horizontlinie
    hudLine(mx-34*u,my,mx-10*u,my,4*u,1,0.85f,0.3f,0.98f);
    hudLine(mx+10*u,my,mx+34*u,my,4*u,1,0.85f,0.3f,0.98f);
    hudQuad(mx-3*u,my-3*u,6*u,6*u,1,0.85f,0.3f,0.98f);
    snprintf(buf,sizeof(buf),"%.0f KT",P.speed*1.944);
    hudText(x+10*u,dy+8*u,2.0f*u,buf,0.45f,1,0.6f);
    snprintf(buf,sizeof(buf),"%.0f FT",P.y*3.281);
    float vw=textW(buf,2.0f*u);
    hudText(x+dw-10*u-vw,dy+8*u,2.0f*u,buf,0.45f,0.85f,1);
    snprintf(buf,sizeof(buf),"%+.0f FPM",P.vy*196.85);
    hudTextC(mx,dy+dh-24*u,1.8f*u,buf,0.85f,0.92f,1);
    hudText(x+10*u,dy+dh-24*u,1.6f*u,"PFD",0.55f,0.75f,0.95f);
  }
  // ND: Kursrose + Flugzeug-Symbol + Mission-Zielpunkt
  {
    float x=dxs[1],mx=x+dw/2,my=dy+dh/2+6*u;
    double hd=headingDeg()*PI/180.0;
    for(int k=0;k<12;k++){
      double a=k*PI/6-hd;
      float x1=mx+(float)sin(a)*44*u, y1=my-(float)cos(a)*44*u;
      float x2=mx+(float)sin(a)*54*u, y2=my-(float)cos(a)*54*u;
      hudLine(x1,y1,x2,y2,k%3==0?4*u:2*u,0.7f,0.85f,1,0.9f);
    }
    hudTextC(mx,dy+8*u,1.9f*u,"N",0.9f,0.95f,1);
    // Flugzeug-Symbol (Draufsicht, Nase oben)
    hudLine(mx,my-26*u,mx,my+22*u,5*u,1,0.85f,0.3f,0.98f);
    hudLine(mx-30*u,my+2*u,mx+30*u,my+2*u,5*u,1,0.85f,0.3f,0.98f);
    hudLine(mx-14*u,my+20*u,mx+14*u,my+20*u,4*u,1,0.85f,0.3f,0.98f);
    snprintf(buf,sizeof(buf),"HDG %03.0f",headingDeg());
    hudTextC(mx,dy+dh-24*u,1.9f*u,buf,0.85f,0.92f,1);
    hudText(x+10*u,dy+dh-24*u,1.6f*u,"ND",0.55f,0.75f,0.95f);
    if(missionIdx>0){
      double tx,ty,tz;missionTarget(tx,ty,tz);
      double brg=atan2(tx-P.x,tz-P.z)-P.heading;
      float gx=mx+(float)sin(brg)*62*u, gy=my-(float)cos(brg)*62*u;
      hudQuad(gx-5*u,gy-5*u,10*u,10*u,0.4f,1,0.55f,0.98f);
    }
  }
  // EICAS: Triebwerk-Balken, Schaden, Systeme
  {
    float x=dxs[2];
    hudText(x+12*u,dy+8*u,1.8f*u,"EICAS",0.55f,0.85f,1);
    struct ERow{const char*t;double v;float r,g,b;};
    ERow rows[4]={
      {isHeli()?"COLLECTIVE":"N1 SCHUB",isHeli()?P.collective:P.engine,
       1,0.72f,0.25f},
      {"TEMPO",clampd(P.speed/std::max(60.0,ac().maxSpeed),0,1),
       0.35f,0.8f,1},
      {"SCHADEN",clampd(P.damage/100.0,0,1),1,0.35f,0.3f},
      {"COINS",clampd(coins808/500.0,0,1),1,0.85f,0.35f}};
    for(int i=0;i<4;i++){
      float y=dy+34*u+i*21*u;
      hudText(x+12*u,y,1.55f*u,rows[i].t,0.75f,0.85f,0.95f);
      float bx=x+118*u,bw=dw-132*u;
      hudQuad(bx,y+1*u,bw,10*u,0.16f,0.22f,0.34f,0.95f);
      hudQuad(bx,y+1*u,(float)(bw*rows[i].v),10*u,
              rows[i].r,rows[i].g,rows[i].b,0.98f);
    }
    snprintf(buf,sizeof(buf),"%s - %s",ac().shortName,
             P.inWater?"WASSER":(P.airborne?"FLUG":"BODEN"));
    hudTextC(x+dw/2,dy+dh-24*u,1.7f*u,buf,0.85f,0.92f,1);
  }
  // Display-Glas: diagonale Reflexe + Innen-Schatten (Tiefe)
  for(int d=0;d<3;d++){
    float x=dxs[d];
    hudQuad(x,dy,dw,5*u,0,0,0,0.35f);
    hudQuad(x,dy,5*u,dh,0,0,0,0.28f);
    hudLine(x+dw*0.18f,dy+dh-8*u,x+dw*0.52f,dy+8*u,16*u,
            0.75f,0.88f,1,0.10f);
    hudLine(x+dw*0.62f,dy+dh-8*u,x+dw*0.84f,dy+8*u,8*u,
            0.75f,0.88f,1,0.07f);
    // Schrauben in den Display-Ecken
    hudQuad(x-3*u,dy-3*u,4*u,4*u,0.45f,0.52f,0.62f,0.95f);
    hudQuad(x+dw-1*u,dy-3*u,4*u,4*u,0.45f,0.52f,0.62f,0.95f);
    hudQuad(x-3*u,dy+dh-1*u,4*u,4*u,0.45f,0.52f,0.62f,0.95f);
    hudQuad(x+dw-1*u,dy+dh-1*u,4*u,4*u,0.45f,0.52f,0.62f,0.95f);
  }
  // Runde Standby-Instrumente links/rechts der Displays:
  // Fahrtmesser + Hoehenmesser mit Zeiger (live aus der Physik)
  for(int sd=-1;sd<=1;sd+=2){
    float gx=cx+sd*(dw*1.62f+150*u),gy=dy+34*u,gr=30*u;
    for(int k=0;k<24;k++){
      double a0=k*6.28318/24,a1=(k+1)*6.28318/24;
      hudLine(gx+(float)cos(a0)*gr,gy+(float)sin(a0)*gr,
              gx+(float)cos(a1)*gr,gy+(float)sin(a1)*gr,
              5*u,0.30f,0.36f,0.46f,0.98f);
    }
    hudQuad(gx-gr+5*u,gy-gr+5*u,(gr-5*u)*2,(gr-5*u)*2,
            0.02f,0.05f,0.10f,0.97f);
    for(int k=0;k<12;k++){
      double a=k*6.28318/12-1.5708;
      hudLine(gx+(float)cos(a)*(gr-11*u),gy+(float)sin(a)*(gr-11*u),
              gx+(float)cos(a)*(gr-6*u),gy+(float)sin(a)*(gr-6*u),
              2.4f*u,0.85f,0.92f,1,0.95f);
    }
    double frac=sd<0?clampd(P.speed*1.944/400.0,0,1)
                    :clampd(P.y*3.281/20000.0,0,1);
    double na=-2.356+frac*4.712;
    hudLine(gx,gy,gx+(float)cos(na)*(gr-10*u),
            gy+(float)sin(na)*(gr-10*u),3.4f*u,1,0.72f,0.25f,0.98f);
    hudQuad(gx-3*u,gy-3*u,6*u,6*u,0.9f,0.93f,0.97f,0.98f);
    hudTextC(gx,gy+gr+6*u,1.5*u,sd<0?"KT":"FT",0.7f,0.85f,1,0.95f);
  }
  // Mittel-Pedestal unter den Displays: Klappen-/Fahrwerk-Hebel
  // mit Positionslichtern + Trimmrad (alles live geschaltet)
  {
    float px2=cx-150*u,py2=dy+dh+8*u;
    hudQuad(px2,py2,300*u,28*u,0.06f,0.08f,0.12f,0.97f);
    hudQuad(px2,py2,300*u,2*u,0.35f,0.55f,0.8f,0.7f);
    // Fahrwerk-Hebel links (oben/unten + 3 gruene Lichter)
    hudText(px2+12*u,py2+9*u,1.6*u,"GEAR",0.75f,0.85f,0.95f);
    float gearY=py2+(P.gearAnim>0.5?20*u:8*u);
    hudLine(px2+78*u,py2+22*u,px2+78*u,gearY,5*u,0.5f,0.56f,0.66f,0.98f);
    hudQuad(px2+70*u,gearY-5*u,16*u,10*u,0.92f,0.94f,0.97f,0.98f);
    for(int i=0;i<3;i++){
      bool ok=P.gearAnim>0.9;
      hudQuad(px2+(96+i*16)*u,py2+10*u,10*u,10*u,
              ok?0.25f:0.35f,ok?0.95f:0.30f,ok?0.45f:0.25f,0.97f);
    }
    // Klappen-Hebel Mitte (Position folgt flapAnim)
    hudText(px2+156*u,py2+9*u,1.6*u,"FLAPS",0.75f,0.85f,0.95f);
    float flapX=px2+222*u+(float)P.flapAnim*52*u;
    hudQuad(px2+220*u,py2+20*u,56*u,4*u,0.30f,0.38f,0.50f,0.95f);
    hudQuad(flapX-6*u,py2+12*u,12*u,16*u,0.92f,0.94f,0.97f,0.98f);
    hudQuad(flapX-6*u,py2+12*u,12*u,4*u,0.25f,0.85f,0.45f,0.98f);
  }
  // Steuerhorn links (bewegt sich mit inR/inP) + Gashebel rechts
  {
    float yx=cx-dw*1.62f-86*u, yy=py+118*u;
    float ox=(float)clampd(inR,-1,1)*26*u;
    float oy=(float)clampd(inP,-1,1)*18*u;
    hudLine(yx,yy+52*u,yx+ox,yy+oy,9*u,0.20f,0.23f,0.30f,0.98f);
    hudLine(yx+ox-38*u,yy+oy-8*u,yx+ox+38*u,yy+oy-8*u,9*u,
            0.13f,0.16f,0.22f,0.98f);
    hudLine(yx+ox-38*u,yy+oy-8*u,yx+ox-38*u,yy+oy+16*u,8*u,
            0.13f,0.16f,0.22f,0.98f);
    hudLine(yx+ox+38*u,yy+oy-8*u,yx+ox+38*u,yy+oy+16*u,8*u,
            0.13f,0.16f,0.22f,0.98f);
    // Griff-Enden mit Lichtkante + Tasten am Horn
    for(int sd=-1;sd<=1;sd+=2){
      hudQuad(yx+ox+sd*38*u-6*u,yy+oy-12*u,12*u,32*u,
              0.16f,0.20f,0.28f,0.98f);
      hudQuad(yx+ox+sd*38*u-6*u,yy+oy-12*u,12*u,4*u,
              0.45f,0.55f,0.70f,0.95f);
      hudQuad(yx+ox+sd*38*u-3*u,yy+oy+2*u,6*u,6*u,
              sd<0?0.95f:0.25f,sd<0?0.30f:0.85f,0.30f,0.98f);
    }
    hudLine(yx+ox-38*u,yy+oy-13*u,yx+ox+38*u,yy+oy-13*u,3*u,
            0.50f,0.60f,0.75f,0.9f); // Lichtkante oben
    hudQuad(yx+ox-16*u,yy+oy-20*u,32*u,24*u,0.08f,0.36f,0.80f,0.98f);
    hudQuad(yx+ox-16*u,yy+oy-20*u,32*u,5*u,0.45f,0.80f,1,0.95f);
    hudTextC(yx+ox,yy+oy-14*u,1.5f*u,"808",1,1,1);
    // Saeulen-Manschette (Faltenbalg) unten
    for(int i=0;i<3;i++)
      hudQuad(yx-(16-i*3)*u,yy+(40+i*7)*u,(32-i*6)*u,5*u,
              0.10f,0.13f,0.19f,0.95f);
  }
  {
    float tx=cx+dw*1.62f+58*u, ty2=py+62*u, th2=104*u;
    hudQuad(tx,ty2,44*u,th2,0.08f,0.11f,0.16f,0.98f);
    hudQuad(tx+19*u,ty2+8*u,6*u,th2-16*u,0.30f,0.36f,0.46f,0.98f);
    double thr=isHeli()?P.collective:P.throttle;
    float hy=ty2+th2-14*u-(float)clampd(thr,0,1)*(th2-28*u);
    hudLine(tx+22*u,ty2+th2-8*u,tx+22*u,hy,7*u,0.45f,0.50f,0.60f,0.98f);
    // Quadrant: Rastpunkte (IDLE/TOGA) + zweiter Hebel bei
    // mehreren Triebwerken + Reverser-Klappe am Griff
    for(int i=0;i<5;i++){
      float ry=ty2+10*u+i*(th2-20*u)/4;
      hudQuad(tx+8*u,ry,10*u,2.4f*u,0.55f,0.65f,0.80f,0.9f);
    }
    hudText(tx-30*u,ty2+4*u,1.4*u,"MAX",0.8f,0.9f,1,0.9f);
    hudText(tx-34*u,ty2+th2-18*u,1.4*u,"IDLE",0.8f,0.9f,1,0.9f);
    if(ac().engines>1){
      float hy2=hy+((int)(simT*2)%2?1.5f*u:-1.5f*u); // leicht versetzt
      hudLine(tx+33*u,ty2+th2-8*u,tx+33*u,hy2,6*u,0.38f,0.44f,0.54f,0.98f);
      hudQuad(tx+18*u,hy2-9*u,30*u,18*u,0.82f,0.86f,0.92f,0.98f);
    }
    hudQuad(tx+2*u,hy-12*u,40*u,24*u,0.92f,0.94f,0.97f,0.98f);
    hudQuad(tx+2*u,hy-12*u,40*u,6*u,1,0.55f,0.15f,0.98f);
    hudQuad(tx+2*u,hy+8*u,40*u,4*u,0.55f,0.60f,0.70f,0.95f);
    for(int i=0;i<4;i++) // Griff-Rillen
      hudQuad(tx+(8+i*9)*u,hy-4*u,3*u,10*u,0.45f,0.50f,0.60f,0.9f);
    snprintf(buf,sizeof(buf),"%.0f%%",thr*100);
    hudTextC(tx+22*u,ty2+th2+6*u,1.7f*u,buf,1,0.85f,0.45f);
  }
  // Windschutzscheibe: diagonale Reflexstreifen + Rahmen-Schatten
  // (nur oben, verdeckt keine Instrumente) + Panel-Ecken-AO.
  hudLine(cx-330*u,py-132*u,cx-90*u,py-6*u,26*u,0.75f,0.88f,1,0.07f);
  hudLine(cx+120*u,py-132*u,cx+300*u,py-6*u,16*u,0.75f,0.88f,1,0.05f);
  hudQuad(0,py,90*u,ph,0,0,0,0.30f);
  hudQuad(winW-90*u,py,90*u,ph,0,0,0,0.30f);
  hudQuad(0,winH-26*u,(float)winW,26*u,0,0,0,0.35f);
  if(dayMode==2){ // Nacht: Display-/Tasten-Hintergrundbeleuchtung
    for(int d=0;d<3;d++)
      hudQuad(dxs[d]-14*u,dy-14*u,dw+28*u,dh+28*u,0.25f,0.55f,1,0.10f);
    hudQuad(cx-260*u,py+10*u,520*u,46*u,1,0.72f,0.35f,0.06f);
  }
  hudTextC(cx,winH-22*u,1.7f*u,"COCKPIT - C = KAMERA (VERFOLGER/COCKPIT/FLUEGEL/TURM/BUG/HECK)",
           0.6f,0.85f,1,0.85f);
}

static void buildHUD(){
  hudVerts.clear();
  {int wx=effectiveWeather(); // Wetter im HUD: bewusst wenige Partikel
   if(wx==1){ // leichter Regen: 46 duenne Streifen, gute Sicht
     for(int i=0;i<46;i++){
       float x=(float)fmod(i*173.0+simT*190.0,winW+80)-40;
       float y=(float)fmod(i*271.0+simT*760.0,winH+60)-30;
       hudLine(x,y,x-5,y+19,1.6f,0.70f,0.85f,1,0.26f);
     }
   }else if(wx==2){ // leichter Schnee: 54 langsame Flocken
     for(int i=0;i<54;i++){
       float x=(float)fmod(i*211.0+simT*34.0+sin(simT*1.2+i)*22,winW+40)-20;
       float y=(float)fmod(i*167.0+simT*88.0,winH+40)-20;
       float sz=2.2f+(i%3)*1.1f;
       hudQuad(x,y,sz,sz,0.97f,0.98f,1,0.55f);
     }
   }}
  float u=(float)clampd(winH/720.0,0.75,1.5); // UI-Skalierung
  if(menuState==MS_HANGAR){buildHangar(u);return;}
  if(menuState==MS_MAIN){buildMenu(u);return;}
  double kt=P.speed*1.944,ft=P.y*3.281,fpm=P.vy*196.85;
  char buf[128];
  // --- Flugdaten links oben ---
  float pw=372*u,ph=(isHeli()?292:256)*u;
  hudPanel(16*u,16*u,pw,ph);
  hudText(32*u,28*u,2.2f*u,"IN-FLIGHT",0.45f,0.85f,1);
  hudText(32*u+textW("IN-FLIGHT ",2.2f*u),28*u,2.2f*u,"808",1,0.8f,0.3f);
  struct Row{const char*label;char val[40];float r,g,b;};
  Row rows[6];
  snprintf(rows[0].val,40,"%.0f KT",kt);   rows[0].label="SPEED";
  rows[0].r=0.45f;rows[0].g=0.85f;rows[0].b=1;
  snprintf(rows[1].val,40,"%.0f FT",ft);   rows[1].label="HOEHE";
  rows[1].r=0.5f;rows[1].g=1;rows[1].b=0.6f;
  snprintf(rows[2].val,40,"%03.0f DEG",headingDeg());rows[2].label="KURS";
  rows[2].r=1;rows[2].g=1;rows[2].b=1;
  snprintf(rows[3].val,40,"%+.0f FT/MIN",fpm);rows[3].label="STEIGEN";
  rows[3].r=fpm<-700?1:0.85f;rows[3].g=fpm<-700?0.45f:0.92f;rows[3].b=0.6f;
  double mach=machOf(P.speed,P.y);
  snprintf(rows[4].val,40,"%.2f%s",mach,P.y>11000?" STRATO":"");
  rows[4].label="MACH";
  rows[4].r=mach>2?1:0.75f;rows[4].g=mach>2?0.55f:0.85f;rows[4].b=0.45f;
  snprintf(rows[5].val,40,"%.0f HPA",airPressureHpa(P.y));
  rows[5].label="LUFTDRUCK";
  rows[5].r=P.y>9000?1:0.65f;rows[5].g=P.y>9000?0.62f:0.85f;rows[5].b=0.95f;
  for(int i=0;i<6;i++){
    float y=(58+i*30)*u;
    hudText(32*u,y+4*u,2*u,rows[i].label,0.65f,0.78f,0.92f);
    hudText(150*u,y,3*u,rows[i].val,rows[i].r,rows[i].g,rows[i].b);
  }
  // Schub-Balken (Heli: Collective mit Hover-Marke + Rotor-Zeile)
  float by=242*u;
  if(isHeli()){
    double hover=heliHoverCollective(P.speed,airDensity(P.y));
    hudText(32*u,by-2*u,1.75f*u,"COLLECTIVE",0.65f,0.78f,0.92f);
    hudQuad(150*u,by,150*u,13*u,0.16f,0.22f,0.34f,0.95f);
    // Fuellung bis Hover = gruen (tragen), darueber = steigen
    double coll=clampd(P.collective,0,1);
    hudQuad(150*u,by,(float)(150*u*std::min(coll,hover)),13*u,
            0.35f,0.95f,0.55f,0.98f);
    if(coll>hover)
      hudQuad((float)(150*u+150*u*hover),by,
              (float)(150*u*(coll-hover)),13*u,1,0.72f,0.22f,0.98f);
    // Hover-Marke: weisser Strich = hier schwebt er (52% ohne Fahrt)
    hudQuad((float)(150*u+150*u*hover-1.5f*u),by-4*u,3*u,21*u,
            1,1,1,0.98f);
    snprintf(buf,sizeof(buf),"%.0f%%",coll*100);
    hudText(308*u,by-2*u,2.4f*u,buf,1,0.85f,0.45f);
    // Rotor-Drehzahl + Zustand: Shift=hoch/schneller/steigen,
    // Alt=runter/langsamer/sinken, an der Marke = schweben
    const char*state=!P.airborne?(coll>hover+0.03?"ABHEBEN BEREIT":
                      "SHIFT = COLLECTIVE HOCH"):
      (P.vy>1.2?"STEIGEN":(P.vy<-1.2?"SINKEN":"SCHWEBEN"));
    snprintf(buf,sizeof(buf),"ROTOR %.0f%%  %.0f RPM  %s",
             P.rotor01*100,P.rotor01*420,state);
    float rsc=2.0f*u;
    if(textW(buf,rsc)>pw-32*u)rsc=(pw-32*u)/textW(buf,1);
    hudText(32*u,by+22*u,rsc,buf,0.55f,0.95f,1);
    snprintf(buf,sizeof(buf),"HOVER %.0f%% - SHIFT HOCH - ALT RUNTER",
             hover*100);
    hudText(32*u,by+44*u,1.7f*u,buf,0.65f,0.78f,0.92f);
  }else{
    hudText(32*u,by-2*u,2*u,"SCHUB",0.65f,0.78f,0.92f);
    hudQuad(150*u,by,150*u,13*u,0.16f,0.22f,0.34f,0.95f);
    hudQuad(150*u,by,(float)(150*u*P.engine),13*u,1,0.72f,0.22f,0.98f);
    snprintf(buf,sizeof(buf),"%.0f%%",P.engine*100);
    hudText(308*u,by-2*u,2.4f*u,buf,1,0.85f,0.45f);
  }
  // --- Systeme rechts oben ---
  float sw=252*u,sx=winW-sw-16*u;
  hudPanel(sx,16*u,sw,512*u);
  hudText(sx+16*u,28*u,2.2f*u,"SYSTEME",0.45f,0.85f,1);
  struct Sys{const char*label;const char*val;bool ok;};
  char coinBuf[24];snprintf(coinBuf,sizeof(coinBuf),"%d",coins808);
  Sys sys[16]={{"FLUGZEUG",ac().shortName,true},
              {"WELT",worldMode?"UNENDLICH":"KLASSISCH",true},
              {"MAP",SPAWN_NAMES[spawnIdx],true},
              {"WETTER",weatherName(),true},
              {"WINTER",winterOn()?"AN":"AUS",true},
              {"COINS",coinBuf,true},
              {"FAHRWERK",isHeli()?"KUFEN":(isSeaplane()?"SCHWIMMER":
                          (P.gearAnim>0.5?"UNTEN":"OBEN")),P.gearAnim>0.5},
              {"KLAPPEN",P.flaps?"AUS":"EIN",true},
              {"BREMSE",(P.brake||keys['B'])?"AN":"AUS",!(P.brake||keys['B'])},
              {"KAMERA",camMode==0?"VERFOLGER":(camMode==1?"COCKPIT":
                          (camMode==2?"FLUEGEL":(camMode==4?"BUG":
                          (camMode==5?"HECK":"TURM")))),true},
              {"ZUSTAND",P.inWater?"WASSER":(P.airborne?"FLUG":"BODEN"),true},
              {"KONTROLLE",fullControl?"VOLL (K)":"NORMAL (K)",
               fullControl},
              {"STALL",stallOn?"AN (J)":"AUS (J)",stallOn},
              {"TRAEGHEIT",inertiaOn?"AN (T)":"AUS (T)",inertiaOn},
              {"SHADER",SHADER_NAMES[shaderPreset],true},
              {"MULTIPLAYER",mpMode==0?"AUS (L)":
                             (mpMode==1?"LAN":"DIREKT"),mpMode!=0}};
  for(int i=0;i<16;i++){
    float y=(56+i*24)*u;
    hudText(sx+16*u,y,2*u,sys[i].label,0.65f,0.78f,0.92f);
    float vs2=2.5f*u;
    if(textW(sys[i].val,vs2)>sw-140*u)vs2=(sw-140*u)/textW(sys[i].val,1);
    hudText(sx+128*u,y-2*u,vs2,sys[i].val,
            sys[i].ok?0.5f:1,sys[i].ok?1:0.55f,sys[i].ok?0.6f:0.4f);
  }
  if(P.damage>0){
    snprintf(buf,sizeof(buf),"SCHADEN %.0f%%%s",P.damage,
             DMG.fire>0.1?" FEUER!":"");
    hudText(sx+16*u,446*u,2.2f*u,buf,1,0.5f,0.4f);
    snprintf(buf,sizeof(buf),"NASE %.0f FL %.0f/%.0f MOT %.0f HECK %.0f FW %.0f",
             DMG.nose,DMG.wingL,DMG.wingR,DMG.engine,DMG.tail,DMG.gear);
    float zsc=1.55f*u;
    if(textW(buf,zsc)>sw-28*u)zsc=(sw-28*u)/textW(buf,1);
    hudText(sx+16*u,470*u,zsc,buf,1,0.72f,0.55f);
  }
  // --- Kuenstlicher Horizont in der Mitte ---
  float cx=winW/2.0f,cy=winH/2.0f;
  float pitchPx=(float)clampd(P.pitch*230,-150,150)*u;
  float ca=cosf((float)P.roll),sa=sinf((float)P.roll);
  float hl=150*u;
  // Horizontlinie (links/rechts vom Zentrum, gedreht mit Roll)
  for(int s=-1;s<=1;s+=2){
    float x1=cx+s*46*u*ca,        y1=cy+pitchPx+s*46*u*sa;
    float x2=cx+s*(46*u+hl)*ca,   y2=cy+pitchPx+s*(46*u+hl)*sa;
    hudLine(x1,y1,x2,y2,4*u,0.45f,0.9f,1,0.9f);
    hudLine(x2,y2,x2,y2+14*u,4*u,0.45f,0.9f,1,0.9f);
  }
  // Flugweg-Marker
  hudLine(cx-26*u,cy,cx-9*u,cy,4*u,1,0.85f,0.3f,0.95f);
  hudLine(cx+9*u,cy,cx+26*u,cy,4*u,1,0.85f,0.3f,0.95f);
  hudLine(cx,cy-9*u,cx,cy+9*u,4*u,1,0.85f,0.3f,0.95f);
  // --- Warnung ---
  const char*w=warnText();
  if(w&&fmod(warnFlash,1.0)<0.72){
    float ww=textW(w,3.4f*u)+56*u;
    hudQuad(cx-ww/2+3,24*u+4,ww,52*u,0,0,0,0.4f);
    hudQuad(cx-ww/2,24*u,ww,52*u,0.82f,0.10f,0.10f,0.92f);
    hudQuad(cx-ww/2,24*u,ww,3,1,0.75f,0.7f,0.8f);
    hudTextC(cx,24*u+13*u,3.4f*u,w,1,1,1);
  }
  // --- Nachricht ---
  if(P.msgT>0&&P.msg[0]){
    float sc=2.6f*u,ww=textW(P.msg,sc)+48*u;
    float y=winH-118*u;
    hudPanel(cx-ww/2,y,ww,46*u);
    hudTextC(cx,y+13*u,sc,P.msg,1,0.95f,0.8f);
  }
  // --- Mission unten links (Ziel, Fortschritt, Belohnung) ---
  if(missionIdx>0&&missionIdx<MISSION_N){
    const MissionInfo&mi=MISSIONS[missionIdx];
    float mw=430*u,mh=104*u,mx=16*u,my=winH-176*u;
    hudPanel(mx,my,mw,mh);
    char mb[160];
    snprintf(mb,sizeof(mb),"MISSION: %s",mi.name);
    hudText(mx+16*u,my+12*u,2.2f*u,mb,1,0.85f,0.4f);
    float gsc=1.95f*u;
    if(textW(mi.goal,gsc)>mw-32*u)gsc=(mw-32*u)/textW(mi.goal,1);
    hudText(mx+16*u,my+40*u,gsc,mi.goal,0.85f,0.93f,1);
    if(missionDone)
      snprintf(mb,sizeof(mb),"GESCHAFFT! +%d COINS - NEUE MISSION IM MENUE",
               mi.reward);
    else if(mi.type==1||mi.type==7){
      double tx,ty,tz;missionTarget(tx,ty,tz);
      double d=sqrt((P.x-tx)*(P.x-tx)+(P.y-ty)*(P.y-ty)+(P.z-tz)*(P.z-tz));
      if(mi.type==7)
        snprintf(mb,sizeof(mb),"RING %d/3 - ZIEL %.0f M - BELOHNUNG %d",
                 missionStep+1,d,mi.reward);
      else
        snprintf(mb,sizeof(mb),"ZIEL %.0f M - BELOHNUNG %d COINS",d,mi.reward);
    }else if(mi.type==2)
      snprintf(mb,sizeof(mb),"HOEHE %.0f / %.0f M - BELOHNUNG %d",
               P.y,mi.target,mi.reward);
    else if(mi.type==3)
      snprintf(mb,sizeof(mb),"MACH %.2f / %.2f - BELOHNUNG %d",
               machOf(P.speed,P.y),mi.target,mi.reward);
    else if(mi.type==6)
      snprintf(mb,sizeof(mb),"SCHWEBEN %.1f / %.0f S - BELOHNUNG %d",
               missionTimer,mi.target,mi.reward);
    else
      snprintf(mb,sizeof(mb),"BELOHNUNG %d COINS - COINS GESAMT %d",
               mi.reward,coins808);
    hudText(mx+16*u,my+68*u,2.0f*u,mb,0.55f,1,0.65f);
    // Fortschrittsbalken
    double prog=missionDone?1.0:0.0;
    if(mi.type==2)prog=clampd(P.y/mi.target,0,1);
    else if(mi.type==3)prog=clampd(machOf(P.speed,P.y)/mi.target,0,1);
    else if(mi.type==6)prog=clampd(missionTimer/mi.target,0,1);
    else if(mi.type==7)prog=missionStep/3.0;
    hudQuad(mx+16*u,my+mh-14*u,mw-32*u,6*u,0.16f,0.22f,0.34f,0.95f);
    hudQuad(mx+16*u,my+mh-14*u,(float)((mw-32*u)*prog),6*u,
            0.35f,0.95f,0.5f,0.98f);
  }
  // --- Trick-Punkte dezent unten rechts (nur Text, kein Effekt) ---
  {
    char tb[80];
    if(trickMsgT>0&&trickMsg[0])
      snprintf(tb,sizeof(tb),"%s  |  TRICKS %d PKT",trickMsg,trickScore);
    else
      snprintf(tb,sizeof(tb),"TRICKS %d PKT",trickScore);
    float tsc=2.0f*u,tw=textW(tb,tsc)+32*u;
    float tx=winW-tw-16*u,ty=winH-108*u;
    hudPanel(tx,ty,tw,38*u);
    hudTextC(tx+tw/2,ty+11*u,tsc,tb,1,0.88f,0.5f,0.95f);
  }
  // --- Multiplayer: Spieler + Kurz-Chat (F5-F8) ---
  if(mpMode!=0||!mpLog.empty()){
    float my2=winH-268*u;
    if(mpMode!=0){
      char mb2[96];
      snprintf(mb2,sizeof(mb2),"MP %s RAUM %s - %d SPIELER - F5-F8 CHAT",
               mpMode==1?"LAN":"DIREKT",mpRoom.c_str(),mpPeerCount()+1);
      hudPanel(16*u,my2,430*u,34*u);
      hudText(30*u,my2+9*u,1.9f*u,mb2,0.55f,0.95f,1);
      my2+=40*u;
    }
    for(auto&lg:mpLog){
      if(simT-lg.t>9)continue;
      hudText(30*u,my2,2.0f*u,lg.text.c_str(),0.85f,0.97f,1,0.92f);
      my2+=26*u;
    }
  }
  // --- Hilfe unten ---
  const char*help=isHeli()?
    "ESC MENUE | SHIFT COLLECTIVE HOCH (ROTOR SCHNELLER = STEIGEN) | ALT COLLECTIVE RUNTER (LANGSAMER = SINKEN) | HOVER 52% | W VORWAERTS | A/D+Q/E DREHEN | TAB FLUGZEUG | C KAMERA":
    "ESC MENUE | SHIFT GAS | ALT GAS WEG | S NASE HOCH | TAB FLUGZEUG | K VOLLE KONTROLLE | O SHADER | L LAN-MP | F5-F8 CHAT | C KAMERA | G FAHRWERK";
  float hsc=1.9f*u;
  if(textW(help,hsc)>winW-60*u)hsc=(winW-60*u)/textW(help,1);
  float hw=textW(help,hsc)+36*u;
  hudPanel(cx-hw/2,winH-56*u,hw,40*u);
  hudTextC(cx,winH-56*u+12*u,hsc,help,0.8f,0.9f,1,0.92f);
  // --- Start-Overlay ---
  if(menuState==MS_PLAY&&!P.airborne&&P.speed<2&&P.throttle<0.05&&!P.crashed){
    float ow=560*u,oh=150*u,ox=cx-ow/2,oy=winH*0.60f;
    hudPanel(ox,oy,ow,oh);
    hudTextC(cx,oy+20*u,4.6f*u,"IN-FLIGHT",1,1,1);
    hudTextC(cx,oy+66*u,2.4f*u,isHeli()?
      "SHIFT = COLLECTIVE HOCH - ROTOR SCHNELLER - STEIGEN":
      "SHIFT = GAS GEBEN - ALT = GAS WEG",0.55f,0.9f,1);
    snprintf(buf,sizeof(buf),isHeli()?
      "ALT = COLLECTIVE RUNTER - LANGSAMER - SINKEN (HOVER 52%%)":
      "BEI %.0f KT: S = ROTIEREN / ABHEBEN",stallSpeed(false)*1.05*1.944);
    hudTextC(cx,oy+98*u,2.4f*u,buf,0.55f,0.9f,1);
  }
  // Hochwertiges Cockpit-Panel (nur Cockpit-Kamera)
  if(camMode==1)buildCockpitPanel(u);
  if(menuState==MS_PAUSE)buildMenu(u);
}


// ---------- Kamera ----------
// Frueher stand die Kamera-Logik doppelt in renderDX/renderGL und die
// Cockpit-Kamera ignorierte Pitch/Roll (Horizont blieb starr, Auge
// klebte an fester Stelle statt im Flugzeug). Jetzt eine Funktion:
// 0=Verfolger (geglaettet, Flugzeug zentriert), 1=Cockpit (Auge und
// Blickrichtung drehen echt mit Pitch/Roll mit), 2=Tower.
// Im Hauptmenue kreist die Kamera langsam ums Flugzeug.
static Vec3 camEyeSmooth={0,30,800};
static double camHeadingSmooth=PI; // geglaetteter Kamera-Kurs
static double camHeadingVel=0;     // Feder-Geschwindigkeit dazu
static double camLastT=0;
static double gFov=1.08;           // Tempo-FOV (beide Renderer)
static double gFovVel=0;
// Weitere Kamera-Federzustaende (kritisch gedaempft, kein Wackeln):
static double camBankSmooth=0,camBankVel=0;
static double camDistSmooth=54,camDistVel=0;
static double camYawSmooth=0,camYawVel=0;
static double camPitchSmooth=0.22,camPitchVel=0;
static double camEyeOff[3]={0,20,-54},camEyeOffVel[3]={0,0,0};
static double camUpSmooth[3]={0,1,0},camUpVel[3]={0,0,0};
static double camAtOff[3]={0,3,0},camAtOffVel[3]={0,0,0};
static double camEyeY=30,camEyeYVel=0; // absolute Augenhoehe (gefiltert)
static double camSpeedSmooth=0; // Tempo fuer Zoom-Ziele (gefiltert)
static double camAtY=10,camAtYVel=0;   // absolute Blickhoehe (gefiltert)
static bool camStateInit=false;
static void camResetState(double heading){
  camHeadingSmooth=heading;camHeadingVel=0;
  camBankSmooth=0;camBankVel=0;
  camDistSmooth=camDist;camDistVel=0;
  camYawSmooth=camYaw;camYawVel=0;
  camPitchSmooth=camPitch;camPitchVel=0;
  camEyeOff[0]=0;camEyeOff[1]=20;camEyeOff[2]=-camDist;
  camAtOff[0]=0;camAtOff[1]=3.2;camAtOff[2]=0;
  for(int i=0;i<3;i++){camEyeOffVel[i]=0;camAtOffVel[i]=0;}
  camEyeY=P.y+camEyeOff[1];camEyeYVel=P.vy;
  camSpeedSmooth=P.speed;
  camAtY=P.y+camAtOff[1];camAtYVel=P.vy;
  camStateInit=true;
}
static void computeCamera(Vec3&eye,Vec3&at,Vec3&up){
  up=Vec3{0,1,0};
  // dt deckeln: ein Frame-Drop darf die Kamera nicht springen lassen
  double dt=clampd(simT-camLastT,0.0,1.0/30.0);camLastT=simT;
  if(!camStateInit)camResetState(P.heading);
  // Tempo-Zoom (V2 Beta): langsam FOV 62 Grad, ab ~340 m/s
  // 51 Grad, Hyperschall 49 Grad - Flugzeug wird bei Tempo
  // groesser statt kleiner. Nur Verfolger; Cockpit/Fluegel/
  // Turm/Menue bleiben bei 62 Grad. Sanft interpoliert ueber
  // gefiltertes Tempo + Feder + Raten-Deckel: kein Pumpen,
  // kein Kamera-Wackeln bei Tempo.
  camSpeedSmooth=dampTo(camSpeedSmooth,P.speed,dt,0.9);
  double zoomT=sstep(140,340,camSpeedSmooth);
  double hyperT=sstep(700,1500,camSpeedSmooth);
  double fovDeg=lerpd(lerpd(62,51,zoomT),49,hyperT);
  double fovT=(menuState!=MS_MAIN&&camMode==0)?fovDeg*PI/180.0
              :(camMode==1?68.0*PI/180.0:62.0*PI/180.0);
  springStep(gFov,gFovVel,fovT,1.25,dt);
  gFovVel=clampd(gFovVel,-0.065,0.065); // max ~3,7 Grad/s
  gFov=clampd(gFov,0.80,1.15);
  if(menuState==MS_MAIN){
    double a=simT*0.14+P.heading+PI;
    double d=camDist*1.12;
    eye={(float)(P.x+sin(a)*d),(float)(P.y+15+sin(simT*0.23)*4),
         (float)(P.z+cos(a)*d)};
    double gy=std::max(terrainH(eye.x,eye.z),-10.0);
    if(eye.y<gy+5)eye.y=(float)gy+5;
    at={(float)P.x,(float)P.y+2.5f,(float)P.z};
    camEyeSmooth=eye;camSnap=true;
    camResetState(P.heading);
  }else if(camMode==1){
    // Cockpit: Auge/Blick/Oben aus dem Flugzeug-Koordinatensystem
    // (Heading+Pitch+Roll echt). Augenposition pro Typ (frueher
    // fest -14,5: beim Heli/Segler sass man VOR dem Flugzeug).
    double eyeY=ac().model==4?1.9:(ac().model==1?2.0:
                (ac().model==7?1.1:(ac().model==9?1.5:2.55)));
    double eyeZ=-ac().len*0.34;
    eye=planePoint(0,eyeY,eyeZ);
    Vec3 ahead=planePoint(0,eyeY-1.2,eyeZ-100);
    Vec3 above=planePoint(0,eyeY+10,eyeZ);
    at=ahead;
    up=vnorm(vsub(above,eye));
    camSnap=true;
    camResetState(P.heading);
  }else if(camMode==2){
    // Fluegel-Kamera: Auge an der rechten Fluegelspitze, Blick
    // zum Rumpf/Nase, Oben = Flugzeug-Oberseite. Rollt wie das
    // Cockpit echt mit (Looping/Rueckenflug drehen die Welt).
    eye=planePoint(ac().span*0.50,1.6+wingFlex,ac().len*0.10);
    at=planePoint(0,0.6,-ac().len*0.28);
    Vec3 above=planePoint(ac().span*0.50,11.6,ac().len*0.10);
    up=vnorm(vsub(above,eye));
    camSnap=true;
    camResetState(P.heading);
  }else if(camMode==4){
    // Bug-Kamera: an der Nase, Blick voraus - man sieht die
    // Welt wie aus dem Bugrad, Modell bleibt aus dem Bild.
    eye=planePoint(0,0.4,-ac().len*0.52);
    at=planePoint(0,-1.5,-ac().len*0.52-120);
    Vec3 above=planePoint(0,10.4,-ac().len*0.52);
    up=vnorm(vsub(above,eye));
    camSnap=true;camResetState(P.heading);
  }else if(camMode==5){
    // Heck-Kamera: knapp hinter/ueber dem Leitwerk, Blick ueber
    // den Rumpf nach vorne (wie Tail-Cam bei Airlinern).
    eye=planePoint(0,ac().len*0.16,ac().len*0.58);
    at=planePoint(0,0,-ac().len*0.60);
    Vec3 above=planePoint(0,ac().len*0.16+10,ac().len*0.58);
    up=vnorm(vsub(above,eye));
    camSnap=true;camResetState(P.heading);
  }else if(camMode==3){
    // Turm an der Heimat-Basis; fern in der Endlos-Welt stattdessen
    // eine feste Beobachtungs-Kamera neben dem Flugzeug.
    if(worldMode&&sqrt(P.x*P.x+P.z*P.z)>9000)
      eye=Vec3{(float)(P.x+260),(float)(P.y+90),(float)(P.z+260)};
    else eye=Vec3{215,80,-500};
    at={(float)P.x,(float)P.y,(float)P.z};
    camSnap=true;
    camResetState(P.heading);
  }else{
    // Verfolger, kritisch gedaempft (7. Runde): Kurs, Maus-Umsehen,
    // Abstand, Augen-Offset, Blick-Offset und Bank sind Federn ohne
    // Ueberschwingen. Frueher folgte das Auge starr P.y/P.pitch -
    // bei Tempo wurde daraus sichtbares Wackeln. Jetzt wirkt die
    // Kamera als Tiefpass: Flugzeug bleibt ueber den Blickpunkt
    // zentriert, hochfrequentes Zittern kommt nicht durch, echte
    // Kurven/Steigen schon. Shake/Turbulenz: bewusst keiner dazu,
    // die Federn deckeln die Restbewegung geschwindigkeitsabhaengig
    // (schneller = ruhigere Kamera, s. omega unten).
    if(camSnap){camResetState(P.heading+camYaw);camSnap=false;}
    // Maus-Umsehen: schnell, aber ohne Treppen/Jitter der Mauswerte
    springStep(camYawSmooth,camYawVel,
               camYawSmooth+angDiff(camYaw,camYawSmooth),11.0,dt);
    springStep(camPitchSmooth,camPitchVel,camPitch,11.0,dt);
    double wantHeading=P.heading+camYawSmooth;
    double headOmega=P.airborne?3.1:4.6;      // Boden direkter
    if(fabs(camYaw)>0.01)headOmega=9.0;       // Umsehen sofort
    headOmega*=1.0-0.35*sstep(300,1600,P.speed); // Speed: ruhiger
    // V2 Beta: Verfolger dreht sich im uneingeschraenkten Modus
    // NICHT mit. In Rueckenlage/Loop-Oberseite (Oberseite unten)
    // und bei Nase senkrecht (Hover/Cobra/Hammerhead) friert der
    // Kamera-Kurs ein - Horizont ruhig, Flugzeug rollt sichtbar
    // im Bild. Maus-Umsehen geht trotzdem immer.
    bool camFreeze=attitudeMode!=0&&fabs(camYaw)<=0.01&&
                   (basisU[1]<0.25||fabs(basisF[1])>0.72);
    if(camFreeze){
      camHeadingVel=dampTo(camHeadingVel,0,dt,8.0);
    }else{
      double headBefore=camHeadingSmooth;
      springStep(camHeadingSmooth,camHeadingVel,
                 camHeadingSmooth+angDiff(wantHeading,camHeadingSmooth),
                 headOmega,dt);
      // Ratenbegrenzung: Kurs schwenkt nie ruckartig hinterher
      double maxRate=fabs(camYaw)>0.01?3.5:
                     (attitudeMode!=0?1.1:(P.airborne?1.6:2.5));
      double dHead=angDiff(camHeadingSmooth,headBefore);
      double cap=maxRate*dt;
      if(dHead>cap){camHeadingSmooth=headBefore+cap;
                    camHeadingVel=maxRate;}
      else if(dHead<-cap){camHeadingSmooth=headBefore-cap;
                          camHeadingVel=-maxRate;}
    }
    // Tempo-Zoom Abstand: Referenz langsam 46 -> ~340 m/s 32 ->
    // Hyperschall 30. camDist ist der langsame Abstand pro
    // Flugzeug (groessenskaliert, Mausrad bleibt Basis), darum
    // Faktoren 32/46 und 30/46. Mindestabstand gegen Clipping
    // (Heck + Puffer), Flugzeug bleibt gross und zentriert.
    double distFactor=lerpd(lerpd(1.0,32.0/46.0,zoomT),
                            30.0/46.0,hyperT);
    double minDist=ac().len*0.5*ac().scale*planeScale()+10.0;
    double distT=std::max(camDist*distFactor,minDist);
    springStep(camDistSmooth,camDistVel,distT,1.4,dt);
    camDistVel=clampd(camDistVel,-7.0,7.0); // sanft, kein Pumpen
    double cy=camHeadingSmooth+PI; // hinter dem Flugzeug
    double eyeOffT[3]={sin(cy)*camDistSmooth*cos(camPitchSmooth),
                       8+sin(camPitchSmooth)*camDistSmooth,
                       cos(cy)*camDistSmooth*cos(camPitchSmooth)};
    // Volle Kontrolle: Augen-Offset bleibt bewusst weltbezogen
    // (hinter dem geglaetteten/eingefrorenen Kurs, Hoehe aus
    // Maus-Pitch) statt hinter der Nase - sonst wuerde die
    // Kamera Loop/Rolle/Rueckenflug mitdrehen.
    double eyeOmega=5.2-1.6*sstep(300,1600,P.speed);
    for(int i=0;i<3;i++)
      springStep(camEyeOff[i],camEyeOffVel[i],eyeOffT[i],eyeOmega,dt);
    // Augenhoehe absolut federn (Feedforward = Steigrate): das
    // Offset allein wuerde P.y-Zittern 1:1 durchreichen.
    springStepFF(camEyeY,camEyeYVel,P.y+camEyeOff[1],P.vy,
                 eyeOmega,dt);
    eye={(float)(P.x+camEyeOff[0]),(float)camEyeY,
         (float)(P.z+camEyeOff[2])};
    // Nie unter Boden/Wasser - aber weich (Soft-Max statt harter
    // Klemme, die bei Wellen/Gelaende als Ruck sichtbar war).
    double gy=std::max(terrainH(eye.x,eye.z),waterY(eye.x,eye.z));
    double floorY=gy+4.0;
    if(eye.y<floorY+6.0){
      double t=(eye.y-floorY)/6.0;
      eye.y=(float)(floorY+6.0*log(1.0+exp(clampd(t,-8,8))));
    }
    // Blickpunkt: Flugzeug mittig, leicht voraus. Pitch-Anteil
    // gedeckelt + gefedert, damit Nase-Bewegung nicht wackelt.
    double ahead=7*cos(camYawSmooth);
    // Voraus-Richtung aus dem Kamera-Kurs (nicht P.heading: der
    // klappt auf der Loop-Oberseite um 180 Grad um).
    double cfx=sin(camHeadingSmooth),cfz=cos(camHeadingSmooth);
    double atOffT[3]={cfx*ahead,
                      3.2-(attitudeMode!=0?0.0:
                           clampd(sin(P.pitch),-0.5,0.5)*2.2),
                      cfz*ahead};
    for(int i=0;i<3;i++)
      springStep(camAtOff[i],camAtOffVel[i],atOffT[i],7.5,dt);
    springStepFF(camAtY,camAtYVel,P.y+camAtOff[1],P.vy,7.5,dt);
    at={(float)(P.x+camAtOff[0]),(float)camAtY,
        (float)(P.z+camAtOff[2])};
    // Bank: klassisch leichtes Mitbanking (gefedert), im
    // uneingeschraenkten Modus exakt welt-aufrecht (Bank 0,
    // Horizont ruhig, Flugzeug rollt sichtbar im Bild).
    double bankFactor=0.34/(1.0+P.speed/750.0);
    if(bankFactor<0.12)bankFactor=0.12;
    double bankT=attitudeMode!=0?0.0:P.roll*bankFactor;
    springStep(camBankSmooth,camBankVel,bankT,3.0,dt);
    double bank=clampd(camBankSmooth,-0.42,0.42);
    double rx2=-cfz,rz2=cfx;
    up=vnorm(Vec3{(float)(-rx2*sin(bank)),(float)cos(bank),
                  (float)(-rz2*sin(bank))});
    camUpSmooth[0]=up.x;camUpSmooth[1]=up.y;camUpSmooth[2]=up.z;
    camUpVel[0]=camUpVel[1]=camUpVel[2]=0;
    // Start-Schwenk: vom Menue-Orbit sanft hinter das Flugzeug
    double st=(simT-startAnimStart)/1.5;
    if(st>=0&&st<1){
      double e=st*st*(3-2*st); // Smoothstep
      double a=P.heading+PI+0.9*(1-e);
      double d=camDist*1.25;
      Vec3 orbit={(float)(P.x+sin(a)*d),(float)(P.y+17),
                  (float)(P.z+cos(a)*d)};
      eye=vadd(orbit,vscale(vsub(eye,orbit),(float)e));
      at={(float)P.x,(float)P.y+2.8f,(float)P.z};
      up=Vec3{0,1,0};
    }
    camEyeSmooth=eye;
  }
  // Kamera-Basis fuer Partikel-Billboards merken
  Vec3 fwd=vnorm(vsub(at,eye));
  camRight=vnorm(vcross(fwd,up));
  if(vdot(camRight,camRight)<0.5f)camRight=Vec3{1,0,0};
  camUpVec=vnorm(vcross(camRight,fwd));
}
// Lichtwerte pro Tageszeit fuer den Shader: Sonnenfarbe, Ambient,
// Sonnenstaerke. Vertex-Farben sind schon tageszeit-getoent, darum
// bleibt das Licht um 1.0 herum statt doppelt abzudunkeln.
static void sunLight(float&sr,float&sg,float&sb,float&ambient,float&strength){
  if(dayMode==2){sr=0.55f;sg=0.68f;sb=1.0f;ambient=0.72f;strength=0.20f;} // Mond
  else if(dayMode==1){sr=1.0f;sg=0.52f;sb=0.26f;ambient=0.66f;strength=0.55f;}
  else{sr=1.0f;sg=0.96f;sb=0.86f;ambient=0.72f;strength=0.46f;}
  double st=stratoFactor(P.y); // Strato: Sonne haerter, Luft streut kaum
  strength*=(float)(1.0+0.38*st);ambient*=(float)(1.0-0.28*st);
}

// ---------- DirectX 11 ----------
static ID3D11Device* dev=NULL;
static ID3D11DeviceContext* ctx=NULL;
static IDXGISwapChain* swap=NULL;
static ID3D11RenderTargetView* rtv=NULL;
static ID3D11DepthStencilView* dsv=NULL;
static ID3D11VertexShader* vs=NULL;
static ID3D11PixelShader* ps=NULL;
static ID3D11InputLayout* layout=NULL;
static ID3D11Buffer* vbuf=NULL,*cbuf=NULL;
static ID3D11BlendState* blend=NULL;
static ID3D11RasterizerState* rast=NULL;
static bool resizePending=false;static int resizeFails=0;
static int rtW=0,rtH=0; // echte Backbuffer-Groesse (nicht Fenster-Ratewert)
static int presentFails=0;
static const int MAXV=560000;   // Welt-Buffer (Ultra-Welt ~430k Vertices)
static const int MAXDYN=200000; // Himmel/Erde, Flugzeug+Nahwasser, HUD
static ID3D11Buffer* wbuf=NULL; // Welt: nur bei Aenderung hochladen
static UINT worldCount=0;static bool worldUploaded=false;

// MVP als 4 Zeilen: clip = (dot(p,r0), dot(p,r1), dot(p,r2), dot(p,r3))
// -> keine Verwechslung von Zeilen-/Spalten-Major moeglich.
// Gemeinsamer Shader-Kern (22.12.2026): EINE Quelle fuer HLSL +
// GLSL (GLSL nutzt #define-Aliase fuer float3/saturate/lerp/...),
// dadurch sind beide Renderer garantiert gleich: PBR-GGX mit
// Roughness/Metalness pro Vertex, Hemisphaerenlicht, AO-Anmutung,
// Wolkenschatten (sonnen-projiziert), Luftperspektive + Hoehen-
// nebel, ACES + Dithering, Wasser mit analytischer Wellen-Normale
// (gleiche 5 Komponenten wie die Physik) + Gerstner-Verschiebung
// im Vertex-Shader, Glas-Reflexion, Wolken-Silberrand. Alpha-
// Marker: 2=Himmel/Lichter, 0.86=Fernwasser, 0.87=Nahwasser,
// 0.92=Glas. sh1=Sat/Belicht/Nebel/Wasser sh2=Glitzer/Detail/
// Neon/Vignette wat1=WindXZ/Amp/Winter wat2=PatchXZ/Radius/Chop.
static const char* HLSL=
"cbuffer C:register(b0){float4 r0;float4 r1;float4 r2;float4 r3;\n"
"float4 fog;float4 sun;float4 sunCol;float4 cam;float4 misc;\n"
"float4 sh1;float4 sh2;float4 wat1;float4 wat2;};\n"
"#define RET(c,a) return float4(c,a)\n"
"struct VIn{float3 p:POSITION;float4 c:COLOR;float3 n:NORMAL;\n"
"float2 m:TEXCOORD0;};\n"
"struct VOut{float4 p:SV_POSITION;float4 c:COLOR;float3 wp:TEXCOORD0;\n"
"float d:TEXCOORD1;float3 n:TEXCOORD2;float2 m:TEXCOORD3;};\n"
"\n"
"float3 waveComp(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float h=amp*wat1.z*(cos(ph)+0.5*q*cos(2.0*ph))/(1.0+0.5*q);\n"
"float xz=-amp*wat1.z*q*cos(ph);\n"
"return float3(dir.x*xz,h,dir.y*xz);}\n"
"float3 waveDisp(float2 p){\n"
"return waveComp(p,0.34,0.035,0.0,0.55)\n"
"+waveComp(p,0.20,0.066,0.62,0.45)\n"
"+waveComp(p,0.10,0.114,-0.85,0.35)\n"
"+waveComp(p,0.42,0.020,2.65,0.30)\n"
"+waveComp(p,0.06,0.190,1.90,0.25);}\n"
"float2 waveGrad(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float df=(-sin(ph)-q*sin(2.0*ph))/(1.0+0.5*q);\n"
"return dir*(amp*wat1.z*df*k);}\n"
"\n"
"float hash21(float2 q){\n"
"return frac(sin(dot(q,float2(127.1,311.7)))*43758.5453);}\n"
"float vnoise(float2 q){\n"
"float2 i=floor(q),f=frac(q);f=f*f*(3.0-2.0*f);\n"
"return lerp(lerp(hash21(i),hash21(i+float2(1.0,0.0)),f.x),\n"
"lerp(hash21(i+float2(0.0,1.0)),hash21(i+float2(1.0,1.0)),f.x),f.y);}\n"
"float3 tonemap(float3 col,float2 suv){\n"
"float lum=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(float3(lum,lum,lum),col,sh1.x);\n"
"col+=max(col-0.58,0.0)*sh2.z*0.55;\n"
"col*=sh1.y;\n"
"float3 cs=saturate(col);\n"
"col=lerp(col,cs*cs*(3.0-2.0*cs),0.18);\n"
"col=saturate(col*(2.51*col+0.03)/(col*(2.43*col+0.59)+0.14));\n"
"float lumH=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(col,float3(lumH,lumH,lumH),\n"
"smoothstep(0.72,1.0,lumH)*0.35);\n"
"if(misc.z>1.0){\n"
"float vig=1.0-sh2.w*pow(length(suv-0.5)*1.32,2.2);\n"
"col*=max(vig,0.0);}\n"
"col+=(hash21(suv*misc.zw)-0.5)/255.0;\n"
"return col;}\n"
"\n"
"VOut VS(VIn i){VOut o;float3 wp=i.p;\n"
"if(i.c.a>0.855&&i.c.a<0.865&&i.c.b>i.c.r*1.2)wp+=waveDisp(wp.xz);\n"
"float4 p=float4(wp,1.0);\n"
"o.p=float4(dot(p,r0),dot(p,r1),dot(p,r2),dot(p,r3));\n"
"o.c=i.c;o.wp=wp;o.d=o.p.w;o.n=i.n;o.m=i.m;return o;}\n"
"float4 PS(VOut i):SV_TARGET{\n"
"float4 C=i.c;float3 WP=i.wp;float D=i.d;float3 NRM=i.n;\n"
"float2 MAT=i.m;float2 SUV=i.p.xy/misc.zw;\n"
"if(misc.x<0.5)RET(C.rgb,C.a);\n"
"float3 V=normalize(cam.xyz-WP);\n"
"float3 dir=-V;\n"
"float sunDot=saturate(dot(dir,sun.xyz));\n"
"if(C.a>1.5){\n"
"  float g=pow(sunDot,8.0);\n"
"  float g2=pow(sunDot,90.0);\n"
"  float g3=pow(sunDot,700.0);\n"
"  float hz=pow(saturate(1.0-abs(dir.y)),7.0);\n"
"  float3 col=C.rgb+sunCol.rgb*(g*0.30+g2*0.55+g3*0.9)*sun.w\n"
"    +fog.rgb*hz*0.20;\n"
"  RET(tonemap(col,SUV),1.0);\n"
"}\n"
"float3 N=normalize(NRM);\n"
"if(dot(N,V)<0.0)N=-N;\n"
"float water=(C.a>0.80&&C.a<0.90&&C.b>C.r*1.2&&WP.y>-23.0&&WP.y<-8.0)?1.0:0.0;\n"
"float glass=(C.a>0.90&&C.a<0.96&&C.b>C.r*1.25&&water<0.5)?1.0:0.0;\n"
"float cloud=(C.a>0.10&&C.a<0.68&&WP.y>250.0&&C.r>0.35\n"
"  &&abs(C.r-C.b)<0.35&&water<0.5)?1.0:0.0;\n"
"if(water>0.5){\n"
"  if(C.a<0.865){\n"
"    float2 grad=float2(0.0,0.0);\n"
"    grad+=waveGrad(WP.xz,0.34,0.035,0.0,0.55);\n"
"    grad+=waveGrad(WP.xz,0.20,0.066,0.62,0.45);\n"
"    grad+=waveGrad(WP.xz,0.10,0.114,-0.85,0.35);\n"
"    grad+=waveGrad(WP.xz,0.42,0.020,2.65,0.30);\n"
"    grad+=waveGrad(WP.xz,0.06,0.190,1.90,0.25);\n"
"    N=normalize(float3(-grad.x,1.0,-grad.y));\n"
"  }\n"
"  float wfade=saturate(1.0-D/7000.0);\n"
"  float2 q=WP.xz;\n"
"  float2 flow=wat1.xy*cam.w;\n"
"  float e=0.55;\n"
"  float h0=vnoise(q*0.22+flow*0.35)+0.55*vnoise(q*0.63-flow*0.50)\n"
"    +0.30*vnoise(q*1.9+flow*0.9);\n"
"  float hx=vnoise((q+float2(e,0.0))*0.22+flow*0.35)\n"
"    +0.55*vnoise((q+float2(e,0.0))*0.63-flow*0.50)\n"
"    +0.30*vnoise((q+float2(e,0.0))*1.9+flow*0.9);\n"
"  float hz2=vnoise((q+float2(0.0,e))*0.22+flow*0.35)\n"
"    +0.55*vnoise((q+float2(0.0,e))*0.63-flow*0.50)\n"
"    +0.30*vnoise((q+float2(0.0,e))*1.9+flow*0.9);\n"
"  float chop=(0.10+0.15*wat2.w)*wfade*max(sh2.y,0.25);\n"
"  N=normalize(N+float3((h0-hx)*chop,0.0,(h0-hz2)*chop));\n"
"}\n"
"float nature=saturate((C.g-C.r*0.92)*6.0);\n"
"if(nature>0.01&&water<0.5&&sh2.y>0.03){\n"
"  float bf=saturate(1.0-D/3600.0)*sh2.y*nature;\n"
"  float2 bq=WP.xz;\n"
"  float b0=vnoise(bq*0.06)+0.6*vnoise(bq*0.28)+0.35*vnoise(bq*1.1);\n"
"  float bx=vnoise(bq*0.06+float2(0.35,0.0))\n"
"    +0.6*vnoise(bq*0.28+float2(1.4,0.0))\n"
"    +0.35*vnoise(bq*1.1+float2(3.0,0.0));\n"
"  float bz=vnoise(bq*0.06+float2(0.0,0.35))\n"
"    +0.6*vnoise(bq*0.28+float2(0.0,1.4))\n"
"    +0.35*vnoise(bq*1.1+float2(0.0,3.0));\n"
"  N=normalize(N+float3((b0-bx)*0.5*bf,0.0,(b0-bz)*0.5*bf));\n"
"}\n"
"float3 base=C.rgb;\n"
"float ndlRaw=dot(N,sun.xyz);\n"
"float wrap=cloud>0.5?0.65:0.16;\n"
"float diff=saturate((ndlRaw+wrap)/(1.0+wrap));\n"
"diff=diff*diff*(3.0-2.0*diff);\n"
"if(nature>0.01&&water<0.5){\n"
"  float det=vnoise(WP.xz*0.045)*0.40+vnoise(WP.xz*0.16)*0.27\n"
"    +vnoise(WP.xz*0.55)*0.19+vnoise(WP.xz*1.8)*0.14;\n"
"  float fade=saturate(1.0-D/4600.0);\n"
"  base*=1.0+(det-0.5)*0.34*sh2.y*fade*nature;\n"
"  float patch=vnoise(WP.xz*0.006+11.0);\n"
"  base=lerp(base,base*float3(1.14,1.05,0.74),\n"
"    saturate((patch-0.62)*2.4)*0.28*fade*nature);\n"
"  base=lerp(base,base*float3(0.72,1.10,0.78),\n"
"    saturate((0.38-patch)*2.4)*0.24*fade*nature);\n"
"  float rock=saturate((0.78-N.y)*2.6)*nature;\n"
"  float dirt=smoothstep(0.62,0.85,vnoise(WP.xz*0.012+31.0));\n"
"  base=lerp(base,float3(0.42,0.34,0.25)*(0.8+det*0.4),\n"
"    dirt*0.32*fade*nature*(1.0-rock));\n"
"  float blade=hash21(floor(WP.xz*2.4));\n"
"  base*=1.0+(blade-0.5)*0.15*fade*nature*saturate(N.y);\n"
"  base=lerp(base,float3(0.48,0.46,0.44)*(0.82+det*0.36),rock*0.75);\n"
"  float strata=0.5+0.5*sin(WP.y*0.055+det*3.0);\n"
"  base*=1.0+(strata-0.5)*0.16*rock;\n"
"  float crack=smoothstep(0.035,0.0,\n"
"    abs(vnoise(float2(WP.x*0.08,WP.y*0.05))-0.5));\n"
"  base*=1.0-crack*0.18*rock*fade;\n"
"  float snow=saturate((WP.y-315.0)/130.0)*saturate((N.y-0.45)*2.2);\n"
"  base=lerp(base,lerp(float3(0.78,0.84,0.96),\n"
"    float3(0.96,0.97,1.0),diff),snow*0.9);\n"
"  base+=float3(0.55,0.48,0.22)*step(0.986,blade)*0.16*fade*nature*(1.0-snow);\n"
"  float moist=smoothstep(0.55,0.85,vnoise(WP.xz*0.004+7.0));\n"
"  base*=1.0-moist*0.16*fade*nature*(1.0-rock);\n"
"  float macro=vnoise(WP.xz*0.0016+3.0);\n"
"  base*=0.94+macro*0.12;\n"
"  float spark=vnoise(WP.xz*2.6);\n"
"  base+=snow*step(0.93,spark)*0.22*sun.w;\n"
"}\n"
"if(water<0.5&&cloud<0.5&&sh2.y>0.03){\n"
"  float2 tuv=abs(N.y)>0.62?WP.xz:(abs(N.x)>abs(N.z)?WP.zy:WP.xy);\n"
"  float paint=saturate((0.55-MAT.x)*4.0)*(1.0-nature);\n"
"  float dscale=lerp(0.09,0.55,paint);\n"
"  float fw=length(fwidth(tuv))*dscale;\n"
"  float aa=saturate(1.0-fw*2.0);\n"
"  float dfade=saturate(1.0-D/5200.0)*sh2.y*aa;\n"
"  float lumB=dot(base,float3(0.299,0.587,0.114));\n"
"  float flatF=saturate((abs(N.y)-0.62)*3.0);\n"
"  float wallF=1.0-flatF;\n"
"  float2 fr=frac(tuv*dscale);\n"
"  float line1=smoothstep(0.0,0.045,fr.x)*smoothstep(1.0,0.955,fr.x)\n"
"    *smoothstep(0.0,0.045,fr.y)*smoothstep(1.0,0.955,fr.y);\n"
"  float2 fr2=frac(tuv*dscale*3.8);\n"
"  float line2=smoothstep(0.0,0.03,fr2.x)*smoothstep(1.0,0.97,fr2.x)\n"
"    *smoothstep(0.0,0.03,fr2.y)*smoothstep(1.0,0.97,fr2.y);\n"
"  base*=1.0-((1.0-line1)*0.15+(1.0-line2)*0.07)*dfade*(1.0-nature*0.75);\n"
"  float2 rp=frac(tuv*lerp(1.7,3.2,paint))-0.5;\n"
"  float riv=smoothstep(0.16,0.08,length(rp));\n"
"  float rivF=saturate((lumB-0.45)*2.5)*(1.0-nature)\n"
"    *saturate(paint+MAT.y+0.25);\n"
"  base*=1.0-riv*0.10*dfade*rivF;\n"
"  float grain=vnoise(tuv*0.85)*0.45+vnoise(tuv*3.4)*0.35\n"
"    +vnoise(tuv*9.0)*0.20;\n"
"  float brushed=vnoise(float2(tuv.x*0.10,tuv.y*2.6));\n"
"  base*=1.0+((grain-0.5)*0.12+(brushed-0.5)*0.06*rivF)*dfade;\n"
"  float winF=wallF*saturate((MAT.x-0.50)*6.0)*(1.0-nature);\n"
"  if(winF>0.03){\n"
"    float2 wc=floor(tuv*float2(0.34,0.30));\n"
"    float2 wf=frac(tuv*float2(0.34,0.30));\n"
"    float win=step(0.20,wf.x)*step(wf.x,0.80)\n"
"      *step(0.24,wf.y)*step(wf.y,0.76);\n"
"    float mull=1.0-smoothstep(0.03,0.06,abs(wf.x-0.5));\n"
"    float winG=win*(1.0-mull*0.7);\n"
"    float h1=hash21(wc);\n"
"    float h2=hash21(wc+17.3);\n"
"    float blind=step(0.5,frac(wf.y*3.0+h1*2.0))*0.12;\n"
"    float3 glassC=lerp(float3(0.10,0.17,0.24),\n"
"      float3(0.38,0.48,0.56),h2);\n"
"    base=lerp(base,glassC*(0.85+blind),winG*0.42*dfade*winF);\n"
"    float night=saturate(1.15-sun.w*2.1)+sh2.z*0.75;\n"
"    float3 litCol=lerp(float3(1.0,0.72,0.38),\n"
"      float3(0.75,0.85,1.0),step(0.8,h2));\n"
"    base+=litCol*winG*step(0.55,h1)*saturate(night)*0.50*dfade*winF;\n"
"    float band=smoothstep(0.06,0.02,min(wf.y,1.0-wf.y));\n"
"    base*=1.0-band*0.10*dfade*winF;\n"
"    float dstreak=vnoise(float2(tuv.x*0.5,tuv.y*0.035));\n"
"    base*=1.0-smoothstep(0.62,0.9,dstreak)*0.14*dfade*winF;\n"
"  }\n"
"  float roofF=flatF*saturate((0.82-lumB)*3.0)*(1.0-nature);\n"
"  if(roofF>0.03){\n"
"    float gravel=vnoise(tuv*1.9)*0.6+vnoise(tuv*6.0)*0.4;\n"
"    base*=1.0+(gravel-0.5)*0.18*dfade*roofF;\n"
"    float2 uc=floor(tuv*0.045);\n"
"    float2 uf=frac(tuv*0.045);\n"
"    float unit=step(0.78,hash21(uc))*step(0.25,uf.x)*step(uf.x,0.75)\n"
"      *step(0.25,uf.y)*step(uf.y,0.75);\n"
"    base=lerp(base,base*0.72+float3(0.05,0.05,0.05),\n"
"      unit*0.5*dfade*roofF);\n"
"    float asph=saturate((0.34-lumB)*4.0)*flatF;\n"
"    float agg=hash21(floor(tuv*3.2));\n"
"    base*=1.0+(agg-0.5)*0.22*asph*dfade;\n"
"    float acrack=smoothstep(0.02,0.0,abs(vnoise(tuv*0.22)-0.5));\n"
"    base*=1.0-acrack*0.20*asph*dfade;\n"
"  }\n"
"}\n"
"if(water<0.5){\n"
"  float wet=saturate((2.5-WP.y)/16.0);\n"
"  float sand=saturate((C.r-C.b)*3.0);\n"
"  base=lerp(base,base*0.70+float3(0.02,0.03,0.03),\n"
"    wet*0.55*max(nature,sand));\n"
"}\n"
"float rough=clamp(MAT.x,0.03,1.0);\n"
"float metal=clamp(MAT.y,0.0,1.0);\n"
"if(water>0.5){rough=0.06;metal=0.0;}\n"
"if(glass>0.5){rough=0.05;metal=0.10;}\n"
"if(cloud>0.5){rough=1.0;metal=0.0;}\n"
"if(nature>0.5&&water<0.5)rough=max(rough,0.90);\n"
"float outA=C.a;\n"
"float csh=1.0;\n"
"if(sun.w>0.25&&cloud<0.5){\n"
"  float t=clamp((900.0-WP.y)/max(sun.y,0.18),0.0,6000.0);\n"
"  float2 sp=WP.xz+sun.xz*t+wat1.xy*cam.w*7.0;\n"
"  float cn=vnoise(sp*0.00042)*0.62+vnoise(sp*0.00125+13.7)*0.38;\n"
"  float sh=smoothstep(0.56,0.80,cn);\n"
"  csh=1.0-sh*0.36*saturate(sun.w)*(water>0.5?0.55:1.0)\n"
"    *saturate(N.y+0.4);\n"
"}\n"
"float hemi=0.5+0.5*N.y;\n"
"float ao=(0.72+0.28*hemi)*(0.90+0.10*saturate(N.y+0.35));\n"
"if(cloud>0.5)ao*=0.80+0.20*hemi;\n"
"float3 skyAmb=fog.rgb*(0.45+0.55*hemi);\n"
"float3 gndAmb=base*float3(0.34,0.32,0.27)*(1.0-hemi);\n"
"float3 amb=(skyAmb*0.40+gndAmb)*sunCol.w*2.45*ao;\n"
"float3 col=base*(1.0-metal*0.85)\n"
"  *(amb+sunCol.rgb*diff*sun.w*1.25*csh);\n"
"float ndv=saturate(dot(N,V));\n"
"float3 H=normalize(sun.xyz+V);\n"
"float ndh=saturate(dot(N,H));\n"
"float vdh=saturate(dot(V,H));\n"
"float aR=rough*rough;\n"
"float a2=aR*aR;\n"
"float denom=ndh*ndh*(a2-1.0)+1.0;\n"
"float Dg=a2/max(3.14159*denom*denom,0.00001);\n"
"float kk=aR*0.5;\n"
"float ndlS=saturate(ndlRaw);\n"
"float Gv=ndv/(ndv*(1.0-kk)+kk+0.00001);\n"
"float Gl=ndlS/(ndlS*(1.0-kk)+kk+0.00001);\n"
"float3 F0=lerp(float3(0.04,0.04,0.04),base,metal);\n"
"if(water>0.5)F0=float3(0.02,0.02,0.02);\n"
"float3 Fres=F0+(float3(1.0,1.0,1.0)-F0)*pow(1.0-vdh,5.0);\n"
"float3 spec=Dg*Gv*Gl*Fres\n"
"  /(4.0*max(ndv,0.02)*max(ndlS,0.02)+0.001);\n"
"spec=min(spec,float3(3.0,3.0,3.0));\n"
"spec*=sunCol.rgb*sun.w*1.25*csh*ndlS;\n"
"if(water>0.5)spec*=2.4*sh2.x;\n"
"else spec*=0.9;\n"
"col+=spec;\n"
"float3 R=reflect(dir,N);\n"
"float envF=pow(1.0-ndv,5.0);\n"
"float3 envCol=lerp(fog.rgb*0.55,fog.rgb*1.18,\n"
"  saturate(R.y*0.5+0.5));\n"
"envCol+=sunCol.rgb*pow(saturate(dot(R,sun.xyz)),24.0)*0.35*sun.w;\n"
"if(water<0.5&&cloud<0.5){\n"
"  float envAmt=(0.04+0.96*envF)*(1.0-rough)*(1.0-rough);\n"
"  col+=envCol*envAmt*lerp(0.35,1.0,metal)*sunCol.w*1.6;\n"
"}\n"
"if(glass>0.5){\n"
"  col=lerp(col,envCol*1.15+sunCol.rgb\n"
"    *pow(saturate(dot(R,sun.xyz)),180.0)*sun.w,\n"
"    0.55+0.40*envF);\n"
"}\n"
"if(cloud>0.5){\n"
"  col+=sunCol.rgb*pow(sunDot,8.0)*0.38*sun.w;\n"
"  col+=sunCol.rgb*pow(sunDot,2.0)*0.10*sun.w*hemi;\n"
"  outA*=0.35+0.65*saturate(ndv*1.8);\n"
"}\n"
"if(water>0.5){\n"
"  float fres=0.02+0.98*pow(1.0-ndv,5.0);\n"
"  float sparkle=vnoise(WP.xz*0.16+cam.w*0.35);\n"
"  float shallow=vnoise(WP.xz*0.004+3.7);\n"
"  float3 deep=float3(0.012,0.13,0.36)*sh1.w*(0.30+0.70*diff);\n"
"  float3 turq=float3(0.03,0.42,0.50)*sh1.w*(0.35+0.65*diff);\n"
"  col=lerp(deep,turq,shallow*0.45);\n"
"  col=lerp(col,envCol*1.05,saturate(fres*0.85+0.03));\n"
"  col+=spec;\n"
"  float depthTint=saturate((WP.y+17.5)/2.2);\n"
"  col=lerp(col,col*float3(0.75,1.05,1.02),depthTint*0.25);\n"
"  col+=sunCol.rgb*pow(sparkle,3.0)*0.20*sh2.x*sun.w*csh;\n"
"  float crest=smoothstep(0.25,1.05,WP.y+16.0);\n"
"  col+=float3(0.0,0.35,0.30)*pow(sunDot,3.0)*crest*sun.w*0.35;\n"
"  col+=sunCol.rgb*pow(sunDot,3.0)*crest*0.13*sun.w;\n"
"  float slopeF=saturate((1.0-N.y)*6.0);\n"
"  float foam=smoothstep(0.70,0.94,\n"
"      vnoise(WP.xz*0.09+cam.w*0.18)+crest*0.22+slopeF*0.18)\n"
"    *(0.35+0.65*crest)\n"
"    +crest*crest*0.55\n"
"    *smoothstep(0.50,0.85,vnoise(WP.xz*0.22-cam.w*0.25))\n"
"    +slopeF*slopeF*0.35\n"
"    *smoothstep(0.55,0.9,vnoise(WP.xz*0.35+cam.w*0.3));\n"
"  foam*=1.0-wat1.w*0.45;\n"
"  col=lerp(col,float3(0.94,0.98,1.0),saturate(foam)*0.50);\n"
"  col=lerp(col,float3(0.62,0.72,0.82)*(0.35+0.65*diff),wat1.w*0.42);\n"
"  col*=lerp(1.0,csh,0.6);\n"
"  if(C.a>0.855&&C.a<0.865&&wat2.z>1.0\n"
"    &&length(WP.xz-wat2.xy)<wat2.z*0.99)discard;\n"
"  if(C.a>0.865&&wat2.z>1.0){\n"
"    float pd=length(WP.xz-wat2.xy);\n"
"    outA*=1.0-smoothstep(wat2.z*0.88,wat2.z,pd)*0.88;\n"
"  }\n"
"}\n"
"float rim=pow(1.0-ndv,3.0)*diff;\n"
"col+=sunCol.rgb*rim*0.08*sun.w*(1.0-water);\n"
"float fs=max(misc.y,0.2);\n"
"float fd=saturate((D-1800.0*fs)/(11500.0*fs));\n"
"float f=(1.0-exp(-fd*fd*3.0))*fog.a;\n"
"float hfy=saturate((320.0-WP.y)/320.0);\n"
"hfy*=hfy;\n"
"float hf=hfy*saturate((D-800.0*fs)/(5200.0*fs))*0.24*fog.a/max(fs,1.0);\n"
"f=saturate(f+(1.0-f)*hf);\n"
"float sc=pow(sunDot,6.0);\n"
"float3 fogCol=fog.rgb+sunCol.rgb*sc*0.30*sun.w;\n"
"float aerial=saturate(D/9000.0);\n"
"fogCol=lerp(fogCol,float3(0.35,0.55,0.95),aerial*0.18*saturate(sun.w));\n"
"float lumA=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(col,lerp(float3(lumA,lumA,lumA),col,0.72),aerial*0.55);\n"
"col=lerp(col,fogCol,f);\n"
"RET(tonemap(col,SUV),outA);\n"
"\n"
"}\n";

struct CB{float row[4][4];float fog[4];float sun[4];float sunCol[4];
          float cam[4];float misc[4];float sh1[4];float sh2[4];
          float wat1[4];float wat2[4];}; // 208 Byte
static CB makeCB(const Mat4&mvp,float fr,float fg,float fb,float fa){
  CB cb={}; // Rest 0 = HUD-Modus (misc.x=0), 3D fuellt renderDX aus
  for(int i=0;i<4;i++)for(int j=0;j<4;j++)cb.row[i][j]=mvp.m[j*4+i]; // Zeile i
  cb.fog[0]=fr;cb.fog[1]=fg;cb.fog[2]=fb;cb.fog[3]=fa;
  ShaderParams sp=shaderParams();
  cb.sh1[0]=sp.sat;cb.sh1[1]=sp.exposure;cb.sh1[2]=sp.fogMul;cb.sh1[3]=sp.water;
  cb.sh2[0]=sp.glitter;cb.sh2[1]=sp.detail;cb.sh2[2]=sp.neon;cb.sh2[3]=sp.vignette;
  waterShaderParams(cb.wat1,cb.wat2); // Wind/Wetter/Patch fuers Wasser
  return cb;
}
static void releaseTargets(){
  if(rtv){rtv->Release();rtv=NULL;}
  if(dsv){dsv->Release();dsv=NULL;}
}
static bool createTargets(){
  releaseTargets();
  if(!dev||!swap)return false;
  ID3D11Texture2D* back=NULL;
  if(FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back))||!back)
    return false;
  // Tiefenpuffer EXAKT so gross wie der echte Backbuffer. Vorher wurde
  // die Fenster-Groesse genommen - weicht die vom Backbuffer ab (DPI,
  // Vollbild, Resize-Rennen), ist das Binden von RTV+DSV ungueltig und
  // manche Treiber (Iris Xe) stuerzen statt nur zu meckern.
  D3D11_TEXTURE2D_DESC bdsc={};back->GetDesc(&bdsc);
  rtW=(int)bdsc.Width;rtH=(int)bdsc.Height;
  if(rtW<16||rtH<16){back->Release();return false;}
  HRESULT hr=dev->CreateRenderTargetView(back,NULL,&rtv);back->Release();
  if(FAILED(hr)||!rtv){releaseTargets();return false;}
  D3D11_TEXTURE2D_DESC dd={};
  dd.Width=rtW;dd.Height=rtH;dd.MipLevels=1;dd.ArraySize=1;
  dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
  dd.SampleDesc.Count=bdsc.SampleDesc.Count; // MSAA: Tiefe wie Backbuffer
  dd.SampleDesc.Quality=bdsc.SampleDesc.Quality;
  dd.BindFlags=D3D11_BIND_DEPTH_STENCIL;
  ID3D11Texture2D* depth=NULL;
  if(FAILED(dev->CreateTexture2D(&dd,NULL,&depth))||!depth){
    releaseTargets();return false;
  }
  hr=dev->CreateDepthStencilView(depth,NULL,&dsv);depth->Release();
  if(FAILED(hr)||!dsv){releaseTargets();return false;}
  return true;
}
static HWND g_hwnd=NULL;
static bool initDX(HWND hwnd);
static void resizeDX(){
  if(!swap||!ctx||winW<64||winH<64){resizePending=false;return;}
  // WM_SIZE beim Fenster-Erzeugen meldet die Groesse, die die Swapchain
  // schon hat: kein ResizeBuffers noetig (unnoetiges Risiko im 1. Frame).
  if(winW==rtW&&winH==rtH){resizePending=false;return;}
  char lb[120];snprintf(lb,sizeof(lb),"Resize auf %dx%d (Backbuffer war %dx%d)",
                        winW,winH,rtW,rtH);logLine(lb);
  ctx->OMSetRenderTargets(0,NULL,NULL);
  ctx->ClearState();ctx->Flush();
  releaseTargets();
  int nw=winW>7680?7680:winW,nh=winH>4320?4320:winH;
  HRESULT hr=swap->ResizeBuffers(0,nw,nh,DXGI_FORMAT_UNKNOWN,0);
  // Bei Fehler (z. B. waehrend Vollbild-Wechsel) naechsten Frame erneut
  // versuchen statt mit halben Pointern weiterzurendern = kein Absturz.
  resizePending=FAILED(hr)||!createTargets();
  if(resizePending){
    if(++resizeFails==1)logLine("Resize fehlgeschlagen, versuche erneut");
    if(resizeFails>40){ // nicht endlos haengen: Renderer einmal neu aufbauen
      resizeFails=0;resizePending=false;worldDirty=true;
      logLine("Resize dauerhaft fehlgeschlagen - Renderer-Neustart");
      if(!initDX(g_hwnd))running=false;
    }
  }else resizeFails=0;
}
static void cleanupDX(){
  // Erst alle Bindungen loesen + GPU-Queue leeren, dann releasen.
  // Sonst haelt der Context noch Referenzen auf RTV/Buffer, waehrend
  // Swapchain/Device schon freigegeben werden (Treiber-Crash-Gefahr
  // beim Renderer-Neustart nach Present-/Resize-Fehlern).
  if(ctx){ctx->OMSetRenderTargets(0,NULL,NULL);ctx->ClearState();ctx->Flush();}
  releaseTargets();
  if(blend){blend->Release();blend=NULL;}
  if(rast){rast->Release();rast=NULL;}
  if(vbuf){vbuf->Release();vbuf=NULL;}
  if(wbuf){wbuf->Release();wbuf=NULL;}worldUploaded=false;worldCount=0;
  for(auto&slot:chunkSlots)for(GpuBuf*g:{&slot.gpuBase,&slot.gpuDeco}){
    if(g->buf)g->buf->Release();g->buf=NULL;g->cap=0;g->count=0;g->dirty=true;}
  for(GpuBuf*g:{&farGpu,&homeGpu}){
    if(g->buf)g->buf->Release();g->buf=NULL;g->cap=0;g->count=0;g->dirty=true;}
  if(cbuf){cbuf->Release();cbuf=NULL;}
  if(layout){layout->Release();layout=NULL;}
  if(vs){vs->Release();vs=NULL;}
  if(ps){ps->Release();ps=NULL;}
  if(swap){swap->Release();swap=NULL;}
  if(ctx){ctx->Release();ctx=NULL;}
  if(dev){dev->Release();dev=NULL;}
}
static bool initDX(HWND hwnd){
  cleanupDX();
  DXGI_SWAP_CHAIN_DESC sd={};
  sd.BufferCount=2; // 2 statt 1: stabiler mit DISCARD auf Intel-Treibern
  sd.BufferDesc.Width=winW<64?64:(winW>7680?7680:winW);
  sd.BufferDesc.Height=winH<64?64:(winH>4320?4320:winH);
  sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferDesc.RefreshRate.Numerator=60;sd.BufferDesc.RefreshRate.Denominator=1;
  sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow=hwnd;sd.Windowed=TRUE;
  sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
  // Feature-Level von neu nach alt: laeuft auch auf aelterer Iris Xe
  D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,
                              D3D_FEATURE_LEVEL_10_1,
                              D3D_FEATURE_LEVEL_10_0};
  D3D_FEATURE_LEVEL fl;
  bool wantWarp=rendererId=="directx11-warp";
  HRESULT hr=E_FAIL;
  // SINGLETHREADED: wir rendern nur aus dem Hauptthread, der Treiber
  // muss keine Thread-Synchronisation um unsere Aufrufe legen.
  const UINT devFlags=D3D11_CREATE_DEVICE_SINGLETHREADED;
  // 4x MSAA gegen Treppen an Fluegel-/Gebaeudekanten (Iris Xe kann
  // das locker). Eco/WARP/Safe-Mode bleiben bei 1x (Tempo/Stabilitaet).
  // Scheitert MSAA auf einem Treiber, wird ehrlich mit 1x neu versucht
  // statt gar nicht zu starten.
  bool ecoMode=rendererId=="directx11-eco"||safeMode;
  bool usedWarp=false;
  UINT msaaWant=(wantWarp||ecoMode)?1:4;
  for(int attempt=0;attempt<2&&FAILED(hr);attempt++){
    sd.SampleDesc.Count=attempt==0?msaaWant:1;
    sd.SampleDesc.Quality=0;
    if(!wantWarp){
      if(attempt==0)logLine("DirectX: Hardware-Device wird erstellt");
      hr=D3D11CreateDeviceAndSwapChain(NULL,D3D_DRIVER_TYPE_HARDWARE,NULL,devFlags,
          levels,3,D3D11_SDK_VERSION,&sd,&swap,&dev,&fl,&ctx);
      if(FAILED(hr)){char lb[160];snprintf(lb,sizeof(lb),
        "Hardware-Device fehlgeschlagen 0x%08lX (MSAA %ux)%s",
        (unsigned long)hr,sd.SampleDesc.Count,
        attempt==0&&msaaWant>1?" - Versuch ohne MSAA":" - WARP-Fallback");
        logLine(lb);cleanupDX();}
    }
    if(FAILED(hr)&&(wantWarp||attempt==1)){
      logLine("DirectX: WARP-Device wird erstellt");
      sd.SampleDesc.Count=1;sd.SampleDesc.Quality=0;
      hr=D3D11CreateDeviceAndSwapChain(NULL,D3D_DRIVER_TYPE_WARP,NULL,devFlags,
          levels,3,D3D11_SDK_VERSION,&sd,&swap,&dev,&fl,&ctx);
      if(SUCCEEDED(hr)){usedWarp=true;
        rendererActual="DirectX 11 WARP (Software)";}
    }
  }
  if(SUCCEEDED(hr)&&!usedWarp){
    rendererActual=rendererId=="directx11-eco"?"DirectX 11 Eco":"DirectX 11";
    if(sd.SampleDesc.Count>1)rendererActual+=" (4x MSAA)";
  }
  if(FAILED(hr)||!dev||!ctx||!swap){cleanupDX();return false;}
  {char lb[200];snprintf(lb,sizeof(lb),
     "DirectX: Device OK, Feature-Level 0x%04X, Fenster %dx%d",
     (unsigned)fl,winW,winH);logLine(lb);
   // Adapter-Name ins Log (z. B. Intel Iris Xe) - rein diagnostisch,
   // jeder Schritt geprueft, Fehler hier sind egal.
   IDXGIDevice*dxdev=NULL;
   if(SUCCEEDED(dev->QueryInterface(__uuidof(IDXGIDevice),(void**)&dxdev))&&dxdev){
     IDXGIAdapter*ad=NULL;
     if(SUCCEEDED(dxdev->GetAdapter(&ad))&&ad){
       DXGI_ADAPTER_DESC adsc;
       if(SUCCEEDED(ad->GetDesc(&adsc))){
         char name[160]={0};
         WideCharToMultiByte(CP_UTF8,0,adsc.Description,-1,name,159,NULL,NULL);
         logLine(std::string("Grafikkarte: ")+(name[0]?name:"unbekannt"));
       }
       ad->Release();
     }
     dxdev->Release();
   }}
  if(!createTargets()){logLine("DirectX: Render-Targets fehlgeschlagen");
    cleanupDX();return false;}
  logLine("DirectX: Render-Targets OK, Shader werden kompiliert");
  ID3DBlob* vsb=NULL;ID3DBlob* psb=NULL;ID3DBlob* err=NULL;
  if(FAILED(D3DCompile(HLSL,strlen(HLSL),NULL,NULL,NULL,"VS","vs_4_0",0,0,&vsb,&err))||!vsb){
    if(err&&err->GetBufferPointer())MessageBoxA(hwnd,
      (const char*)err->GetBufferPointer(),
      "IN-Flight PC Shader-Fehler",MB_ICONERROR);
    if(err)err->Release();if(vsb)vsb->Release();
    cleanupDX();return false;
  }
  if(err){err->Release();err=NULL;} // Warnungen nicht leaken/ueberschreiben
  if(FAILED(D3DCompile(HLSL,strlen(HLSL),NULL,NULL,NULL,"PS","ps_4_0",0,0,&psb,&err))||!psb){
    if(err&&err->GetBufferPointer())MessageBoxA(hwnd,
      (const char*)err->GetBufferPointer(),
      "IN-Flight PC Shader-Fehler",MB_ICONERROR);
    if(err)err->Release();if(psb)psb->Release();
    vsb->Release();cleanupDX();return false;
  }
  if(err){err->Release();err=NULL;}
  logLine("DirectX: Shader OK, Buffer werden erstellt");
  hr=dev->CreateVertexShader(vsb->GetBufferPointer(),vsb->GetBufferSize(),NULL,&vs);
  if(SUCCEEDED(hr))
    hr=dev->CreatePixelShader(psb->GetBufferPointer(),psb->GetBufferSize(),NULL,&ps);
  D3D11_INPUT_ELEMENT_DESC el[4]={
    {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
    {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
    {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
    {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0}};
  if(SUCCEEDED(hr))
    hr=dev->CreateInputLayout(el,4,vsb->GetBufferPointer(),vsb->GetBufferSize(),&layout);
  vsb->Release();psb->Release();
  if(FAILED(hr)){cleanupDX();return false;}
  D3D11_BUFFER_DESC bd={};
  bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
  bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
  // Dynamischer Buffer nur fuer Himmel/Flugzeug/HUD (<30k Vertices pro
  // Draw) statt Welt-Buffer-Groesse: weniger Speicher + weniger Map-DISCARD-Last fuer
  // den Treiber. Die Welt hat ihren eigenen grossen Buffer.
  bd.ByteWidth=MAXDYN*sizeof(Vertex);
  hr=dev->CreateBuffer(&bd,NULL,&vbuf);
  if(SUCCEEDED(hr)){bd.ByteWidth=MAXV*sizeof(Vertex);
    hr=dev->CreateBuffer(&bd,NULL,&wbuf);}
  if(SUCCEEDED(hr)){
    D3D11_BUFFER_DESC cd={}; // frische Desc, keine Altwerte aus bd
    cd.ByteWidth=sizeof(CB);cd.Usage=D3D11_USAGE_DYNAMIC;
    cd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    cd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    hr=dev->CreateBuffer(&cd,NULL,&cbuf);
  }
  if(FAILED(hr)||!vbuf||!wbuf||!cbuf){cleanupDX();return false;}
  logLine("DirectX: Buffer OK");
  D3D11_BLEND_DESC bl={};
  bl.RenderTarget[0].BlendEnable=TRUE;
  bl.RenderTarget[0].SrcBlend=D3D11_BLEND_SRC_ALPHA;
  bl.RenderTarget[0].DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
  bl.RenderTarget[0].BlendOp=D3D11_BLEND_OP_ADD;
  bl.RenderTarget[0].SrcBlendAlpha=D3D11_BLEND_ONE;
  bl.RenderTarget[0].DestBlendAlpha=D3D11_BLEND_ZERO;
  bl.RenderTarget[0].BlendOpAlpha=D3D11_BLEND_OP_ADD;
  bl.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
  hr=dev->CreateBlendState(&bl,&blend);
  if(FAILED(hr)){cleanupDX();return false;}
  D3D11_RASTERIZER_DESC rd={};
  rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
  hr=dev->CreateRasterizerState(&rd,&rast);
  if(FAILED(hr)){cleanupDX();return false;}
  return vs&&ps&&layout&&vbuf&&wbuf&&cbuf&&rtv&&dsv;
}
static void updateTitle(){
  char buf[220];
  const char*w=warnText();
  snprintf(buf,sizeof(buf),"IN-Flight V2 Beta PC (%s) - %s - %.0f kt | %.0f ft | Kurs %03.0f%s%s",
    rendererActual.c_str(),ac().shortName,P.speed*1.944,P.y*3.281,
    headingDeg(),w?" | ":"",w?w:"");
  SetWindowTextA(g_hwnd,buf);
}
static void sanitizeState(){ // nie mit kaputten Indizes/Groessen rendern
  if(dayMode<0||dayMode>2)dayMode=0;
  if(camMode<0||camMode>5)camMode=0;
  if(spawnIdx<0||spawnIdx>=SPAWN_N)spawnIdx=0;
  if(missionIdx<0||missionIdx>=MISSION_N)missionIdx=0;
  if(weatherMode<0||weatherMode>3)weatherMode=0;
  if(biomeIdx<0||biomeIdx>10)biomeIdx=0;
  if(aircraft<0||aircraft>=AIRCRAFT_N)aircraft=0;
  if(worldMode<0||worldMode>1)worldMode=0;
  if(shaderPreset<0||shaderPreset>=SHADER_N)shaderPreset=0;
  if(mpMode<0||mpMode>2)mpMode=0;
  if(menuSel<0||menuSel>=MENU_ITEMS)menuSel=0;
  if(winW<64)winW=64;if(winH<64)winH=64;
  if(winW>7680)winW=7680;if(winH>4320)winH=4320;
}
// Chunk-GPU-Buffer: nur geaenderte Chunks hochladen, Buffer wird
// nur neu erstellt, wenn er zu klein ist (Kapazitaet bleibt).
// Upload-Budget pro Frame: Basis-Chunks immer (kein Loch), Deko/
// Fern/Heimat duerfen bei vielen fertigen Chunks einen Frame
// warten (alter Buffer bleibt sichtbar) statt Upload-Spike.
static size_t uploadVertsFrame=0;
static void uploadGpuBuf(GpuBuf&g,const std::vector<Vertex>&v,
                         bool essential=true){
  if(!g.dirty&&g.buf)return;
  if(!essential&&g.buf&&uploadVertsFrame>260000)return; // spaeter
  size_t n=v.size();n-=n%3;
  if(n==0){g.count=0;g.dirty=false;return;}
  if(!g.buf||g.cap<n){
    if(g.buf){g.buf->Release();g.buf=NULL;g.cap=0;}
    D3D11_BUFFER_DESC bd={};
    bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    UINT cap=(UINT)((n+1023)/1024*1024);
    bd.ByteWidth=cap*sizeof(Vertex);
    if(FAILED(dev->CreateBuffer(&bd,NULL,&g.buf))||!g.buf){
      g.count=0;return; // dirty bleibt: naechster Frame erneut
    }
    g.cap=cap;
  }
  D3D11_MAPPED_SUBRESOURCE ms={};
  if(SUCCEEDED(ctx->Map(g.buf,0,D3D11_MAP_WRITE_DISCARD,0,&ms))&&ms.pData){
    memcpy(ms.pData,v.data(),n*sizeof(Vertex));
    ctx->Unmap(g.buf,0);g.count=(UINT)n;g.dirty=false;
    uploadVertsFrame+=n;
  }
}
static void drawGpuBuf(GpuBuf&g,const std::vector<Vertex>&v,UINT stride,
                       bool essential=true){
  uploadGpuBuf(g,v,essential);
  if(!g.buf||g.count==0)return;
  UINT off=0;ctx->IASetVertexBuffers(0,1,&g.buf,&stride,&off);
  ctx->Draw(g.count,0);
}
static void renderDX(){
  frameNo++;uploadVertsFrame=0;
  sanitizeState();
  if(resizePending)resizeDX();
  if(!dev||!ctx||!swap||!rtv||!dsv||!vs||!ps||!layout||!vbuf||!wbuf||!cbuf||
     !blend||!rast)return; // nie mit halben DirectX-Pointern rendern
  Vec3 eye,at,up;computeCamera(eye,at,up);
  frameLog("Himmel bauen");buildSky(eye,at);
  bool rebuildWorld=buildWorld(); // Endlos: Streaming-Budget pro Frame
  if(rebuildWorld){frameLog("Welt bauen");
    char lb[160];snprintf(lb,sizeof(lb),
      "Welt gebaut: %u Vertices (Himmel %u)",(unsigned)worldVerts.size(),
      (unsigned)skyVerts.size());if(frameNo<=3)logLine(lb);}
  frameLog("Flugzeug+HUD bauen");buildPlane();buildHUD();
  float sky[3][4]={{0.45f,0.72f,0.98f,1},{0.98f,0.55f,0.32f,1},{0.03f,0.05f,0.13f,1}};
  {float hr,hg,hb;horizonColor(hr,hg,hb);
   sky[dayMode][0]=hr;sky[dayMode][1]=hg;sky[dayMode][2]=hb;}
  ctx->ClearRenderTargetView(rtv,sky[dayMode]);
  ctx->ClearDepthStencilView(dsv,D3D11_CLEAR_DEPTH,1,0);
  ctx->OMSetRenderTargets(1,&rtv,dsv);
  D3D11_VIEWPORT vp={0,0,(float)rtW,(float)rtH,0,1}; // echte Backbuffer-Groesse
  ctx->RSSetViewports(1,&vp);
  ctx->RSSetState(rast);
  float bf[4]={0,0,0,0};
  ctx->OMSetBlendState(blend,bf,0xffffffff);
  ctx->IASetInputLayout(layout);
  ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  ctx->VSSetShader(vs,NULL,0);ctx->PSSetShader(ps,NULL,0);
  UINT stride=sizeof(Vertex),off=0;
  ctx->IASetVertexBuffers(0,1,&vbuf,&stride,&off);
  ctx->VSSetConstantBuffers(0,1,&cbuf);
  ctx->PSSetConstantBuffers(0,1,&cbuf);
  Mat4 view=matLook(eye,at,up);
  Mat4 proj=matPersp((float)gFov,rtH>0?(float)rtW/rtH:1.78f,viewNear(),viewFar());
  Mat4 mvp=matMul(proj,view); // clip = proj * view * position
  auto setCB=[&](const CB&c){
    D3D11_MAPPED_SUBRESOURCE ms={};
    if(SUCCEEDED(ctx->Map(cbuf,0,D3D11_MAP_WRITE_DISCARD,0,&ms))&&ms.pData){
      memcpy(ms.pData,&c,sizeof(CB));ctx->Unmap(cbuf,0);
    }
  };
  auto draw=[&](const std::vector<Vertex>&v){
    if(v.empty()||!v.data())return;
    D3D11_MAPPED_SUBRESOURCE ms={};
    if(SUCCEEDED(ctx->Map(vbuf,0,D3D11_MAP_WRITE_DISCARD,0,&ms))&&ms.pData){
      size_t n=std::min(v.size(),(size_t)MAXDYN);n-=n%3;
      if(n==0){ctx->Unmap(vbuf,0);return;}
      memcpy(ms.pData,v.data(),n*sizeof(Vertex));
      ctx->Unmap(vbuf,0);
      ctx->Draw((UINT)n,0);
    }
  };
  float fogA=clampd((dayMode==2?std::min(weatherFogA(),0.92f):weatherFogA())*
             (1.0-0.72*stratoFactor(P.y))*shaderParams().fogMul,0,0.97);
  {CB cb=makeCB(mvp,sky[dayMode][0],sky[dayMode][1],sky[dayMode][2],fogA);
   Vec3 sd=sunDirection();float sr,sg,sb,amb,str;sunLight(sr,sg,sb,amb,str);
   cb.sun[0]=sd.x;cb.sun[1]=sd.y;cb.sun[2]=sd.z;cb.sun[3]=str;
   cb.sunCol[0]=sr;cb.sunCol[1]=sg;cb.sunCol[2]=sb;cb.sunCol[3]=amb;
   cb.cam[0]=eye.x;cb.cam[1]=eye.y;cb.cam[2]=eye.z;cb.cam[3]=(float)simT;
   cb.misc[0]=1;cb.misc[1]=(float)fogScale();
   cb.misc[2]=(float)rtW;cb.misc[3]=(float)rtH;
   setCB(cb);}
  frameLog("Himmel zeichnen");draw(skyVerts);
  if(!worldMode&&(rebuildWorld||!worldUploaded)){
    frameLog("Welt zur GPU laden");
    D3D11_MAPPED_SUBRESOURCE ms={};
    if(!worldVerts.empty()&&worldVerts.data()&&
       SUCCEEDED(ctx->Map(wbuf,0,D3D11_MAP_WRITE_DISCARD,0,&ms))&&ms.pData){
      size_t n=std::min(worldVerts.size(),(size_t)MAXV);n-=n%3;
      memcpy(ms.pData,worldVerts.data(),n*sizeof(Vertex));
      ctx->Unmap(wbuf,0);worldCount=(UINT)n;worldUploaded=true;
    }else if(frameNo<=3)logLine("Welt-Upload fehlgeschlagen (Map)");
  }
  frameLog("Welt+Flugzeug+HUD zeichnen");
  if(worldMode){ // Chunks einzeln: Upload nur fuer geaenderte,
    // erst alle Basis-Chunks, dann Deko (Upload-Budget s. oben)
    drawGpuBuf(farGpu,farVerts,stride,false);
    for(auto&slot:chunkSlots)if(chunkVisible(slot))
      drawGpuBuf(slot.gpuBase,slot.base,stride);
    for(auto&slot:chunkSlots)
      if(chunkVisible(slot)&&slot.lod==0)
        drawGpuBuf(slot.gpuDeco,slot.deco,stride,false);
    if(homeValid&&llabs(streamPcx)<=3&&llabs(streamPcz)<=3)
      drawGpuBuf(homeGpu,homeVerts,stride,false);
    ctx->IASetVertexBuffers(0,1,&vbuf,&stride,&off);
  }else if(worldUploaded&&worldCount>0){
    ctx->IASetVertexBuffers(0,1,&wbuf,&stride,&off);
    ctx->Draw(worldCount,0);
    ctx->IASetVertexBuffers(0,1,&vbuf,&stride,&off);
  }
  draw(planeVerts);
  // HUD: NDC direkt, ohne Tiefe
  ctx->OMSetRenderTargets(1,&rtv,NULL);
  setCB(makeCB(matIdentity(),0,0,0,0));
  draw(hudVerts);
  frameLog("Present");
  HRESULT pr=swap->Present(1,0);
  if(SUCCEEDED(pr)){presentFails=0;frameLog("Present OK");}
  if(pr==DXGI_ERROR_DEVICE_REMOVED||pr==DXGI_ERROR_DEVICE_RESET||
     pr==DXGI_ERROR_INVALID_CALL||pr==DXGI_ERROR_DRIVER_INTERNAL_ERROR){
    char lb[160];snprintf(lb,sizeof(lb),"Present-Fehler 0x%08lX - Renderer-Neustart",
                          (unsigned long)pr);logLine(lb);
    // Grafiktreiber hat sich neu gestartet: einmal sauber neu aufbauen
    // statt abzustuerzen. Klappt das nicht, ehrlich melden und beenden.
    worldDirty=true;
    if(++presentFails>3){ // nicht endlos Renderer neu aufbauen
      MessageBoxA(g_hwnd,"Die Grafikkarte meldet dauerhaft Fehler.\n"
        "Bitte Spiel erneut starten (im Launcher Renderer WARP oder "
        "OpenGL waehlen) und inflight-log.txt schicken.",
        "IN-Flight PC",MB_ICONERROR);
      running=false;return;
    }
    if(!initDX(g_hwnd)){
      MessageBoxA(g_hwnd,"Die Grafikkarte wurde zurueckgesetzt und DirectX 11 "
        "konnte nicht neu gestartet werden.\nBitte Spiel erneut starten "
        "(im Launcher ggf. Renderer WARP waehlen).",
        "IN-Flight PC",MB_ICONERROR);
      running=false;
    }
  }
}


// ---------- OpenGL-Renderer (Kompatibilitaet) ----------
// Echtes OpenGL ueber wgl/opengl32 (in Windows eingebaut). Gleiche
// Welt, gleiches HUD, gleiche Physik - nur andere Grafik-API.
// Alpha=2 (Himmel-Marker) wird auf 1 begrenzt, Nebel nur fuer Welt.
static HDC glDC=NULL;static HGLRC glRC=NULL;

// ---------- OpenGL-GLSL-Shader (gleiche Effekte wie HLSL) ----------
// Laeuft nur, wenn der Treiber GLSL-Programme annimmt. Scheitert
// irgendwas (alte Treiber, kein dFdx), bleibt der bisherige
// Fixed-Function-Pfad aktiv - OpenGL startet also nie schlechter
// als vorher. Funktionen werden zur Laufzeit geholt (opengl32.dll
// exportiert nur GL 1.1 direkt).
typedef unsigned int GLhandle;
typedef GLhandle (WINAPI *PFN_glCreateShader)(unsigned int);
typedef void (WINAPI *PFN_glShaderSource)(GLhandle,int,const char*const*,const int*);
typedef void (WINAPI *PFN_glCompileShader)(GLhandle);
typedef void (WINAPI *PFN_glGetShaderiv)(GLhandle,unsigned int,int*);
typedef GLhandle (WINAPI *PFN_glCreateProgram)();
typedef void (WINAPI *PFN_glAttachShader)(GLhandle,GLhandle);
typedef void (WINAPI *PFN_glLinkProgram)(GLhandle);
typedef void (WINAPI *PFN_glGetProgramiv)(GLhandle,unsigned int,int*);
typedef void (WINAPI *PFN_glUseProgram)(GLhandle);
typedef int (WINAPI *PFN_glGetUniformLocation)(GLhandle,const char*);
typedef void (WINAPI *PFN_glUniform4f)(int,float,float,float,float);
typedef void (WINAPI *PFN_glDeleteShader)(GLhandle);
static PFN_glCreateShader pglCreateShader=NULL;
static PFN_glShaderSource pglShaderSource=NULL;
static PFN_glCompileShader pglCompileShader=NULL;
static PFN_glGetShaderiv pglGetShaderiv=NULL;
static PFN_glCreateProgram pglCreateProgram=NULL;
static PFN_glAttachShader pglAttachShader=NULL;
static PFN_glLinkProgram pglLinkProgram=NULL;
static PFN_glGetProgramiv pglGetProgramiv=NULL;
static PFN_glUseProgram pglUseProgram=NULL;
static PFN_glGetUniformLocation pglGetUniformLocation=NULL;
static PFN_glUniform4f pglUniform4f=NULL;
static PFN_glDeleteShader pglDeleteShader=NULL;
static GLhandle glProg=0;
static int glLocFog=-1,glLocSun=-1,glLocSunCol=-1,glLocCam=-1,glLocMisc=-1;
static int glLocSh1=-1,glLocSh2=-1,glLocWat1=-1,glLocWat2=-1;
// GLSL aus demselben Kern wie HLSL (siehe oben), nur Wrapper anders.
static const char* GLSL_VS=
"#define float2 vec2\n"
"#define float3 vec3\n"
"#define float4 vec4\n"
"#define saturate(x) clamp(x,0.0,1.0)\n"
"#define lerp mix\n"
"#define frac fract\n"
"#define ddx dFdx\n"
"#define ddy dFdy\n"
"#define cam uCam\n"
"#define wat1 uWat1\n"
"\n"
"varying vec4 vC;varying vec3 vWp;varying float vD;\n"
"varying vec3 vN;varying vec2 vM;\n"
"uniform vec4 uCam;uniform vec4 uWat1;\n"
"\n"
"float3 waveComp(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float h=amp*wat1.z*(cos(ph)+0.5*q*cos(2.0*ph))/(1.0+0.5*q);\n"
"float xz=-amp*wat1.z*q*cos(ph);\n"
"return float3(dir.x*xz,h,dir.y*xz);}\n"
"float3 waveDisp(float2 p){\n"
"return waveComp(p,0.34,0.035,0.0,0.55)\n"
"+waveComp(p,0.20,0.066,0.62,0.45)\n"
"+waveComp(p,0.10,0.114,-0.85,0.35)\n"
"+waveComp(p,0.42,0.020,2.65,0.30)\n"
"+waveComp(p,0.06,0.190,1.90,0.25);}\n"
"float2 waveGrad(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float df=(-sin(ph)-q*sin(2.0*ph))/(1.0+0.5*q);\n"
"return dir*(amp*wat1.z*df*k);}\n"
"\n"
"void main(){vec4 pos=gl_Vertex;\n"
"if(gl_Color.a>0.855&&gl_Color.a<0.865&&gl_Color.b>gl_Color.r*1.2)\n"
"pos.xyz+=waveDisp(pos.xz);\n"
"gl_Position=gl_ModelViewProjectionMatrix*pos;\n"
"vC=gl_Color;vWp=pos.xyz;vD=gl_Position.w;\n"
"vN=gl_Normal;vM=gl_MultiTexCoord0.xy;}\n";

static const char* GLSL_FS=
"#define float2 vec2\n"
"#define float3 vec3\n"
"#define float4 vec4\n"
"#define saturate(x) clamp(x,0.0,1.0)\n"
"#define lerp mix\n"
"#define frac fract\n"
"#define ddx dFdx\n"
"#define ddy dFdy\n"
"#define cam uCam\n"
"#define wat1 uWat1\n"
"\n"
"#define fog uFog\n"
"#define sun uSun\n"
"#define sunCol uSunCol\n"
"#define misc uMisc\n"
"#define sh1 uSh1\n"
"#define sh2 uSh2\n"
"#define wat2 uWat2\n"
"#define RET(c,a) {gl_FragColor=float4(c,a);return;}\n"
"varying vec4 vC;varying vec3 vWp;varying float vD;\n"
"varying vec3 vN;varying vec2 vM;\n"
"uniform vec4 uFog;uniform vec4 uSun;uniform vec4 uSunCol;\n"
"uniform vec4 uCam;uniform vec4 uMisc;uniform vec4 uSh1;\n"
"uniform vec4 uSh2;uniform vec4 uWat1;uniform vec4 uWat2;\n"
"\n"
"float3 waveComp(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float h=amp*wat1.z*(cos(ph)+0.5*q*cos(2.0*ph))/(1.0+0.5*q);\n"
"float xz=-amp*wat1.z*q*cos(ph);\n"
"return float3(dir.x*xz,h,dir.y*xz);}\n"
"float3 waveDisp(float2 p){\n"
"return waveComp(p,0.34,0.035,0.0,0.55)\n"
"+waveComp(p,0.20,0.066,0.62,0.45)\n"
"+waveComp(p,0.10,0.114,-0.85,0.35)\n"
"+waveComp(p,0.42,0.020,2.65,0.30)\n"
"+waveComp(p,0.06,0.190,1.90,0.25);}\n"
"float2 waveGrad(float2 p,float amp,float k,float off,float q){\n"
"float co=cos(off),so=sin(off);\n"
"float2 dir=float2(wat1.x*co+wat1.y*so,wat1.y*co-wat1.x*so);\n"
"float ph=k*dot(dir,p)-sqrt(9.81*k)*cam.w;\n"
"float df=(-sin(ph)-q*sin(2.0*ph))/(1.0+0.5*q);\n"
"return dir*(amp*wat1.z*df*k);}\n"
"\n"
"float hash21(float2 q){\n"
"return frac(sin(dot(q,float2(127.1,311.7)))*43758.5453);}\n"
"float vnoise(float2 q){\n"
"float2 i=floor(q),f=frac(q);f=f*f*(3.0-2.0*f);\n"
"return lerp(lerp(hash21(i),hash21(i+float2(1.0,0.0)),f.x),\n"
"lerp(hash21(i+float2(0.0,1.0)),hash21(i+float2(1.0,1.0)),f.x),f.y);}\n"
"float3 tonemap(float3 col,float2 suv){\n"
"float lum=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(float3(lum,lum,lum),col,sh1.x);\n"
"col+=max(col-0.58,0.0)*sh2.z*0.55;\n"
"col*=sh1.y;\n"
"float3 cs=saturate(col);\n"
"col=lerp(col,cs*cs*(3.0-2.0*cs),0.18);\n"
"col=saturate(col*(2.51*col+0.03)/(col*(2.43*col+0.59)+0.14));\n"
"float lumH=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(col,float3(lumH,lumH,lumH),\n"
"smoothstep(0.72,1.0,lumH)*0.35);\n"
"if(misc.z>1.0){\n"
"float vig=1.0-sh2.w*pow(length(suv-0.5)*1.32,2.2);\n"
"col*=max(vig,0.0);}\n"
"col+=(hash21(suv*misc.zw)-0.5)/255.0;\n"
"return col;}\n"
"\n"
"void main(){\n"
"float4 C=vC;float3 WP=vWp;float D=vD;float3 NRM=vN;\n"
"float2 MAT=vM;float2 SUV=gl_FragCoord.xy/misc.zw;\n"
"if(misc.x<0.5)RET(C.rgb,C.a);\n"
"float3 V=normalize(cam.xyz-WP);\n"
"float3 dir=-V;\n"
"float sunDot=saturate(dot(dir,sun.xyz));\n"
"if(C.a>1.5){\n"
"  float g=pow(sunDot,8.0);\n"
"  float g2=pow(sunDot,90.0);\n"
"  float g3=pow(sunDot,700.0);\n"
"  float hz=pow(saturate(1.0-abs(dir.y)),7.0);\n"
"  float3 col=C.rgb+sunCol.rgb*(g*0.30+g2*0.55+g3*0.9)*sun.w\n"
"    +fog.rgb*hz*0.20;\n"
"  RET(tonemap(col,SUV),1.0);\n"
"}\n"
"float3 N=normalize(NRM);\n"
"if(dot(N,V)<0.0)N=-N;\n"
"float water=(C.a>0.80&&C.a<0.90&&C.b>C.r*1.2&&WP.y>-23.0&&WP.y<-8.0)?1.0:0.0;\n"
"float glass=(C.a>0.90&&C.a<0.96&&C.b>C.r*1.25&&water<0.5)?1.0:0.0;\n"
"float cloud=(C.a>0.10&&C.a<0.68&&WP.y>250.0&&C.r>0.35\n"
"  &&abs(C.r-C.b)<0.35&&water<0.5)?1.0:0.0;\n"
"if(water>0.5){\n"
"  if(C.a<0.865){\n"
"    float2 grad=float2(0.0,0.0);\n"
"    grad+=waveGrad(WP.xz,0.34,0.035,0.0,0.55);\n"
"    grad+=waveGrad(WP.xz,0.20,0.066,0.62,0.45);\n"
"    grad+=waveGrad(WP.xz,0.10,0.114,-0.85,0.35);\n"
"    grad+=waveGrad(WP.xz,0.42,0.020,2.65,0.30);\n"
"    grad+=waveGrad(WP.xz,0.06,0.190,1.90,0.25);\n"
"    N=normalize(float3(-grad.x,1.0,-grad.y));\n"
"  }\n"
"  float wfade=saturate(1.0-D/7000.0);\n"
"  float2 q=WP.xz;\n"
"  float2 flow=wat1.xy*cam.w;\n"
"  float e=0.55;\n"
"  float h0=vnoise(q*0.22+flow*0.35)+0.55*vnoise(q*0.63-flow*0.50)\n"
"    +0.30*vnoise(q*1.9+flow*0.9);\n"
"  float hx=vnoise((q+float2(e,0.0))*0.22+flow*0.35)\n"
"    +0.55*vnoise((q+float2(e,0.0))*0.63-flow*0.50)\n"
"    +0.30*vnoise((q+float2(e,0.0))*1.9+flow*0.9);\n"
"  float hz2=vnoise((q+float2(0.0,e))*0.22+flow*0.35)\n"
"    +0.55*vnoise((q+float2(0.0,e))*0.63-flow*0.50)\n"
"    +0.30*vnoise((q+float2(0.0,e))*1.9+flow*0.9);\n"
"  float chop=(0.10+0.15*wat2.w)*wfade*max(sh2.y,0.25);\n"
"  N=normalize(N+float3((h0-hx)*chop,0.0,(h0-hz2)*chop));\n"
"}\n"
"float nature=saturate((C.g-C.r*0.92)*6.0);\n"
"if(nature>0.01&&water<0.5&&sh2.y>0.03){\n"
"  float bf=saturate(1.0-D/3600.0)*sh2.y*nature;\n"
"  float2 bq=WP.xz;\n"
"  float b0=vnoise(bq*0.06)+0.6*vnoise(bq*0.28)+0.35*vnoise(bq*1.1);\n"
"  float bx=vnoise(bq*0.06+float2(0.35,0.0))\n"
"    +0.6*vnoise(bq*0.28+float2(1.4,0.0))\n"
"    +0.35*vnoise(bq*1.1+float2(3.0,0.0));\n"
"  float bz=vnoise(bq*0.06+float2(0.0,0.35))\n"
"    +0.6*vnoise(bq*0.28+float2(0.0,1.4))\n"
"    +0.35*vnoise(bq*1.1+float2(0.0,3.0));\n"
"  N=normalize(N+float3((b0-bx)*0.5*bf,0.0,(b0-bz)*0.5*bf));\n"
"}\n"
"float3 base=C.rgb;\n"
"float ndlRaw=dot(N,sun.xyz);\n"
"float wrap=cloud>0.5?0.65:0.16;\n"
"float diff=saturate((ndlRaw+wrap)/(1.0+wrap));\n"
"diff=diff*diff*(3.0-2.0*diff);\n"
"if(nature>0.01&&water<0.5){\n"
"  float det=vnoise(WP.xz*0.045)*0.40+vnoise(WP.xz*0.16)*0.27\n"
"    +vnoise(WP.xz*0.55)*0.19+vnoise(WP.xz*1.8)*0.14;\n"
"  float fade=saturate(1.0-D/4600.0);\n"
"  base*=1.0+(det-0.5)*0.34*sh2.y*fade*nature;\n"
"  float patch=vnoise(WP.xz*0.006+11.0);\n"
"  base=lerp(base,base*float3(1.14,1.05,0.74),\n"
"    saturate((patch-0.62)*2.4)*0.28*fade*nature);\n"
"  base=lerp(base,base*float3(0.72,1.10,0.78),\n"
"    saturate((0.38-patch)*2.4)*0.24*fade*nature);\n"
"  float rock=saturate((0.78-N.y)*2.6)*nature;\n"
"  float dirt=smoothstep(0.62,0.85,vnoise(WP.xz*0.012+31.0));\n"
"  base=lerp(base,float3(0.42,0.34,0.25)*(0.8+det*0.4),\n"
"    dirt*0.32*fade*nature*(1.0-rock));\n"
"  float blade=hash21(floor(WP.xz*2.4));\n"
"  base*=1.0+(blade-0.5)*0.15*fade*nature*saturate(N.y);\n"
"  base=lerp(base,float3(0.48,0.46,0.44)*(0.82+det*0.36),rock*0.75);\n"
"  float strata=0.5+0.5*sin(WP.y*0.055+det*3.0);\n"
"  base*=1.0+(strata-0.5)*0.16*rock;\n"
"  float crack=smoothstep(0.035,0.0,\n"
"    abs(vnoise(float2(WP.x*0.08,WP.y*0.05))-0.5));\n"
"  base*=1.0-crack*0.18*rock*fade;\n"
"  float snow=saturate((WP.y-315.0)/130.0)*saturate((N.y-0.45)*2.2);\n"
"  base=lerp(base,lerp(float3(0.78,0.84,0.96),\n"
"    float3(0.96,0.97,1.0),diff),snow*0.9);\n"
"  base+=float3(0.55,0.48,0.22)*step(0.986,blade)*0.16*fade*nature*(1.0-snow);\n"
"  float moist=smoothstep(0.55,0.85,vnoise(WP.xz*0.004+7.0));\n"
"  base*=1.0-moist*0.16*fade*nature*(1.0-rock);\n"
"  float macro=vnoise(WP.xz*0.0016+3.0);\n"
"  base*=0.94+macro*0.12;\n"
"  float spark=vnoise(WP.xz*2.6);\n"
"  base+=snow*step(0.93,spark)*0.22*sun.w;\n"
"}\n"
"if(water<0.5&&cloud<0.5&&sh2.y>0.03){\n"
"  float2 tuv=abs(N.y)>0.62?WP.xz:(abs(N.x)>abs(N.z)?WP.zy:WP.xy);\n"
"  float paint=saturate((0.55-MAT.x)*4.0)*(1.0-nature);\n"
"  float dscale=lerp(0.09,0.55,paint);\n"
"  float fw=length(fwidth(tuv))*dscale;\n"
"  float aa=saturate(1.0-fw*2.0);\n"
"  float dfade=saturate(1.0-D/5200.0)*sh2.y*aa;\n"
"  float lumB=dot(base,float3(0.299,0.587,0.114));\n"
"  float flatF=saturate((abs(N.y)-0.62)*3.0);\n"
"  float wallF=1.0-flatF;\n"
"  float2 fr=frac(tuv*dscale);\n"
"  float line1=smoothstep(0.0,0.045,fr.x)*smoothstep(1.0,0.955,fr.x)\n"
"    *smoothstep(0.0,0.045,fr.y)*smoothstep(1.0,0.955,fr.y);\n"
"  float2 fr2=frac(tuv*dscale*3.8);\n"
"  float line2=smoothstep(0.0,0.03,fr2.x)*smoothstep(1.0,0.97,fr2.x)\n"
"    *smoothstep(0.0,0.03,fr2.y)*smoothstep(1.0,0.97,fr2.y);\n"
"  base*=1.0-((1.0-line1)*0.15+(1.0-line2)*0.07)*dfade*(1.0-nature*0.75);\n"
"  float2 rp=frac(tuv*lerp(1.7,3.2,paint))-0.5;\n"
"  float riv=smoothstep(0.16,0.08,length(rp));\n"
"  float rivF=saturate((lumB-0.45)*2.5)*(1.0-nature)\n"
"    *saturate(paint+MAT.y+0.25);\n"
"  base*=1.0-riv*0.10*dfade*rivF;\n"
"  float grain=vnoise(tuv*0.85)*0.45+vnoise(tuv*3.4)*0.35\n"
"    +vnoise(tuv*9.0)*0.20;\n"
"  float brushed=vnoise(float2(tuv.x*0.10,tuv.y*2.6));\n"
"  base*=1.0+((grain-0.5)*0.12+(brushed-0.5)*0.06*rivF)*dfade;\n"
"  float winF=wallF*saturate((MAT.x-0.50)*6.0)*(1.0-nature);\n"
"  if(winF>0.03){\n"
"    float2 wc=floor(tuv*float2(0.34,0.30));\n"
"    float2 wf=frac(tuv*float2(0.34,0.30));\n"
"    float win=step(0.20,wf.x)*step(wf.x,0.80)\n"
"      *step(0.24,wf.y)*step(wf.y,0.76);\n"
"    float mull=1.0-smoothstep(0.03,0.06,abs(wf.x-0.5));\n"
"    float winG=win*(1.0-mull*0.7);\n"
"    float h1=hash21(wc);\n"
"    float h2=hash21(wc+17.3);\n"
"    float blind=step(0.5,frac(wf.y*3.0+h1*2.0))*0.12;\n"
"    float3 glassC=lerp(float3(0.10,0.17,0.24),\n"
"      float3(0.38,0.48,0.56),h2);\n"
"    base=lerp(base,glassC*(0.85+blind),winG*0.42*dfade*winF);\n"
"    float night=saturate(1.15-sun.w*2.1)+sh2.z*0.75;\n"
"    float3 litCol=lerp(float3(1.0,0.72,0.38),\n"
"      float3(0.75,0.85,1.0),step(0.8,h2));\n"
"    base+=litCol*winG*step(0.55,h1)*saturate(night)*0.50*dfade*winF;\n"
"    float band=smoothstep(0.06,0.02,min(wf.y,1.0-wf.y));\n"
"    base*=1.0-band*0.10*dfade*winF;\n"
"    float dstreak=vnoise(float2(tuv.x*0.5,tuv.y*0.035));\n"
"    base*=1.0-smoothstep(0.62,0.9,dstreak)*0.14*dfade*winF;\n"
"  }\n"
"  float roofF=flatF*saturate((0.82-lumB)*3.0)*(1.0-nature);\n"
"  if(roofF>0.03){\n"
"    float gravel=vnoise(tuv*1.9)*0.6+vnoise(tuv*6.0)*0.4;\n"
"    base*=1.0+(gravel-0.5)*0.18*dfade*roofF;\n"
"    float2 uc=floor(tuv*0.045);\n"
"    float2 uf=frac(tuv*0.045);\n"
"    float unit=step(0.78,hash21(uc))*step(0.25,uf.x)*step(uf.x,0.75)\n"
"      *step(0.25,uf.y)*step(uf.y,0.75);\n"
"    base=lerp(base,base*0.72+float3(0.05,0.05,0.05),\n"
"      unit*0.5*dfade*roofF);\n"
"    float asph=saturate((0.34-lumB)*4.0)*flatF;\n"
"    float agg=hash21(floor(tuv*3.2));\n"
"    base*=1.0+(agg-0.5)*0.22*asph*dfade;\n"
"    float acrack=smoothstep(0.02,0.0,abs(vnoise(tuv*0.22)-0.5));\n"
"    base*=1.0-acrack*0.20*asph*dfade;\n"
"  }\n"
"}\n"
"if(water<0.5){\n"
"  float wet=saturate((2.5-WP.y)/16.0);\n"
"  float sand=saturate((C.r-C.b)*3.0);\n"
"  base=lerp(base,base*0.70+float3(0.02,0.03,0.03),\n"
"    wet*0.55*max(nature,sand));\n"
"}\n"
"float rough=clamp(MAT.x,0.03,1.0);\n"
"float metal=clamp(MAT.y,0.0,1.0);\n"
"if(water>0.5){rough=0.06;metal=0.0;}\n"
"if(glass>0.5){rough=0.05;metal=0.10;}\n"
"if(cloud>0.5){rough=1.0;metal=0.0;}\n"
"if(nature>0.5&&water<0.5)rough=max(rough,0.90);\n"
"float outA=C.a;\n"
"float csh=1.0;\n"
"if(sun.w>0.25&&cloud<0.5){\n"
"  float t=clamp((900.0-WP.y)/max(sun.y,0.18),0.0,6000.0);\n"
"  float2 sp=WP.xz+sun.xz*t+wat1.xy*cam.w*7.0;\n"
"  float cn=vnoise(sp*0.00042)*0.62+vnoise(sp*0.00125+13.7)*0.38;\n"
"  float sh=smoothstep(0.56,0.80,cn);\n"
"  csh=1.0-sh*0.36*saturate(sun.w)*(water>0.5?0.55:1.0)\n"
"    *saturate(N.y+0.4);\n"
"}\n"
"float hemi=0.5+0.5*N.y;\n"
"float ao=(0.72+0.28*hemi)*(0.90+0.10*saturate(N.y+0.35));\n"
"if(cloud>0.5)ao*=0.80+0.20*hemi;\n"
"float3 skyAmb=fog.rgb*(0.45+0.55*hemi);\n"
"float3 gndAmb=base*float3(0.34,0.32,0.27)*(1.0-hemi);\n"
"float3 amb=(skyAmb*0.40+gndAmb)*sunCol.w*2.45*ao;\n"
"float3 col=base*(1.0-metal*0.85)\n"
"  *(amb+sunCol.rgb*diff*sun.w*1.25*csh);\n"
"float ndv=saturate(dot(N,V));\n"
"float3 H=normalize(sun.xyz+V);\n"
"float ndh=saturate(dot(N,H));\n"
"float vdh=saturate(dot(V,H));\n"
"float aR=rough*rough;\n"
"float a2=aR*aR;\n"
"float denom=ndh*ndh*(a2-1.0)+1.0;\n"
"float Dg=a2/max(3.14159*denom*denom,0.00001);\n"
"float kk=aR*0.5;\n"
"float ndlS=saturate(ndlRaw);\n"
"float Gv=ndv/(ndv*(1.0-kk)+kk+0.00001);\n"
"float Gl=ndlS/(ndlS*(1.0-kk)+kk+0.00001);\n"
"float3 F0=lerp(float3(0.04,0.04,0.04),base,metal);\n"
"if(water>0.5)F0=float3(0.02,0.02,0.02);\n"
"float3 Fres=F0+(float3(1.0,1.0,1.0)-F0)*pow(1.0-vdh,5.0);\n"
"float3 spec=Dg*Gv*Gl*Fres\n"
"  /(4.0*max(ndv,0.02)*max(ndlS,0.02)+0.001);\n"
"spec=min(spec,float3(3.0,3.0,3.0));\n"
"spec*=sunCol.rgb*sun.w*1.25*csh*ndlS;\n"
"if(water>0.5)spec*=2.4*sh2.x;\n"
"else spec*=0.9;\n"
"col+=spec;\n"
"float3 R=reflect(dir,N);\n"
"float envF=pow(1.0-ndv,5.0);\n"
"float3 envCol=lerp(fog.rgb*0.55,fog.rgb*1.18,\n"
"  saturate(R.y*0.5+0.5));\n"
"envCol+=sunCol.rgb*pow(saturate(dot(R,sun.xyz)),24.0)*0.35*sun.w;\n"
"if(water<0.5&&cloud<0.5){\n"
"  float envAmt=(0.04+0.96*envF)*(1.0-rough)*(1.0-rough);\n"
"  col+=envCol*envAmt*lerp(0.35,1.0,metal)*sunCol.w*1.6;\n"
"}\n"
"if(glass>0.5){\n"
"  col=lerp(col,envCol*1.15+sunCol.rgb\n"
"    *pow(saturate(dot(R,sun.xyz)),180.0)*sun.w,\n"
"    0.55+0.40*envF);\n"
"}\n"
"if(cloud>0.5){\n"
"  col+=sunCol.rgb*pow(sunDot,8.0)*0.38*sun.w;\n"
"  col+=sunCol.rgb*pow(sunDot,2.0)*0.10*sun.w*hemi;\n"
"  outA*=0.35+0.65*saturate(ndv*1.8);\n"
"}\n"
"if(water>0.5){\n"
"  float fres=0.02+0.98*pow(1.0-ndv,5.0);\n"
"  float sparkle=vnoise(WP.xz*0.16+cam.w*0.35);\n"
"  float shallow=vnoise(WP.xz*0.004+3.7);\n"
"  float3 deep=float3(0.012,0.13,0.36)*sh1.w*(0.30+0.70*diff);\n"
"  float3 turq=float3(0.03,0.42,0.50)*sh1.w*(0.35+0.65*diff);\n"
"  col=lerp(deep,turq,shallow*0.45);\n"
"  col=lerp(col,envCol*1.05,saturate(fres*0.85+0.03));\n"
"  col+=spec;\n"
"  float depthTint=saturate((WP.y+17.5)/2.2);\n"
"  col=lerp(col,col*float3(0.75,1.05,1.02),depthTint*0.25);\n"
"  col+=sunCol.rgb*pow(sparkle,3.0)*0.20*sh2.x*sun.w*csh;\n"
"  float crest=smoothstep(0.25,1.05,WP.y+16.0);\n"
"  col+=float3(0.0,0.35,0.30)*pow(sunDot,3.0)*crest*sun.w*0.35;\n"
"  col+=sunCol.rgb*pow(sunDot,3.0)*crest*0.13*sun.w;\n"
"  float slopeF=saturate((1.0-N.y)*6.0);\n"
"  float foam=smoothstep(0.70,0.94,\n"
"      vnoise(WP.xz*0.09+cam.w*0.18)+crest*0.22+slopeF*0.18)\n"
"    *(0.35+0.65*crest)\n"
"    +crest*crest*0.55\n"
"    *smoothstep(0.50,0.85,vnoise(WP.xz*0.22-cam.w*0.25))\n"
"    +slopeF*slopeF*0.35\n"
"    *smoothstep(0.55,0.9,vnoise(WP.xz*0.35+cam.w*0.3));\n"
"  foam*=1.0-wat1.w*0.45;\n"
"  col=lerp(col,float3(0.94,0.98,1.0),saturate(foam)*0.50);\n"
"  col=lerp(col,float3(0.62,0.72,0.82)*(0.35+0.65*diff),wat1.w*0.42);\n"
"  col*=lerp(1.0,csh,0.6);\n"
"  if(C.a>0.855&&C.a<0.865&&wat2.z>1.0\n"
"    &&length(WP.xz-wat2.xy)<wat2.z*0.99)discard;\n"
"  if(C.a>0.865&&wat2.z>1.0){\n"
"    float pd=length(WP.xz-wat2.xy);\n"
"    outA*=1.0-smoothstep(wat2.z*0.88,wat2.z,pd)*0.88;\n"
"  }\n"
"}\n"
"float rim=pow(1.0-ndv,3.0)*diff;\n"
"col+=sunCol.rgb*rim*0.08*sun.w*(1.0-water);\n"
"float fs=max(misc.y,0.2);\n"
"float fd=saturate((D-1800.0*fs)/(11500.0*fs));\n"
"float f=(1.0-exp(-fd*fd*3.0))*fog.a;\n"
"float hfy=saturate((320.0-WP.y)/320.0);\n"
"hfy*=hfy;\n"
"float hf=hfy*saturate((D-800.0*fs)/(5200.0*fs))*0.24*fog.a/max(fs,1.0);\n"
"f=saturate(f+(1.0-f)*hf);\n"
"float sc=pow(sunDot,6.0);\n"
"float3 fogCol=fog.rgb+sunCol.rgb*sc*0.30*sun.w;\n"
"float aerial=saturate(D/9000.0);\n"
"fogCol=lerp(fogCol,float3(0.35,0.55,0.95),aerial*0.18*saturate(sun.w));\n"
"float lumA=dot(col,float3(0.299,0.587,0.114));\n"
"col=lerp(col,lerp(float3(lumA,lumA,lumA),col,0.72),aerial*0.55);\n"
"col=lerp(col,fogCol,f);\n"
"RET(tonemap(col,SUV),outA);\n"
"\n"
"}\n";
static bool initGLShader(){
  glProg=0;
  pglCreateShader=(PFN_glCreateShader)wglGetProcAddress("glCreateShader");
  pglShaderSource=(PFN_glShaderSource)wglGetProcAddress("glShaderSource");
  pglCompileShader=(PFN_glCompileShader)wglGetProcAddress("glCompileShader");
  pglGetShaderiv=(PFN_glGetShaderiv)wglGetProcAddress("glGetShaderiv");
  pglCreateProgram=(PFN_glCreateProgram)wglGetProcAddress("glCreateProgram");
  pglAttachShader=(PFN_glAttachShader)wglGetProcAddress("glAttachShader");
  pglLinkProgram=(PFN_glLinkProgram)wglGetProcAddress("glLinkProgram");
  pglGetProgramiv=(PFN_glGetProgramiv)wglGetProcAddress("glGetProgramiv");
  pglUseProgram=(PFN_glUseProgram)wglGetProcAddress("glUseProgram");
  pglGetUniformLocation=(PFN_glGetUniformLocation)
    wglGetProcAddress("glGetUniformLocation");
  pglUniform4f=(PFN_glUniform4f)wglGetProcAddress("glUniform4f");
  pglDeleteShader=(PFN_glDeleteShader)wglGetProcAddress("glDeleteShader");
  if(!pglCreateShader||!pglShaderSource||!pglCompileShader||!pglGetShaderiv||
     !pglCreateProgram||!pglAttachShader||!pglLinkProgram||!pglGetProgramiv||
     !pglUseProgram||!pglGetUniformLocation||!pglUniform4f){
    logLine("OpenGL: GLSL-Funktionen fehlen - Fixed-Function-Pfad");
    return false;
  }
  const unsigned int GL_VERTEX_SHADER=0x8B31,GL_FRAGMENT_SHADER=0x8B30;
  const unsigned int GL_COMPILE_STATUS=0x8B81,GL_LINK_STATUS=0x8B82;
  GLhandle vs2=pglCreateShader(GL_VERTEX_SHADER);
  GLhandle fs2=pglCreateShader(GL_FRAGMENT_SHADER);
  if(!vs2||!fs2){logLine("OpenGL: Shader-Objekte fehlgeschlagen");return false;}
  pglShaderSource(vs2,1,&GLSL_VS,NULL);pglCompileShader(vs2);
  pglShaderSource(fs2,1,&GLSL_FS,NULL);pglCompileShader(fs2);
  int okV=0,okF=0;
  pglGetShaderiv(vs2,GL_COMPILE_STATUS,&okV);
  pglGetShaderiv(fs2,GL_COMPILE_STATUS,&okF);
  if(!okV||!okF){
    logLine("OpenGL: GLSL-Compile fehlgeschlagen - Fixed-Function-Pfad");
    if(pglDeleteShader){pglDeleteShader(vs2);pglDeleteShader(fs2);}
    return false;
  }
  glProg=pglCreateProgram();
  if(!glProg)return false;
  pglAttachShader(glProg,vs2);pglAttachShader(glProg,fs2);
  pglLinkProgram(glProg);
  int okL=0;pglGetProgramiv(glProg,GL_LINK_STATUS,&okL);
  if(pglDeleteShader){pglDeleteShader(vs2);pglDeleteShader(fs2);}
  if(!okL){logLine("OpenGL: GLSL-Link fehlgeschlagen - Fixed-Function-Pfad");
    glProg=0;return false;}
  glLocFog=pglGetUniformLocation(glProg,"uFog");
  glLocSun=pglGetUniformLocation(glProg,"uSun");
  glLocSunCol=pglGetUniformLocation(glProg,"uSunCol");
  glLocCam=pglGetUniformLocation(glProg,"uCam");
  glLocMisc=pglGetUniformLocation(glProg,"uMisc");
  glLocSh1=pglGetUniformLocation(glProg,"uSh1");
  glLocSh2=pglGetUniformLocation(glProg,"uSh2");
  glLocWat1=pglGetUniformLocation(glProg,"uWat1");
  glLocWat2=pglGetUniformLocation(glProg,"uWat2");
  logLine("OpenGL: GLSL-Shader aktiv (Licht/Wasser/Nebel wie DirectX)");
  return true;
}
static void cleanupGL(){
  glProg=0;
  if(glRC){wglMakeCurrent(NULL,NULL);wglDeleteContext(glRC);glRC=NULL;}
  if(glDC&&g_hwnd){ReleaseDC(g_hwnd,glDC);glDC=NULL;}
}
static bool initGL(HWND hwnd){
  cleanupGL();
  glDC=GetDC(hwnd);if(!glDC)return false;
  PIXELFORMATDESCRIPTOR pfd={};
  pfd.nSize=sizeof(pfd);pfd.nVersion=1;
  pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
  pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;
  pfd.cStencilBits=8;pfd.iLayerType=PFD_MAIN_PLANE;
  int pf=ChoosePixelFormat(glDC,&pfd);
  if(!pf||!SetPixelFormat(glDC,pf,&pfd)){cleanupGL();return false;}
  glRC=wglCreateContext(glDC);
  if(!glRC||!wglMakeCurrent(glDC,glRC)){cleanupGL();return false;}
  glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_CULL_FACE);
  rendererActual="OpenGL";
  initGLShader(); // bei Misserfolg bleibt Fixed-Function aktiv
  {const char*ver=(const char*)glGetString(GL_VERSION);
   const char*ren=(const char*)glGetString(GL_RENDERER);
   logLine(std::string("OpenGL bereit: ")+(ver?ver:"?")+" / "+(ren?ren:"?"));}
  return true;
}
static void glDraw(const std::vector<Vertex>&v,bool fog){
  if(v.empty())return;
  if(glProg)glDisable(GL_FOG); // Shader macht den Nebel selbst
  else if(fog)glEnable(GL_FOG);else glDisable(GL_FOG);
  // Alpha-Marker 2 -> 1 (Kopie nur wenn noetig: Himmel)
  static std::vector<Vertex> tmp;
  const Vertex* data=v.data();
  bool needFix=false;
  if(glProg)needFix=false; // Shader kennt den Alpha=2-Marker
  else
  for(size_t i=0;i<std::min(v.size(),(size_t)64);i++)
    if(v[i].a>1.5f){needFix=true;break;}
  if(needFix){
    tmp=v;
    for(auto&x:tmp)if(x.a>1.5f)x.a=1;
    data=tmp.data();
  }
  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_COLOR_ARRAY);
  glEnableClientState(GL_NORMAL_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glVertexPointer(3,GL_FLOAT,sizeof(Vertex),data);
  glColorPointer(4,GL_FLOAT,sizeof(Vertex),(const char*)data+12);
  glNormalPointer(GL_FLOAT,sizeof(Vertex),(const char*)data+28);
  glTexCoordPointer(2,GL_FLOAT,sizeof(Vertex),(const char*)data+40);
  glDrawArrays(GL_TRIANGLES,0,(GLsizei)std::min(v.size(),(size_t)900000));
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);
  glDisableClientState(GL_NORMAL_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}
static void renderGL(){
  frameNo++;sanitizeState();
  if(!glRC||!glDC)return;
  if(resizePending){resizePending=false;logLine("OpenGL Resize");}
  Vec3 eye,at,up;computeCamera(eye,at,up);
  buildSky(eye,at);
  buildWorld(); // Endlos: Streaming-Budget pro Frame
  buildPlane();buildHUD();
  float sky[3][4]={{0.45f,0.72f,0.98f,1},{0.98f,0.55f,0.32f,1},{0.03f,0.05f,0.13f,1}};
  {float hr,hg,hb;horizonColor(hr,hg,hb);
   sky[dayMode][0]=hr;sky[dayMode][1]=hg;sky[dayMode][2]=hb;}
  glViewport(0,0,winW,winH);
  glClearColor(sky[dayMode][0],sky[dayMode][1],sky[dayMode][2],1);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  glMatrixMode(GL_PROJECTION);glLoadIdentity();
  Mat4 view=matLook(eye,at,up);
  Mat4 proj=matPersp((float)gFov,winH>0?(float)winW/winH:1.78f,viewNear(),viewFar());
  Mat4 mvp=matMul(proj,view);
  glLoadMatrixf(mvp.m); // Mat4 ist column-major = OpenGL-Layout
  glMatrixMode(GL_MODELVIEW);glLoadIdentity();
  glFogi(GL_FOG_MODE,GL_LINEAR);
  glFogf(GL_FOG_START,(float)(2600*fogScale()));
  glFogf(GL_FOG_END,(float)(13100*fogScale()));
  float fogCol[4]={sky[dayMode][0],sky[dayMode][1],sky[dayMode][2],1};
  glFogfv(GL_FOG_COLOR,fogCol);
  glEnable(GL_DEPTH_TEST);
  if(glProg&&pglUseProgram){
    pglUseProgram(glProg);
    Vec3 sd=sunDirection();float sr,sg,sb,amb,str;sunLight(sr,sg,sb,amb,str);
    float fogA=(float)clampd((dayMode==2?std::min(weatherFogA(),0.92f):weatherFogA())*
               (1.0-0.72*stratoFactor(P.y))*shaderParams().fogMul,0,0.97);
    if(glLocFog>=0)pglUniform4f(glLocFog,sky[dayMode][0],sky[dayMode][1],
                                 sky[dayMode][2],fogA);
    if(glLocSun>=0)pglUniform4f(glLocSun,sd.x,sd.y,sd.z,str);
    if(glLocSunCol>=0)pglUniform4f(glLocSunCol,sr,sg,sb,amb);
    if(glLocCam>=0)pglUniform4f(glLocCam,eye.x,eye.y,eye.z,(float)simT);
    if(glLocMisc>=0)pglUniform4f(glLocMisc,1,(float)fogScale(),
                                 (float)winW,(float)winH);
    {ShaderParams sp=shaderParams();
     if(glLocSh1>=0)pglUniform4f(glLocSh1,sp.sat,sp.exposure,sp.fogMul,sp.water);
     if(glLocSh2>=0)pglUniform4f(glLocSh2,sp.glitter,sp.detail,sp.neon,sp.vignette);
     float wat1[4],wat2[4];waterShaderParams(wat1,wat2);
     if(glLocWat1>=0)pglUniform4f(glLocWat1,wat1[0],wat1[1],wat1[2],wat1[3]);
     if(glLocWat2>=0)pglUniform4f(glLocWat2,wat2[0],wat2[1],wat2[2],wat2[3]);}
  }
  glDraw(skyVerts,false);
  if(worldMode){ // Chunks einzeln aus dem Cache, keine Welt-Kopie
    glDraw(farVerts,true);
    for(auto&slot:chunkSlots)if(chunkVisible(slot)){
      glDraw(slot.base,true);
      // OpenGL laedt Client-Arrays jeden Frame hoch: Deko bei
      // langsamen Frames auslassen statt weiter zu ruckeln
      if(slot.lod==0&&gFrameMs<25.0)glDraw(slot.deco,true);
    }
    if(homeValid&&llabs(streamPcx)<=3&&llabs(streamPcz)<=3)
      glDraw(homeVerts,true);
  }else glDraw(worldVerts,true);
  glDraw(planeVerts,true);
  glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);
  glMatrixMode(GL_PROJECTION);glLoadIdentity();
  glMatrixMode(GL_MODELVIEW);glLoadIdentity();
  if(glProg&&pglUseProgram&&glLocMisc>=0)
    pglUniform4f(glLocMisc,0,0,(float)winW,(float)winH); // HUD unveraendert
  glDraw(hudVerts,false);
  if(glProg&&pglUseProgram)pglUseProgram(0);
  SwapBuffers(glDC);
}
// Vulkan: Treiber/DLL pruefen. Ein vollstaendiger Vulkan-Renderer
// braucht das Vulkan SDK (Header + SPIR-V-Shader-Compiler) zum Bauen -
// das ist bei w64devkit nicht dabei. Darum ehrlich: Check + OpenGL-
// Fallback statt Fake-Vulkan.
static bool vulkanAvailable(std::string&info){
  HMODULE dll=LoadLibraryA("vulkan-1.dll");
  if(!dll){info="vulkan-1.dll nicht gefunden";return false;}
  bool ok=GetProcAddress(dll,"vkCreateInstance")!=NULL&&
          GetProcAddress(dll,"vkEnumerateInstanceVersion")!=NULL;
  info=ok?"Vulkan-Treiber gefunden":"vulkan-1.dll ohne Vulkan-Funktionen";
  FreeLibrary(dll);
  return ok;
}
static bool useGL=false;
static void render(){if(useGL)renderGL();else renderDX();}


// ---------- Prozeduraler Sound + Musik (winmm, keine Dateien) ----------
// Alles wird Sample fuer Sample synthetisiert: Menue-Musik
// (Akkordfolge Am-F-C-G mit Pad, Bass und Pentatonik-Melodie),
// im Flug dieselbe Musik leise + Triebwerk, Wind und Warnton.
// Lautstaerken sind bewusst gedeckelt, Menue bleibt bis zum Start
// frei von Triebwerksgeraeuschen. M = alles stumm, im Menue lassen
// sich Musik/Sound getrennt schalten. Fehlt ein Audiogeraet, laeuft
// das Spiel einfach stumm weiter.
static const int AUD_SR=22050,AUD_N=2048,AUD_BUFS=4;
static HWAVEOUT audOut=NULL;
static short audBuf[AUD_BUFS][AUD_N];
static WAVEHDR audHdr[AUD_BUFS];
static bool audReady=false;
static double audT=0;                 // Sample-Zeit (Sekunden)
static double musGain=0,sndGain=0;    // geglaettete Lautstaerken
static double engPhase=0,engLP=0,windLP=0,chopPhase=0;
static unsigned audRng=808808;
static double clickAmp=0;
static void sfxClick(){clickAmp=1.0;}
static double audNoise(){ // schneller LCG, deterministisch
  audRng=audRng*1664525u+1013904223u;
  return ((audRng>>9)&0x7FFFFF)/4194304.0-1.0;
}
static double noteHz(double root,int semis){
  return root*pow(2.0,semis/12.0);
}
static float synthSample(){
  audT+=1.0/AUD_SR;
  // --- Musik: 8 Schritte pro Akkord, Schritt = 0.32 s ---
  const double stepDur=0.32;
  long step=(long)(audT/stepDur);
  double stepPhase=(audT-step*stepDur)/stepDur;      // 0..1 im Schritt
  int bar=(int)((step/8)%4);
  double barPhase=((step%8)+stepPhase)/8.0;          // 0..1 im Takt
  const double roots[4]={110.0,87.31,130.81,98.0};   // Am F C G
  const int chordSemis[4][3]={{0,3,7},{0,4,7},{0,4,7},{0,4,7}};
  double root=roots[bar];
  double pad=0;
  for(int k=0;k<3;k++){
    double f=noteHz(root*2,chordSemis[bar][k]);
    pad+=sin(2*PI*f*audT)+0.35*sin(2*PI*f*2*audT+0.7);
  }
  pad*=0.16*sin(PI*std::min(1.0,barPhase*1.15));     // weich ein/aus
  double bass=sin(2*PI*root*audT)*0.30*
    ((step%4==0)?exp(-stepPhase*2.2):0.25*exp(-stepPhase*3.0));
  // Melodie: A-Moll-Pentatonik, -1 = Pause (32 Schritte = 4 Takte)
  static const int mel[32]={12,-1,15,-1,19,-1,15,-1,
                            17,-1,15,-1,12,-1,-1,-1,
                            12,-1,15,-1,22,-1,19,-1,
                            17,-1,15,12,-1,-1,-1,-1};
  double melody=0;
  int m=mel[step%32];
  if(m>=0){
    double f=noteHz(220.0,m-12);
    double env=exp(-stepPhase*2.6)*(stepPhase<0.03?stepPhase/0.03:1.0);
    melody=(sin(2*PI*f*audT)+0.30*sin(2*PI*f*2*audT))*0.20*env;
  }
  double music=pad+bass+melody;
  // --- Triebwerk / Rotor / Propeller ---
  double engBase[13]={52,68,38,46,30,56,42,24,40,36,48,44,58};
  double engSpan[13]={95,150,55,80,25,105,62,18,58,52,70,85,210};
  int mdl=ac().model;
  if(mdl<0||mdl>12)mdl=0; // nie ausserhalb der Arrays lesen
  double engFreq=engBase[mdl]+P.engine*engSpan[mdl]+
                 std::min(P.speed,700.0)*0.07;
  if(mdl==4) // Heli: Tonhoehe folgt der Rotor-Drehzahl (Collective)
    engFreq=engBase[mdl]+P.rotor01*engSpan[mdl]*1.6;
  engPhase+=engFreq/AUD_SR;if(engPhase>1e6)engPhase-=1e6;
  double engRaw=sin(2*PI*engPhase)+0.5*sin(4*PI*engPhase)
               +0.22*sin(6*PI*engPhase);
  double lpK=0.07+P.engine*0.16;
  engLP+=lpK*(engRaw-engLP);
  double chop=1.0;
  if(mdl==2||mdl==4||mdl==6||mdl==8||mdl==9){ // Propeller-/Rotor-Schlagen
    // Heli Blade-Pass: 2 Blaetter x Drehzahl (420 RPM = 14 Hz),
    // Tiefe waechst mit Collective (mehr Blattwinkel = mehr Wumms)
    double chopHz=mdl==4?P.rotor01*14.0:7+P.engine*24;
    chopPhase+=chopHz/AUD_SR;
    double depth=mdl==4?0.34+0.38*clampd(P.collective,0,1):0.38;
    chop=1.0-depth*(0.5+0.5*sin(2*PI*chopPhase));
  }
  double engine=engLP*chop*(mdl==4?0.015+P.rotor01*0.105
                                   :0.015+P.engine*0.115);
  // --- Wind (gefiltertes Rauschen, waechst mit Tempo) ---
  windLP+=0.035*(audNoise()-windLP);
  double wind=windLP*std::min(1.0,P.speed/240.0)*0.20
             +(P.inWater?windLP*std::min(1.0,P.speed/60.0)*0.16:0);
  // --- Warnton: kurzer Piep, max. alle 0.8 s, leise ---
  double warn=0;
  if(menuState==MS_PLAY&&warnText()){
    double ph=fmod(audT,0.8);
    if(ph<0.13)warn=sin(2*PI*880*audT)*0.045*sin(PI*ph/0.13);
  }
  // --- Menue-Klick ---
  double click=0;
  if(clickAmp>0.001){click=audNoise()*clickAmp*0.10;clickAmp*=0.994;}
  // --- Lautstaerke-Ziele (geglaettet, keine Spruenge) ---
  double musTarget=(musicOn&&!masterMute)?
    (menuState==MS_PLAY?0.16:0.42):0.0;   // Menue hoerbar, Flug leise
  double sndTarget=(soundOn&&!masterMute&&menuState==MS_PLAY)?1.0:0.0;
  musGain+=(musTarget-musGain)*0.0006;
  sndGain+=(sndTarget-sndGain)*0.0012;
  double x=music*musGain+(engine+wind)*sndGain+warn*sndGain
          +click*(masterMute?0:1);
  x=x/(1.0+fabs(x)*0.65);                 // sanfte Begrenzung
  if(x>0.85)x=0.85;if(x<-0.85)x=-0.85;    // harte Deckelung
  return (float)x;
}
static void audioFill(int i){
  for(int k=0;k<AUD_N;k++)
    audBuf[i][k]=(short)(synthSample()*32767.0f);
}
static void audioInit(){
  WAVEFORMATEX fmt={};
  fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;
  fmt.nSamplesPerSec=AUD_SR;fmt.wBitsPerSample=16;
  fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=AUD_SR*2;
  if(waveOutOpen(&audOut,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
    audOut=NULL;logLine("Audio: kein Geraet - Spiel laeuft stumm");
    return;
  }
  for(int i=0;i<AUD_BUFS;i++){
    memset(&audHdr[i],0,sizeof(WAVEHDR));
    audHdr[i].lpData=(LPSTR)audBuf[i];
    audHdr[i].dwBufferLength=AUD_N*sizeof(short);
    audioFill(i);
    if(waveOutPrepareHeader(audOut,&audHdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR||
       waveOutWrite(audOut,&audHdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
      logLine("Audio: Buffer-Start fehlgeschlagen - stumm");
      waveOutClose(audOut);audOut=NULL;return;
    }
  }
  audReady=true;
  logLine("Audio bereit: prozedurale Musik + Sound (M = stumm)");
}
static void audioUpdate(){ // fertige Buffer neu fuellen (nicht blockierend)
  if(!audReady||!audOut)return;
  for(int i=0;i<AUD_BUFS;i++){
    if(audHdr[i].dwFlags&WHDR_DONE){
      waveOutUnprepareHeader(audOut,&audHdr[i],sizeof(WAVEHDR));
      audioFill(i);
      audHdr[i].dwFlags=0;
      if(waveOutPrepareHeader(audOut,&audHdr[i],sizeof(WAVEHDR))==MMSYSERR_NOERROR)
        waveOutWrite(audOut,&audHdr[i],sizeof(WAVEHDR));
    }
  }
}
static void audioClose(){
  if(!audOut)return;
  audReady=false;
  waveOutReset(audOut);
  for(int i=0;i<AUD_BUFS;i++)
    waveOutUnprepareHeader(audOut,&audHdr[i],sizeof(WAVEHDR));
  waveOutClose(audOut);audOut=NULL;
}

// ---------- Win32 ----------
static bool mouseDown=false,fullscreen=false;
static int lastMX=0,lastMY=0;
static RECT savedRect={0,0,0,0};static LONG savedStyle=0;
static void toggleFullscreen(HWND h){
  if(!fullscreen){
    GetWindowRect(h,&savedRect);savedStyle=GetWindowLongA(h,GWL_STYLE);
    HMONITOR mon=MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi={sizeof(mi)};GetMonitorInfoA(mon,&mi);
    SetWindowLongA(h,GWL_STYLE,WS_POPUP|WS_VISIBLE);
    SetWindowPos(h,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,
      mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,
      SWP_FRAMECHANGED);
    fullscreen=true;
  }else{
    SetWindowLongA(h,GWL_STYLE,savedStyle);
    SetWindowPos(h,NULL,savedRect.left,savedRect.top,
      savedRect.right-savedRect.left,savedRect.bottom-savedRect.top,
      SWP_FRAMECHANGED|SWP_NOZORDER);
    fullscreen=false;
  }
}
static int mouseX=0,mouseY=0;
static int menuRowAt(int mx,int my){ // -1 = keine Zeile getroffen
  float u=(float)clampd(winH/720.0,0.75,1.5);
  float px,py,pw,itemsY,rowH;menuGeom(u,px,py,pw,itemsY,rowH);
  if(mx<px||mx>px+pw)return -1;
  int row=(int)((my-(itemsY-6*u))/rowH);
  return (row>=0&&row<MENU_ITEMS)?row:-1;
}
static void enterMenu(int state){
  menuState=state;menuSel=0;
  memset(keys,0,sizeof(keys)); // keine haengenden Tasten im Menue
  mouseDown=false;
}
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
  case WM_CLOSE:running=false;PostQuitMessage(0);return 0;
  case WM_SIZE:
    if(LOWORD(l)>0&&HIWORD(l)>0){winW=LOWORD(l);winH=HIWORD(l);resizePending=true;}
    return 0;
  case WM_KEYDOWN:{
    keys[w&0xff]=true;
    bool repeat=(l&0x40000000)!=0;
    if(w==VK_F11&&!repeat){toggleFullscreen(h);return 0;}
    if(w=='M'&&!repeat){masterMute=!masterMute;
      snprintf(P.msg,sizeof(P.msg),masterMute?"Ton stumm (M)":"Ton an (M)");
      P.msgT=2.5;return 0;}
    if(menuState==MS_HANGAR){ // ---- Hangar-Grid-Steuerung ----
      if(!repeat){
        int cols=hangarCols();
        if(w==VK_RIGHT||w=='D')hangarMove(1);
        else if(w==VK_LEFT||w=='A')hangarMove(-1);
        else if(w==VK_DOWN||w=='S')hangarMove(cols);
        else if(w==VK_UP||w=='W')hangarMove(-cols);
        else if(w==VK_NEXT)hangarMove(cols*3);
        else if(w==VK_PRIOR)hangarMove(-cols*3);
        else if(w=='Q')hangarSetCat(hangarCat<=-1?6:hangarCat-1);
        else if(w=='E'||w==VK_TAB)hangarSetCat(hangarCat>=6?-1:hangarCat+1);
        else if(w==VK_RETURN||w==VK_SPACE)hangarChoose();
        else if(w==VK_ESCAPE||w=='P'){menuState=hangarReturn;menuSel=1;sfxClick();}
        else if(w>='A'&&w<='Z'){
          std::vector<int> list=hangarList();
          for(size_t k=1;k<=list.size();k++){
            int pos=(hangarSel+(int)k)%(int)list.size();
            if(AIRCRAFT[list[pos]].name[0]==(char)w){hangarSel=pos;sfxClick();break;}
          }
        }
      }
      return 0;
    }
    if(menuState!=MS_PLAY){ // ---- Menue-Steuerung ----
      if(!repeat){
        if(w==VK_DOWN||w=='S'){menuSel=(menuSel+1)%MENU_ITEMS;sfxClick();}
        else if(w==VK_UP||w=='W'){menuSel=(menuSel+MENU_ITEMS-1)%MENU_ITEMS;sfxClick();}
        else if(w==VK_RIGHT||w=='D')activateMenuItem(menuSel,1);
        else if(w==VK_LEFT||w=='A')activateMenuItem(menuSel,-1);
        else if(w==VK_RETURN||w==VK_SPACE){
          hangarOpenRequest=true;activateMenuItem(menuSel,1);
          hangarOpenRequest=false;
        }
        else if(w==VK_TAB)setAircraft(aircraft+((keys[VK_SHIFT]||
                (GetAsyncKeyState(VK_SHIFT)&0x8000))?-1:1));
        else if(w==VK_NEXT)setAircraft(aircraft+10);  // Bild ab = +10
        else if(w==VK_PRIOR)setAircraft(aircraft-10); // Bild auf = -10
        else if(w>='A'&&w<='Z'&&w!='W'&&w!='A'&&w!='S'&&w!='D'&&w!='P'){
          // Suche: naechstes Flugzeug mit diesem Anfangsbuchstaben
          for(int k=1;k<=AIRCRAFT_N;k++){
            int idx=(aircraft+k)%AIRCRAFT_N;
            if(AIRCRAFT[idx].name[0]==(char)w){setAircraft(idx);break;}
          }
        }
        else if(w>=VK_F5&&w<=VK_F8)mpSendChat((int)(w-VK_F5)+1);
        else if((w==VK_ESCAPE||w=='P')&&menuState==MS_PAUSE)menuState=MS_PLAY;
        // Im Hauptmenue beendet ESC nichts (BEENDEN steht im Menue),
        // Vollbild geht mit F11 an/aus statt ESC.
      }
      return 0;
    }
    // ---- Flug-Steuerung ----
    if(!repeat){
      if(w==VK_ESCAPE||w=='P')enterMenu(MS_PAUSE);
      else if(w=='C'){camMode=(camMode+1)%6;camSnap=true;sfxClick();}
      else if(w=='J')setStallOn(!stallOn);
      else if(w=='T')setInertiaOn(!inertiaOn);
      else if(w=='0'){camYaw=0;camPitch=0.22;camDist=ac().camDist;camSnap=true;}
      else if(w==VK_TAB)setAircraft(aircraft+((keys[VK_SHIFT]||
              (GetAsyncKeyState(VK_SHIFT)&0x8000))?-1:1));
      else if(w==VK_NEXT)setAircraft(aircraft+10);  // Bild ab = +10
      else if(w==VK_PRIOR)setAircraft(aircraft-10); // Bild auf = -10
      else if(w>='1'&&w<='5')setAircraft(w-'1');
      else if(w=='6')setAircraft(32); // Stealth-Bomber
      else if(w=='7')setAircraft(33); // Mach-Jet
      else if(w=='U'){ // Welt wechseln (sicher am Startort neu)
        worldMode=worldMode?0:1;worldColorsDirty=true;worldDirty=true;
        chunkInit=false;resetPlane();
        snprintf(P.msg,sizeof(P.msg),worldMode?
          "UNENDLICHE WELT - Chunk-Streaming, Heimat in der Mitte!":
          "KLASSISCHE WELT - 18 km wie immer");
        P.msgT=5;}
      else if(w=='N'){dayMode=(dayMode+1)%3;
        worldDirty=true;worldColorsDirty=true;}
      else if(w=='K')setFullControl(!fullControl);
      else if(w=='O')setShaderPreset(shaderPreset+1);
      else if(w=='L')mpSetMode(mpMode==1?0:1);
      else if(w>=VK_F5&&w<=VK_F8)mpSendChat((int)(w-VK_F5)+1);
      else if(w=='R')resetPlane();
      else if(w=='F'){P.flaps=!P.flaps;sfxClick();}
      else if(w=='G'&&P.airborne&&!isHeli()){P.gear=!P.gear;sfxClick();}
      else if(w=='B')P.brake=!P.brake;
    }
    return 0;}
  case WM_KEYUP:keys[w&0xff]=false;return 0;
  // Alt kommt als WM_SYSKEYDOWN: abfangen, sonst oeffnet Windows das
  // Fenster-Menue und Alt = Gas weg wuerde nicht funktionieren.
  // (Alt+Tab/Alt+F4 macht Windows trotzdem selbst.)
  case WM_SYSKEYDOWN:
    keys[w&0xff]=true;
    if(w==VK_F4){running=false;PostQuitMessage(0);}
    return 0;
  case WM_SYSKEYUP:keys[w&0xff]=false;return 0;
  case WM_LBUTTONDOWN:{
    mouseX=(short)LOWORD(l);mouseY=(short)HIWORD(l);
    if(menuState==MS_HANGAR){
      int tab=hangarTabAt(mouseX,mouseY);
      if(tab!=-99){hangarSetCat(tab);return 0;}
      int pos=hangarCardAt(mouseX,mouseY);
      if(pos>=0){hangarSel=pos;hangarChoose();}
      return 0;
    }
    if(menuState!=MS_PLAY){
      int row=menuRowAt(mouseX,mouseY);
      if(row>=0){menuSel=row;
        hangarOpenRequest=true;activateMenuItem(row,1);
        hangarOpenRequest=false;}
      return 0;
    }
    mouseDown=true;lastMX=mouseX;lastMY=mouseY;SetCapture(h);return 0;}
  case WM_RBUTTONDOWN:{
    if(menuState==MS_HANGAR){menuState=hangarReturn;menuSel=1;sfxClick();return 0;}
    if(menuState!=MS_PLAY){
      int row=menuRowAt((short)LOWORD(l),(short)HIWORD(l));
      if(row>=0){menuSel=row;activateMenuItem(row,-1);}
    }
    return 0;}
  case WM_LBUTTONUP:mouseDown=false;ReleaseCapture();return 0;
  case WM_MOUSEMOVE:{
    int mx=(short)LOWORD(l),my=(short)HIWORD(l);
    mouseX=mx;mouseY=my;
    if(menuState==MS_HANGAR){
      int pos=hangarCardAt(mx,my);
      if(pos>=0&&pos!=hangarSel){hangarSel=pos;sfxClick();}
    }else if(menuState!=MS_PLAY){
      int row=menuRowAt(mx,my);
      if(row>=0)menuSel=row; // Hover waehlt die Zeile
    }else if(mouseDown){
      camYaw+=(mx-lastMX)*0.006;
      camPitch=clampd(camPitch+(my-lastMY)*0.005,-0.15,1.1);
      lastMX=mx;lastMY=my;
    }
    return 0;}
  case WM_MOUSEWHEEL:
    if(menuState==MS_HANGAR){
      hangarMove(((short)HIWORD(w)>0?-1:1)*hangarCols());
    }else if(menuState!=MS_PLAY){
      int d=(short)HIWORD(w)>0?-1:1;
      menuSel=(menuSel+d+MENU_ITEMS)%MENU_ITEMS;sfxClick();
    }else camDist=clampd(camDist-(short)HIWORD(w)/12.0,22,190);
    return 0;
  }
  return DefWindowProc(h,m,w,l);
}
// Wert zu --name aus der Kommandozeile holen (mit oder ohne Anfuehrungszeichen)
static std::string argValue(const std::string&cmd,const std::string&name){
  size_t p=cmd.find(name);if(p==std::string::npos)return "";
  p+=name.size();
  if(p<cmd.size()&&cmd[p]=='=')p++; // --edition=kampfjet vom Launcher
  while(p<cmd.size()&&(cmd[p]==' '||cmd[p]=='\t'))p++;
  if(p<cmd.size()&&cmd[p]=='"'){
    size_t e=cmd.find('"',p+1);
    return e==std::string::npos?cmd.substr(p+1):cmd.substr(p+1,e-p-1);
  }
  size_t e=cmd.find_first_of(" \t",p);
  return cmd.substr(p,e==std::string::npos?std::string::npos:e-p);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR cmd,int){
  std::string c=cmd?cmd:"";
  std::string rend=argValue(c,"--renderer");
  if(rend=="directx11"||rend=="directx11-eco"||rend=="directx11-warp"||
     rend=="opengl"||rend=="vulkan")
    rendererId=rend;
  SetUnhandledExceptionFilter(crashHandler);
  {
    // Safe-Mode eskaliert, statt immer wieder gleich abzustuerzen:
    // 1. Crash -> WARP+Eco, crasht auch das -> OpenGL+Eco+960x540.
    std::string flag=exeDirPath()+"\\inflight-laeuft.flag";
    std::string tried=exeDirPath()+"\\inflight-safemode.flag";
    FILE*ff=fopen(flag.c_str(),"r");
    if(ff){ // letzter Lauf ist abgestuerzt -> Safe-Mode
      fclose(ff);safeMode=true;
      FILE*tf=fopen(tried.c_str(),"r");
      if(tf){fclose(tf);
        logLine("Auch Safe-Mode abgestuerzt - Stufe 2: OpenGL + Eco + 960x540");
        rendererId="opengl";winW=960;winH=540;
      }else{
        logLine("Letzter Lauf abgestuerzt - Safe-Mode Stufe 1 (WARP + Eco)");
        rendererId="directx11-warp";
        FILE*nf=fopen(tried.c_str(),"w");
        if(nf){fprintf(nf,"warp\n");fclose(nf);}
      }
    }
    FILE*nf=fopen(flag.c_str(),"w");
    if(nf){fprintf(nf,"laeuft\n");fclose(nf);}
  }
  { // Instanz vom Launcher: Einstellungen gelten pro Instanz
    std::string inst=argValue(c,"--instanz");
    std::string clean;
    for(char ch:inst)
      if((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||
         (ch>='0'&&ch<='9')||ch=='-'||ch=='_')clean+=ch;
    if(!clean.empty()&&clean.size()<=40)instanceName=clean;
  }
  loadSettings(); // Winter/Wetter/Flugzeug/Map/Mission/Coins/Kontrolle
  logLine("Start, gewuenschter Renderer: "+rendererId);
  {char lb[200];
#if defined(_MSC_VER)
   snprintf(lb,sizeof(lb),"Prozess: %d Bit, MSVC %d, Fenster %dx%d",
            (int)(sizeof(void*)*8),_MSC_VER,winW,winH);
#elif defined(__VERSION__)
   snprintf(lb,sizeof(lb),"Prozess: %d Bit, g++ %s, Fenster %dx%d",
            (int)(sizeof(void*)*8),__VERSION__,winW,winH);
#else
   snprintf(lb,sizeof(lb),"Prozess: %d Bit, Fenster %dx%d",
            (int)(sizeof(void*)*8),winW,winH);
#endif
   logLine(lb);}
  gfxUltra=argValue(c,"--grafik")=="ultra";
  std::string res=argValue(c,"--aufloesung");
  if(safeMode&&rendererId=="opengl")res=""; // Stufe 2 bleibt klein
  if(res=="vollbild")startFullscreen=true;
  else{
    int rw=0,rh=0;
    if(sscanf(res.c_str(),"%dx%d",&rw,&rh)==2&&
       rw>=800&&rw<=3840&&rh>=450&&rh<=2160){winW=rw;winH=rh;}
  }
  // Mods exakt aus der Komma-Liste (kein strstr-Fehlalarm durch
  // Instanznamen, die zufaellig wie ein Mod heissen)
  std::string modList=","+argValue(c,"--mods")+",";
  auto hasMod=[&](const char*n){
    return modList.find(std::string(",")+n+",")!=std::string::npos;};
  modRot=hasMod("beispiel-flugzeug-rot");
  modNeon=hasMod("beispiel-nacht-neon");
  modGold=hasMod("gold-flugzeug");
  mod808=hasMod("808-blau");
  modSunset=hasMod("sonnenuntergang");
  modTurbo=hasMod("turbo-schub");
  modArcade=hasMod("arcade-steuerung");
  modRain=hasMod("regenwetter");
  modWinter=hasMod("winterwelt");
  modGiant=hasMod("riesen-flugzeug");
  modMini=hasMod("mini-flugzeug");
  modClouds=hasMod("wolkenmeer");
  modStars=hasMod("sternen-nacht");
  if(modNeon||modStars)dayMode=2;
  else if(modSunset)dayMode=1;
  // Edition vom Launcher: --edition=v1|kampfjet|classic|ultra.
  // Ohne Argument (Direktstart) gilt die Standard-Edition.
  editionId=argValue(c,"--edition");
  if(editionId=="kampfjet")aircraft=1;       // startet im Kampfjet
  else if(editionId=="ultra")gfxUltra=true;  // mehr Objekte/Details
  else if(editionId=="classic"||editionId=="v1"){} // Standard
  else if(!editionId.empty())
    logLine("Unbekannte Edition '"+editionId+"' - Standard wird benutzt");
  if(!editionId.empty())logLine("Edition: "+editionId);
  // Welt vom Launcher/Menue: --welt=unendlich|klassisch.
  // Safe-Mode startet immer klassisch (kleinste, sicherste Welt),
  // im Menue kann Manuel danach trotzdem auf unendlich schalten.
  std::string welt=argValue(c,"--welt");
  if(welt=="unendlich")worldMode=1;
  else if(welt=="klassisch")worldMode=0;
  else if(!welt.empty())
    logLine("Unbekannte Welt '"+welt+"' - klassisch wird benutzt");
  if(safeMode&&worldMode){
    worldMode=0;
    logLine("Safe-Mode: Welt auf klassisch gesetzt (Sicherheit)");
  }
  if(safeMode&&spawnIdx==6)spawnIdx=0; // Safe-Mode nicht endlos fern
  // Winter/Wetter vom Launcher gewinnen ueber gespeicherte Werte
  std::string winterArg=argValue(c,"--winter");
  if(winterArg=="an")winterEvent=true;
  else if(winterArg=="aus")winterEvent=false;
  // Shader vom Launcher gewinnt ueber gespeicherten Wert
  {int si=shaderIndexForId(argValue(c,"--shader"));
   if(si>=0)shaderPreset=si;}
  // Multiplayer vom Launcher: --mp=lan|direkt|aus + Raum/IP/Name
  {std::string mpa=argValue(c,"--mp");
   if(mpa=="lan")mpMode=1;
   else if(mpa=="direkt"||mpa=="ip")mpMode=2;
   else if(mpa=="aus")mpMode=0;
   std::string room=mpSanitize(argValue(c,"--mp-raum"),16,true);
   if(!room.empty())mpRoom=room;
   std::string ip=mpSanitize(argValue(c,"--mp-ip"),45,false);
   if(!ip.empty())mpIp=ip;
   std::string nm=mpSanitize(argValue(c,"--name"),16,true);
   if(!nm.empty())mpName=nm;
   int bp=atoi(argValue(c,"--mp-port").c_str());
   if(bp>1024&&bp<65536)mpBindPort=bp;
   int tp=atoi(argValue(c,"--mp-zielport").c_str());
   if(tp>1024&&tp<65536)mpTargetPort=tp;
   if(mpRoom.empty())mpRoom="808";}
  std::string wetterArg=argValue(c,"--wetter");
  if(wetterArg=="klar")weatherMode=0;
  else if(wetterArg=="regen")weatherMode=1;
  else if(wetterArg=="schnee")weatherMode=2;
  else if(wetterArg=="nebel")weatherMode=3;
  {char lb[220];snprintf(lb,sizeof(lb),
     "Winter %s, Wetter %s, Flugzeug %d/%d, Map %s, Mission %s, Coins %d",
     winterOn()?"AN":"AUS",weatherName(),aircraft+1,AIRCRAFT_N,
     SPAWN_NAMES[spawnIdx],MISSIONS[missionIdx].name,coins808);
   logLine(lb);}
  logLine(std::string("Welt: ")+(worldMode?"unendlich (Chunk-Streaming)"
                                          :"klassisch (18 km)"));
  logLine("Instanz: "+instanceName+", volle Kontrolle: "+
          std::string(fullControl?"AN":"AUS"));
  camDist=ac().camDist;
  makeDpiAware();
  WNDCLASS wc={};wc.style=CS_OWNDC;wc.lpfnWndProc=WndProc;
  wc.hInstance=hi;wc.hCursor=LoadCursor(NULL,IDC_ARROW);
  wc.lpszClassName="INFlightPC";
  RegisterClass(&wc);
  RECT rc={0,0,winW,winH};
  AdjustWindowRect(&rc,WS_OVERLAPPEDWINDOW,FALSE);
  int ww=rc.right-rc.left,wh=rc.bottom-rc.top;
  int sx=(GetSystemMetrics(SM_CXSCREEN)-ww)/2,sy=(GetSystemMetrics(SM_CYSCREEN)-wh)/2;
  if(sx<0)sx=0;if(sy<0)sy=0;
  g_hwnd=CreateWindow("INFlightPC","IN-Flight V2 Beta PC - Informer808",
    WS_OVERLAPPEDWINDOW|WS_VISIBLE,sx,sy,ww,wh,NULL,NULL,hi,NULL);
  if(!g_hwnd)return 1;
  if(rendererId=="vulkan"){
    std::string info;bool vk=vulkanAvailable(info);
    logLine("Vulkan-Check: "+info+" -> OpenGL-Fallback");
    rendererActual=vk?"Vulkan-Check OK, OpenGL-Fallback"
                     :"Vulkan fehlt, OpenGL-Fallback";
    rendererId="opengl";
  }
  if(rendererId=="opengl"){
    useGL=true;
    if(!initGL(g_hwnd)){
      logLine("OpenGL fehlgeschlagen - Fallback DirectX 11 WARP");
      useGL=false;rendererId="directx11-warp";
    }
  }
  if(!useGL&&!initDX(g_hwnd)){
    if(rendererId!="directx11-warp"){
      logLine("DirectX 11 fehlgeschlagen - Fallback WARP");
      rendererId="directx11-warp";
    }
    if(rendererId=="directx11-warp"&&!initDX(g_hwnd)){
      logLine("Auch WARP fehlgeschlagen - Abbruch");
      MessageBoxA(g_hwnd,"Grafik konnte nicht gestartet werden (DirectX 11 "
        "und WARP fehlgeschlagen).\nBitte Grafikkartentreiber aktualisieren "
        "und inflight-log.txt pruefen.","IN-Flight PC",MB_ICONERROR);
      return 1;
    }
  }
  logLine("Renderer aktiv: "+rendererActual);
  resetPlane();
  // Erster Frame SOFORT (vor Safe-Mode-Dialog): Fenster ist nicht mehr
  // weiss und das Log zeigt, ob Welt/Upload/Draw/Present durchlaufen.
  logLine("Erster Frame wird gerendert");
  render();
  logLine("Erster Frame OK");
  if(safeMode)
    MessageBoxA(g_hwnd,"Letzter Lauf ist abgestuerzt - Safe-Mode aktiv:\n"
      "Sicherer Renderer + weniger Objekte.\n"
      "crashlog.txt + inflight-log.txt liegen neben der .exe.",
      "IN-Flight PC Safe-Mode",MB_ICONWARNING);
  if(startFullscreen)toggleFullscreen(g_hwnd);
  audioInit(); // erst nach dem 1. Frame: Start bleibt crash-sicher
  logLine(std::string("Shader: ")+SHADER_NAMES[shaderPreset]);
  if(mpMode!=0)mpSetMode(mpMode,true); // LAN/Direkt vom Launcher/Settings
  logLine("Hauptmenue - STARTEN waehlen (Enter oder Klick)");
  LARGE_INTEGER freq,last,now;
  QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&last);
  double titleT=0;
  MSG msg;
  while(running){
    while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)){
      if(msg.message==WM_QUIT)running=false;
      TranslateMessage(&msg);DispatchMessage(&msg);
    }
    QueryPerformanceCounter(&now);
    double rawDt=clampd((double)(now.QuadPart-last.QuadPart)/
                        freq.QuadPart,0.001,0.25);
    last=now;
    gFrameMs=lerpd(gFrameMs,rawDt*1000.0,0.08); // fuer Chunk-Budget
    // Frame-Drop: hoechstens 1/30 s simulieren, Rest verwerfen.
    // Lieber ein Moment Zeitlupe als ein Steuer-/Kamera-Sprung.
    double dt=std::min(rawDt,1.0/30.0);
    audioUpdate(); // Musik/Sound auch im Menue weiterfuellen
    mpUpdate(dt); // Multiplayer senden/empfangen (10 Hz, nonblocking)
    if(IsIconic(g_hwnd)){Sleep(60);continue;} // minimiert: nicht rendern
    simT+=dt; // Animationen (Rotor, Wasser, Menue-Kamera) laufen immer
    if(menuState==MS_PLAY){
      for(double rest=dt;rest>0;){ // <=1/120 s: stabile, glatte Physik
        double h=std::min(rest,1.0/120.0);stepPhysics(h);rest-=h;
      }
    }else{
      warnFlash+=dt*6;
      if(P.msgT>0)P.msgT-=dt;
      P.engine=std::max(0.0,P.engine-dt*0.4); // Triebwerk laeuft aus
      // Rotor laeuft im Menue sichtbar aus / dreht weiter
      P.rotor01=dampTo(P.rotor01,isHeli()?heliRotorTarget(P.collective)
                                         :P.engine,dt,1.2);
      rotorAngle+=P.rotor01*38.0*dt;
      tailRotorAngle+=P.rotor01*155.0*dt;
    }
    render();
    titleT+=dt;
    if(titleT>0.2){titleT=0;updateTitle();}
  }
  saveSettings();
  mpShutdown();
  audioClose();
  cleanupDX();cleanupGL();
  DeleteFileA((exeDirPath()+"\\inflight-laeuft.flag").c_str());
  DeleteFileA((exeDirPath()+"\\inflight-safemode.flag").c_str());
  logLine("Sauber beendet");
  return 0;
}
