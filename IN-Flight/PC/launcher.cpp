// IN-Flight Launcher - Informer808 / 808 FORGE
// Wie ein grosser Game-Launcher (Minecraft-Stil): Intro-Splash mit
// Logo, Splash-Text und Ladebalken, danach Liquid-Glass-Oberflaeche
// mit Editionen-Auswahl (IN-Flight V1 / Kampfjet / Classic / Ultra,
// wird als --edition=<id> ans Spiel uebergeben), klickbaren
// Editionen-Karten, Startsequenz mit Phasen und linkem Bild wie ein
// Gameplay-Screenshot
// (Verfolgerkamera: Flugzeug ueber Bahn 09, Terminal, Stadt, See).
// Instanzen, Renderer-Auswahl (DirectX 11 / OpenGL / Vulkan-Check /
// WARP), Welt-Auswahl (klassisch / unendlich prozedural, wird als
// --welt=... ans Spiel uebergeben), Winter/Weihnachten an/aus
// (--winter=an/aus) + leichtes Wetter (--wetter=...), Fenster/
// Grafikpakete und Mods mit Beschreibung. Einstellungen werden pro
// Instanz gespeichert und beim naechsten Start wieder geladen.
// Win32, keine Abhaengigkeiten, kein OpenGL.
// Neu 19.12.2026: Start wie Fortnite/Minecraft: erst kleines
// Intro-Fenster mit animierter Szene + prozeduraler Musik aus dem
// Spiel (Klick/Taste = Skip, M = Ton an/aus), danach Vollbild-
// Launcher (ESC = Fenster, Alt+Enter/F11 = Vollbild umschalten).
// Dazu Shader-Auswahl (Standard/Realistisch/Ultra/Bunt/Nacht-
// Neon/Eco -> --shader=), Multiplayer LAN/Direkt-IP mit Raumcode/
// IP/Name (-> --mp=) und Deinstallieren-Button (loescht nur den
// eigenen entpackten Ordner, nie den uebergeordneten Ordner/ZIP).
// Update-Button (ID 105, 19.12.2026): ZIP per Dateidialog waehlen,
// Inhalt vorher pruefen (Marker-Dateien, kein Path-Traversal),
// dann uebernimmt ein PowerShell-Skript in %TEMP% (wie beim
// Deinstallieren): wartet aufs Launcher-Ende, entpackt in Temp,
// sichert ersetzte Dateien als Backup, kopiert ins eigene
// Verzeichnis (Instanzen/Einstellungen bleiben), baut per
// build_all.bat neu, meldet Erfolg/Fehler, macht bei Fehler ein
// Rollback und startet den Launcher neu.
// DevLauncher (19.12.2026): Derselbe Code, aber mit
// -DINFLIGHT_DEV_LAUNCHER als IN-Flight-DevLauncher.exe gebaut.
// Nur der DevLauncher (fuer Manuel) hat den Button
// "INSTALLER ERSTELLEN" (ID 106): Er startet make_installer.bat,
// die Spiel + normalen Launcher frisch baut und alles in EINE
// IN-Flight-Setup.exe buendelt (Postman-Stil). Freunde bekommen
// nur diese Setup.exe - installiert werden Spiel + NORMALER
// Launcher, der DevLauncher ist NICHT im Installer-Payload.
// Der normale Launcher hat keinen Installer-Button.
// Auto-Update (19.12.2026, 7. Runde): UPDATE-Knopf nimmt jetzt die
// neue IN-Flight-Setup.exe ODER eine ZIP. Beim Start sucht der
// Launcher selbst nach neueren Setups (eigener Ordner, Downloads,
// Desktop - Build-Nummer steckt als Marker in der Setup.exe) und
// prueft die vorhandene Website (informer808.de/inflight/
// update.json, kein neuer Server noetig). Gefunden = erst fragen,
// dann erst herunterladen/installieren. Nein = diese Build-Nummer
// wird nicht mehr angeboten (update-dismissed.txt), manuelles
// UPDATE geht immer. Datei keine-update-pruefung.txt neben der
// .exe schaltet die automatische Suche komplett aus.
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
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h> // OPENFILENAMEA fuer den Update-Dateidialog
#include <shellapi.h>
#include <mmsystem.h> // Intro-Musik (winmm, wie im Spiel)
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <utility>
#include <filesystem>
#include <cmath>
#include "version.h"
namespace fs=std::filesystem;
#ifdef INFLIGHT_DEV_LAUNCHER
static const bool DEV_LAUNCHER=true;
#else
static const bool DEV_LAUNCHER=false;
#endif

// DPI-Awareness ohne Header-Abhaengigkeit (MinGW deklariert
// SetProcessDPIAware nur mit _WIN32_WINNT>=0x0600): Funktion zur
// Laufzeit aus user32.dll holen - kompiliert immer.
static void makeDpiAware(){
  HMODULE u=GetModuleHandleA("user32.dll");
  if(!u)return;
  typedef BOOL (WINAPI *PfnSetProcessDPIAware)(void);
  PfnSetProcessDPIAware fn=(PfnSetProcessDPIAware)
    GetProcAddress(u,"SetProcessDPIAware");
  if(fn)fn();
}

// ---------------- Layout ----------------
static const int W=1100,H=720;
static const int CARD_X=590,CARD_Y=24,CARD_W=474,CARD_H=684;
static const int LX=CARD_X+30,CW=CARD_W-60;
// Zeilen in der Karte (Label-Y / Control-Y), Edition ganz oben
// wie die Versions-/Edition-Auswahl in grossen Launchern.
static const int Y_ED_L=48,   Y_ED=70;
static const int Y_INST_L=100,Y_INST=122;
static const int Y_REND_L=152,Y_REND=174;
static const int Y_SH_L=204,  Y_SH=226;   // Shader + Welt (halbe Breite)
static const int Y_GFX_L=256, Y_GFX=278;  // Grafikpaket + Aufloesung
static const int Y_WX_L=308,  Y_WX=330;   // Winter + Wetter
static const int Y_MP_L=360,  Y_MP=382;   // Multiplayer + Name
static const int Y_ROOM_L=412,Y_ROOM=434; // Raumcode + IP
static const int Y_MOD_L=464, Y_MOD=486, MOD_H=36;
static const int Y_DESC=526,  DESC_H=28;
static const int Y_START=560, START_H=40;
static const int Y_SMALL=606, SMALL_H=28;
static const int Y_STAT=640,  STAT_H=34;
// Editionen-Karten unten links auf der Szene (klickbar)
static const int ED_CARD_Y=H-188,ED_CARD_H=64,ED_CARD_X=26,ED_CARD_W=123,ED_CARD_GAP=10;

static HWND hEd=NULL,hInst=NULL,hRend=NULL,hRes=NULL,hGfx=NULL,hWelt=NULL,hWinter=NULL,hWetter=NULL,hMods=NULL,hStart=NULL;
static HWND hShader=NULL,hMp=NULL,hRoom=NULL,hIp=NULL,hName=NULL;
// Skalierung: logische Leinwand 1100x720 wird ins Fenster/Vollbild
// eingepasst (Letterbox), Controls werden mitbewegt + Schrift skaliert.
static double viewScale=1.0,viewOffX=0,viewOffY=0;
static bool launcherFullscreen=false;
static RECT savedWinRect={0,0,0,0};static LONG savedWinStyle=0;
struct CtrlRect{HWND h;int x,y,w,hgt,dropH;};
static std::vector<CtrlRect> ctrlRects;
static HFONT fCtrlLabel=NULL,fCtrlBtn=NULL,fCtrlSmall=NULL;
static double ctrlFontScale=0;
static HFONT fTitle=NULL,fSub=NULL,fLabel=NULL,fBtn=NULL,fSmall=NULL,fTiny=NULL;
static HFONT fHuge=NULL,fSplash=NULL;
static std::string status="Bereit. Edition waehlen und losfliegen!";
static std::string modDesc="Mod anklicken = aktiv. Mehrere Mods gleichzeitig moeglich.";
static DWORD startTick=0,launchTick=0,sceneTick=0;
static bool launching=false;
static bool introDone=false;   // Intro-Splash laeuft, Controls versteckt
static int editionIdx=0;       // aktuelle Edition (faerbt die ganze UI)
static int hoverEdition=-1;    // Editionen-Karte unter der Maus
static int launchPhase=-1;     // Phase der Startsequenz (Button-Text)
static std::vector<HWND> allControls; // erst nach dem Intro sichtbar
static HANDLE gameProcess=NULL;static DWORD gameStartTick=0;
static int hoverId=0;
static bool hoverClose=false; // X oben rechts (auch Vollbild)
static RECT closeRect(){return {W-58,14,W-14,58};}
static bool inCloseRect(int mx,int my){RECT r=closeRect();return mx>=r.left&&mx<r.right&&my>=r.top&&my<r.bottom;}
static WNDPROC oldButtonProc=NULL;

struct ModInfo{std::string folder,name,desc;};
static std::vector<ModInfo> mods;

// Editionen wie bei Minecraft (Java/Bedrock/...): Auswahl oben in der
// Karte + klickbare Karten auf der Szene. Die ID wird beim Start als
// --edition=<id> ans Spiel uebergeben und pro Instanz gespeichert.
// Jede Edition faerbt Launcher-Akzent, Flugzeug und Himmel um.
static const std::vector<std::pair<std::string,std::string>> EDITIONS={
  {"IN-Flight V1 - Standard","v1"},
  {"Kampfjet Edition","kampfjet"},
  {"Classic Edition","classic"},
  {"Ultra Edition","ultra"},
};
static const char* EDITION_SHORT[4]={"V1","KAMPFJET","CLASSIC","ULTRA"};
static const char* EDITION_TAG[4]={
  "Der Standard-Flug","Jet statt Airliner",
  "Retro wie frueher","Maximale Grafik"};
static const char* EDITION_DESC[4]={
  "IN-Flight V2 Beta: der normale Flugsimulator mit Airliner, Bahn 09 "
  "und allen Mods. Wird als --edition=v1 ans Spiel uebergeben.",
  "Kampfjet Edition: Jet-Feeling statt Airliner. Wird als "
  "--edition=kampfjet ans Spiel uebergeben.",
  "Classic Edition: Retro-Look wie die ersten Versionen. Wird als "
  "--edition=classic ans Spiel uebergeben.",
  "Ultra Edition: maximale Grafik-Details fuer starke PCs. Wird "
  "als --edition=ultra ans Spiel uebergeben."};
// Splash-Texte wie im Minecraft-Hauptmenue (gelb, schraeg, huepfend)
static const char* SPLASHES[]={
  "92 Flugzeuge!","17 Maps!","12 Missionen!","808 FORGE!",
  "Nicht abstuerzen!","100% offline!","Fluessig wie Butter!",
  "InformerAchtNullAcht!","Shift = Schub!","V2 Beta!"};
// Renderer: Anzeigetext + ID, die ans Spiel uebergeben wird.
// DirectX 11 und OpenGL sind echte Renderer. Vulkan ist ehrlich als
// experimentell markiert: Treiber-Check + OpenGL-Fallback, weil ein
// voller Vulkan-Renderer das Vulkan SDK zum Bauen braeuchte.
static const std::vector<std::pair<std::string,std::string>> RENDERERS={
  {"DirectX 11 - Hardware (empfohlen)","directx11"},
  {"DirectX 11 - Eco (Iris Xe / Akku sparen)","directx11-eco"},
  {"OpenGL - Kompatibilitaet","opengl"},
  {"Vulkan - experimentell (Check + OpenGL-Fallback)","vulkan"},
  {"DirectX 11 - WARP Software (Notfall)","directx11-warp"},
};
// Welt: klassisch (feste 18-km-Welt) oder unendlich (prozedurales
// Chunk-Streaming mit Ozeanen/Bergen/Staedten, Heimat in der Mitte).
static const std::vector<std::pair<std::string,std::string>> WORLDS={
  {"Klassisch (18 km)","klassisch"},
  {"Unendlich (endlos)","unendlich"},
};
// Winter-/Weihnachts-Update: an = Schnee, Baum, Lichter; aus = weg.
static const std::vector<std::pair<std::string,std::string>> WINTERS={
  {"Winter/Weihnachten AN","an"},
  {"Winter/Weihnachten AUS","aus"},
};
// Wetter bewusst leicht: Sicht bleibt gut, wenige Partikel.
static const std::vector<std::pair<std::string,std::string>> WEATHERS={
  {"Klar","klar"},{"Regen leicht","regen"},
  {"Schnee leicht","schnee"},{"Nebel leicht","nebel"},
};
// Shader-Presets: wirken im Spiel echt (Farben/Wasser/Nebel/
// Tonemapping/Details), ID geht als --shader=<id> ans Spiel.
static const std::vector<std::pair<std::string,std::string>> SHADERS={
  {"Standard","standard"},
  {"Realistisch","realistisch"},
  {"Ultra","ultra"},
  {"Bunt","bunt"},
  {"Nacht-Neon","nacht-neon"},
  {"Eco (Iris Xe sparen)","eco"},
};
static const char* SHADER_DESC[6]={
  "Shader Standard: ausgewogene Farben, tiefblaues Wasser mit "
  "Fresnel-Glitzer und Panel-/Fenster-Texturen.",
  "Shader Realistisch: ruhigere Saettigung, mehr Detail, "
  "natuerlicheres Licht und Wasser.",
  "Shader Ultra: maximale Saettigung, Glitzer, Detail-Texturen "
  "und klare Fernsicht (starker PC).",
  "Shader Bunt: knallige Farben ueberall - Terrain, Stadt, "
  "Flugzeug und Wasser extra farbenfroh.",
  "Shader Nacht-Neon: Neon-Glow an Lichtern/Fenstern, satte "
  "Farben, dunkle Vignette. Am besten mit Nacht (N im Spiel).",
  "Shader Eco: weniger Detail/Glitzer, mehr Nebel - fluessiger "
  "auf Iris Xe und schont den Akku.",
};
// Multiplayer: LAN-Broadcast oder Direkt-IP, UDP 7777, kein Server.
static const std::vector<std::pair<std::string,std::string>> MP_MODES={
  {"Multiplayer AUS","aus"},
  {"LAN (gleiches WLAN)","lan"},
  {"Direkt-IP (Freund/Internet)","direkt"},
};
static const std::vector<std::pair<std::string,std::string>> RESOLUTIONS={
  {"Fenster 1280 x 720","1280x720"},
  {"Fenster 1600 x 900","1600x900"},
  {"Fenster 1920 x 1080","1920x1080"},
  {"Vollbild (F11 im Spiel zum Umschalten)","vollbild"},
};

// ---------------- Helfer ----------------
static std::string exeDir(){
  char buf[MAX_PATH]={0};GetModuleFileNameA(NULL,buf,MAX_PATH-1);
  std::string s=buf;size_t p=s.find_last_of("\\/");
  return p==std::string::npos?std::string("."):s.substr(0,p);
}
static std::vector<std::string> listDirs(const std::string&p){
  std::vector<std::string>v;std::error_code ec;
  for(auto&e:fs::directory_iterator(p,ec)){
    std::error_code ec2;
    if(e.is_directory(ec2))v.push_back(e.path().filename().string());
  }
  std::sort(v.begin(),v.end());
  return v;
}
static std::string readFile(const std::string&p){
  std::ifstream f(p);if(!f)return "";
  std::stringstream ss;ss<<f.rdbuf();return ss.str();
}
static std::string jsonString(const std::string&js,const std::string&key){
  std::string pat="\""+key+"\"";
  size_t p=js.find(pat);if(p==std::string::npos)return "";
  p=js.find(':',p+pat.size());if(p==std::string::npos)return "";
  p=js.find('"',p);if(p==std::string::npos)return "";
  size_t e=js.find('"',p+1);if(e==std::string::npos)return "";
  return js.substr(p+1,e-p-1);
}
static std::string trim(const std::string&s){
  size_t a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
  return a==std::string::npos?"":s.substr(a,b-a+1);
}
static std::vector<std::string> splitComma(const std::string&s){
  std::vector<std::string>v;std::string cur;
  for(char c:s){if(c==','){if(!trim(cur).empty())v.push_back(trim(cur));cur="";}
                else cur+=c;}
  if(!trim(cur).empty())v.push_back(trim(cur));
  return v;
}
static std::string sanitizeField(const std::string&in,int maxLen,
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
static std::string editText(HWND h){
  char b[256]={0};if(h)GetWindowTextA(h,b,255);return trim(b);
}
// UNINSTALL-LOGIK-START (reine Logik, per Test-Harness pruefbar)
// Darf dieser Ordner deinstalliert werden? Nur der eigene entpackte
// IN-Flight-Ordner mit Marker-Dateien - nie Laufwerk/Root/System/
// Benutzerordner/Downloads/Desktop selbst. Der uebergeordnete
// Ordner (z. B. "extrahiert") und eine ZIP daneben bleiben stehen,
// weil exakt nur dieser eine Ordner geloescht wird.
static std::string normPathLower(std::string p){
  for(char&c:p){if(c=='/')c='\\';
    if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');}
  while(p.size()>3&&p.back()=='\\')p.pop_back();
  return p;
}
static bool uninstallPathSafe(const std::string&dirRaw,
                              const std::string&profileRaw,
                              bool hasMarkers,std::string&reason){
  std::string dir=normPathLower(dirRaw);
  std::string profile=normPathLower(profileRaw);
  if(!hasMarkers){reason="Marker-Dateien (main.cpp/launcher.cpp) fehlen";return false;}
  if(dir.size()<6||dir[1]!=':'||dir[2]!='\\'){
    reason="Kein normaler Windows-Ordnerpfad";return false;}
  if(dir.find('"')!=std::string::npos||dir.find('%')!=std::string::npos){
    reason="Pfad enthaelt unzulaessige Zeichen";return false;}
  int depth=0;for(char c:dir)if(c=='\\')depth++;
  std::string base=dir.substr(dir.find_last_of('\\')+1);
  // Generische Ordner nie loeschen (darin koennte die ZIP liegen)
  const char* generic[]={"extrahiert","extracted","downloads",
    "desktop","documents","users","windows","programme","spiele",
    "games","temp","tmp"};
  for(const char*g:generic)
    if(base==g){reason="Generischer Ordnername - IN-Flight muss in "
                       "seinem eigenen Unterordner liegen";return false;}
  if(depth<2&&base.find("flight")==std::string::npos
     &&base.find("informer")==std::string::npos){
    reason="Zu nah am Laufwerks-Root";return false;}
  const char* sysDirs[]={"\\windows","\\program files",
    "\\program files (x86)","\\programdata","\\system volume information"};
  for(const char*sd:sysDirs)
    if(dir.find(sd)!=std::string::npos){
      reason="Systemordner wird nie geloescht";return false;}
  if(!profile.empty()){
    if(dir==profile){reason="Das ist dein Benutzerordner";return false;}
    const char* userDirs[]={"\\downloads","\\desktop","\\documents",
      "\\pictures","\\music","\\videos","\\appdata"};
    for(const char*ud:userDirs)
      if(dir==profile+ud){
        reason="Das ist ein persoenlicher Ordner (Downloads/Desktop/...)";
        return false;}
  }
  reason="OK";return true;
}
// UNINSTALL-LOGIK-ENDE
// UPDATE-LOGIK-START (reine Logik, per Test-Harness pruefbar)
// ZIP-Inhalt VOR dem Entpacken pruefen: Central Directory lesen,
// jeden Eintrag auf Path-Traversal (..), absolute Pfade, Symlinks
// und Windows-verbotene Namen pruefen und sicherstellen, dass
// main.cpp + launcher.cpp + build_all.bat enthalten sind - direkt
// in der ZIP oder in genau einem gemeinsamen Unterordner (so wie
// man einen Ordner zippt). Erst wenn das alles passt, darf das
// Update-Skript entpacken und in den eigenen Ordner kopieren.
struct ZipEntryInfo{
  std::string name;
  unsigned long long uncompSize=0;
  unsigned int externalAttrs=0;
  int method=0,flags=0;
};
struct ZipCheckResult{
  bool ok=false;
  std::string prefix; // "" oder "ordner/" (gemeinsamer ZIP-Ordner)
  int fileCount=0;
  unsigned long long totalSize=0;
  std::string error;
};
static bool zipEntryNameSafe(const std::string&raw,std::string&norm,
                             std::string&reason){
  norm.clear();
  if(raw.empty()){reason="Leerer Dateiname in der ZIP";return false;}
  if(raw.size()>400){reason="Dateiname in der ZIP zu lang: "+raw;return false;}
  std::string s=raw;
  for(char&c:s)if(c=='\\')c='/';
  if(s.front()=='/'){reason="Absoluter Pfad in der ZIP: "+raw;return false;}
  bool isDir=s.back()=='/';
  size_t pos=0;
  while(pos<s.size()){
    size_t slash=s.find('/',pos);
    std::string comp=s.substr(pos,slash==std::string::npos
                                    ?std::string::npos:slash-pos);
    if(comp.empty()){
      if(!(isDir&&slash==s.size()-1)){
        reason="Ungueltiger Pfad in der ZIP: "+raw;return false;}
    }else{
      if(comp=="."||comp==".."){
        reason="Path-Traversal in der ZIP: "+raw;return false;}
      if(comp.back()=='.'||comp.back()==' '){
        reason="Ungueltiger Windows-Dateiname in der ZIP: "+raw;
        return false;}
      for(unsigned char c:comp){
        if(c<32||c=='<'||c=='>'||c==':'||c=='"'||c=='|'||c=='?'||c=='*'){
          reason="Verbotenes Zeichen im ZIP-Dateinamen: "+raw;
          return false;}
      }
      std::string base=normPathLower(comp.substr(0,comp.find('.')));
      const char* reserved[]={"con","prn","aux","nul","com1","com2",
        "com3","com4","com5","com6","com7","com8","com9","lpt1",
        "lpt2","lpt3","lpt4","lpt5","lpt6","lpt7","lpt8","lpt9"};
      for(const char*r:reserved)
        if(base==r){reason="Reservierter Windows-Name in der ZIP: "
                           +raw;return false;}
      if(!norm.empty())norm+="/";
      norm+=comp;
    }
    if(slash==std::string::npos)break;
    pos=slash+1;
  }
  if(norm.empty()){reason="Ungueltiger Pfad in der ZIP: "+raw;return false;}
  return true;
}
static bool validateZipEntries(const std::vector<ZipEntryInfo>&entries,
                               const std::string&installDir,
                               ZipCheckResult&out){
  out=ZipCheckResult();
  if(entries.empty()){out.error="Die ZIP ist leer.";return false;}
  if(entries.size()>10000){
    out.error="Die ZIP enthaelt zu viele Dateien (>10000).";return false;}
  std::vector<std::string> norms,lowerNorms;
  std::vector<unsigned long long> sizes;
  unsigned long long total=0;
  int files=0;
  for(const ZipEntryInfo&e:entries){
    std::string norm,reason;
    if(!zipEntryNameSafe(e.name,norm,reason)){out.error=reason;return false;}
    if(e.flags&1){
      out.error="Die ZIP ist passwortgeschuetzt: "+e.name;return false;}
    if(e.method!=0&&e.method!=8){
      out.error="Nicht unterstuetzte ZIP-Kompression bei: "+e.name;
      return false;}
    // Unix-Dateityp aus den External Attributes: Symlinks und
    // Spezialdateien nie entpacken (koennten aus dem Ordner zeigen).
    unsigned int unixType=(e.externalAttrs>>16)&0xF000u;
    if(unixType!=0&&unixType!=0x8000u&&unixType!=0x4000u){
      out.error="Symlink/Spezialdatei in der ZIP wird abgelehnt: "
                +e.name;return false;}
    bool isDir=!e.name.empty()&&(e.name.back()=='/'||e.name.back()=='\\');
    if(!isDir){
      files++;
      total+=e.uncompSize;
      if(total>2ull*1024*1024*1024){
        out.error="Die ZIP ist entpackt zu gross (>2 GB).";return false;}
      if(installDir.size()+1+norm.size()>240){
        out.error="Zielpfad waere zu lang: "+norm;return false;}
    }
    norms.push_back(norm);
    // Kleinschreibung fuer Vergleiche, aber "/" behalten
    // (normPathLower wuerde daraus Windows-"\" machen).
    std::string lower=norm;
    for(char&c:lower)if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');
    lowerNorms.push_back(lower);
    sizes.push_back(isDir?0:e.uncompSize);
  }
  { // Doppelte Eintraege (auch nur Gross-/Kleinschreibung) ablehnen
    std::vector<std::string> sorted=lowerNorms;
    std::sort(sorted.begin(),sorted.end());
    for(size_t i=1;i<sorted.size();i++)
      if(sorted[i]==sorted[i-1]){
        out.error="Doppelter Eintrag in der ZIP: "+sorted[i];
        return false;}
  }
  auto findEntry=[&](const std::string&lowerName)->int{
    for(size_t i=0;i<lowerNorms.size();i++)
      if(lowerNorms[i]==lowerName)return (int)i;
    return -1;
  };
  // Gemeinsamen Ordner finden: kuerzestes Praefix, unter dem alle
  // drei Marker-Dateien liegen ("" = direkt in der ZIP).
  std::vector<std::string> candidates;
  candidates.push_back("");
  for(const std::string&n:lowerNorms){
    const std::string tail="/main.cpp";
    if(n.size()>tail.size()
       &&n.substr(n.size()-tail.size())==tail)
      candidates.push_back(n.substr(0,n.size()-tail.size()+1));
  }
  std::sort(candidates.begin(),candidates.end(),
            [](const std::string&a,const std::string&b){
              return a.size()<b.size();});
  std::string prefix;
  bool found=false;
  for(const std::string&cand:candidates){
    int iMain=findEntry(cand+"main.cpp");
    int iLaunch=findEntry(cand+"launcher.cpp");
    int iBuild=findEntry(cand+"build_all.bat");
    if(iMain<0||iLaunch<0||iBuild<0)continue;
    if(sizes[iMain]==0||sizes[iLaunch]==0||sizes[iBuild]==0){
      out.error="Eine Marker-Datei in der ZIP ist leer "
                "(main.cpp/launcher.cpp/build_all.bat).";
      return false;
    }
    prefix=cand;found=true;break;
  }
  if(!found){
    out.error="Das ist keine IN-Flight-Update-ZIP: main.cpp, "
              "launcher.cpp und build_all.bat muessen zusammen "
              "enthalten sein (direkt oder in einem Ordner).";
    return false;
  }
  if(!prefix.empty()){
    std::string prefixDir=prefix.substr(0,prefix.size()-1);
    for(const std::string&n:lowerNorms){
      if(n==prefixDir)continue;
      if(n.rfind(prefix,0)==0)continue;
      if(n.rfind("__macosx/",0)==0)continue; // macOS-Beifang, wird ignoriert
      out.error="Die ZIP enthaelt Dateien ausserhalb des "
                "IN-Flight-Ordners: "+n;
      return false;
    }
  }
  out.ok=true;out.prefix=prefix;out.fileCount=files;out.totalSize=total;
  return true;
}
static bool checkUpdateZip(const std::string&zipPath,
                           const std::string&installDir,
                           ZipCheckResult&out){
  out=ZipCheckResult();
  std::ifstream f(zipPath,std::ios::binary|std::ios::ate);
  if(!f){out.error="ZIP-Datei kann nicht geoeffnet werden.";return false;}
  long long size=(long long)f.tellg();
  if(size<22){out.error="Die Datei ist keine gueltige ZIP (zu klein).";
              return false;}
  if(size>512ll*1024*1024){
    out.error="Die ZIP ist zu gross (>512 MB).";return false;}
  auto u16=[](const unsigned char*p)->unsigned int{
    return (unsigned int)p[0]|((unsigned int)p[1]<<8);};
  auto u32=[](const unsigned char*p)->unsigned int{
    return (unsigned int)p[0]|((unsigned int)p[1]<<8)
          |((unsigned int)p[2]<<16)|((unsigned int)p[3]<<24);};
  // End-of-Central-Directory am Dateiende suchen (mit Kommentar)
  long long tailLen=std::min<long long>(size,65557);
  std::vector<unsigned char> tail((size_t)tailLen);
  f.seekg(size-tailLen);
  if(!f.read((char*)tail.data(),tailLen)){
    out.error="ZIP kann nicht gelesen werden.";return false;}
  long long eocdPos=-1;
  for(long long i=tailLen-22;i>=0;i--){
    if(u32(&tail[(size_t)i])==0x06054b50u
       &&i+22+(long long)u16(&tail[(size_t)i+20])==tailLen){
      eocdPos=size-tailLen+i;break;}
  }
  if(eocdPos<0){
    out.error="Die Datei ist keine gueltige ZIP "
              "(kein Central Directory gefunden).";return false;}
  const unsigned char*eo=&tail[(size_t)(eocdPos-(size-tailLen))];
  unsigned int disk=u16(eo+4),cdDisk=u16(eo+6);
  unsigned int countDisk=u16(eo+8),count=u16(eo+10);
  unsigned int cdSize=u32(eo+12),cdOffset=u32(eo+16);
  if(disk!=0||cdDisk!=0||countDisk!=count){
    out.error="Mehrteilige ZIPs werden nicht unterstuetzt.";return false;}
  if(count==0xFFFFu||cdSize==0xFFFFFFFFu||cdOffset==0xFFFFFFFFu){
    out.error="ZIP64 wird nicht unterstuetzt - bitte normale ZIP "
              "verwenden.";return false;}
  if(count==0||count>10000){
    out.error="Die ZIP enthaelt zu viele Dateien (>10000).";return false;}
  if(cdSize>64u*1024*1024
     ||(long long)cdOffset+(long long)cdSize>eocdPos){
    out.error="Die ZIP ist beschaedigt (Central Directory).";
    return false;}
  std::vector<unsigned char> cd(cdSize);
  f.seekg(cdOffset);
  if(cdSize&&!f.read((char*)cd.data(),cdSize)){
    out.error="ZIP kann nicht gelesen werden.";return false;}
  std::vector<ZipEntryInfo> entries;
  size_t pos=0;
  for(unsigned int i=0;i<count;i++){
    if(pos+46>cd.size()||u32(&cd[pos])!=0x02014b50u){
      out.error="Die ZIP ist beschaedigt (Eintrag "+std::to_string(i)
                +").";return false;}
    const unsigned char*p=&cd[pos];
    ZipEntryInfo e;
    e.flags=(int)u16(p+8);
    e.method=(int)u16(p+10);
    unsigned int compSize=u32(p+20);
    e.uncompSize=u32(p+24);
    unsigned int nameLen=u16(p+28),extraLen=u16(p+30),
                 commentLen=u16(p+32);
    e.externalAttrs=u32(p+38);
    unsigned int localOffset=u32(p+42);
    if(compSize==0xFFFFFFFFu||e.uncompSize==0xFFFFFFFFull
       ||localOffset==0xFFFFFFFFu){
      out.error="ZIP64 wird nicht unterstuetzt - bitte normale ZIP "
                "verwenden.";return false;}
    if(pos+46+nameLen+extraLen+commentLen>cd.size()){
      out.error="Die ZIP ist beschaedigt (Eintrag "+std::to_string(i)
                +").";return false;}
    e.name.assign((const char*)&cd[pos+46],nameLen);
    entries.push_back(e);
    pos+=46+nameLen+extraLen+commentLen;
  }
  if(!validateZipEntries(entries,installDir,out))return false;
  // Zip-Bomben-Bremse: entpackt darf es nicht absurd viel groesser
  // sein als die ZIP selbst (Quellcode komprimiert nie 100x).
  if(out.totalSize>(unsigned long long)size*100ull+100ull*1024*1024){
    out.ok=false;
    out.error="Die ZIP sieht nach einer Zip-Bombe aus "
              "(entpackt viel groesser als gepackt).";
    return false;
  }
  return true;
}
// UPDATE-LOGIK-ENDE
static void fillCombo(HWND h,const std::vector<std::string>&v){
  SendMessageA(h,CB_RESETCONTENT,0,0);
  for(auto&s:v)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)s.c_str());
  if(!v.empty())SendMessageA(h,CB_SETCURSEL,0,0);
}
static void fillComboPairs(HWND h,
    const std::vector<std::pair<std::string,std::string>>&v){
  SendMessageA(h,CB_RESETCONTENT,0,0);
  for(auto&pr:v)SendMessageA(h,CB_ADDSTRING,0,(LPARAM)pr.first.c_str());
  if(!v.empty())SendMessageA(h,CB_SETCURSEL,0,0);
}
static std::string comboText(HWND h){
  char b[512]={0};GetWindowTextA(h,b,511);return b;
}
static int comboIndex(HWND h){
  int i=(int)SendMessageA(h,CB_GETCURSEL,0,0);
  int n=(int)SendMessageA(h,CB_GETCOUNT,0,0);
  if(i<0||n<=0)return 0;
  return i>=n?n-1:i; // nie ausserhalb von RENDERERS/RESOLUTIONS lesen
}
static void selectComboText(HWND h,const std::string&t){
  int n=(int)SendMessageA(h,CB_GETCOUNT,0,0);
  for(int i=0;i<n;i++){
    char b[512]={0};SendMessageA(h,CB_GETLBTEXT,i,(LPARAM)b);
    if(t==b){SendMessageA(h,CB_SETCURSEL,i,0);return;}
  }
}
static void selectComboId(HWND h,
    const std::vector<std::pair<std::string,std::string>>&v,
    const std::string&id){
  for(size_t i=0;i<v.size();i++)
    if(v[i].second==id){SendMessageA(h,CB_SETCURSEL,(WPARAM)i,0);return;}
}
static void invalidateLogical(HWND h,RECT rc){
  RECT cr={(LONG)(viewOffX+rc.left*viewScale)-2,
           (LONG)(viewOffY+rc.top*viewScale)-2,
           (LONG)(viewOffX+rc.right*viewScale)+2,
           (LONG)(viewOffY+rc.bottom*viewScale)+2};
  InvalidateRect(h,&cr,FALSE);
}
static void setStatus(HWND h,const std::string&s){
  status=s;
  invalidateLogical(h,{CARD_X,CARD_Y+Y_STAT-6,
                       CARD_X+CARD_W,CARD_Y+Y_STAT+STAT_H+8});
}
static void setModDesc(HWND h,const std::string&s){
  modDesc=s;
  invalidateLogical(h,{CARD_X,CARD_Y+Y_DESC-6,
                       CARD_X+CARD_W,CARD_Y+Y_DESC+DESC_H+8});
}
// Logische Leinwand (1100x720) ins echte Fenster einpassen:
// gleiches Seitenverhaeltnis, Letterbox-Rand dunkel. So geht
// Vollbild auf jedem Monitor ohne verzerrte UI.
static void computeView(HWND h){
  RECT rc;GetClientRect(h,&rc);
  int cw=std::max(320,(int)(rc.right-rc.left));
  int ch=std::max(240,(int)(rc.bottom-rc.top));
  viewScale=std::min(cw/(double)W,ch/(double)H);
  viewOffX=(cw-W*viewScale)/2;
  viewOffY=(ch-H*viewScale)/2;
}
static void layoutControls(HWND h){
  computeView(h);
  if(fabs(viewScale-ctrlFontScale)>0.02){
    ctrlFontScale=viewScale;
    if(fCtrlLabel)DeleteObject(fCtrlLabel);
    if(fCtrlBtn)DeleteObject(fCtrlBtn);
    if(fCtrlSmall)DeleteObject(fCtrlSmall);
    fCtrlLabel=CreateFontA(std::max(11,(int)(19*viewScale)),0,0,0,
      FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    fCtrlBtn=CreateFontA(std::max(14,(int)(27*viewScale)),0,0,0,
      FW_BLACK,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    fCtrlSmall=CreateFontA(std::max(10,(int)(15*viewScale)),0,0,0,
      FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    for(auto&c:ctrlRects){
      int id=GetDlgCtrlID(c.h);
      if(id<100||id>106) // Combos/Edits/Liste (Buttons 100-106 owner-draw)
        SendMessageA(c.h,WM_SETFONT,(WPARAM)fCtrlLabel,TRUE);
    }
    if(hMods)SendMessageA(hMods,LB_SETITEMHEIGHT,0,
                          std::max(16,(int)(26*viewScale)));
  }
  for(auto&c:ctrlRects){
    int x=(int)(viewOffX+c.x*viewScale),y=(int)(viewOffY+c.y*viewScale);
    int w=(int)(c.w*viewScale);
    int hgt=(int)((c.dropH>0?c.dropH:c.hgt)*viewScale);
    MoveWindow(c.h,x,y,std::max(40,w),std::max(18,hgt),TRUE);
  }
  InvalidateRect(h,NULL,FALSE);
}
// Vollbild wie Minecraft-Launcher: randlos ueber den ganzen Monitor.
// ESC geht zurueck ins Fenster, Alt+Enter/F11 schaltet um.
static void setLauncherFullscreen(HWND h,bool on){
  if(on==launcherFullscreen){layoutControls(h);return;}
  if(on){
    GetWindowRect(h,&savedWinRect);
    savedWinStyle=GetWindowLongA(h,GWL_STYLE);
    HMONITOR mon=MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi={sizeof(mi)};GetMonitorInfoA(mon,&mi);
    SetWindowLongA(h,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);
    SetWindowPos(h,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,
      mi.rcMonitor.right-mi.rcMonitor.left,
      mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED);
    launcherFullscreen=true;
  }else{
    LONG style=savedWinStyle?savedWinStyle
      :(WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN);
    SetWindowLongA(h,GWL_STYLE,style|WS_VISIBLE);
    RECT rc={0,0,W,H};
    AdjustWindowRect(&rc,style,FALSE);
    int ww=rc.right-rc.left,wh=rc.bottom-rc.top;
    int sx=(GetSystemMetrics(SM_CXSCREEN)-ww)/2;
    int sy=(GetSystemMetrics(SM_CYSCREEN)-wh)/2;
    if(sx<0)sx=0;if(sy<0)sy=0;
    SetWindowPos(h,NULL,sx,sy,ww,wh,SWP_FRAMECHANGED|SWP_NOZORDER);
    launcherFullscreen=false;
  }
  layoutControls(h);
}
// ---- Intro-Musik: prozedural wie im Spiel (winmm, keine Dateien) ----
// Ruhige Akkordfolge Am-F-C-G mit Arpeggio. Kein Ton-Zwang: M =
// stumm, Skip beendet sie, Fehler = einfach still weiter.
static HWAVEOUT introAud=NULL;
static const int IAUD_SR=22050,IAUD_N=2048,IAUD_BUFS=4;
static short introBuf[IAUD_BUFS][IAUD_N];
static WAVEHDR introHdr[IAUD_BUFS];
static double introAudT=0;
static bool introMuted=false;
static double introSample(){
  double t=introAudT;
  static const double roots[4]={110.0,87.31,130.81,98.0}; // Am F C G
  static const int semis[4][4]={{0,3,7,12},{0,4,7,12},
                                {0,4,7,12},{0,4,7,12}};
  int bar=(int)(t/2.0)%4;
  double root=roots[bar];
  double beat=fmod(t,0.5);
  int step=(int)(t/0.25)%8;
  int arpIdx=step<4?step:7-step;
  double arpHz=root*2*pow(2.0,semis[bar][arpIdx]/12.0);
  double arpEnv=exp(-fmod(t,0.25)*7.0);
  double arp=(sin(2*3.14159265*arpHz*t)
             +0.35*sin(2*3.14159265*arpHz*2*t))*arpEnv*0.20;
  double pad=(sin(2*3.14159265*root*t)
             +sin(2*3.14159265*root*1.5*t)*0.6
             +sin(2*3.14159265*root*2*t)*0.4)*0.10;
  double bass=sin(2*3.14159265*root*0.5*t)*0.14*exp(-beat*2.2);
  double fade=std::min(1.0,t/0.35);
  return (arp+pad+bass)*fade*(introMuted?0:1);
}
static void introAudioFill(int i){
  for(int k=0;k<IAUD_N;k++){
    double v=introSample();
    introAudT+=1.0/IAUD_SR;
    if(v>0.92)v=0.92;if(v<-0.92)v=-0.92;
    introBuf[i][k]=(short)(v*28000);
  }
  introHdr[i].lpData=(char*)introBuf[i];
  introHdr[i].dwBufferLength=IAUD_N*sizeof(short);
  introHdr[i].dwFlags=0;
  waveOutPrepareHeader(introAud,&introHdr[i],sizeof(WAVEHDR));
  waveOutWrite(introAud,&introHdr[i],sizeof(WAVEHDR));
}
static void introAudioStart(){
  WAVEFORMATEX fmt={};
  fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;
  fmt.nSamplesPerSec=IAUD_SR;fmt.wBitsPerSample=16;
  fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=IAUD_SR*2;
  if(waveOutOpen(&introAud,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=0){
    introAud=NULL;return; // kein Ton-Geraet: Intro bleibt still
  }
  for(int i=0;i<IAUD_BUFS;i++)introAudioFill(i);
}
static void introAudioUpdate(){
  if(!introAud)return;
  for(int i=0;i<IAUD_BUFS;i++)
    if(introHdr[i].dwFlags&WHDR_DONE){
      waveOutUnprepareHeader(introAud,&introHdr[i],sizeof(WAVEHDR));
      introAudioFill(i);
    }
}
static void introAudioStop(){
  if(!introAud)return;
  waveOutReset(introAud);
  for(int i=0;i<IAUD_BUFS;i++)
    waveOutUnprepareHeader(introAud,&introHdr[i],sizeof(WAVEHDR));
  waveOutClose(introAud);introAud=NULL;
}
static int activeModCount(){
  int n=0,c=(int)SendMessageA(hMods,LB_GETCOUNT,0,0);
  for(int i=0;i<c;i++)if(SendMessageA(hMods,LB_GETSEL,i,0)>0)n++;
  return n;
}
// Edition uebernehmen: Akzentfarbe/Flugzeug/Himmel + Beschreibung.
// announce=false beim Laden einer Instanz (dort steht die
// Instanz-Meldung in der Beschreibungs-Box).
static void applyEdition(HWND h,bool announce){
  if(!hEd)return;
  int i=comboIndex(hEd);
  if(i<0)i=0;if(i>=(int)EDITIONS.size())i=(int)EDITIONS.size()-1;
  editionIdx=i;
  if(announce){
    setModDesc(h,EDITION_DESC[editionIdx]);
    setStatus(h,"Edition: "+EDITIONS[editionIdx].first+
                ". Bereit zum Starten!");
  }
  InvalidateRect(h,NULL,FALSE); // Szene + Karte neu faerben
  if(hStart)InvalidateRect(hStart,NULL,FALSE);
}
// Intro beenden: Controls einblenden, Szenen-Intro (Flugzeug steigt
// ein) startet jetzt erst, damit der Uebergang lebendig wirkt.
static void startAutoUpdateCheck(HWND h);
static void endIntro(HWND h){
  if(introDone)return;
  introDone=true;
  introAudioStop(); // Musik endet mit dem Intro
  sceneTick=GetTickCount();
  for(HWND c:allControls)ShowWindow(c,SW_SHOW);
  // Nach dem kleinen Intro-Fenster: Vollbild-Launcher wie Minecraft.
  // ESC = Fenster, Alt+Enter/F11 = umschalten.
  setLauncherFullscreen(h,true);
  setStatus(h,"Vollbild-Launcher. ESC = Fenster, Alt+Enter = Vollbild. "
              "Edition waehlen und losfliegen!");
  startAutoUpdateCheck(h); // sucht Update, fragt erst vor Installation
}

// ---------------- Instanz-Einstellungen laden ----------------
static void loadInstanceSettings(HWND h){
  std::string inst=comboText(hInst);
  if(inst.empty())inst="standard";
  std::string dir=exeDir()+"\\instanzen\\"+inst;
  // config.txt: renderer / grafikpaket / aufloesung wiederherstellen
  std::string cfg=readFile(dir+"\\config.txt");
  std::stringstream ss(cfg);std::string line;
  while(std::getline(ss,line)){
    size_t eq=line.find('=');if(eq==std::string::npos)continue;
    std::string k=trim(line.substr(0,eq)),v=trim(line.substr(eq+1));
    if(k=="edition")selectComboId(hEd,EDITIONS,v);
    else if(k=="renderer")selectComboId(hRend,RENDERERS,v);
    else if(k=="aufloesung")selectComboId(hRes,RESOLUTIONS,v);
    else if(k=="grafikpaket")selectComboText(hGfx,v);
    else if(k=="welt")selectComboId(hWelt,WORLDS,v);
    else if(k=="winter")selectComboId(hWinter,WINTERS,v);
    else if(k=="wetter")selectComboId(hWetter,WEATHERS,v);
    else if(k=="shader")selectComboId(hShader,SHADERS,v);
    else if(k=="mp")selectComboId(hMp,MP_MODES,v);
    else if(k=="mp_raum"&&hRoom)SetWindowTextA(hRoom,sanitizeField(v,16,true).c_str());
    else if(k=="mp_ip"&&hIp)SetWindowTextA(hIp,sanitizeField(v,45,false).c_str());
    else if(k=="mp_name"&&hName)SetWindowTextA(hName,sanitizeField(v,16,true).c_str());
  }
  // mods.txt: nur die gespeicherten Mods aktiv (nicht mehr alle!)
  std::vector<std::string> saved=splitComma(readFile(dir+"\\mods.txt"));
  for(size_t i=0;i<mods.size();i++){
    bool on=std::find(saved.begin(),saved.end(),mods[i].folder)!=saved.end();
    SendMessageA(hMods,LB_SETSEL,on?TRUE:FALSE,(LPARAM)i);
  }
  applyEdition(h,false); // gespeicherte Edition faerbt die UI
  char buf[192];
  snprintf(buf,sizeof(buf),
    "Instanz \"%s\" geladen (%s). %d Mod(s) aktiv, %d verfuegbar.",
    inst.c_str(),EDITIONS[editionIdx].first.c_str(),
    activeModCount(),(int)mods.size());
  setModDesc(h,buf);
}
static void refresh(HWND h,const std::string&keepInst=""){
  std::string d=exeDir();std::error_code ec;
  fs::create_directories(d+"\\instanzen\\standard",ec);
  fs::create_directories(d+"\\mods",ec);
  fs::create_directories(d+"\\grafikpakete\\standard",ec);
  std::string curInst=keepInst.empty()?comboText(hInst):keepInst;
  fillCombo(hInst,listDirs(d+"\\instanzen"));
  if(!curInst.empty())selectComboText(hInst,curInst);
  std::string curGfx=comboText(hGfx);
  std::vector<std::string> gfx=listDirs(d+"\\grafikpakete");
  if(gfx.empty())gfx.push_back("standard");
  fillCombo(hGfx,gfx);
  if(!curGfx.empty())selectComboText(hGfx,curGfx);
  // Mods mit Name + Beschreibung aus mod.json
  mods.clear();
  for(auto&folder:listDirs(d+"\\mods")){
    std::string js=readFile(d+"\\mods\\"+folder+"\\mod.json");
    ModInfo m;m.folder=folder;
    m.name=jsonString(js,"name");if(m.name.empty())m.name=folder;
    m.desc=jsonString(js,"beschreibung");
    if(m.desc.empty())m.desc="Kein Beschreibungstext in mod.json.";
    mods.push_back(m);
  }
  SendMessageA(hMods,LB_RESETCONTENT,0,0);
  for(auto&m:mods)SendMessageA(hMods,LB_ADDSTRING,0,(LPARAM)m.name.c_str());
  loadInstanceSettings(h);
}

// ---------------- Spiel starten ----------------
static std::string pendingArgs,pendingDir,pendingEditionName;
static void beginLaunch(HWND h){
  if(launching)return;
  if(gameProcess){
    if(WaitForSingleObject(gameProcess,0)==WAIT_TIMEOUT){
      setStatus(h,"IN-Flight laeuft schon. Erst im Spiel ESC druecken, dann neu starten.");
      return;
    }
    CloseHandle(gameProcess);gameProcess=NULL;
  }
  std::string d=exeDir(),inst=comboText(hInst),gfx=comboText(hGfx);
  if(inst.empty())inst="standard";
  if(gfx.empty())gfx="standard";
  int edIdx=comboIndex(hEd);
  if(edIdx<0)edIdx=0;
  if(edIdx>=(int)EDITIONS.size())edIdx=(int)EDITIONS.size()-1;
  editionIdx=edIdx;
  std::string edition=EDITIONS[edIdx].second;
  pendingEditionName=EDITIONS[edIdx].first;
  std::string renderer=RENDERERS[comboIndex(hRend)].second;
  std::string res=RESOLUTIONS[comboIndex(hRes)].second;
  std::string welt=WORLDS[comboIndex(hWelt)].second;
  std::string winter=WINTERS[comboIndex(hWinter)].second;
  std::string wetter=WEATHERS[comboIndex(hWetter)].second;
  std::string shader=SHADERS[comboIndex(hShader)].second;
  std::string mp=MP_MODES[comboIndex(hMp)].second;
  std::string mpRoom=sanitizeField(editText(hRoom),16,true);
  if(mpRoom.empty())mpRoom="808";
  std::string mpIp=sanitizeField(editText(hIp),45,false);
  std::string mpName=sanitizeField(editText(hName),16,true);
  if(mpName.empty())mpName="MANUEL808";
  if(mp=="direkt"&&mpIp.empty()){
    setStatus(h,"Multiplayer Direkt-IP: erst IP vom Freund eintragen "
                "(oder LAN waehlen). Spiel startet nicht.");
    setModDesc(h,"Direkt-IP braucht die IP des anderen PCs. Im selben "
                 "WLAN reicht LAN + gleicher Raumcode. Internet: Host "
                 "braucht UDP-Port 7777 im Router freigegeben.");
    return;
  }
  std::string game=d+"\\IN-Flight-PC.exe";
  std::error_code ec;
  if(!fs::exists(game,ec)){
    setStatus(h,"IN-Flight-PC.exe fehlt - erst build_all.bat ausfuehren!");
    return;
  }
  fs::create_directories(d+"\\instanzen\\"+inst,ec);
  std::string modList;
  for(size_t i=0;i<mods.size();i++)
    if(SendMessageA(hMods,LB_GETSEL,(WPARAM)i,0)>0){
      if(!modList.empty())modList+=",";modList+=mods[i].folder;
    }
  {
    std::ofstream cfg(d+"\\instanzen\\"+inst+"\\config.txt");
    cfg<<"edition="<<edition<<"\n"<<"renderer="<<renderer<<"\n"
       <<"welt="<<welt<<"\n"<<"winter="<<winter<<"\n"
       <<"wetter="<<wetter<<"\n"<<"shader="<<shader<<"\n"
       <<"mp="<<mp<<"\n"<<"mp_raum="<<mpRoom<<"\n"
       <<"mp_ip="<<mpIp<<"\n"<<"mp_name="<<mpName<<"\n"
       <<"grafikpaket="<<gfx<<"\n"
       <<"instanz="<<inst<<"\n"<<"aufloesung="<<res<<"\n";
    std::ofstream mf(d+"\\instanzen\\"+inst+"\\mods.txt");
    mf<<modList<<"\n";
    if(!cfg||!mf){
      setStatus(h,"Einstellungen konnten nicht gespeichert werden (Ordner schreibgeschuetzt?).");
      return;
    }
  }
  pendingDir=d;
  pendingArgs="\""+game+"\" --edition="+edition+
              " --instanz \""+inst+"\" --renderer "+renderer+
              " --grafik \""+gfx+"\" --aufloesung "+res+
              " --welt="+welt+" --winter="+winter+
              " --wetter="+wetter+" --shader="+shader+
              " --mp="+mp+" --mp-raum="+mpRoom+
              (mpIp.empty()?"":" --mp-ip="+mpIp)+
              " --name="+mpName+
              " --mods \""+modList+"\"";
  launching=true;launchTick=GetTickCount();launchPhase=-1;
  EnableWindow(hStart,FALSE);
  SetWindowTextA(hStart,"TRIEBWERKE STARTEN ...");
  setStatus(h,"Startsequenz: "+pendingEditionName+
              " - Triebwerke laufen hoch ...");
}
static void finishLaunch(HWND h){
  launching=false;
  EnableWindow(hStart,TRUE);
  SetWindowTextA(hStart,"SPIEL STARTEN");
  InvalidateRect(hStart,NULL,FALSE);
  STARTUPINFOA si={};si.cb=sizeof(si);
  PROCESS_INFORMATION pi={};
  std::vector<char>cmd(pendingArgs.begin(),pendingArgs.end());
  cmd.push_back(0);
  if(CreateProcessA(NULL,cmd.data(),NULL,NULL,FALSE,0,NULL,
                    pendingDir.c_str(),&si,&pi)){
    CloseHandle(pi.hThread);
    gameProcess=pi.hProcess;gameStartTick=GetTickCount();
    setStatus(h,pendingEditionName+
      " gestartet. Viel Spass, Kapitaen! (ESC beendet das Spiel)");
  }else{
    char buf[200];
    snprintf(buf,sizeof(buf),
      "Start fehlgeschlagen (Fehler %lu) - build_all.bat erneut ausfuehren.",
      (unsigned long)GetLastError());
    setStatus(h,buf);
  }
}

// ---------------- Deinstallieren ----------------
// Loescht NUR den eigenen entpackten Ordner (mit Marker-Check),
// nie den uebergeordneten Ordner und nie eine ZIP daneben.
// Selbstloeschung: kleine Batch in %TEMP% wartet, bis der Launcher
// zu ist, prueft die Marker nochmal und loescht dann exakt diesen
// Ordner (rmdir /s /q). Danach loescht sie sich selbst.
static void uninstallGame(HWND h){
  if(gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_TIMEOUT){
    MessageBoxA(h,"IN-Flight laeuft noch. Erst das Spiel beenden "
                  "(ESC im Spiel), dann deinstallieren.",
                "IN-Flight deinstallieren",MB_ICONWARNING);
    return;
  }
  std::string dir=exeDir();
  std::error_code ec;
  bool markers=fs::exists(dir+"\\main.cpp",ec)
            &&fs::exists(dir+"\\launcher.cpp",ec)
            &&fs::exists(dir+"\\build_all.bat",ec);
  // ZIP im selben Ordner wuerde mitgeloescht -> abbrechen, damit
  // die ZIP (wie gewuenscht) immer stehen bleibt.
  try{for(auto&e:fs::directory_iterator(dir,ec)){
    std::string fn=e.path().filename().string();
    std::string low=normPathLower(fn);
    if(low.size()>4&&low.substr(low.size()-4)==".zip"){
      MessageBoxA(h,("In diesem Ordner liegt eine ZIP-Datei ("+fn+"). "
        "Sie wuerde mitgeloescht, darum wurde NICHTS geloescht.\n\n"
        "Bitte die ZIP erst in den uebergeordneten Ordner verschieben, "
        "dann Deinstallieren erneut klicken.").c_str(),
        "IN-Flight deinstallieren",MB_ICONWARNING);
      return;
    }
  }}catch(...){} // Scan-Fehler darf Deinstallation nicht crashen
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string reason;
  if(!uninstallPathSafe(dir,profile,markers,reason)){
    std::string msg="Deinstallieren abgebrochen (Sicherheit): "+reason
      +".\n\nOrdner: "+dir
      +"\n\nEs wurde NICHTS geloescht. IN-Flight muss in seinem "
        "eigenen entpackten Ordner liegen (mit main.cpp + "
        "launcher.cpp), nicht direkt in Downloads/Desktop/Root.";
    MessageBoxA(h,msg.c_str(),"IN-Flight deinstallieren",MB_ICONERROR);
    return;
  }
  std::string parent=dir;
  size_t slash=parent.find_last_of("\\/");
  if(slash!=std::string::npos)parent=parent.substr(0,slash);
  std::string msg=
    "IN-Flight wirklich deinstallieren?\n\n"
    "GELOESCHT wird nur dieser Ordner mit allem darin "
    "(Spiel, Launcher, Mods, Instanzen, Einstellungen):\n"+dir+
    "\n\nSTEHEN BLEIBEN:\n- der uebergeordnete Ordner: "+parent+
    "\n- eine ZIP-Datei daneben (falls vorhanden) - daraus kannst "
    "du jederzeit neu entpacken und mit build_all.bat neu bauen."
    "\n\nDas kann nicht rueckgaengig gemacht werden.";
  int answer=MessageBoxA(h,msg.c_str(),"IN-Flight deinstallieren",
                         MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
  if(answer!=IDYES)return;
  int answer2=MessageBoxA(h,
    "Wirklich sicher? Der Ordner oben wird komplett geloescht.",
    "IN-Flight deinstallieren",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
  if(answer2!=IDYES)return;
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir)){
    MessageBoxA(h,"TEMP-Ordner nicht gefunden - nichts geloescht.",
                "IN-Flight deinstallieren",MB_ICONERROR);
    return;
  }
  std::string batch=std::string(tempDir)+"inflight-deinstall-"
                   +std::to_string(GetCurrentProcessId())+".bat";
  {
    std::ofstream bf(batch);
    if(!bf){
      MessageBoxA(h,"Deinstall-Batch konnte nicht geschrieben werden "
                    "- nichts geloescht.",
                  "IN-Flight deinstallieren",MB_ICONERROR);
      return;
    }
    bf<<"@echo off\r\n"
      <<"rem IN-Flight Deinstallation: nur der eigene Ordner.\r\n"
      <<"rem Marker-Check: ohne main.cpp/launcher.cpp wird NICHTS geloescht.\r\n"
      <<"if not exist \""<<dir<<"\\main.cpp\" goto ende\r\n"
      <<"if not exist \""<<dir<<"\\launcher.cpp\" goto ende\r\n"
      <<"set /a versuch=0\r\n"
      <<":warten\r\n"
      <<"ping -n 2 127.0.0.1 >nul\r\n"
      <<"rmdir /s /q \""<<dir<<"\" 2>nul\r\n"
      <<"if not exist \""<<dir<<"\" goto ende\r\n"
      <<"set /a versuch+=1\r\n"
      <<"if %versuch% LSS 12 goto warten\r\n"
      <<":ende\r\n"
      <<"del /q \"%~f0\" 2>nul\r\n";
  }
  std::string cmd="cmd.exe /c \""+batch+"\"";
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char>cmdBuf(cmd.begin(),cmd.end());cmdBuf.push_back(0);
  if(!CreateProcessA(NULL,cmdBuf.data(),NULL,NULL,FALSE,
                     CREATE_NO_WINDOW,NULL,tempDir,&si,&pi)){
    MessageBoxA(h,"Deinstallation konnte nicht gestartet werden "
                  "- nichts geloescht.",
                "IN-Flight deinstallieren",MB_ICONERROR);
    return;
  }
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  MessageBoxA(h,"Deinstallation laeuft: Der Launcher schliesst sich "
                "jetzt, danach wird nur der IN-Flight-Ordner geloescht. "
                "Uebergeordneter Ordner und ZIP bleiben stehen.",
              "IN-Flight deinstallieren",MB_ICONINFORMATION);
  DestroyWindow(h);
}

// ---------------- Update (ZIP) ----------------
// Ablauf: ZIP waehlen -> Inhalt pruefen (checkUpdateZip) -> Bestae-
// tigung -> laufendes Spiel schliessen -> PowerShell-Skript in
// %TEMP% starten (Muster wie Deinstallieren) -> Launcher schliesst
// sich, damit auch IN-Flight-Launcher.exe ersetzt/gebaut werden
// kann. Das Skript wartet aufs Launcher-Ende, entpackt nur nach
// %TEMP%, prueft Marker + Symlinks erneut, sichert alle Dateien,
// die ersetzt werden, kopiert dann in den eigenen Ordner
// (Instanzen/Einstellungen bleiben erhalten), fuehrt
// build_all.bat aus und meldet Erfolg/Fehler im eigenen Fenster.
// Bei jedem Fehler nach dem Kopieren: Rollback aus dem Backup.
// Danach startet es den (neuen oder alten) Launcher wieder.
static const char* UPDATE_PS_SCRIPT=R"INFLIGHT_PS(
param([string]$Dir,[string]$Zip,[int]$LauncherPid)
$ErrorActionPreference='Stop'
# Eigenes Fortschrittsfenster (Konsole bleibt versteckt):
# Prozent gross, Balken, Status-Schritte mit Haken, Log unten.
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$form=New-Object System.Windows.Forms.Form
$form.Text='IN-Flight Update - 808 FORGE'
$form.Size=New-Object System.Drawing.Size(580,470)
$form.StartPosition='CenterScreen'
$form.FormBorderStyle='FixedDialog'
$form.MaximizeBox=$false;$form.MinimizeBox=$false
$form.BackColor=[System.Drawing.Color]::FromArgb(10,28,54)
$form.ForeColor=[System.Drawing.Color]::White
$form.Font=New-Object System.Drawing.Font('Segoe UI',10)
$script:canClose=$false
$form.Add_FormClosing({if(-not $script:canClose){$_.Cancel=$true}})
$lblTitle=New-Object System.Windows.Forms.Label
$lblTitle.Text='IN-FLIGHT UPDATE';$lblTitle.AutoSize=$true
$lblTitle.Font=New-Object System.Drawing.Font('Segoe UI',20,[System.Drawing.FontStyle]::Bold)
$lblTitle.Location=New-Object System.Drawing.Point(24,16)
$form.Controls.Add($lblTitle)
$lblPct=New-Object System.Windows.Forms.Label
$lblPct.Text='0 %';$lblPct.AutoSize=$true
$lblPct.Font=New-Object System.Drawing.Font('Segoe UI',26,[System.Drawing.FontStyle]::Bold)
$lblPct.ForeColor=[System.Drawing.Color]::FromArgb(90,200,255)
$lblPct.Location=New-Object System.Drawing.Point(440,14)
$form.Controls.Add($lblPct)
$lblStep=New-Object System.Windows.Forms.Label
$lblStep.Text='Update wird vorbereitet ...'
$lblStep.Size=New-Object System.Drawing.Size(520,26)
$lblStep.Location=New-Object System.Drawing.Point(24,62)
$form.Controls.Add($lblStep)
$bar=New-Object System.Windows.Forms.ProgressBar
$bar.Minimum=0;$bar.Maximum=100;$bar.Value=0
$bar.Size=New-Object System.Drawing.Size(520,26)
$bar.Location=New-Object System.Drawing.Point(24,92)
$form.Controls.Add($bar)
$script:stepNames=@('Launcher schliessen + ZIP pruefen','ZIP entpacken',
 'Inhalt pruefen + Plan','Alte Dateien sichern (Backup)',
 'Neue Dateien kopieren (Einstellungen bleiben)','Neu bauen (build_all.bat)','Fertig')
$script:stepLabels=@()
for($i=0;$i -lt $script:stepNames.Count;$i++){
  $l=New-Object System.Windows.Forms.Label
  $l.Text='o  '+$script:stepNames[$i]
  $l.Size=New-Object System.Drawing.Size(520,22)
  $l.Location=New-Object System.Drawing.Point(28,(128+$i*24))
  $l.ForeColor=[System.Drawing.Color]::FromArgb(150,185,220)
  $form.Controls.Add($l);$script:stepLabels+=$l
}
$txtLog=New-Object System.Windows.Forms.TextBox
$txtLog.Multiline=$true;$txtLog.ReadOnly=$true
$txtLog.ScrollBars='Vertical'
$txtLog.Size=New-Object System.Drawing.Size(520,74)
$txtLog.Location=New-Object System.Drawing.Point(24,302)
$txtLog.BackColor=[System.Drawing.Color]::FromArgb(6,18,38)
$txtLog.ForeColor=[System.Drawing.Color]::FromArgb(190,225,255)
$txtLog.Font=New-Object System.Drawing.Font('Consolas',8)
$form.Controls.Add($txtLog)
$btnClose=New-Object System.Windows.Forms.Button
$btnClose.Text='Bitte warten ...';$btnClose.Enabled=$false
$btnClose.Size=New-Object System.Drawing.Size(220,38)
$btnClose.Location=New-Object System.Drawing.Point(324,388)
$btnClose.BackColor=[System.Drawing.Color]::FromArgb(0,140,220)
$btnClose.ForeColor=[System.Drawing.Color]::White
$btnClose.FlatStyle='Flat'
$btnClose.Add_Click({$script:canClose=$true;$form.Close()})
$form.Controls.Add($btnClose)
$form.Show();$form.Activate()
[System.Windows.Forms.Application]::DoEvents()
function Say($m,$c='White'){
  Write-Host $m -ForegroundColor $c
  try{$txtLog.AppendText($m+"`r`n")}catch{}
  [System.Windows.Forms.Application]::DoEvents()
}
$script:curIdx=0
function Step($pct,$idx,$msg){
  if($pct -gt $bar.Value){$bar.Value=[Math]::Min(100,[int]$pct)}
  $lblPct.Text=([string]$bar.Value)+' %'
  if($msg){$lblStep.Text=$msg}
  if($idx -ge 0){$script:curIdx=$idx}else{$idx=$script:curIdx}
  for($i=0;$i -lt $script:stepLabels.Count;$i++){
    if($i -lt $idx){$script:stepLabels[$i].Text='[OK]  '+$script:stepNames[$i]
      $script:stepLabels[$i].ForeColor=[System.Drawing.Color]::FromArgb(90,235,160)}
    elseif($i -eq $idx){$script:stepLabels[$i].Text='>>  '+$script:stepNames[$i]
      $script:stepLabels[$i].ForeColor=[System.Drawing.Color]::White}
    else{$script:stepLabels[$i].Text='o  '+$script:stepNames[$i]}
  }
  [System.Windows.Forms.Application]::DoEvents()
}
$Dir=[IO.Path]::GetFullPath($Dir).TrimEnd('\')
$Zip=[IO.Path]::GetFullPath($Zip)
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss'
$Work=Join-Path $env:TEMP ("inflight-update-"+$LauncherPid+"-"+$stamp)
$Stage=Join-Path $Work 'stage'
$Backup=Join-Path $Work 'backup'
$script:createdDirs=@()
$added=@();$backedUp=@();$plan=@()
$modifyStarted=$false;$success=$false;$keepWork=$false
$transcript=$false
function Ensure-ParentDir($fileDest){
  $parent=Split-Path $fileDest -Parent
  if($parent -and -not (Test-Path -LiteralPath $parent)){
    $missing=@();$cur=$parent
    while($cur -and -not (Test-Path -LiteralPath $cur)){
      $missing+=$cur
      $next=Split-Path $cur -Parent
      if($next -eq $cur){break}
      $cur=$next
    }
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    foreach($d in $missing){$script:createdDirs+=$d}
  }
}
function Restore-Backup{
  foreach($rel in $backedUp){
    $src=Join-Path $Backup $rel
    $dest=Join-Path $Dir $rel
    if(Test-Path -LiteralPath $src){
      $parent=Split-Path $dest -Parent
      if($parent -and -not (Test-Path -LiteralPath $parent)){
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
      }
      Copy-Item -LiteralPath $src -Destination $dest -Force
    }
  }
  foreach($rel in $added){
    $dest=Join-Path $Dir $rel
    if(Test-Path -LiteralPath $dest -PathType Leaf){
      Remove-Item -LiteralPath $dest -Force
    }
  }
  foreach($d in ($script:createdDirs | Sort-Object { $_.Length } -Descending)){
    if((Test-Path -LiteralPath $d) -and
       @(Get-ChildItem -LiteralPath $d -Force).Count -eq 0){
      Remove-Item -LiteralPath $d -Force
    }
  }
}
try{
  Step 4 0 'Launcher schliesst sich, ZIP wird geprueft ...'
  Say '=== IN-Flight Update ===' 'Cyan'
  Say ("Ordner: "+$Dir)
  Say ("ZIP:    "+$Zip)
  Say 'Dieses Fenster bitte NICHT schliessen, bis das Update fertig ist.' 'Yellow'
  try{
    Start-Transcript -LiteralPath (Join-Path $Dir 'update-log.txt') -Force | Out-Null
    $transcript=$true
  }catch{}
  $deadline=(Get-Date).AddSeconds(60)
  while((Get-Date) -lt $deadline){
    if(-not (Get-Process -Id $LauncherPid -ErrorAction SilentlyContinue)){break}
    Start-Sleep -Milliseconds 250
  }
  if(Get-Process -Id $LauncherPid -ErrorAction SilentlyContinue){
    throw 'Der Launcher laeuft noch - Update abgebrochen, nichts geaendert.'
  }
  foreach($marker in @('main.cpp','launcher.cpp','build_all.bat')){
    if(-not (Test-Path -LiteralPath (Join-Path $Dir $marker))){
      throw ("Marker-Datei fehlt im Zielordner: "+$marker)
    }
  }
  if(-not (Test-Path -LiteralPath $Zip -PathType Leaf)){
    throw 'Die gewaehlte ZIP-Datei ist nicht mehr da.'
  }
  if(Get-Process -Name 'IN-Flight-PC' -ErrorAction SilentlyContinue){
    throw 'IN-Flight laeuft noch. Erst das Spiel beenden (ESC), dann Update erneut starten.'
  }
  if(Get-Process -Name 'IN-Flight-Launcher' -ErrorAction SilentlyContinue){
    throw 'Ein anderer IN-Flight-Launcher laeuft noch. Erst alle Launcher schliessen, dann Update erneut starten.'
  }
  New-Item -ItemType Directory -Path $Stage -Force | Out-Null
  New-Item -ItemType Directory -Path $Backup -Force | Out-Null
  Step 18 1 'ZIP wird entpackt ...'
  Say 'Entpacke ZIP in einen Temp-Ordner ...'
  try{
    Expand-Archive -LiteralPath $Zip -DestinationPath $Stage -Force
  }catch{
    Say 'Expand-Archive ging nicht, versuche tar.exe ...' 'Yellow'
    Get-ChildItem -LiteralPath $Stage -Force | Remove-Item -Recurse -Force
    $tar=Join-Path $env:SystemRoot 'System32\tar.exe'
    if(-not (Test-Path -LiteralPath $tar)){throw 'Weder Expand-Archive noch tar.exe verfuegbar.'}
    & $tar -xf $Zip -C $Stage
    if($LASTEXITCODE -ne 0){throw 'Entpacken mit tar.exe ist fehlgeschlagen.'}
  }
  $links=@(Get-ChildItem -LiteralPath $Stage -Recurse -Force |
    Where-Object { ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0 })
  if($links.Count -gt 0){throw 'Die ZIP enthaelt Links (Symlinks) - abgelehnt.'}
  $Src=$null
  $hasMarkers={ param($p)
    (Test-Path -LiteralPath (Join-Path $p 'main.cpp')) -and
    (Test-Path -LiteralPath (Join-Path $p 'launcher.cpp')) -and
    (Test-Path -LiteralPath (Join-Path $p 'build_all.bat')) }
  if(& $hasMarkers $Stage){$Src=$Stage}
  else{
    $cands=@(Get-ChildItem -LiteralPath $Stage -Directory -Force |
      Where-Object { & $hasMarkers $_.FullName })
    if($cands.Count -eq 1){$Src=$cands[0].FullName}
  }
  if(-not $Src){
    throw 'In der ZIP fehlen main.cpp/launcher.cpp/build_all.bat (zusammen in einem Ordner). Nichts geaendert.'
  }
  Step 34 2 'Inhalt wird geprueft ...'
  Say ("Update-Quelle: "+$Src)
  $files=@(Get-ChildItem -LiteralPath $Src -Recurse -File -Force)
  if($files.Count -eq 0 -or $files.Count -gt 10000){
    throw 'Unplausible Dateianzahl in der ZIP.'
  }
  $skipped=0
  foreach($f in $files){
    $rel=$f.FullName.Substring($Src.Length).TrimStart('\')
    if($rel -match '(^|\\)\.\.(\\|$)' -or [IO.Path]::IsPathRooted($rel)){
      throw ("Unsicherer Pfad in der ZIP: "+$rel)
    }
    if($rel -match '^(instanzen|__MACOSX|\.git)\\'){ $skipped++; continue }
    if($rel -notmatch '\\' -and $rel -match '\.(zip|log)$'){ $skipped++; continue }
    $dest=Join-Path $Dir $rel
    if(-not $dest.StartsWith($Dir+'\',[StringComparison]::OrdinalIgnoreCase)){
      throw ("Zielpfad ausserhalb des IN-Flight-Ordners: "+$rel)
    }
    if(Test-Path -LiteralPath $dest -PathType Container){
      throw ("Konflikt: "+$rel+" ist im Ziel ein Ordner, in der ZIP eine Datei.")
    }
    $plan+=[pscustomobject]@{Rel=$rel;Src=$f.FullName;Dest=$dest}
  }
  if($plan.Count -eq 0){throw 'Die ZIP enthaelt keine kopierbaren Dateien.'}
  Say ("Dateien im Update: "+$plan.Count+" (uebersprungen: "+$skipped+
       ", Instanzen/Einstellungen bleiben erhalten)")
  Step 46 3 'Alte Dateien werden gesichert ...'
  Say 'Sichere alte Dateien (Backup fuer Rollback) ...'
  foreach($item in $plan){
    if(Test-Path -LiteralPath $item.Dest -PathType Leaf){
      $bDest=Join-Path $Backup $item.Rel
      $bParent=Split-Path $bDest -Parent
      if($bParent -and -not (Test-Path -LiteralPath $bParent)){
        New-Item -ItemType Directory -Path $bParent -Force | Out-Null
      }
      Copy-Item -LiteralPath $item.Dest -Destination $bDest -Force
      $backedUp+=$item.Rel
    }else{
      $added+=$item.Rel
    }
  }
  foreach($exe in @('IN-Flight-PC.exe','IN-Flight-Launcher.exe')){
    if(($backedUp -contains $exe) -or ($added -contains $exe)){continue}
    $exeDest=Join-Path $Dir $exe
    if(Test-Path -LiteralPath $exeDest -PathType Leaf){
      Copy-Item -LiteralPath $exeDest -Destination (Join-Path $Backup $exe) -Force
      $backedUp+=$exe
    }else{
      $added+=$exe
    }
  }
  Say 'Kopiere neue Dateien in den IN-Flight-Ordner ...'
  $modifyStarted=$true
  $copyN=0
  foreach($item in $plan){
    Ensure-ParentDir $item.Dest
    Copy-Item -LiteralPath $item.Src -Destination $item.Dest -Force
    $copyN++
    if(($copyN % 4) -eq 0){
      Step (54+[int](14*$copyN/[Math]::Max(1,$plan.Count))) 4 ('Kopiere Datei '+$copyN+' von '+$plan.Count+' ...')
    }
  }
  Step 68 4 'Kopieren fertig. Jetzt wird neu gebaut ...'
  foreach($marker in @('main.cpp','launcher.cpp','build_all.bat')){
    $srcFile=Join-Path $Src $marker
    $dstFile=Join-Path $Dir $marker
    if((Get-Item -LiteralPath $srcFile).Length -ne
       (Get-Item -LiteralPath $dstFile).Length){
      throw ("Kopieren fehlgeschlagen bei: "+$marker)
    }
  }
  Step 70 5 'Neu bauen laeuft (Konsole versteckt, kann dauern) ...'
  Say 'Baue neu mit build_all.bat (kann ein paar Minuten dauern) ...' 'Cyan'
  $buildStarted=Get-Date
  $buildCmd=Join-Path $Work 'build-update.cmd'
  $buildLog=Join-Path $Work 'build.log'
  $buildErr=Join-Path $Work 'build-err.log'
  "@echo off`r`necho.|call build_all.bat`r`nexit /b %errorlevel%" |
    Set-Content -LiteralPath $buildCmd -Encoding ASCII
  $bp=Start-Process -FilePath 'cmd.exe' -ArgumentList @('/c',('"'+$buildCmd+'"')) `
    -WorkingDirectory $Dir -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput $buildLog -RedirectStandardError $buildErr
  $creep=70
  while(-not $bp.HasExited){
    Start-Sleep -Milliseconds 400
    if($creep -lt 92){$creep++}
    Step $creep 5 'Neu bauen laeuft (Spiel + Launcher + DevLauncher) ...'
  }
  $buildCode=$bp.ExitCode
  foreach($lf in @($buildLog,$buildErr)){
    if(Test-Path -LiteralPath $lf){
      Get-Content -LiteralPath $lf -ErrorAction SilentlyContinue |
        ForEach-Object { Write-Host $_ }
    }
  }
  Step 94 5 'Build fertig, Ergebnis wird geprueft ...'
  if($buildCode -ne 0){
    throw ("build_all.bat ist fehlgeschlagen (Fehlercode "+$buildCode+").")
  }
  foreach($exe in @('IN-Flight-PC.exe','IN-Flight-Launcher.exe')){
    $exePath=Join-Path $Dir $exe
    if(-not (Test-Path -LiteralPath $exePath -PathType Leaf)){
      throw ("Build meldete OK, aber "+$exe+" fehlt.")
    }
    if((Get-Item -LiteralPath $exePath).LastWriteTime -lt $buildStarted.AddSeconds(-2)){
      throw ("Build meldete OK, aber "+$exe+" ist alt (nicht neu gebaut).")
    }
  }
  $success=$true
  Step 100 6 'Update erfolgreich!'
  Say ''
  Say 'UPDATE ERFOLGREICH! Neue Version ist gebaut.' 'Green'
}catch{
  $lblStep.Text='Update fehlgeschlagen - Details unten / im Log.'
  $lblStep.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  $lblPct.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  Say ''
  Say ("UPDATE FEHLGESCHLAGEN: "+$_.Exception.Message) 'Red'
  if($modifyStarted){
    Say 'Mache alles rueckgaengig (Rollback aus dem Backup) ...' 'Yellow'
    try{
      Restore-Backup
      Say 'Rollback fertig: Die alte Version ist wieder da.' 'Green'
    }catch{
      $keepWork=$true
      Say ("ROLLBACK FEHLER: "+$_.Exception.Message) 'Red'
      Say ("Backup bleibt hier liegen: "+$Backup) 'Red'
    }
  }else{
    Say 'Am Spiel wurde nichts veraendert (nur update-log.txt).' 'Yellow'
  }
}
if($transcript){try{Stop-Transcript | Out-Null}catch{}}
if(-not $keepWork){
  try{Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction Stop}
  catch{Say ("Temp-Ordner konnte nicht geloescht werden: "+$Work) 'Yellow'}
}
$launcherExe=Join-Path $Dir 'IN-Flight-Launcher.exe'
if(Test-Path -LiteralPath $launcherExe){
  Say 'Starte den Launcher wieder ...'
  try{Start-Process -FilePath $launcherExe -WorkingDirectory $Dir}
  catch{Say 'Launcher konnte nicht automatisch starten - bitte von Hand starten.' 'Yellow'}
}else{
  Say 'IN-Flight-Launcher.exe fehlt - bitte build_all.bat von Hand ausfuehren.' 'Red'
}
Say 'Fertig. Protokoll: update-log.txt im IN-Flight-Ordner.'
if($success){Step 100 6 'Fertig! Der Launcher startet neu.'}
$btnClose.Text='Schliessen';$btnClose.Enabled=$true
$script:canClose=$true
[System.Windows.Forms.Application]::Run($form)
try{Remove-Item -LiteralPath $PSCommandPath -Force -ErrorAction SilentlyContinue}catch{}
)INFLIGHT_PS";
static DWORD closeGamePid=0;
static BOOL CALLBACK closeGameWindowProc(HWND w,LPARAM){
  DWORD pid=0;GetWindowThreadProcessId(w,&pid);
  if(pid==closeGamePid)PostMessageA(w,WM_CLOSE,0,0);
  return TRUE;
}
// Laufendes Spiel schliessen: erst hoeflich per WM_CLOSE, nach
// 5 Sekunden nur mit ausdruecklicher Erlaubnis hart beenden.
static bool closeRunningGame(HWND h){
  if(!gameProcess)return true;
  if(WaitForSingleObject(gameProcess,0)!=WAIT_TIMEOUT){
    CloseHandle(gameProcess);gameProcess=NULL;return true;
  }
  closeGamePid=GetProcessId(gameProcess);
  if(closeGamePid)EnumWindows(closeGameWindowProc,0);
  if(WaitForSingleObject(gameProcess,5000)==WAIT_TIMEOUT){
    int a=MessageBoxA(h,"Das Spiel reagiert nicht aufs Schliessen. "
                        "Hart beenden? (Nicht gespeicherter Flug geht "
                        "verloren.)",
                      "IN-Flight Update",
                      MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
    if(a!=IDYES)return false;
    TerminateProcess(gameProcess,0);
    if(WaitForSingleObject(gameProcess,3000)==WAIT_TIMEOUT){
      MessageBoxA(h,"Das Spiel laesst sich nicht beenden. Update "
                    "abgebrochen - bitte Spiel von Hand schliessen.",
                  "IN-Flight Update",MB_ICONERROR);
      return false;
    }
  }
  CloseHandle(gameProcess);gameProcess=NULL;
  return true;
}
// ---------------- Auto-Update + Update per Installer ----------------
// Kein Server zum Einrichten: Der Launcher findet neue Setups
// (a) lokal in Downloads/Desktop/eigenem Ordner (Build-Marker in
// der Setup.exe bzw. inflight-update.json daneben) und (b) ueber
// die schon vorhandene Website informer808.de/inflight/update.json
// (Fallback in-flight.netlify.app). Erst FRAGEN, dann installieren.
static const UINT WM_UPDATE_FOUND=WM_APP+77;
static const UINT WM_UPDATE_DOWNLOADED=WM_APP+78;
struct FoundUpdate{
  bool online=false;
  long long build=0;
  std::string version,path,url,sha256,source;
  long long size=0;
};
struct DownloadResult{bool ok=false;std::string path,error;};
static bool autoUpdateStarted=false;
static long long parseBuildAfter(const std::string&s,size_t pos){
  while(pos<s.size()&&!(s[pos]>='0'&&s[pos]<='9'))pos++;
  long long v=0;bool any=false;
  while(pos<s.size()&&s[pos]>='0'&&s[pos]<='9'){
    v=v*10+(s[pos]-'0');pos++;any=true;
    if(v>999999999999LL)return 0;
  }
  return any?v:0;
}
static long long jsonBuildNumber(const std::string&js){
  size_t p=js.find("\"build\"");
  if(p==std::string::npos)return 0;
  p=js.find(':',p);
  return p==std::string::npos?0:parseBuildAfter(js,p+1);
}
static long long setupMarkerBuild(const std::string&path){
  std::ifstream f(path,std::ios::binary|std::ios::ate);
  if(!f)return 0;
  std::streamoff sz=f.tellg();
  if(sz<1024)return 0;
  std::streamoff tail=std::min<std::streamoff>(sz,8192);
  f.seekg(sz-tail);
  std::string buf((size_t)tail,'\0');
  f.read(&buf[0],tail);
  const std::string key="INFLIGHT_SETUP_BUILD=";
  size_t p=buf.rfind(key);
  if(p==std::string::npos)return 0;
  return parseBuildAfter(buf,p+key.size());
}
static bool validSetupFile(const std::string&path,std::string&reason){
  std::error_code ec;
  auto sz=fs::file_size(path,ec);
  if(ec||sz<100000||sz>200ull*1024*1024){
    reason="Datei zu klein/gross fuer ein IN-Flight-Setup";return false;}
  std::ifstream f(path,std::ios::binary);
  char mz[2]={0,0};f.read(mz,2);
  if(mz[0]!='M'||mz[1]!='Z'){
    reason="Keine Windows-.exe (MZ fehlt)";return false;}
  return true;
}
static long long dismissedBuild(){
  std::string t=readFile(exeDir()+"\\update-dismissed.txt");
  return parseBuildAfter(t,0);
}
static void rememberDismissed(long long build){
  std::ofstream f(exeDir()+"\\update-dismissed.txt",std::ios::trunc);
  if(f)f<<build<<"\n";
}
// Setup.exe starten (sie erkennt die vorhandene Installation und
// aktualisiert sie, instanzen\ bleibt). Vorher Spiel schliessen.
static void runSetupInstaller(HWND h,const std::string&setup){
  if(gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_TIMEOUT){
    int a=MessageBoxA(h,"IN-Flight laeuft noch. Spiel jetzt "
                        "schliessen und Update starten?",
                      "IN-Flight Update",
                      MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
    if(a!=IDYES){setStatus(h,"Update abgebrochen (Spiel laeuft).");return;}
    if(!closeRunningGame(h)){
      setStatus(h,"Update abgebrochen (Spiel nicht geschlossen).");return;}
  }
  std::string dir=setup;
  size_t slash=dir.find_last_of("\\/");
  dir=slash==std::string::npos?exeDir():dir.substr(0,slash);
  HINSTANCE r=ShellExecuteA(h,"open",setup.c_str(),NULL,
                            dir.c_str(),SW_SHOWNORMAL);
  if((INT_PTR)r<=32){
    MessageBoxA(h,("Setup konnte nicht gestartet werden:\n"+setup+
                   "\n\nNichts veraendert.").c_str(),
                "IN-Flight Update",MB_ICONERROR);
    return;
  }
  setStatus(h,"Setup laeuft - dort Aktualisieren klicken. "
              "Launcher schliesst sich ...");
  DestroyWindow(h);
}
// --- WinINet dynamisch laden (keine zusaetzliche Linker-Lib) ---
typedef void* HINET;
typedef HINET (WINAPI *PfnInternetOpenA)(const char*,DWORD,const char*,
                                         const char*,DWORD);
typedef HINET (WINAPI *PfnInternetOpenUrlA)(HINET,const char*,const char*,
                                            DWORD,DWORD,DWORD_PTR);
typedef BOOL (WINAPI *PfnInternetReadFile)(HINET,void*,DWORD,DWORD*);
typedef BOOL (WINAPI *PfnInternetCloseHandle)(HINET);
typedef BOOL (WINAPI *PfnInternetSetOptionA)(HINET,DWORD,void*,DWORD);
struct WinInet{
  HMODULE dll=NULL;
  PfnInternetOpenA open=NULL;PfnInternetOpenUrlA openUrl=NULL;
  PfnInternetReadFile read=NULL;PfnInternetCloseHandle close=NULL;
  PfnInternetSetOptionA setOpt=NULL;
  bool load(){
    dll=LoadLibraryA("wininet.dll");if(!dll)return false;
    open=(PfnInternetOpenA)GetProcAddress(dll,"InternetOpenA");
    openUrl=(PfnInternetOpenUrlA)GetProcAddress(dll,"InternetOpenUrlA");
    read=(PfnInternetReadFile)GetProcAddress(dll,"InternetReadFile");
    close=(PfnInternetCloseHandle)GetProcAddress(dll,"InternetCloseHandle");
    setOpt=(PfnInternetSetOptionA)GetProcAddress(dll,"InternetSetOptionA");
    return open&&openUrl&&read&&close;
  }
};
static bool httpsHostAllowed(const std::string&url){
  if(url.rfind("https://",0)!=0)return false;
  std::string rest=url.substr(8);
  size_t slash=rest.find('/');
  std::string host=normPathLower(rest.substr(0,slash));
  return host=="informer808.de"||host=="www.informer808.de"
      ||host=="in-flight.netlify.app";
}
static bool fetchUrlText(const std::string&url,std::string&out){
  WinInet wi;if(!wi.load())return false;
  HINET ses=wi.open("IN-Flight-Launcher/2.0",1,NULL,NULL,0);
  if(!ses)return false;
  DWORD to=3500;
  if(wi.setOpt){wi.setOpt(ses,2,&to,sizeof(to));
                wi.setOpt(ses,6,&to,sizeof(to));}
  HINET req=wi.openUrl(ses,url.c_str(),NULL,0,
                       0x80000000|0x04000000,0); // Reload, kein Cache
  if(!req){wi.close(ses);return false;}
  char buf[4096];DWORD got=0;out.clear();
  while(wi.read(req,buf,sizeof(buf),&got)&&got>0){
    out.append(buf,got);
    if(out.size()>65536){out.clear();break;}
  }
  wi.close(req);wi.close(ses);
  return out.find("\"build\"")!=std::string::npos;
}
static std::string sha256OfFile(const std::string&path){
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir))return "";
  std::string outFile=std::string(tempDir)+"inflight-hash-"
                     +std::to_string(GetCurrentProcessId())+".txt";
  std::string esc;
  for(char c:path){if(c=='\'')esc+="''";else esc+=c;}
  std::string cmd="powershell.exe -NoProfile -Command \""
    "(Get-FileHash -Algorithm SHA256 -LiteralPath '"+esc+"').Hash\" > \""
    +outFile+"\"";
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char>cb(cmd.begin(),cmd.end());cb.push_back(0);
  if(!CreateProcessA(NULL,cb.data(),NULL,NULL,FALSE,CREATE_NO_WINDOW,
                     NULL,NULL,&si,&pi))return "";
  WaitForSingleObject(pi.hProcess,30000);
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  std::string h=trim(readFile(outFile));
  DeleteFileA(outFile.c_str());
  for(char&c:h)if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');
  return h.size()==64?h:std::string();
}
static bool downloadSetup(const FoundUpdate&u,std::string&outPath,
                          std::string&error){
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string dl=std::string(profile)+"\\Downloads";
  std::error_code ec;
  if(!fs::is_directory(dl,ec))dl=exeDir();
  outPath=dl+"\\IN-Flight-Setup.exe";
  std::string tmp=outPath+".download";
  WinInet wi;
  if(!wi.load()){error="wininet.dll nicht verfuegbar";return false;}
  HINET ses=wi.open("IN-Flight-Launcher/2.0",1,NULL,NULL,0);
  if(!ses){error="Keine Internetverbindung";return false;}
  DWORD to=20000;
  if(wi.setOpt){wi.setOpt(ses,2,&to,sizeof(to));
                wi.setOpt(ses,6,&to,sizeof(to));}
  HINET req=wi.openUrl(ses,u.url.c_str(),NULL,0,
                       0x80000000|0x04000000,0);
  if(!req){wi.close(ses);error="Download konnte nicht starten";return false;}
  std::ofstream f(tmp,std::ios::binary|std::ios::trunc);
  if(!f){wi.close(req);wi.close(ses);
         error="Downloads-Ordner nicht beschreibbar";return false;}
  char buf[32768];DWORD got=0;long long total=0;bool ok=true;
  while(wi.read(req,buf,sizeof(buf),&got)&&got>0){
    f.write(buf,got);total+=got;
    if(total>200LL*1024*1024){ok=false;break;}
  }
  f.close();wi.close(req);wi.close(ses);
  std::string reason;
  if(!ok||!validSetupFile(tmp,reason)){
    DeleteFileA(tmp.c_str());
    error="Heruntergeladene Datei ungueltig ("+reason+")";return false;
  }
  if(u.size>0&&total!=u.size){
    DeleteFileA(tmp.c_str());
    error="Download unvollstaendig (Groesse passt nicht)";return false;
  }
  if(u.sha256.size()==64){
    std::string h=sha256OfFile(tmp);
    std::string want=u.sha256;
    for(char&c:want)if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');
    if(h!=want){DeleteFileA(tmp.c_str());
      error="Pruefsumme (SHA256) passt nicht - abgebrochen";return false;}
  }
  // Vorhandene Setup.exe ersetzen (laufende wird umbenannt)
  if(!MoveFileExA(tmp.c_str(),outPath.c_str(),
                  MOVEFILE_REPLACE_EXISTING|MOVEFILE_COPY_ALLOWED)){
    std::string alt=dl+"\\IN-Flight-Setup-neu.exe";
    if(!MoveFileExA(tmp.c_str(),alt.c_str(),
                    MOVEFILE_REPLACE_EXISTING|MOVEFILE_COPY_ALLOWED)){
      error="Setup konnte nicht in Downloads gelegt werden";return false;
    }
    outPath=alt;
  }
  return true;
}
static void scanLocalUpdates(FoundUpdate&best){
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string dir=exeDir();
  std::string parent=dir;
  size_t slash=parent.find_last_of("\\/");
  if(slash!=std::string::npos&&slash>2)parent=parent.substr(0,slash);
  std::vector<std::string> dirs={dir,parent,
    std::string(profile)+"\\Downloads",
    std::string(profile)+"\\Desktop"};
  std::vector<std::string> seen;
  for(std::string d:dirs){
    std::string nd=normPathLower(d);
    if(std::find(seen.begin(),seen.end(),nd)!=seen.end())continue;
    seen.push_back(nd);
    std::error_code ec;
    if(!fs::is_directory(d,ec))continue;
    for(auto&e:fs::directory_iterator(d,ec)){
      std::error_code ec2;
      if(!e.is_regular_file(ec2))continue;
      std::string name=e.path().filename().string();
      std::string low=normPathLower(name);
      std::string path=e.path().string();
      long long build=0;std::string setupPath;
      if(low.rfind("in-flight-setup",0)==0
         &&low.size()>4&&low.substr(low.size()-4)==".exe"){
        build=setupMarkerBuild(path);setupPath=path;
      }else if(low=="inflight-update.json"||low=="update.json"){
        std::string js=readFile(path);
        build=jsonBuildNumber(js);
        std::string fn=jsonString(js,"setup");
        if(fn.empty())fn=jsonString(js,"file");
        if(fn.find('\\')==std::string::npos
           &&fn.find('/')==std::string::npos&&!fn.empty())
          setupPath=d+"\\"+fn;
      }
      if(build>INFLIGHT_BUILD&&build>best.build&&!setupPath.empty()){
        std::string reason;
        if(!validSetupFile(setupPath,reason))continue;
        best=FoundUpdate();
        best.online=false;best.build=build;best.path=setupPath;
        best.version=INFLIGHT_VERSION;
        best.source="gefunden in "+d;
      }
    }
  }
}
static void scanOnlineUpdate(FoundUpdate&best){
  const char* manifests[]={
    "https://informer808.de/inflight/update.json",
    "https://in-flight.netlify.app/inflight/update.json"};
  for(const char*m:manifests){
    std::string js;
    if(!fetchUrlText(m,js))continue;
    long long build=jsonBuildNumber(js);
    if(build<=INFLIGHT_BUILD||build<best.build)continue;
    std::string url=jsonString(js,"setup_url");
    if(url.empty())url=jsonString(js,"url");
    if(url.empty())url="IN-Flight-Setup.exe";
    if(url.rfind("https://",0)!=0){ // relativ zum Manifest
      std::string base=m;
      url=base.substr(0,base.find_last_of('/')+1)+url;
    }
    if(!httpsHostAllowed(url))continue;
    FoundUpdate cand;
    cand.online=true;cand.build=build;cand.url=url;
    cand.version=jsonString(js,"version");
    if(cand.version.empty())cand.version=INFLIGHT_VERSION;
    cand.sha256=jsonString(js,"sha256");
    size_t sp=js.find("\"size\"");
    if(sp!=std::string::npos){
      sp=js.find(':',sp);
      if(sp!=std::string::npos)cand.size=parseBuildAfter(js,sp+1);
    }
    cand.source="von informer808.de";
    best=cand;
    return;
  }
}
static DWORD WINAPI autoUpdateThread(LPVOID param){
  HWND h=(HWND)param;
  Sleep(1200); // erst Vollbild-Launcher zeigen, dann fragen
  FoundUpdate best;
  scanLocalUpdates(best);
  scanOnlineUpdate(best); // nur neuer als lokal gewinnt
  if(best.build>INFLIGHT_BUILD&&best.build>dismissedBuild()
     &&IsWindow(h)){
    FoundUpdate* copy=new FoundUpdate(best);
    if(!PostMessageA(h,WM_UPDATE_FOUND,0,(LPARAM)copy))delete copy;
  }
  return 0;
}
static void startAutoUpdateCheck(HWND h){
  if(autoUpdateStarted)return;
  autoUpdateStarted=true;
  std::error_code ec;
  if(fs::exists(exeDir()+"\\keine-update-pruefung.txt",ec))return;
  HANDLE t=CreateThread(NULL,0,autoUpdateThread,(LPVOID)h,0,NULL);
  if(t)CloseHandle(t);
}
struct DownloadJob{HWND h;FoundUpdate u;};
static DWORD WINAPI downloadThread(LPVOID param){
  DownloadJob* job=(DownloadJob*)param;
  DownloadResult* r=new DownloadResult();
  r->ok=downloadSetup(job->u,r->path,r->error);
  if(IsWindow(job->h)){
    if(!PostMessageA(job->h,WM_UPDATE_DOWNLOADED,0,(LPARAM)r))delete r;
  }else delete r;
  delete job;
  return 0;
}
static void handleFoundUpdate(HWND h,FoundUpdate* u){
  if(!u)return;
  std::string msg=
    "Ein IN-Flight-Update ist verfuegbar!\n\n"
    "Installiert: "+std::string(INFLIGHT_VERSION)+" (Build "
    +std::to_string(INFLIGHT_BUILD)+")\n"
    "Neu: "+u->version+" (Build "+std::to_string(u->build)+") "
    +u->source+"\n\n"
    +(u->online
      ?"Soll der Launcher das neue Setup jetzt herunterladen "
       "(nach Downloads) und das Update starten?\n"
      :"Soll das Update aus dieser Setup-Datei jetzt starten?\n"
       +u->path+"\n")
    +"\nEinstellungen (instanzen) bleiben erhalten. "
     "Nein = diese Version nicht mehr fragen "
     "(manuell geht immer ueber den UPDATE-Knopf).";
  int a=MessageBoxA(h,msg.c_str(),"IN-Flight Update verfuegbar",
                    MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON1);
  if(a!=IDYES){
    rememberDismissed(u->build);
    setStatus(h,"Update spaeter. Manuell jederzeit ueber UPDATE.");
    delete u;return;
  }
  if(u->online){
    setStatus(h,"Update wird heruntergeladen ...");
    DownloadJob* job=new DownloadJob{h,*u};
    HANDLE t=CreateThread(NULL,0,downloadThread,job,0,NULL);
    if(t)CloseHandle(t);
    else{delete job;
      MessageBoxA(h,"Download konnte nicht starten.",
                  "IN-Flight Update",MB_ICONERROR);}
  }else{
    runSetupInstaller(h,u->path);
  }
  delete u;
}
static void updateGame(HWND h){
  if(launching){
    MessageBoxA(h,"Das Spiel startet gerade. Kurz warten, dann "
                  "Update erneut klicken.",
                "IN-Flight Update",MB_ICONWARNING);
    return;
  }
  std::string dir=exeDir();
  std::string parent=dir;
  size_t slash=parent.find_last_of("\\/");
  if(slash!=std::string::npos&&slash>2)parent=parent.substr(0,slash);
  // Downloads ist der wahrscheinlichste Ort fuer die neue Setup.exe
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string downloads=std::string(profile)+"\\Downloads";
  std::error_code ec0;
  std::string initialDir=fs::is_directory(downloads,ec0)?downloads:parent;
  // Dateidialog: comdlg32 dynamisch laden, damit build_all.bat
  // keine zusaetzliche Linker-Lib braucht (wie bei der DPI-Funktion).
  HMODULE dlg=LoadLibraryA("comdlg32.dll");
  typedef BOOL (WINAPI *PfnGetOpenFileNameA)(LPOPENFILENAMEA);
  PfnGetOpenFileNameA getOpenFile=dlg?(PfnGetOpenFileNameA)
    GetProcAddress(dlg,"GetOpenFileNameA"):NULL;
  if(!getOpenFile){
    MessageBoxA(h,"Dateidialog nicht verfuegbar (comdlg32.dll). "
                  "Nichts veraendert.",
                "IN-Flight Update",MB_ICONERROR);
    return;
  }
  char fileBuf[MAX_PATH]={0};
  char filter[]="IN-Flight Update: Setup.exe oder ZIP (*.exe;*.zip)\0*.exe;*.zip\0"
                "IN-Flight-Setup.exe (*.exe)\0*.exe\0"
                "Update-ZIP (*.zip)\0*.zip\0"
                "Alle Dateien (*.*)\0*.*\0\0";
  char dlgTitle[]="Neues IN-Flight-Setup (oder Update-ZIP) waehlen";
  OPENFILENAMEA ofn={};
  ofn.lStructSize=sizeof(ofn);
  ofn.hwndOwner=h;
  ofn.lpstrFilter=filter;
  ofn.nFilterIndex=1;
  ofn.lpstrFile=fileBuf;
  ofn.nMaxFile=MAX_PATH;
  ofn.lpstrInitialDir=initialDir.c_str();
  ofn.lpstrTitle=dlgTitle;
  ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR
           |OFN_HIDEREADONLY|OFN_EXPLORER;
  if(!getOpenFile(&ofn)){
    setStatus(h,"Update abgebrochen (keine Datei gewaehlt).");
    return;
  }
  std::string chosen=fileBuf;
  std::string chosenLower=normPathLower(chosen);
  bool isExe=chosenLower.size()>4
    &&chosenLower.substr(chosenLower.size()-4)==".exe";
  bool isZip=chosenLower.size()>4
    &&chosenLower.substr(chosenLower.size()-4)==".zip";
  if(isExe){
    // Update per neuem Installer: Setup erkennt die vorhandene
    // Installation selbst und aktualisiert sie (instanzen bleibt).
    std::string reason;
    if(!validSetupFile(chosen,reason)){
      MessageBoxA(h,("Das ist kein gueltiges IN-Flight-Setup: "+reason
        +"\n\nDatei: "+chosen+"\n\nEs wurde NICHTS veraendert.").c_str(),
        "IN-Flight Update",MB_ICONERROR);
      return;
    }
    long long build=setupMarkerBuild(chosen);
    std::string base=chosenLower.substr(
      chosenLower.find_last_of('\\')+1);
    bool looksLikeSetup=base.find("in-flight")!=std::string::npos
                     &&base.find("setup")!=std::string::npos;
    if(build==0&&!looksLikeSetup){
      MessageBoxA(h,("Diese .exe sieht nicht nach IN-Flight-Setup aus "
        "(Name und Build-Marker fehlen):\n"+chosen+
        "\n\nBitte die neue IN-Flight-Setup.exe waehlen. "
        "Nichts veraendert.").c_str(),
        "IN-Flight Update",MB_ICONERROR);
      return;
    }
    std::string msg=
      "IN-Flight mit diesem Installer updaten?\n\nSetup: "+chosen+"\n"
      +(build>0
        ?"Setup-Build: "+std::to_string(build)
         +"  (installiert: "+std::to_string(INFLIGHT_BUILD)+")\n"
        :"Setup-Build: unbekannt (aelteres Setup ohne Marker)\n")
      +"\nSo laeuft es:\n"
       "- Laufendes Spiel wird vorher geschlossen (mit Nachfrage).\n"
       "- Das Setup-Fenster oeffnet sich (Postman-Stil): dort "
       "Aktualisieren klicken, Fortschritt mit Prozent.\n"
       "- Einstellungen (instanzen) und Mods bleiben erhalten.\n"
       "- Danach im Setup direkt IN-Flight starten.";
    if(build>0&&build<=INFLIGHT_BUILD)
      msg+="\n\nACHTUNG: Dieses Setup ist NICHT neuer als deine "
           "installierte Version.";
    int answer=MessageBoxA(h,msg.c_str(),"IN-Flight Update",
                           MB_YESNO|MB_ICONQUESTION
                           |(build>0&&build<=INFLIGHT_BUILD
                             ?MB_DEFBUTTON2:MB_DEFBUTTON1));
    if(answer!=IDYES){setStatus(h,"Update abgebrochen.");return;}
    runSetupInstaller(h,chosen);
    return;
  }
  if(!isZip){
    MessageBoxA(h,"Bitte die neue IN-Flight-Setup.exe oder eine "
                  "Update-ZIP waehlen. Nichts veraendert.",
                "IN-Flight Update",MB_ICONERROR);
    return;
  }
  // ZIP-Weg wie bisher: erst Zielordner-Sicherheit pruefen.
  std::error_code ec;
  bool markers=fs::exists(dir+"\\main.cpp",ec)
            &&fs::exists(dir+"\\launcher.cpp",ec)
            &&fs::exists(dir+"\\build_all.bat",ec);
  std::string reason;
  if(!uninstallPathSafe(dir,profile,markers,reason)){
    MessageBoxA(h,("Update abgebrochen (Sicherheit): "+reason
      +".\n\nOrdner: "+dir
      +"\n\nEs wurde NICHTS veraendert. IN-Flight muss in seinem "
        "eigenen entpackten Ordner liegen (mit main.cpp + "
        "launcher.cpp + build_all.bat).").c_str(),
      "IN-Flight Update",MB_ICONERROR);
    return;
  }
  std::string zip=chosen;
  ZipCheckResult check;
  if(!checkUpdateZip(zip,dir,check)){
    MessageBoxA(h,("Update abgebrochen: "+check.error
      +"\n\nZIP: "+zip+"\n\nEs wurde NICHTS veraendert.").c_str(),
      "IN-Flight Update",MB_ICONERROR);
    setStatus(h,"Update-ZIP abgelehnt: "+check.error);
    return;
  }
  char sizeBuf[64];
  snprintf(sizeBuf,sizeof(sizeBuf),"%.1f MB",
           check.totalSize/(1024.0*1024.0));
  std::string msg=
    "IN-Flight aus dieser ZIP updaten?\n\nZIP: "+zip+
    "\nInhalt geprueft: "+std::to_string(check.fileCount)+
    " Dateien, "+sizeBuf+" entpackt"+
    (check.prefix.empty()
       ?" (Dateien direkt in der ZIP)."
       :" (Ordner in der ZIP: "+check.prefix+").")+
    "\n\nSo laeuft es:\n"
    "- Laufendes Spiel wird vorher geschlossen (mit Nachfrage).\n"
    "- Der Launcher schliesst sich und startet danach neu, damit "
    "auch er selbst ersetzt werden kann.\n"
    "- Ein Update-Fenster entpackt die ZIP, sichert die alten "
    "Dateien als Backup und kopiert die neuen in:\n"+dir+
    "\n- Instanzen/Einstellungen bleiben erhalten.\n"
    "- Danach baut build_all.bat alles neu. Bei einem Fehler "
    "wird automatisch die alte Version wiederhergestellt "
    "(Rollback).\n"
    "- Eigenes Update-Fenster mit Prozent + Fortschrittsbalken, "
    "kein Terminal. Protokoll: update-log.txt.";
  int answer=MessageBoxA(h,msg.c_str(),"IN-Flight Update",
                         MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);
  if(answer!=IDYES){
    setStatus(h,"Update abgebrochen.");
    return;
  }
  if(gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_TIMEOUT){
    int a=MessageBoxA(h,"IN-Flight laeuft noch. Spiel jetzt "
                        "schliessen und Update starten?",
                      "IN-Flight Update",
                      MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
    if(a!=IDYES){
      setStatus(h,"Update abgebrochen (Spiel laeuft noch).");
      return;
    }
    if(!closeRunningGame(h)){
      setStatus(h,"Update abgebrochen (Spiel nicht geschlossen).");
      return;
    }
  }
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir)){
    MessageBoxA(h,"TEMP-Ordner nicht gefunden - nichts veraendert.",
                "IN-Flight Update",MB_ICONERROR);
    return;
  }
  std::string script=std::string(tempDir)+"inflight-update-"
                    +std::to_string(GetCurrentProcessId())+".ps1";
  {
    std::ofstream sf(script,std::ios::binary);
    if(!sf){
      MessageBoxA(h,"Update-Skript konnte nicht geschrieben werden "
                    "- nichts veraendert.",
                  "IN-Flight Update",MB_ICONERROR);
      return;
    }
    sf<<UPDATE_PS_SCRIPT;
    if(!sf){
      MessageBoxA(h,"Update-Skript konnte nicht geschrieben werden "
                    "- nichts veraendert.",
                  "IN-Flight Update",MB_ICONERROR);
      return;
    }
  }
  char sysDir[MAX_PATH]={0};
  std::string powershell="powershell.exe";
  if(GetSystemDirectoryA(sysDir,MAX_PATH-1))
    powershell=std::string(sysDir)
              +"\\WindowsPowerShell\\v1.0\\powershell.exe";
  std::string cmd="\""+powershell+"\" -NoProfile -WindowStyle Hidden "
                  "-ExecutionPolicy Bypass -File \""+script+"\" -Dir \""+dir
                  +"\" -Zip \""+zip+"\" -LauncherPid "
                  +std::to_string(GetCurrentProcessId());
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char>cmdBuf(cmd.begin(),cmd.end());cmdBuf.push_back(0);
  // Keine Konsole: Das PS-Skript zeigt sein eigenes Fenster mit
  // Prozent + Balken + Schritten, Terminal bleibt versteckt.
  if(!CreateProcessA(NULL,cmdBuf.data(),NULL,NULL,FALSE,
                     CREATE_NO_WINDOW,NULL,tempDir,&si,&pi)){
    char buf[256];
    snprintf(buf,sizeof(buf),
      "Update konnte nicht gestartet werden (Fehler %lu) - "
      "nichts veraendert.",(unsigned long)GetLastError());
    MessageBoxA(h,buf,"IN-Flight Update",MB_ICONERROR);
    return;
  }
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  setStatus(h,"Update laeuft im eigenen Fenster. Launcher "
              "schliesst sich und startet danach neu ...");
  DestroyWindow(h);
}

// ---------------- Zeichnen ----------------
static COLORREF mix(COLORREF a,COLORREF b,double t){
  if(t<0)t=0;if(t>1)t=1;
  return RGB((int)(GetRValue(a)+(GetRValue(b)-GetRValue(a))*t),
             (int)(GetGValue(a)+(GetGValue(b)-GetGValue(a))*t),
             (int)(GetBValue(a)+(GetBValue(b)-GetBValue(a))*t));
}
static double easeOut(double t){if(t<0)t=0;if(t>1)t=1;return 1-pow(1-t,3);}
// Akzentfarbe der aktuellen Edition (UI, Flugzeug, Start-Button)
static COLORREF editionAccent(){
  switch(editionIdx){
    case 1:return RGB(255,110,30);  // Kampfjet: Orange
    case 2:return RGB(255,180,60);  // Classic: Gold
    case 3:return RGB(155,85,255);  // Ultra: Violett
    default:return RGB(0,170,255);  // V1: 808-Blau
  }
}
static void fillRound(HDC dc,RECT rc,int rad,COLORREF col){
  HBRUSH br=CreateSolidBrush(col);HPEN pen=CreatePen(PS_SOLID,1,col);
  HGDIOBJ ob=SelectObject(dc,br),op=SelectObject(dc,pen);
  RoundRect(dc,rc.left,rc.top,rc.right,rc.bottom,rad,rad);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(br);DeleteObject(pen);
}
static void strokeRound(HDC dc,RECT rc,int rad,COLORREF col,int width=1){
  HPEN pen=CreatePen(PS_SOLID,width,col);
  HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
  RoundRect(dc,rc.left,rc.top,rc.right,rc.bottom,rad,rad);
  SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
}
static void fillRectC(HDC dc,RECT rc,COLORREF col){
  HBRUSH br=CreateSolidBrush(col);FillRect(dc,&rc,br);DeleteObject(br);
}
static void text(HDC dc,int x,int y,const char*s,HFONT f,COLORREF col){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,col);
  HGDIOBJ of=SelectObject(dc,f);
  RECT rc={x,y,x+900,y+80};
  DrawTextA(dc,s,-1,&rc,DT_LEFT|DT_SINGLELINE|DT_NOCLIP);
  SelectObject(dc,of);
}
static void textCenter(HDC dc,int cx,int y,const char*s,HFONT f,COLORREF col){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,col);
  HGDIOBJ of=SelectObject(dc,f);
  RECT rc={cx-500,y,cx+500,y+120};
  DrawTextA(dc,s,-1,&rc,DT_CENTER|DT_SINGLELINE|DT_NOCLIP);
  SelectObject(dc,of);
}
static void poly(HDC dc,POINT*pts,int n,COLORREF fill,COLORREF pen=CLR_INVALID){
  HBRUSH br=CreateSolidBrush(fill);
  HPEN pn=pen==CLR_INVALID?NULL:CreatePen(PS_SOLID,1,pen);
  HGDIOBJ ob=SelectObject(dc,br);
  HGDIOBJ op=SelectObject(dc,pn?(HGDIOBJ)pn:GetStockObject(NULL_PEN));
  Polygon(dc,pts,n);
  SelectObject(dc,ob);SelectObject(dc,op);
  DeleteObject(br);if(pn)DeleteObject(pn);
}
static void ell(HDC dc,int x0,int y0,int x1,int y1,COLORREF fill){
  HBRUSH br=CreateSolidBrush(fill);
  HGDIOBJ ob=SelectObject(dc,br),op=SelectObject(dc,GetStockObject(NULL_PEN));
  Ellipse(dc,x0,y0,x1,y1);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(br);
}
// Linie mit Farbe + Staerke (Panel-Linien, Glas-Reflexe, Details)
static void lineC(HDC dc,int x0,int y0,int x1,int y1,COLORREF col,int w=1){
  HPEN pen=CreatePen(PS_SOLID,w,col);
  HGDIOBJ op=SelectObject(dc,pen);
  MoveToEx(dc,x0,y0,NULL);LineTo(dc,x1,y1);
  SelectObject(dc,op);DeleteObject(pen);
}
// Weicher Schatten: mehrere versetzte, immer hellere Rundrechtecke
// (GDI hat kein Alpha - die Abstufung simuliert den Blur).
static void softShadow(HDC dc,RECT rc,int rad,int depth=5){
  for(int i=depth;i>=1;i--){
    int o=i*2;
    fillRound(dc,{rc.left+o/2,rc.top+o,rc.right+o/2,rc.bottom+o},rad,
              mix(RGB(4,12,26),RGB(30,58,92),1.0-(double)i/(depth+1)));
  }
}
// Liquid-Glass-Panel: vertikaler Verlauf (fein, 2px-Schritte),
// helle Oberkante, diagonaler Glas-Schimmer, Doppel-Rahmen.
// sheenX verschiebt den Schimmer (animiert oder statisch).
static void glassPanel(HDC dc,RECT rc,int rad,COLORREF top,COLORREF bot,
                       COLORREF border,int bw=1,int sheenX=-100000){
  softShadow(dc,rc,rad,4);
  HRGN rgn=CreateRoundRectRgn(rc.left,rc.top,rc.right+1,rc.bottom+1,rad,rad);
  SelectClipRgn(dc,rgn);
  int hh=rc.bottom-rc.top;if(hh<1)hh=1;
  for(int y=rc.top;y<rc.bottom;y+=2){
    double t=(double)(y-rc.top)/hh;
    // Verlauf mit leichtem S-Knick = edler als linear
    double tt=t*t*(3-2*t);
    fillRectC(dc,{rc.left,y,rc.right,y+2},mix(top,bot,tt));
  }
  // Glas-Schimmer: schraeger Lichtstreifen, wandert mit sheenX
  int sx=sheenX==-100000?rc.left+(rc.right-rc.left)/4:sheenX;
  int sw=(rc.right-rc.left)/3+30;
  POINT sh[]={{sx,rc.bottom},{sx+sw/2,rc.top},
              {sx+sw,rc.top},{sx+sw/2,rc.bottom}};
  poly(dc,sh,4,mix(top,RGB(255,255,255),0.13));
  POINT sh2[]={{sx+sw+14,rc.bottom},{sx+sw+14+sw/4,rc.top},
               {sx+sw+14+sw/3,rc.top},{sx+sw+14+sw/6,rc.bottom}};
  poly(dc,sh2,4,mix(top,RGB(255,255,255),0.07));
  // helle Oberkante + dunkle Unterkante = Glas-Dicke
  fillRectC(dc,{rc.left+rad/2,rc.top+1,rc.right-rad/2,rc.top+3},
            mix(top,RGB(255,255,255),0.55));
  fillRectC(dc,{rc.left+rad/2,rc.bottom-3,rc.right-rad/2,rc.bottom-1},
            mix(bot,RGB(0,0,0),0.35));
  SelectClipRgn(dc,NULL);DeleteObject(rgn);
  strokeRound(dc,rc,rad,border,bw);
  strokeRound(dc,{rc.left+1,rc.top+1,rc.right-1,rc.bottom-1},rad>2?rad-2:rad,
              mix(border,RGB(255,255,255),0.35),1);
}
// Text mit weichem Schatten (2 versetzte, dunkle Kopien)
static void textShadow(HDC dc,int x,int y,const char*s,HFONT f,COLORREF col){
  text(dc,x+2,y+2,s,f,RGB(3,10,22));
  text(dc,x+1,y+1,s,f,mix(col,RGB(3,10,22),0.55));
  text(dc,x,y,s,f,col);
}
// Kleines Badge/Pill (z. B. "V2 BETA") mit Verlauf + Punkt
static void badge(HDC dc,int x,int y,int w,int h,const char*label,
                  COLORREF fill,COLORREF fg,bool dotPulse,DWORD now){
  RECT rc={x,y,x+w,y+h};
  softShadow(dc,rc,h/2,3);
  HRGN rgn=CreateRoundRectRgn(x,y,x+w+1,y+h+1,h,h);
  SelectClipRgn(dc,rgn);
  for(int yy=y;yy<y+h;yy+=2)
    fillRectC(dc,{x,yy,x+w,yy+2},
              mix(mix(fill,RGB(255,255,255),0.35),mix(fill,RGB(0,0,0),0.18),
                  (double)(yy-y)/h));
  fillRectC(dc,{x+h/2,y+1,x+w-h/2,y+3},mix(fill,RGB(255,255,255),0.7));
  SelectClipRgn(dc,NULL);DeleteObject(rgn);
  strokeRound(dc,rc,h/2,mix(fill,RGB(255,255,255),0.45),1);
  int dx=x+11,dy=y+h/2;
  if(dotPulse&&(now/600)%2==0)ell(dc,dx-6,dy-6,dx+6,dy+6,mix(fill,RGB(255,255,255),0.55));
  ell(dc,dx-3,dy-3,dx+3,dy+3,fg);
  textCenter(dc,x+w/2+7,y+(h-20)/2,label,fTiny,fg);
}
// Linkes Bild wie ein echter Gameplay-Screenshot (Verfolgerkamera):
// Tag-Himmel, Sonne, Wolken, Berge, See, Stadt, Terminal + Tower,
// Bahn 09 in Perspektive und das Flugzeug gross von hinten-oben,
// wie man es im Spiel sieht. Dazu ein kleines HUD-Panel wie im Spiel.
static void drawScene(HDC dc,DWORD now){
  DWORD sceneStart=sceneTick?sceneTick:startTick;
  double intro=easeOut((now-sceneStart)/1400.0);
  double launch=launching?easeOut((now-launchTick)/1400.0):0;
  COLORREF accent=editionAccent();
  const int SW=CARD_X-16; // Szenen-Breite links von der Karte
  // Himmel-Verlauf pro Edition: V1 Tag, Kampfjet Stahl-Daemmerung,
  // Classic warmer Retro-Abend, Ultra tiefes Violett-Blau.
  static const COLORREF SKY_TOP[4]={RGB(46,118,205),RGB(38,62,104),
                                    RGB(196,110,70),RGB(44,34,110)};
  static const COLORREF SKY_MID[4]={RGB(168,214,248),RGB(130,160,200),
                                    RGB(250,196,140),RGB(130,120,220)};
  static const COLORREF SKY_LOW[4]={RGB(214,238,252),RGB(190,205,225),
                                    RGB(255,226,180),RGB(190,180,245)};
  int ei=editionIdx<0?0:(editionIdx>3?3:editionIdx);
  for(int y=0;y<H;y+=2){
    double t=(double)y/H;
    COLORREF c=t<0.62?mix(SKY_TOP[ei],SKY_MID[ei],t/0.62)
                      :mix(SKY_MID[ei],SKY_LOW[ei],(t-0.62)/0.38);
    fillRectC(dc,{0,y,SW,y+2},c);
  }
  // Sonne mit mehrschichtigem Halo (pulsiert ganz leicht)
  {
    int scx=SW-94,scy=92;
    int pulseR=4+(int)(sin(now/1400.0)*3);
    ell(dc,scx-92-pulseR,scy-92-pulseR,scx+92+pulseR,scy+92+pulseR,
        mix(SKY_TOP[ei],RGB(255,240,180),0.22));
    ell(dc,scx-74,scy-74,scx+74,scy+74,mix(SKY_TOP[ei],RGB(255,244,190),0.42));
    ell(dc,scx-58,scy-58,scx+58,scy+58,RGB(255,244,190));
    ell(dc,scx-40,scy-40,scx+40,scy+40,RGB(255,252,225));
    ell(dc,scx-24,scy-30,scx+8,scy-2,RGB(255,255,255)); // Glanzpunkt
  }
  // Wolken ziehen vorbei
  for(int i=0;i<5;i++){
    int bx=(int)fmod(now*(0.010+i*0.004)+i*260.0,SW+360.0)-180;
    int cy=74+i*62+(i%2)*22;
    COLORREF cc=RGB(250,253,255),sh=RGB(196,220,242);
    ell(dc,bx-88,cy-14,bx+88,cy+28,mix(sh,SKY_MID[ei],0.35)); // weiche Kante
    ell(dc,bx-86,cy-20,bx+86,cy+24,sh);                      // Unterseite
    ell(dc,bx-70,cy-34,bx+40,cy+16,cc);
    ell(dc,bx-8,cy-28,bx+92,cy+18,cc);
    ell(dc,bx-52,cy-40,bx+6,cy-8,RGB(255,255,255));          // Lichtkuppel
    ell(dc,bx+18,cy-34,bx+64,cy-6,RGB(255,255,255));
  }
  // Ferne Berge mit Schnee
  POINT m1[]={{0,430},{90,300},{170,430}};
  POINT m2[]={{110,430},{225,268},{340,430}};
  POINT m3[]={{300,430},{420,318},{SW,430}};
  poly(dc,m1,3,RGB(96,128,168));poly(dc,m2,3,RGB(82,114,156));
  poly(dc,m3,3,RGB(104,136,176));
  POINT sn1[]={{205,296},{225,268},{246,296},{234,288},{225,298},{215,288}};
  poly(dc,sn1,6,RGB(248,252,255));
  POINT sn2[]={{74,322},{90,300},{107,322},{97,315},{90,324},{82,315}};
  poly(dc,sn2,6,RGB(248,252,255));
  lineC(dc,225,268,340,430,RGB(150,178,212),2); // Grat-Licht
  lineC(dc,90,300,170,430,RGB(150,178,212),2);
  lineC(dc,420,318,SW,430,RGB(160,186,216),2);
  for(int i=0;i<5;i++) // Dunst am Horizont (Atmosphaere)
    fillRectC(dc,{0,404+i*5,SW,409+i*5},
              mix(SKY_LOW[ei],RGB(120,150,180),0.25+i*0.13));
  // Boden / Wiese
  fillRectC(dc,{0,428,SW,H},RGB(86,156,74));
  for(int y=428;y<H;y+=3)
    fillRectC(dc,{0,y,SW,y+3},mix(RGB(92,164,78),RGB(46,108,50),(y-428)/292.0));
  // Maehstreifen in Perspektive (wie am echten Flugplatz)
  for(int i=0;i<7;i++){
    int x0=i*86-30;
    POINT ms[]={{x0,H},{x0+43,H},{SW/2+(x0+43-SW/2)/4,432},
                {SW/2+(x0-SW/2)/4,432}};
    if(i%2==0)poly(dc,ms,4,RGB(98,172,82));
  }
  // Wolken-Schatten ziehen ueber den Boden (gleiche Bewegung wie oben)
  for(int i=0;i<5;i++){
    int bx=(int)fmod(now*(0.010+i*0.004)+i*260.0,SW+360.0)-180;
    int sy=486+i*44;
    ell(dc,bx-30,sy-13,bx+150,sy+15,RGB(58,122,58));
    ell(dc,bx-10,sy-9,bx+128,sy+11,RGB(52,114,54));
  }
  // See links
  ell(dc,-76,514,216,666,RGB(214,196,150)); // Sandufer
  ell(dc,-70,520,210,660,RGB(44,128,196));
  ell(dc,-44,536,176,638,mix(RGB(52,140,205),SKY_MID[ei],0.35));
  ell(dc,-20,552,140,616,RGB(104,188,238));
  // Sonnen-Reflex: wandernde helle Streifen auf dem Wasser
  for(int i=0;i<6;i++){
    int ry=556+i*15;
    int rx=6+(int)fmod(now*0.02+i*47.0,90.0);
    int rl=34-i*3;
    fillRound(dc,{rx,ry,rx+rl,ry+3},2,RGB(210,240,255));
    fillRound(dc,{rx+rl+12,ry+4,rx+rl+30,ry+6},2,RGB(170,222,252));
  }
  // Glitzern: deterministische Punkte, funkeln im Takt
  for(int i=0;i<42;i++){
    int lx=-30+((i*67)%215),ly=542+((i*37)%102);
    double dx=(lx-70)/140.0,dy=(ly-590)/68.0;
    if(dx*dx+dy*dy>0.82)continue; // nur auf der Wasserflaeche
    int tw=(int)((now/230)+i*7)%5;
    if(tw==0){ // heller Funke mit Kreuz
      ell(dc,lx-2,ly-2,lx+2,ly+2,RGB(255,255,255));
      lineC(dc,lx-6,ly,lx+6,ly,RGB(220,246,255),1);
      lineC(dc,lx,ly-4,lx,ly+4,RGB(220,246,255),1);
    }else if(tw==1)ell(dc,lx-2,ly-1,lx+3,ly+2,RGB(190,232,255));
  }
  // Stadt rechts am Horizont
  for(int i=0;i<9;i++){
    int bx=SW-190+i*22,bh=44+((i*37)%70);
    COLORREF bc=mix(RGB(118,140,170),RGB(172,190,212),(i%4)/4.0);
    fillRectC(dc,{bx,428-bh,bx+18,428},bc);
    fillRectC(dc,{bx+13,428-bh,bx+18,428},mix(bc,RGB(40,60,90),0.35)); // Schattenseite
    fillRectC(dc,{bx-1,428-bh-3,bx+19,428-bh},mix(bc,RGB(255,255,255),0.35)); // Dachkante
    for(int wy=428-bh+8;wy<420;wy+=14)
      for(int wx=0;wx<2;wx++){
        bool lit=((i*5+wy/14+wx*3+(int)(now/2600))%4)!=0;
        fillRectC(dc,{bx+3+wx*8,wy,bx+7+wx*8,wy+6},
                  lit?RGB(255,226,150):RGB(96,124,156));
      }
  }
  // Antenne mit blinkendem Beacon auf dem hoechsten Haus
  lineC(dc,SW-62,356,SW-62,330,RGB(90,104,124),2);
  if((now/1100)%2==0){
    ell(dc,SW-69,320,SW-55,334,RGB(255,150,140));
    ell(dc,SW-66,323,SW-58,331,RGB(255,60,50));
  }
  // Terminal + Tower + Hangar (wie im Spiel rechts von der Bahn)
  fillRectC(dc,{SW-168,392,SW-28,452},RGB(205,214,226));
  fillRectC(dc,{SW-168,392,SW-28,402},RGB(30,110,205));
  fillRectC(dc,{SW-162,408,SW-34,438},RGB(110,190,235));
  for(int i=0;i<6;i++)fillRectC(dc,{SW-158+i*22,408,SW-154+i*22,438},RGB(70,96,128));
  // Glas-Reflexe schraeg ueber die Terminal-Front
  for(int i=0;i<3;i++)
    lineC(dc,SW-150+i*38,438,SW-128+i*38,408,RGB(215,244,255),3);
  fillRectC(dc,{SW-168,446,SW-28,452},RGB(150,160,174)); // Sockel-Schatten
  fillRectC(dc,{SW-140,438,SW-104,446},RGB(120,130,144)); // Jetbridge
  fillRectC(dc,{SW-96,330,SW-78,392},RGB(228,232,238));       // Tower
  fillRectC(dc,{SW-104,314,SW-70,334},RGB(40,110,175));
  fillRectC(dc,{SW-108,310,SW-66,316},RGB(80,88,100));
  lineC(dc,SW-100,332,SW-84,316,RGB(200,238,255),3); // Tower-Glas-Reflex
  if((now/900)%2==0){ // Tower-Beacon
    ell(dc,SW-94,300,SW-80,314,RGB(255,160,150));
    ell(dc,SW-90,304,SW-84,310,RGB(255,70,60));
  }
  lineC(dc,SW-87,310,SW-87,300,RGB(90,98,110),2);
  fillRectC(dc,{SW-214,414,SW-172,452},RGB(165,172,182));     // Hangar
  fillRectC(dc,{SW-214,414,SW-172,422},RGB(90,140,195));
  for(int i=0;i<4;i++) // Hangar-Tor-Linien
    lineC(dc,SW-206+i*10,424,SW-206+i*10,450,RGB(128,136,148),1);
  // Apron + Taxiway
  POINT ap[]={{SW-230,452},{SW,452},{SW,520},{SW-180,520}};
  poly(dc,ap,4,RGB(128,132,140));
  // Bahn 09 in Perspektive (Mitte), Markierungen + Lichter
  POINT rwg[]={{104,H},{SW-104,H},{SW/2+60,444},{SW/2-60,444}};
  poly(dc,rwg,4,RGB(66,84,74)); // dunkler Saum = Bahn hebt sich ab
  POINT rw[]={{120,H},{SW-120,H},{SW/2+52,448},{SW/2-52,448}};
  poly(dc,rw,4,RGB(44,48,56));
  for(int y=452;y<H;y+=8) // Asphalt-Verlauf zur Kamera hin heller
    fillRectC(dc,{120+(SW/2-52-120)*(H-y)/(H-452),y,
                  SW-120-(SW/2-52-120)*(H-y)/(H-452),y+4},
              mix(RGB(52,57,66),RGB(38,42,50),(double)(y-452)/(H-452)));
  // weisse Kantenlinien in Perspektive
  POINT el1[]={{126,H},{136,H},{SW/2-46,450},{SW/2-50,450}};
  POINT el2[]={{SW-136,H},{SW-126,H},{SW/2+46,450},{SW/2+50,450}};
  poly(dc,el1,4,RGB(232,238,244));poly(dc,el2,4,RGB(232,238,244));
  // Aufsetzzonen-Markierungen (zwei dicke Balkenpaare)
  for(int s2=-1;s2<=1;s2+=2){
    POINT tz[]={{SW/2+s2*66-14,566},{SW/2+s2*66+14,566},
                {SW/2+s2*80+16,606},{SW/2+s2*80-16,606}};
    poly(dc,tz,4,RGB(240,244,248));
  }
  for(int i=0;i<7;i++){ // Mittellinie
    double t=i/7.0,t2=t+0.07;
    int y1=H-(int)(t*(H-452)),y2=H-(int)(t2*(H-452));
    int w1=(int)(7*(1-t)+2);
    fillRectC(dc,{SW/2-w1/2,y2,SW/2+w1/2,y1},RGB(248,250,252));
  }
  for(int i=0;i<6;i++){ // Schwelle
    int x=SW/2-44+i*16;
    POINT th[]={{x,466},{x+9,466},{x+12,492},{x-3,492}};
    poly(dc,th,4,RGB(248,250,252));
  }
  int pulse=(int)((now/170)%8);
  for(int i=0;i<8;i++){ // Randlichter laufen
    double t=i/7.0;int y=H-(int)(t*(H-452));
    int lx=(int)(112+t*(SW/2-52-112)),rx=(int)(SW-112-t*(SW/2-52-112));
    bool hot=(i==pulse)||launching;
    int r=hot?6:4;
    if(hot){ // Licht-Halo um das aktive Randlicht
      ell(dc,lx-13,y-13,lx+13,y+13,RGB(70,120,150));
      ell(dc,rx-13,y-13,rx+13,y+13,RGB(70,120,150));
    }
    ell(dc,lx-r,y-r,lx+r,y+r,hot?RGB(215,250,255):RGB(90,190,235));
    ell(dc,rx-r,y-r,rx+r,y+r,hot?RGB(215,250,255):RGB(90,190,235));
    ell(dc,lx-1,y-2,lx+2,y+1,RGB(255,255,255));
    ell(dc,rx-1,y-2,rx+2,y+1,RGB(255,255,255));
  }
  // Baeume als dunkle Dreiecke
  for(int i=0;i<26;i++){
    int tx=(i*83+30)%SW,ty=470+((i*47)%190);
    if(tx>100&&tx<SW-100&&ty>500)continue; // nicht auf der Bahn
    int th=22+((i*13)%18);
    ell(dc,tx-13,ty+2,tx+17,ty+10,RGB(50,110,52)); // Baum-Schatten
    POINT tr[]={{tx-11,ty},{tx+11,ty},{tx,ty-th}};
    poly(dc,tr,3,RGB(30,88,44));
    POINT tr2[]={{tx-11,ty},{tx,ty},{tx,ty-th}}; // Sonnenseite heller
    poly(dc,tr2,3,RGB(52,128,62));
    POINT tr3[]={{tx-6,ty-th/2},{tx+6,ty-th/2},{tx,ty-th-6}};
    poly(dc,tr3,3,RGB(40,110,54));
    fillRectC(dc,{tx-2,ty,tx+2,ty+7},RGB(96,64,38));
  }
  // Flugzeug gross von hinten-oben (Verfolgerkamera wie im Spiel),
  // steigt beim Intro ein und hebt bei der Startsequenz ab.
  // Speed-Linien waehrend der Startsequenz (Geschwindigkeits-Gefuehl)
  if(launching){
    for(int i=0;i<14;i++){
      int ly=(int)((i*97+now/3)%H);
      int lx=(int)((i*173)%SW);
      int len=40+(int)(launch*90);
      fillRectC(dc,{lx,ly,lx+len,ly+3},RGB(240,250,255));
    }
  }
  double bob=sin(now/850.0)*4;
  double sc=(0.86+0.14*intro)*(1.0-0.30*launch);
  double shake=launching?sin(now/28.0)*2.0*launch:0; // leichtes Vibrieren
  int cx=(int)(SW/2+launch*40+shake);
  int cy=(int)(372+(1-intro)*150-launch*215+bob*(1-launch)+shake*0.6);
  auto PX=[&](double dx){return (int)(cx+dx*sc);};
  auto PY=[&](double dy){return (int)(cy+dy*sc);};
  // Weicher Schatten auf der Bahn (wird beim Abheben kleiner/heller)
  {
    int shOff=(int)(launch*26);
    double shSc=1.0-launch*0.35;
    for(int i=3;i>=1;i--){
      int hw=(int)(150*shSc)+i*14,hh=(int)(15*shSc)+i*4;
      int scx2=cx+shOff,scy2=PY(164)+shOff/2;
      ell(dc,scx2-hw,scy2-hh,scx2+hw,scy2+hh,
          mix(RGB(44,48,56),RGB(16,20,26),0.28+0.16*(3-i)-launch*0.15));
    }
  }
  // Kondensstreifen / Abgas
  if(launching||launch>0){
    for(int s2=-1;s2<=1;s2+=2){
      POINT ct[]={{PX(s2*62-11),PY(66)},{PX(s2*62+11),PY(66)},
                  {PX(s2*88+26),PY(216)},{PX(s2*88-26),PY(216)}};
      poly(dc,ct,4,RGB(205,230,248)); // aussen weich
      POINT ct2[]={{PX(s2*62-6),PY(66)},{PX(s2*62+6),PY(66)},
                   {PX(s2*84+13),PY(200)},{PX(s2*84-13),PY(200)}};
      poly(dc,ct2,4,RGB(248,252,255)); // Kern hell
    }
  }
  COLORREF wingC=RGB(226,234,244),wingD=RGB(178,192,210);
  POINT wl[]={{PX(-238),PY(38)},{PX(-30),PY(-6)},{PX(-30),PY(34)},{PX(-218),PY(66)}};
  POINT wr[]={{PX(238),PY(38)},{PX(30),PY(-6)},{PX(30),PY(34)},{PX(218),PY(66)}};
  poly(dc,wl,4,wingC,RGB(140,160,185));poly(dc,wr,4,wingD,RGB(140,160,185));
  // Panel-Linien + Klappen-Trennung + helle Vorderkante
  for(int s2=-1;s2<=1;s2+=2){
    lineC(dc,PX(s2*34),PY(2),PX(s2*226),PY(42),RGB(255,255,255),2);
    lineC(dc,PX(s2*40),PY(24),PX(s2*214),PY(58),RGB(150,170,196),1);
    lineC(dc,PX(s2*110),PY(8),PX(s2*104),PY(48),RGB(150,170,196),1);
    lineC(dc,PX(s2*168),PY(20),PX(s2*164),PY(56),RGB(150,170,196),1);
    // Spoiler-Felder
    for(int i=0;i<3;i++)
      fillRound(dc,{PX(s2*(70+i*34))-9,PY(16+i*6),PX(s2*(70+i*34))+9,PY(24+i*6)},
                3,mix(wingC,RGB(120,145,175),0.35));
  }
  // Winglets in Editions-Farbe + Nav-Lichter
  POINT gl[]={{PX(-238),PY(38)},{PX(-224),PY(6)},{PX(-206),PY(10)},{PX(-218),PY(66)}};
  POINT gr[]={{PX(238),PY(38)},{PX(224),PY(6)},{PX(206),PY(10)},{PX(218),PY(66)}};
  poly(dc,gl,4,accent);poly(dc,gr,4,accent);
  lineC(dc,PX(-230),PY(14),PX(-222),PY(58),RGB(255,255,255),2);
  lineC(dc,PX(230),PY(14),PX(222),PY(58),RGB(255,255,255),2);
  // Nav-Lichter mit Halo (links rot, rechts gruen - wie echt)
  ell(dc,PX(-252),PY(24),PX(-222),PY(52),RGB(150,70,70));
  ell(dc,PX(222),PY(24),PX(252),PY(52),RGB(60,150,95));
  ell(dc,PX(-244),PY(30),PX(-228),PY(46),RGB(255,60,60));
  ell(dc,PX(228),PY(30),PX(244),PY(46),RGB(50,235,120));
  ell(dc,PX(-240),PY(33),PX(-233),PY(40),RGB(255,220,220));
  ell(dc,PX(233),PY(33),PX(240),PY(40),RGB(220,255,235));
  // Weisser Doppel-Strobe an den Fluegelspitzen (echtes Blinkmuster)
  {
    DWORD ph=now%1400;
    if(ph<70||(ph>170&&ph<240)){
      ell(dc,PX(-256),PY(22),PX(-220),PY(54),RGB(205,232,250));
      ell(dc,PX(220),PY(22),PX(256),PY(54),RGB(205,232,250));
      ell(dc,PX(-248),PY(28),PX(-226),PY(48),RGB(255,255,255));
      ell(dc,PX(226),PY(28),PX(248),PY(48),RGB(255,255,255));
    }
  }
  // Triebwerke
  for(int s2=-1;s2<=1;s2+=2){
    int ex=PX(s2*96),ey=PY(56);
    // Glow hinter dem Triebwerk (staerker in der Startsequenz)
    if(launching){
      int gr2=(int)(34+launch*26+sin(now/90.0)*4);
      ell(dc,ex-gr2,ey+6,ex+gr2,ey+6+gr2,
          mix(mix(accent,RGB(255,170,60),0.55),RGB(245,250,255),0.45));
      ell(dc,ex-gr2/2,ey+16,ex+gr2/2,ey+16+gr2/2,RGB(255,214,130));
    }
    ell(dc,PX(s2*96-24),PY(28),PX(s2*96+24),PY(84),RGB(196,208,224));
    ell(dc,PX(s2*96-24),PY(28),PX(s2*96+4),PY(84),RGB(232,240,248)); // Lichtseite
    ell(dc,PX(s2*96-17),PY(52),PX(s2*96+17),PY(84),RGB(30,40,58));   // Einlass
    // Fan-Blaetter drehen sich (schneller beim Start)
    {
      double ang=now/(launching?55.0:260.0);
      int fx2=ex,fy2=PY(68);
      for(int b=0;b<6;b++){
        double a=ang+b*1.047;
        lineC(dc,fx2,fy2,fx2+(int)(cos(a)*13*sc),fy2+(int)(sin(a)*10*sc),
              RGB(150,175,205),2);
      }
      ell(dc,fx2-4,fy2-4,fx2+4,fy2+4,RGB(220,232,245)); // Spinner
    }
    fillRectC(dc,{PX(s2*96-24),PY(76),PX(s2*96+24),PY(82)},accent);
    lineC(dc,PX(s2*96-20),PY(36),PX(s2*96+20),PY(36),RGB(255,255,255),2);
  }
  // Rumpf (Ellipse) + Fensterband + Zierstreifen + Cockpit
  static const COLORREF FUSE[4]={RGB(246,250,253),RGB(196,206,218),
                                 RGB(252,240,214),RGB(232,230,250)};
  ell(dc,PX(-42),PY(-128),PX(42),PY(96),FUSE[ei]);
  ell(dc,PX(8),PY(-120),PX(42),PY(88),mix(FUSE[ei],RGB(110,135,170),0.38)); // Schattenseite
  ell(dc,PX(-42),PY(-128),PX(-2),PY(96),RGB(255,255,255));                  // Lichtseite
  ell(dc,PX(-30),PY(58),PX(30),PY(96),mix(FUSE[ei],RGB(120,145,180),0.30)); // Bauch-Schatten
  // Querstreifen hinten (innerhalb der Rumpf-Ellipse) + weisse Linie
  fillRectC(dc,{PX(-36),PY(40),PX(36),PY(50)},accent);
  fillRectC(dc,{PX(-34),PY(52),PX(34),PY(55)},RGB(255,255,255));
  // Fensterreihen links/rechts mit Glanzpunkt (wie von hinten-oben)
  for(int s2=-1;s2<=1;s2+=2)
    for(int i=0;i<8;i++){
      int wy=-72+i*15;
      fillRound(dc,{PX(s2*30-5),PY(wy),PX(s2*30+5),PY(wy+9)},4,RGB(22,60,106));
      fillRound(dc,{PX(s2*30-3),PY(wy+1),PX(s2*30+1),PY(wy+4)},2,RGB(150,215,250));
    }
  // Tueren (Umriss) vorne + hinten
  for(int s2=-1;s2<=1;s2+=2){
    strokeRound(dc,{PX(s2*30-7),PY(-92),PX(s2*30+7),PY(-66)},5,RGB(150,170,195),1);
    strokeRound(dc,{PX(s2*30-7),PY(52),PX(s2*30+7),PY(76)},5,RGB(150,170,195),1);
  }
  // WLAN-Dom + Antenne auf dem Rumpf
  ell(dc,PX(-11),PY(-46),PX(11),PY(-28),mix(FUSE[ei],RGB(160,180,205),0.4));
  POINT ant[]={{PX(-2),PY(6)},{PX(2),PY(6)},{PX(0),PY(-8)}};
  poly(dc,ant,3,RGB(90,110,140));
  // Cockpit mit Rahmen + diagonalem Glanz
  ell(dc,PX(-27),PY(-118),PX(27),PY(-80),RGB(14,48,92));
  ell(dc,PX(-24),PY(-115),PX(24),PY(-84),RGB(24,78,132));
  lineC(dc,PX(-16),PY(-88),PX(4),PY(-112),RGB(190,235,255),3);
  lineC(dc,PX(2),PY(-86),PX(16),PY(-106),RGB(140,205,248),2);
  lineC(dc,PX(0),PY(-116),PX(0),PY(-84),RGB(10,36,70),2); // Mittelsteg
  // Leitwerk mit 808
  POINT fin[]={{PX(-7),PY(52)},{PX(7),PY(52)},{PX(16),PY(118)},{PX(-16),PY(118)}};
  poly(dc,fin,4,accent);
  POINT finL[]={{PX(-7),PY(52)},{PX(0),PY(52)},{PX(0),PY(118)},{PX(-16),PY(118)}};
  poly(dc,finL,4,mix(accent,RGB(255,255,255),0.28)); // Lichtseite
  lineC(dc,PX(-13),PY(112),PX(13),PY(112),RGB(255,255,255),2);
  // Weisse Chevrons auf dem Leitwerk (808-Schrift waere zu breit)
  lineC(dc,PX(-9),PY(84),PX(0),PY(74),RGB(255,255,255),3);
  lineC(dc,PX(0),PY(74),PX(9),PY(84),RGB(255,255,255),3);
  lineC(dc,PX(-10),PY(98),PX(0),PY(88),RGB(255,255,255),3);
  lineC(dc,PX(0),PY(88),PX(10),PY(98),RGB(255,255,255),3);
  POINT stab[]={{PX(-96),PY(100)},{PX(96),PY(100)},{PX(78),PY(122)},{PX(-78),PY(122)}};
  poly(dc,stab,4,wingC,RGB(140,160,185));
  POINT stl[]={{PX(-96),PY(100)},{PX(-74),PY(100)},{PX(-62),PY(122)},{PX(-78),PY(122)}};
  POINT str2[]={{PX(96),PY(100)},{PX(74),PY(100)},{PX(62),PY(122)},{PX(78),PY(122)}};
  poly(dc,stl,4,accent);poly(dc,str2,4,accent); // Hoehenleitwerk-Spitzen
  // Roter Beacon oben: Doppelpuls wie am echten Flugzeug
  {
    DWORD ph=now%1600;
    if(ph<110||(ph>230&&ph<340)){
      ell(dc,PX(-14),PY(-147),PX(14),PY(-121),RGB(245,190,185));
      ell(dc,PX(-7),PY(-142),PX(7),PY(-126),RGB(255,70,60));
      ell(dc,PX(-3),PY(-139),PX(2),PY(-133),RGB(255,235,230));
    }else ell(dc,PX(-5),PY(-140),PX(5),PY(-128),RGB(190,80,80));
  }
  // Titel als Glas-Chip oben links (wie HUD im Spiel)
  int tx=34-(int)((1-intro)*40);
  {
    int sheen=tx-60+(int)fmod(now*0.045,520.0); // Schimmer wandert
    glassPanel(dc,{tx-14,30,tx+330,150},22,RGB(20,54,98),RGB(6,22,48),
               accent,2,sheen);
  }
  fillRound(dc,{tx-14,52,tx-9,128},3,accent); // Akzent-Balken links
  textShadow(dc,tx+6,42,"808 FORGE",fLabel,RGB(255,196,64));
  badge(dc,tx+224,40,94,26,"V2 BETA",RGB(255,176,32),RGB(58,34,0),true,now);
  textShadow(dc,tx,62,"IN-FLIGHT",fTitle,RGB(255,255,255));
  // News-Zeile wie im grossen Launcher (aktuelle Inhalte)
  ell(dc,tx+4,133,tx+10,139,RGB(90,235,160));
  text(dc,tx+16,124,"NEU: 92 Flugzeuge - 17 Maps - 12 Missionen",
       fTiny,RGB(175,222,252));
  // Editions-Badge unter dem Titel (wie Versions-Anzeige im Launcher)
  glassPanel(dc,{tx-14,162,tx+330,204},14,RGB(18,48,88),RGB(7,24,50),
             mix(accent,RGB(120,190,245),0.4),1);
  fillRound(dc,{tx-2,172,tx+8,194},5,accent);
  fillRound(dc,{tx-2,172,tx+8,178},3,mix(accent,RGB(255,255,255),0.5));
  text(dc,tx+18,166,EDITIONS[ei].first.c_str(),fLabel,RGB(255,255,255));
  text(dc,tx+18,186,EDITION_TAG[ei],fTiny,mix(accent,RGB(255,255,255),0.45));
  // Editionen-Karten unten links (klickbar, wie Spielmodi-Auswahl)
  for(int i=0;i<4;i++){
    int kx=ED_CARD_X+i*(ED_CARD_W+ED_CARD_GAP);
    RECT kr={kx,ED_CARD_Y,kx+ED_CARD_W,ED_CARD_Y+ED_CARD_H};
    bool sel=i==ei,hov=i==hoverEdition;
    COLORREF ca=i==0?RGB(0,170,255):i==1?RGB(255,110,30)
                   :i==2?RGB(255,180,60):RGB(155,85,255);
    if(hov&&!sel){kr.top-=3;kr.bottom-=3;} // Hover: Karte hebt sich
    if(sel){ // Glow-Rahmen um die aktive Edition
      strokeRound(dc,{kr.left-3,kr.top-3,kr.right+3,kr.bottom+3},16,
                  mix(ca,RGB(10,30,60),0.45),3);
    }
    glassPanel(dc,kr,14,
               sel?mix(RGB(22,58,104),ca,0.22):hov?RGB(20,52,96):RGB(12,36,70),
               sel?RGB(10,32,66):RGB(6,22,46),
               sel?ca:hov?RGB(130,200,250):RGB(70,130,190),sel?2:1,
               sel?kr.left-40+(int)fmod(now*0.05,240.0):-100000);
    // Farb-Streifen oben mit Verlauf in der Editions-Farbe
    for(int gx=kr.left+10;gx<kr.right-10;gx+=4)
      fillRectC(dc,{gx,kr.top+8,gx+4,kr.top+13},
                mix(mix(ca,RGB(255,255,255),0.4),ca,
                    (double)(gx-kr.left)/ED_CARD_W));
    if(sel){ // Haekchen oben rechts = aktiv
      ell(dc,kr.right-22,kr.top+16,kr.right-6,kr.top+32,ca);
      lineC(dc,kr.right-18,kr.top+24,kr.right-15,kr.top+28,RGB(255,255,255),2);
      lineC(dc,kr.right-15,kr.top+28,kr.right-10,kr.top+20,RGB(255,255,255),2);
    }
    textCenter(dc,(kr.left+kr.right)/2,kr.top+16,EDITION_SHORT[i],
               fLabel,sel?RGB(255,255,255):RGB(205,230,252));
    textCenter(dc,(kr.left+kr.right)/2,kr.top+38,EDITION_TAG[i],
               fTiny,sel?mix(ca,RGB(255,255,255),0.55):RGB(150,195,235));
    // Mini-Meter unten (Detail-Stufe der Edition, 5 Segmente)
    {
      static const int lvl[4]={3,4,2,5};
      int mw=12,mg=4,total=5*mw+4*mg;
      int mx0=(kr.left+kr.right)/2-total/2,my0=kr.bottom-11;
      for(int sg=0;sg<5;sg++)
        fillRound(dc,{mx0+sg*(mw+mg),my0,mx0+sg*(mw+mg)+mw,my0+5},2,
                  sg<lvl[i]?(sel?ca:mix(ca,RGB(20,50,90),0.35))
                           :RGB(28,58,96));
    }
  }
  // Mini-HUD unten links wie im Spiel
  glassPanel(dc,{26,H-100,300,H-24},16,RGB(18,48,88),RGB(7,24,50),
             RGB(90,180,240),1);
  text(dc,44,H-90,"SPEED  0 KT",fLabel,RGB(120,215,255));
  // Mini-Gauge-Balken rechts im HUD
  for(int i=0;i<5;i++)
    fillRound(dc,{196+i*18,H-86,208+i*18,H-72},3,
              i<1?RGB(90,220,255):RGB(30,66,110));
  lineC(dc,44,H-64,282,H-64,RGB(50,110,170),1); // Trenner
  if((now/700)%2==0)ell(dc,44,H-52,56,H-40,RGB(70,255,150));
  else ell(dc,44,H-52,56,H-40,RGB(40,160,95));
  text(dc,64,H-58,"BAHN 09  BEREIT",fLabel,RGB(140,255,170));
  glassPanel(dc,{322,H-64,548,H-36},12,RGB(18,48,88),RGB(7,24,50),
             mix(accent,RGB(120,190,245),0.4),1);
  ell(dc,336,H-55,344,H-47,accent);
  text(dc,352,H-57,"Launcher " INFLIGHT_VERSION " (" INFLIGHT_BUILD_SHORT ")",fTiny,RGB(220,240,255));
  // Glas-Karte rechts
  RECT card={CARD_X,CARD_Y,CARD_X+CARD_W,CARD_Y+CARD_H};
  glassPanel(dc,card,30,RGB(26,60,106),RGB(9,25,52),
             mix(RGB(110,190,245),accent,0.35),2);
  // Akzent-Linie unten mit Verlauf + Versions-Footer
  for(int gx=card.left+24;gx<card.right-24;gx+=6)
    fillRectC(dc,{gx,card.bottom-7,gx+6,card.bottom-4},
              mix(accent,mix(accent,RGB(255,255,255),0.6),
                  (double)(gx-card.left)/CARD_W));
  // Kopfzeile: Akzent-Balken, Titel, V2-Beta-Badge rechts
  fillRound(dc,{LX-14,CARD_Y+20,LX-9,CARD_Y+40},3,accent);
  textShadow(dc,LX,CARD_Y+18,"STARTKLAR MACHEN",fLabel,RGB(140,218,255));
  badge(dc,card.right-124,CARD_Y+14,94,26,DEV_LAUNCHER?"DEV":"V2 BETA",
        RGB(255,176,32),RGB(58,34,0),false,now);
  // Trenner unter der Kopfzeile (Verlauf, laeuft aus)
  for(int gx=LX;gx<LX+CW;gx+=6){
    double t=(double)(gx-LX)/CW;
    fillRectC(dc,{gx,CARD_Y+48,gx+6,CARD_Y+50},
              mix(mix(accent,RGB(20,55,100),0.25),RGB(16,42,80),
                  t<0.5?t*0.6:0.3+(t-0.5)*1.4));
  }
  // Abschnitts-Labels mit kleinem Icon-Quadrat in Editions-Farbe
  auto sectionLabel=[&](int x,int y,const char*label){
    fillRound(dc,{x-14,y+4,x-5,y+13},3,accent);
    fillRound(dc,{x-14,y+4,x-5,y+7},2,mix(accent,RGB(255,255,255),0.55));
    text(dc,x,y,label,fLabel,RGB(238,247,255));
  };
  sectionLabel(LX,CARD_Y+Y_ED_L,"Edition (Spielmodus)");
  sectionLabel(LX,CARD_Y+Y_INST_L,"Instanz");
  sectionLabel(LX,CARD_Y+Y_REND_L,"Renderer");
  sectionLabel(LX,CARD_Y+Y_SH_L,"Shader");
  sectionLabel(LX+212,CARD_Y+Y_SH_L,"Welt");
  sectionLabel(LX,CARD_Y+Y_GFX_L,"Grafikpaket");
  sectionLabel(LX+212,CARD_Y+Y_GFX_L,"Fenster / Aufloesung");
  sectionLabel(LX,CARD_Y+Y_WX_L,"Winter / Weihnachten");
  sectionLabel(LX+212,CARD_Y+Y_WX_L,"Wetter (leicht)");
  sectionLabel(LX,CARD_Y+Y_MP_L,"Multiplayer");
  sectionLabel(LX+212,CARD_Y+Y_MP_L,"Dein Name");
  sectionLabel(LX,CARD_Y+Y_ROOM_L,"Raumcode");
  sectionLabel(LX+212,CARD_Y+Y_ROOM_L,"IP (nur Direkt)");
  char modLabel[96];
  snprintf(modLabel,sizeof(modLabel),"Mods (anklicken = aktiv, %d aktiv)",
           activeModCount());
  sectionLabel(LX,CARD_Y+Y_MOD_L,modLabel);
  RECT db={LX,CARD_Y+Y_DESC,LX+CW,CARD_Y+Y_DESC+DESC_H};
  glassPanel(dc,db,12,RGB(16,42,80),RGB(8,24,48),RGB(60,125,190),1);
  fillRound(dc,{db.left+6,db.top+8,db.left+10,db.bottom-8},2,accent);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(175,220,250));
  HGDIOBJ of=SelectObject(dc,fTiny);
  RECT dt={db.left+18,db.top+5,db.right-12,db.bottom-3};
  DrawTextA(dc,modDesc.c_str(),-1,&dt,DT_LEFT|DT_WORDBREAK);
  SelectObject(dc,of);
  RECT st={LX,CARD_Y+Y_STAT,LX+CW,CARD_Y+Y_STAT+STAT_H};
  glassPanel(dc,st,14,RGB(16,42,80),RGB(8,24,48),
             launching?accent:RGB(60,125,190),launching?2:1);
  ell(dc,st.left+10,st.top+13,st.left+20,st.top+23,
      launching?RGB(255,205,80):RGB(80,240,160)); // Status-Punkt
  SetTextColor(dc,RGB(190,230,255));
  of=SelectObject(dc,fSmall);
  RECT tr={st.left+28,st.top+6,st.right-14,st.bottom-4};
  DrawTextA(dc,status.c_str(),-1,&tr,DT_LEFT|DT_WORDBREAK);
  SelectObject(dc,of);
}
// Intro-Splash wie bei einem grossen Game-Launcher: dunkler
// Hintergrund mit Sternen, 808-FORGE-Logo blendet ein, IN-FLIGHT
// gross, gelber Splash-Text schraeg daneben (huepft), Ladebalken
// mit Phasen-Text. Klick/Taste ueberspringt (siehe WndProc).
static void drawIntro(HDC dc,DWORD now){
  double t=(now-startTick)/2400.0;if(t>1)t=1;
  double fadeIn=easeOut(t*3.0);
  double fadeOut=t>0.88?1.0-(t-0.88)/0.12:1.0; // weich ausblenden
  double vis=fadeIn*fadeOut;
  auto F=[&](COLORREF c){ // Farbe mit Sichtbarkeit abdunkeln
    return mix(RGB(4,10,24),c,vis);};
  for(int y=0;y<H;y+=2){
    double tt=(double)y/H;
    fillRectC(dc,{0,y,W,y+2},
      mix(RGB(10,26,56),RGB(3,7,18),tt));
  }
  // Sterne / Partikel, funkeln
  for(int i=0;i<90;i++){
    int sx=(i*197+53)%W,sy=(i*131+29)%H;
    int tw=((now/300)+i)%3;
    int r=tw==0?2:1;
    ell(dc,sx-r,sy-r,sx+r,sy+r,F(tw==0?RGB(190,230,255):RGB(110,160,220)));
  }
  // Glow hinter dem Logo (konzentrische Kreise, kein Alpha noetig)
  for(int i=6;i>=1;i--){
    int r=i*46;
    ell(dc,W/2-r,330-r*2/3,W/2+r,330+r*2/3,
        F(mix(RGB(4,10,24),RGB(0,110,200),0.30-i*0.04)));
  }
  // Flugzeug-Silhouette fliegt oben vorbei
  double fly=easeOut(t*1.15);
  int fx=(int)(-160+fly*(W+320)),fy=150+(int)(sin(now/420.0)*10);
  POINT body[]={{fx-70,fy},{fx+55,fy-10},{fx+86,fy},{fx+55,fy+10},{fx-70,fy+8}};
  poly(dc,body,5,F(RGB(220,238,252)));
  POINT wing[]={{fx-6,fy+2},{fx+22,fy+2},{fx-16,fy+42},{fx-34,fy+42}};
  poly(dc,wing,4,F(RGB(0,170,255)));
  POINT tail[]={{fx-70,fy},{fx-48,fy-2},{fx-62,fy-34},{fx-80,fy-34}};
  poly(dc,tail,4,F(RGB(0,170,255)));
  ell(dc,fx+30,fy-8,fx+72,fy+2,F(RGB(20,70,130))); // Cockpit
  // Logo-Text steigt leicht auf und blendet ein
  int rise=(int)((1-fadeIn)*26);
  textCenter(dc,W/2,238-rise,"8 0 8   F O R G E",fSub,F(RGB(255,196,64)));
  // Goldene Linie waechst unter 808 FORGE
  int lw=(int)(210*fadeIn);
  fillRound(dc,{W/2-lw,278-rise,W/2+lw,282-rise},2,F(RGB(255,196,64)));
  textCenter(dc,W/2+3,296-rise+4,"IN-FLIGHT",fHuge,F(RGB(0,60,120)));
  textCenter(dc,W/2,296-rise,"IN-FLIGHT",fHuge,F(RGB(255,255,255)));
  textCenter(dc,W/2,402-rise,"Der Flugsimulator von Informer808",
             fSub,F(RGB(170,215,250)));
  // Gelber Splash-Text, schraeg + huepfend (Minecraft-Stil)
  const char* splash=SPLASHES[(startTick/1000)%(sizeof(SPLASHES)/sizeof(SPLASHES[0]))];
  int bounce=(int)(fabs(sin(now/280.0))*8);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,F(RGB(255,235,60)));
  HGDIOBJ of=SelectObject(dc,fSplash);
  RECT sr={W/2+120,368-rise-bounce,W/2+520,430-rise-bounce};
  DrawTextA(dc,splash,-1,&sr,DT_LEFT|DT_SINGLELINE|DT_NOCLIP);
  SelectObject(dc,of);
  if(vis>0.55) // V2-Beta-Badge unter dem Untertitel
    badge(dc,W/2-47,448-rise,94,26,"V2 BETA",
          F(RGB(255,176,32)),F(RGB(58,34,0)),true,now);
  // Ladebalken mit Phasen-Text
  const char* phase=t<0.35?"Launcher wird geladen ..."
                    :t<0.7?"Editionen werden bereit gemacht ..."
                          :"Bahn 09 ist frei!";
  int bw2=440,bx=W/2-bw2/2,by=520;
  fillRound(dc,{bx,by,bx+bw2,by+16},8,F(RGB(16,40,74)));
  int pw=(int)((bw2-6)*easeOut(t));
  if(pw>8){
    fillRound(dc,{bx+3,by+3,bx+3+pw,by+13},6,F(RGB(0,190,255)));
    fillRound(dc,{bx+5,by+4,bx+1+pw,by+8},3,F(RGB(170,235,255))); // Gloss
    ell(dc,bx+pw-4,by+1,bx+pw+10,by+15,F(RGB(200,245,255)));     // Spitze
  }
  strokeRound(dc,{bx,by,bx+bw2,by+16},8,F(RGB(90,180,240)),1);
  {
    char pct[16];snprintf(pct,sizeof(pct),"%d %%",(int)(easeOut(t)*100));
    text(dc,bx+bw2-52,by-26,pct,fTiny,F(RGB(150,215,255)));
  }
  textCenter(dc,W/2,by+28,phase,fLabel,F(RGB(190,225,255)));
  if(now-startTick>700)
    textCenter(dc,W/2,H-64,
               introMuted?"Klicken = Skip - M = Musik an"
                         :"Klicken = Skip - M = Musik aus",
               fTiny,F(RGB(140,180,220)));
  textCenter(dc,W/2,H-38,"IN-Flight V2 Beta - Launcher - 808 FORGE",fTiny,
             F(RGB(100,140,185)));
}
static void paint(HWND h){
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
  computeView(h);
  RECT client;GetClientRect(h,&client);
  int cw=std::max(1,(int)(client.right-client.left));
  int ch=std::max(1,(int)(client.bottom-client.top));
  // Doppelpuffer in echter Fenstergroesse, logische Leinwand
  // 1100x720 wird per Mapping eingepasst (Vollbild ohne Verzerrung)
  HDC mem=CreateCompatibleDC(dc);
  HBITMAP bmp=mem?CreateCompatibleBitmap(dc,cw,ch):NULL;
  HDC target=dc;
  HGDIOBJ ob=NULL;
  if(mem&&bmp){ob=SelectObject(mem,bmp);target=mem;}
  { // Letterbox-Rand dunkel fuellen
    HBRUSH bg=CreateSolidBrush(RGB(5,12,28));
    FillRect(target,&client,bg);DeleteObject(bg);
  }
  SetMapMode(target,MM_ANISOTROPIC);
  SetWindowExtEx(target,W,H,NULL);
  SetViewportExtEx(target,(int)(W*viewScale),(int)(H*viewScale),NULL);
  SetViewportOrgEx(target,(int)viewOffX,(int)viewOffY,NULL);
  if(introDone)drawScene(target,GetTickCount());
  else drawIntro(target,GetTickCount());
  // Schliessen-X oben rechts: immer sichtbar (Fenster + Vollbild
  // + Intro), rotes Glas, Hover heller. ESC bleibt zusaetzlich.
  {
    RECT cr=closeRect();
    fillRound(target,{cr.left+2,cr.top+3,cr.right+2,cr.bottom+3},12,RGB(3,10,22));
    fillRound(target,cr,12,hoverClose?RGB(215,45,45):RGB(150,32,38));
    fillRound(target,{cr.left+4,cr.top+3,cr.right-4,cr.top+16},8,
              hoverClose?RGB(245,110,105):RGB(195,70,72));
    strokeRound(target,cr,12,hoverClose?RGB(255,205,200):RGB(255,150,145),2);
    lineC(target,cr.left+14,cr.top+14,cr.right-14,cr.bottom-14,RGB(255,255,255),5);
    lineC(target,cr.right-14,cr.top+14,cr.left+14,cr.bottom-14,RGB(255,255,255),5);
  }
  SetMapMode(target,MM_TEXT);
  SetViewportOrgEx(target,0,0,NULL);
  if(target==mem){
    BitBlt(dc,0,0,cw,ch,mem,0,0,SRCCOPY);
    SelectObject(mem,ob);
  }
  if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);
  EndPaint(h,&ps);
}
static void drawButton(LPDRAWITEMSTRUCT d){
  HDC dc=d->hDC;RECT rc=d->rcItem;
  bool start=d->CtlID==100,pressed=(d->itemState&ODS_SELECTED)!=0;
  bool danger=d->CtlID==104; // Deinstallieren = rot
  bool update=d->CtlID==105; // Update (ZIP) = gruen
  bool devBtn=d->CtlID==106; // Installer erstellen = Postman-Orange
  bool hover=hoverId==(int)d->CtlID&&!pressed;
  bool disabled=(d->itemState&ODS_DISABLED)!=0;
  DWORD nowB=GetTickCount();
  fillRound(dc,rc,18,RGB(12,30,56));
  RECT in={rc.left+2,rc.top+2,rc.right-2,rc.bottom-2};
  COLORREF acc=editionAccent();
  if(start){
    // Glow-Rahmen: bei Hover/Start staerker (pulsiert leicht)
    int glow=hover||launching?3:2;
    double puls=0.5+0.5*sin(nowB/420.0);
    for(int i=glow;i>=1;i--)
      strokeRound(dc,{in.left-i,in.top-i,in.right+i,in.bottom+i},16+i*2,
                  mix(acc,RGB(12,30,56),0.25+0.22*i-(hover?puls*0.18:0)),2);
    COLORREF top=pressed?mix(acc,RGB(0,0,0),0.25)
                :hover?mix(acc,RGB(255,255,255),0.48)
                      :mix(acc,RGB(255,255,255),0.30);
    COLORREF mid=pressed?mix(acc,RGB(0,0,0),0.12)
                :hover?mix(acc,RGB(255,255,255),0.16):acc;
    COLORREF bot=pressed?mix(acc,RGB(0,0,0),0.45)
                :mix(acc,RGB(0,0,0),0.26);
    HRGN rgn=CreateRoundRectRgn(in.left,in.top,in.right+1,in.bottom+1,16,16);
    SelectClipRgn(dc,rgn);
    for(int y=in.top;y<in.bottom;y+=1){ // feiner 3-Stufen-Verlauf
      double t=(double)(y-in.top)/(in.bottom-in.top);
      fillRectC(dc,{in.left,y,in.right,y+1},
                t<0.5?mix(top,mid,t*2):mix(mid,bot,(t-0.5)*2));
    }
    // Glas-Gloss: helle obere Haelfte mit weicher Unterkante
    for(int y=in.top;y<in.top+(in.bottom-in.top)/2;y+=2){
      double t=(double)(y-in.top)/((in.bottom-in.top)/2);
      fillRectC(dc,{in.left+10,y,in.right-10,y+2},
                mix(RGB(255,255,255),mix(top,mid,t),0.25+0.65*t));
    }
    // Shine-Sweep wandert bei Hover (und langsam im Leerlauf) durch
    {
      double cyc=fmod(nowB*(hover?0.16:0.045),900.0);
      int sx=in.left-160+(int)cyc;
      POINT sh[]={{sx,in.bottom},{sx+70,in.top},{sx+130,in.top},{sx+60,in.bottom}};
      poly(dc,sh,4,mix(mid,RGB(255,255,255),hover?0.38:0.20));
    }
    SelectClipRgn(dc,NULL);DeleteObject(rgn);
    // Fortschrittsbalken waehrend der Startsequenz (mit Glow)
    if(launching){
      double p=easeOut((nowB-launchTick)/1400.0);
      int pw=(int)((in.right-in.left-16)*p);
      fillRound(dc,{in.left+8,in.bottom-13,in.left+8+pw,in.bottom-3},6,
                RGB(180,130,40));
      fillRound(dc,{in.left+8,in.bottom-11,in.left+8+pw,in.bottom-5},6,
                RGB(255,220,110));
      if(pw>10)ell(dc,in.left+2+pw,in.bottom-14,in.left+14+pw,in.bottom-2,
                   RGB(255,240,180)); // leuchtende Spitze
    }
    strokeRound(dc,in,16,hover?RGB(220,250,255):RGB(150,230,255),2);
    strokeRound(dc,{in.left+1,in.top+1,in.right-1,in.bottom-1},14,
                mix(acc,RGB(255,255,255),0.55),1);
    // Play-Dreieck links im Button
    {
      int cyB=(in.top+in.bottom)/2;
      POINT triS[]={{in.left+27,cyB-11},{in.left+27,cyB+13},{in.left+47,cyB+1}};
      poly(dc,triS,3,RGB(8,36,70));
      POINT tri[]={{in.left+25,cyB-12},{in.left+25,cyB+12},{in.left+45,cyB}};
      poly(dc,tri,3,RGB(255,255,255));
    }
  }else{
    COLORREF bTop=danger?(pressed?RGB(120,26,26):hover?RGB(190,44,44):RGB(150,32,32))
                :devBtn?(pressed?RGB(200,84,20):hover?RGB(255,128,40):RGB(242,108,26))
                :update?(pressed?RGB(18,110,60):hover?RGB(34,170,92):RGB(24,140,76))
                :pressed?RGB(26,62,106):hover?RGB(40,88,146):RGB(28,64,110);
    COLORREF bBot=danger?(pressed?RGB(80,16,16):RGB(105,20,20))
                :devBtn?(pressed?RGB(150,58,12):RGB(196,82,18))
                :update?(pressed?RGB(10,70,38):RGB(14,96,52))
                :pressed?RGB(16,40,74):hover?RGB(24,56,100):RGB(18,44,80);
    HRGN rgn=CreateRoundRectRgn(in.left,in.top,in.right+1,in.bottom+1,16,16);
    SelectClipRgn(dc,rgn);
    for(int y=in.top;y<in.bottom;y+=1){
      double t=(double)(y-in.top)/(in.bottom-in.top);
      fillRectC(dc,{in.left,y,in.right,y+1},mix(bTop,bBot,t));
    }
    for(int y=in.top;y<in.top+(in.bottom-in.top)/2;y+=2){
      double t=(double)(y-in.top)/((in.bottom-in.top)/2);
      fillRectC(dc,{in.left+8,y,in.right-8,y+2},
                mix(RGB(255,255,255),mix(bTop,bBot,t*0.5),0.35+0.6*t));
    }
    SelectClipRgn(dc,NULL);DeleteObject(rgn);
    strokeRound(dc,in,16,hover?(update?RGB(170,255,205)
                                      :mix(acc,RGB(160,220,255),0.4))
                              :(update?RGB(90,220,150):RGB(90,160,220)),
                hover?2:1);
    if(hover) // Akzent-Unterstrich bei Hover
      fillRound(dc,{in.left+18,in.bottom-6,in.right-18,in.bottom-3},2,
                update?RGB(120,255,180):acc);
  }
  char buf[128]={0};GetWindowTextA(d->hwndItem,buf,127);
  SetBkMode(dc,TRANSPARENT);
  HFONT useFont=start?(fCtrlBtn?fCtrlBtn:fBtn)
                     :(update||devBtn)?(fCtrlLabel?fCtrlLabel:fLabel)
                     :(fCtrlSmall?fCtrlSmall:fLabel);
  HGDIOBJ of=SelectObject(dc,useFont);
  RECT rcS=rc;rcS.left+=1;rcS.top+=2;rcS.right+=1;rcS.bottom+=2;
  SetTextColor(dc,RGB(6,24,48)); // Text-Schatten
  DrawTextA(dc,buf,-1,&rcS,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  SetTextColor(dc,disabled?RGB(200,228,250):RGB(255,255,255));
  DrawTextA(dc,buf,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  SelectObject(dc,of);
}
// ---------------- Installer erstellen (nur DevLauncher) ----------------
// Startet make_installer.bat VERSTECKT (keine Konsole): Ein eigenes
// Fortschrittsfenster (PowerShell/WinForms in %TEMP%) zeigt Prozent,
// Balken und Status-Schritte und liest dafuer das Build-Log mit.
// Existiert IN-Flight-Setup.exe schon, wird sie automatisch
// AKTUALISIERT (ueberschrieben, auch wenn sie gerade laeuft -
// make_installer.bat benennt die alte .exe dann um), kein Fehler.
// Freunde bekommen nur die Setup.exe, DevLauncher ist nicht drin.
static const char* INSTALLER_PS_SCRIPT=R"INFLIGHT_PS(
param([string]$Dir)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$setup=Join-Path $Dir 'IN-Flight-Setup.exe'
$existed=Test-Path -LiteralPath $setup -PathType Leaf
$form=New-Object System.Windows.Forms.Form
$form.Text='IN-Flight Installer erstellen - 808 FORGE'
$form.Size=New-Object System.Drawing.Size(580,470)
$form.StartPosition='CenterScreen'
$form.FormBorderStyle='FixedDialog'
$form.MaximizeBox=$false;$form.MinimizeBox=$false
$form.BackColor=[System.Drawing.Color]::FromArgb(10,28,54)
$form.ForeColor=[System.Drawing.Color]::White
$form.Font=New-Object System.Drawing.Font('Segoe UI',10)
$script:canClose=$false
$form.Add_FormClosing({if(-not $script:canClose){$_.Cancel=$true}})
$lblTitle=New-Object System.Windows.Forms.Label
$lblTitle.Text=if($existed){'SETUP AKTUALISIEREN'}else{'INSTALLER ERSTELLEN'}
$lblTitle.AutoSize=$true
$lblTitle.Font=New-Object System.Drawing.Font('Segoe UI',19,[System.Drawing.FontStyle]::Bold)
$lblTitle.Location=New-Object System.Drawing.Point(24,16)
$form.Controls.Add($lblTitle)
$lblPct=New-Object System.Windows.Forms.Label
$lblPct.Text='0 %';$lblPct.AutoSize=$true
$lblPct.Font=New-Object System.Drawing.Font('Segoe UI',26,[System.Drawing.FontStyle]::Bold)
$lblPct.ForeColor=[System.Drawing.Color]::FromArgb(255,170,80)
$lblPct.Location=New-Object System.Drawing.Point(440,14)
$form.Controls.Add($lblPct)
$lblStep=New-Object System.Windows.Forms.Label
$lblStep.Text=if($existed){'Vorhandene IN-Flight-Setup.exe wird aktualisiert ...'}else{'IN-Flight-Setup.exe wird erstellt ...'}
$lblStep.Size=New-Object System.Drawing.Size(520,26)
$lblStep.Location=New-Object System.Drawing.Point(24,62)
$form.Controls.Add($lblStep)
$bar=New-Object System.Windows.Forms.ProgressBar
$bar.Minimum=0;$bar.Maximum=100;$bar.Value=0
$bar.Size=New-Object System.Drawing.Size(520,26)
$bar.Location=New-Object System.Drawing.Point(24,92)
$form.Controls.Add($bar)
$script:stepNames=@('Pruefen (vorhandene Setup.exe?)','Spiel bauen (IN-Flight-PC.exe)',
 'Launcher bauen (normal + Dev)','Spieldateien packen (Payload)',
 'IN-Flight-Setup.exe bauen','Alte Setup.exe ersetzen / aktualisieren','Fertig')
$script:stepLabels=@()
for($i=0;$i -lt $script:stepNames.Count;$i++){
  $l=New-Object System.Windows.Forms.Label
  $l.Text='o  '+$script:stepNames[$i]
  $l.Size=New-Object System.Drawing.Size(520,22)
  $l.Location=New-Object System.Drawing.Point(28,(128+$i*24))
  $l.ForeColor=[System.Drawing.Color]::FromArgb(150,185,220)
  $form.Controls.Add($l);$script:stepLabels+=$l
}
$txtLog=New-Object System.Windows.Forms.TextBox
$txtLog.Multiline=$true;$txtLog.ReadOnly=$true;$txtLog.ScrollBars='Vertical'
$txtLog.Size=New-Object System.Drawing.Size(520,74)
$txtLog.Location=New-Object System.Drawing.Point(24,302)
$txtLog.BackColor=[System.Drawing.Color]::FromArgb(6,18,38)
$txtLog.ForeColor=[System.Drawing.Color]::FromArgb(190,225,255)
$txtLog.Font=New-Object System.Drawing.Font('Consolas',8)
$form.Controls.Add($txtLog)
$btnFolder=New-Object System.Windows.Forms.Button
$btnFolder.Text='Ordner oeffnen';$btnFolder.Enabled=$false
$btnFolder.Size=New-Object System.Drawing.Size(170,38)
$btnFolder.Location=New-Object System.Drawing.Point(24,388)
$btnFolder.FlatStyle='Flat'
$btnFolder.Add_Click({Start-Process explorer.exe -ArgumentList ('/select,"'+$setup+'"')})
$form.Controls.Add($btnFolder)
$btnClose=New-Object System.Windows.Forms.Button
$btnClose.Text='Bitte warten ...';$btnClose.Enabled=$false
$btnClose.Size=New-Object System.Drawing.Size(220,38)
$btnClose.Location=New-Object System.Drawing.Point(324,388)
$btnClose.BackColor=[System.Drawing.Color]::FromArgb(242,108,26)
$btnClose.ForeColor=[System.Drawing.Color]::White
$btnClose.FlatStyle='Flat'
$btnClose.Add_Click({$script:canClose=$true;$form.Close()})
$form.Controls.Add($btnClose)
$form.Show();$form.Activate()
[System.Windows.Forms.Application]::DoEvents()
$script:curIdx=0
function Step($pct,$idx,$msg){
  if($pct -gt $bar.Value){$bar.Value=[Math]::Min(100,[int]$pct)}
  $lblPct.Text=([string]$bar.Value)+' %'
  if($msg){$lblStep.Text=$msg}
  if($idx -ge 0){$script:curIdx=$idx}else{$idx=$script:curIdx}
  for($i=0;$i -lt $script:stepLabels.Count;$i++){
    if($i -lt $idx){$script:stepLabels[$i].Text='[OK]  '+$script:stepNames[$i]
      $script:stepLabels[$i].ForeColor=[System.Drawing.Color]::FromArgb(90,235,160)}
    elseif($i -eq $idx){$script:stepLabels[$i].Text='>>  '+$script:stepNames[$i]
      $script:stepLabels[$i].ForeColor=[System.Drawing.Color]::White}
    else{$script:stepLabels[$i].Text='o  '+$script:stepNames[$i]}
  }
  [System.Windows.Forms.Application]::DoEvents()
}
$log=Join-Path $env:TEMP ('inflight-installer-'+$PID+'.log')
$errLog=Join-Path $env:TEMP ('inflight-installer-'+$PID+'-err.log')
$wrap=Join-Path $env:TEMP ('inflight-installer-'+$PID+'.cmd')
try{
  Step 4 0 $(if($existed){'Vorhandene Setup.exe gefunden - wird aktualisiert.'}else{'Keine Setup.exe da - wird neu erstellt.'})
  "@echo off`r`necho.|call make_installer.bat`r`nexit /b %errorlevel%" |
    Set-Content -LiteralPath $wrap -Encoding ASCII
  $bp=Start-Process -FilePath 'cmd.exe' -ArgumentList @('/c',('"'+$wrap+'"')) `
    -WorkingDirectory $Dir -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput $log -RedirectStandardError $errLog
  $seen=0;$creep=6
  while(-not $bp.HasExited){
    Start-Sleep -Milliseconds 350
    $lines=@()
    if(Test-Path -LiteralPath $log){
      try{$lines=@(Get-Content -LiteralPath $log -ErrorAction Stop)}catch{}
    }
    if($lines.Count -gt $seen){
      for($i=$seen;$i -lt $lines.Count;$i++){
        $ln=$lines[$i]
        if($ln){$txtLog.AppendText($ln+"`r`n")}
        if($ln -match 'Baue Spiel|IN-Flight-PC\.exe \(DirectX') {Step 16 1 'Spiel wird gebaut ...'}
        elseif($ln -match 'IN-Flight-Launcher\.exe \(normal') {Step 38 2 'Normaler Launcher wird gebaut ...'}
        elseif($ln -match 'IN-Flight-DevLauncher\.exe') {Step 52 2 'DevLauncher wird gebaut ...'}
        elseif($ln -match 'Packe Spieldateien') {Step 64 3 'Spieldateien werden gepackt ...'}
        elseif($ln -match 'Payload gepackt') {Step 74 4 'Payload fertig, Setup.exe wird gebaut ...'}
        elseif($ln -match 'Baue IN-Flight-Setup\.exe') {Step 84 4 'IN-Flight-Setup.exe wird gebaut ...'}
        elseif($ln -match 'Aktualisiere vorhandene|ersetze|Ersetze') {Step 94 5 'Alte Setup.exe wird ersetzt ...'}
        elseif($ln -match 'FERTIG: IN-Flight-Setup') {Step 98 5 'Fast fertig ...'}
      }
      $seen=$lines.Count
    }
    if($creep -lt 90){$creep++}
    if($bar.Value -lt $creep){Step $creep -1 $null}
    [System.Windows.Forms.Application]::DoEvents()
  }
  if(Test-Path -LiteralPath $errLog){
    Get-Content -LiteralPath $errLog -ErrorAction SilentlyContinue |
      ForEach-Object { if($_){$txtLog.AppendText($_+"`r`n")} }
  }
  if($bp.ExitCode -ne 0){throw ('make_installer.bat Fehlercode '+$bp.ExitCode+' - Log unten pruefen.')}
  if(-not (Test-Path -LiteralPath $setup -PathType Leaf)){throw 'IN-Flight-Setup.exe fehlt nach dem Bauen.'}
  $mb=[Math]::Round((Get-Item -LiteralPath $setup).Length/1MB,1)
  Step 100 6 $(if($existed){'Setup.exe aktualisiert! ('+$mb+' MB)'}else{'Setup.exe erstellt! ('+$mb+' MB)'})
  $txtLog.AppendText(('FERTIG: '+$setup+"`r`n"))
  $btnFolder.Enabled=$true
}catch{
  $lblStep.Text='Fehler: '+$_.Exception.Message
  $lblStep.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  $lblPct.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  $txtLog.AppendText(('FEHLER: '+$_.Exception.Message+"`r`n"))
}
$btnClose.Text='Schliessen';$btnClose.Enabled=$true
$script:canClose=$true
[System.Windows.Forms.Application]::Run($form)
try{Remove-Item -LiteralPath $PSCommandPath -Force -ErrorAction SilentlyContinue}catch{}
)INFLIGHT_PS";
static void createInstaller(HWND h){
  if(!DEV_LAUNCHER)return; // normaler Launcher: kein Dev-Button
  std::string dir=exeDir();
  std::string bat=dir+"\\make_installer.bat";
  std::error_code ec;
  if(!fs::exists(bat,ec)){
    MessageBoxA(h,("make_installer.bat nicht gefunden:\n"+bat+
      "\n\nDer DevLauncher muss im IN-Flight-Ordner liegen "
      "(neben main.cpp/launcher.cpp), damit er den Installer "
      "bauen kann.").c_str(),
      "IN-Flight DevLauncher",MB_ICONERROR);
    return;
  }
  if(gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_TIMEOUT){
    MessageBoxA(h,"Das Spiel laeuft noch. Erst beenden (ESC), "
      "dann Installer erstellen - sonst kann die .exe nicht "
      "neu gebaut werden.","IN-Flight DevLauncher",MB_ICONWARNING);
    return;
  }
  bool existed=fs::exists(dir+"\\IN-Flight-Setup.exe",ec);
  std::string msg=existed?
    "IN-Flight-Setup.exe ist schon da - sie wird jetzt "
    "AUTOMATISCH AKTUALISIERT (ueberschrieben, kein Fehler, "
    "auch wenn sie gerade offen ist).\n\n":
    "IN-Flight-Setup.exe jetzt erstellen?\n\n";
  msg+="Ein eigenes Fenster mit Prozent + Fortschrittsbalken "
    "zeigt alles (kein Terminal):\n"
    "1. Spiel + normaler Launcher werden frisch gebaut\n"
    "2. Alle Spieldateien werden in EINE Setup.exe gebuendelt\n"
    "3. Fertig: IN-Flight-Setup.exe liegt in diesem Ordner\n\n"
    "Diese eine Datei kannst du Freunden schicken - Doppelklick, "
    "Installieren/Aktualisieren, fertig. Der DevLauncher ist "
    "nicht darin.\n\nDas Bauen dauert ein paar Minuten.";
  int answer=MessageBoxA(h,msg.c_str(),
    existed?"IN-Flight DevLauncher - Setup aktualisieren"
           :"IN-Flight DevLauncher - Installer erstellen",
    MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON1);
  if(answer!=IDYES){setStatus(h,"Installer erstellen abgebrochen.");return;}
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir)){
    MessageBoxA(h,"TEMP-Ordner nicht gefunden.",
      "IN-Flight DevLauncher",MB_ICONERROR);return;
  }
  std::string script=std::string(tempDir)+"inflight-installer-"
                    +std::to_string(GetCurrentProcessId())+".ps1";
  {
    std::ofstream sf(script,std::ios::binary);
    if(!sf){MessageBoxA(h,"Installer-Skript konnte nicht geschrieben werden.",
      "IN-Flight DevLauncher",MB_ICONERROR);return;}
    sf<<INSTALLER_PS_SCRIPT;
    if(!sf){MessageBoxA(h,"Installer-Skript konnte nicht geschrieben werden.",
      "IN-Flight DevLauncher",MB_ICONERROR);return;}
  }
  char sysDir[MAX_PATH]={0};
  std::string powershell="powershell.exe";
  if(GetSystemDirectoryA(sysDir,MAX_PATH-1))
    powershell=std::string(sysDir)
              +"\\WindowsPowerShell\\v1.0\\powershell.exe";
  std::string cmd="\""+powershell+"\" -NoProfile -WindowStyle Hidden "
                  "-ExecutionPolicy Bypass -File \""+script
                  +"\" -Dir \""+dir+"\"";
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char>cmdBuf(cmd.begin(),cmd.end());cmdBuf.push_back(0);
  // CREATE_NO_WINDOW: Terminal/Konsole bleibt versteckt, nur das
  // Fortschrittsfenster des Skripts ist sichtbar.
  if(!CreateProcessA(NULL,cmdBuf.data(),NULL,NULL,FALSE,
                     CREATE_NO_WINDOW,NULL,tempDir,&si,&pi)){
    MessageBoxA(h,"Installer-Fenster konnte nicht gestartet werden.",
      "IN-Flight DevLauncher",MB_ICONERROR);
    return;
  }
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  setStatus(h,existed?
    "Setup.exe wird aktualisiert (Fortschrittsfenster). Danach "
    "IN-Flight-Setup.exe an Freunde schicken.":
    "Installer wird erstellt (Fortschrittsfenster). Danach "
    "IN-Flight-Setup.exe an Freunde schicken.");
}
// Hover-Effekt fuer die Owner-Draw-Buttons
static LRESULT CALLBACK ButtonProc(HWND h,UINT m,WPARAM w,LPARAM l){
  int id=GetDlgCtrlID(h);
  if(m==WM_MOUSEMOVE&&hoverId!=id){
    hoverId=id;
    TRACKMOUSEEVENT tme={sizeof(tme),TME_LEAVE,h,0};
    TrackMouseEvent(&tme);
    InvalidateRect(h,NULL,FALSE);
  }
  if(m==WM_MOUSELEAVE&&hoverId==id){hoverId=0;InvalidateRect(h,NULL,FALSE);}
  if(m==WM_SETCURSOR){SetCursor(LoadCursor(NULL,IDC_HAND));return TRUE;}
  return CallWindowProcA(oldButtonProc,h,m,w,l);
}
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
  case WM_PAINT:paint(h);return 0;
  case WM_APP+77:handleFoundUpdate(h,(FoundUpdate*)l);return 0;
  case WM_APP+78:{
    DownloadResult* r=(DownloadResult*)l;
    if(r&&r->ok)runSetupInstaller(h,r->path);
    else if(r){
      MessageBoxA(h,("Update-Download fehlgeschlagen: "+r->error+
                     "\n\nNichts veraendert.").c_str(),
                  "IN-Flight Update",MB_ICONERROR);
      setStatus(h,"Update-Download fehlgeschlagen.");
    }
    delete r;return 0;}
  case WM_ERASEBKGND:return 1;
  case WM_DRAWITEM:drawButton((LPDRAWITEMSTRUCT)l);return TRUE;
  case WM_TIMER:{
    if(IsIconic(h))return 0; // minimiert: keine Animation/CPU-Last
    DWORD now=GetTickCount();
    if(!introDone){
      introAudioUpdate(); // Musik-Puffer nachfuellen
      if(now-startTick>=2400)endIntro(h);
      else InvalidateRect(h,NULL,FALSE); // Intro animieren
      return 0;
    }
    if(launching){
      DWORD el=now-launchTick;
      int phase=el<500?0:(el<1000?1:2);
      if(phase!=launchPhase&&el<1400){
        launchPhase=phase;
        if(phase==1){
          SetWindowTextA(hStart,"CHECKLISTE ...");
          setStatus(h,"Checkliste: Klappen, Fahrwerk, Bahn 09 frei ...");
        }else if(phase==2){
          SetWindowTextA(hStart,"ABHEBEN!");
          setStatus(h,"Voller Schub - "+pendingEditionName+" hebt ab!");
        }
        InvalidateRect(hStart,NULL,FALSE);
      }
      if(el>=1400)finishLaunch(h);
    }
    if(gameProcess&&WaitForSingleObject(gameProcess,0)!=WAIT_TIMEOUT){
      DWORD code=0;GetExitCodeProcess(gameProcess,&code);
      DWORD ran=(now-gameStartTick)/1000;
      CloseHandle(gameProcess);gameProcess=NULL;
      if(code!=0){
        char buf[256];
        snprintf(buf,sizeof(buf),
          "Spiel abgestuerzt (Code 0x%08lX nach %lus). crashlog.txt + "
          "inflight-log.txt liegen neben der .exe - bitte schicken! "
          "Naechster Start: Safe-Mode.",(unsigned long)code,
          (unsigned long)ran);
        setStatus(h,buf);
      }else if(ran<3)
        setStatus(h,"Spiel wurde sofort beendet. inflight-log.txt pruefen "
                    "oder Renderer WARP/OpenGL waehlen.");
      else setStatus(h,"Spiel beendet. Bereit fuer den naechsten Flug!");
    }
    // Nur die animierte linke Seite neu zeichnen (Karte bleibt ruhig)
    invalidateLogical(h,{0,0,CARD_X-10,H});
    if(launching||hoverId==100)InvalidateRect(hStart,NULL,FALSE);
    return 0;}
  case WM_LBUTTONDOWN:{
    {
      int mx=(int)(((short)LOWORD(l)-viewOffX)/viewScale);
      int my=(int)(((short)HIWORD(l)-viewOffY)/viewScale);
      if(inCloseRect(mx,my)){DestroyWindow(h);return 0;}
    }
    if(!introDone){
      if(GetTickCount()-startTick>350)endIntro(h); // Klick = skip
      return 0;
    }
    int mx=(int)(((short)LOWORD(l)-viewOffX)/viewScale);
    int my=(int)(((short)HIWORD(l)-viewOffY)/viewScale);
    for(int i=0;i<4;i++){
      int kx=ED_CARD_X+i*(ED_CARD_W+ED_CARD_GAP);
      if(mx>=kx&&mx<kx+ED_CARD_W&&my>=ED_CARD_Y&&my<ED_CARD_Y+ED_CARD_H){
        SendMessageA(hEd,CB_SETCURSEL,i,0);
        applyEdition(h,true);
        break;
      }
    }
    return 0;}
  case WM_MOUSEMOVE:{
    int mx=(int)(((short)LOWORD(l)-viewOffX)/viewScale);
    int my=(int)(((short)HIWORD(l)-viewOffY)/viewScale),hov=-1;
    bool hc=inCloseRect(mx,my);
    if(hc!=hoverClose){hoverClose=hc;
      invalidateLogical(h,{W-64,8,W-8,64});}
    if(hc){SetCursor(LoadCursor(NULL,IDC_HAND));return 0;}
    if(!introDone)return 0;
    for(int i=0;i<4;i++){
      int kx=ED_CARD_X+i*(ED_CARD_W+ED_CARD_GAP);
      if(mx>=kx&&mx<kx+ED_CARD_W&&my>=ED_CARD_Y&&my<ED_CARD_Y+ED_CARD_H)
        hov=i;
    }
    if(hov!=hoverEdition){
      hoverEdition=hov;
      invalidateLogical(h,{ED_CARD_X-4,ED_CARD_Y-4,
        ED_CARD_X+4*ED_CARD_W+3*ED_CARD_GAP+4,ED_CARD_Y+ED_CARD_H+4});
    }
    if(hov>=0)SetCursor(LoadCursor(NULL,IDC_HAND));
    return 0;}
  case WM_SIZE:
    if(introDone)layoutControls(h);
    else {computeView(h);InvalidateRect(h,NULL,FALSE);}
    return 0;
  case WM_SYSKEYDOWN:
    if(w==VK_RETURN){ // Alt+Enter = Vollbild umschalten
      if(!introDone)endIntro(h);
      else setLauncherFullscreen(h,!launcherFullscreen);
      return 0;
    }
    return DefWindowProcA(h,m,w,l);
  case WM_KEYDOWN:
    if(!introDone){
      if(w=='M'){introMuted=!introMuted;InvalidateRect(h,NULL,FALSE);}
      else endIntro(h); // Taste = Skip (ausser M)
      return 0;
    }
    if(w==VK_ESCAPE&&launcherFullscreen){
      setLauncherFullscreen(h,false);return 0;}
    if(w==VK_F11){setLauncherFullscreen(h,!launcherFullscreen);return 0;}
    return DefWindowProcA(h,m,w,l);
  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORLISTBOX:{
    HDC dc=(HDC)w;SetBkColor(dc,RGB(10,28,54));SetTextColor(dc,RGB(235,245,255));
    static HBRUSH br=NULL;if(!br)br=CreateSolidBrush(RGB(10,28,54));
    return (LRESULT)br;}
  case WM_COMMAND:{
    int id=LOWORD(w),code=HIWORD(w);
    if(id==100)beginLaunch(h);
    else if(id==105)updateGame(h);
    else if(id==106)createInstaller(h); // nur DevLauncher
    else if(id==104)uninstallGame(h);
    else if(id==209&&code==CBN_SELCHANGE){
      int si=comboIndex(hShader);
      setModDesc(h,SHADER_DESC[si<0?0:(si>5?5:si)]);
      setStatus(h,"Shader: "+SHADERS[si].first+". Bereit zum Starten!");
    }
    else if(id==210&&code==CBN_SELCHANGE){
      int mi=comboIndex(hMp);
      setModDesc(h,mi==1?
        "LAN-Multiplayer: Freunde im selben WLAN, gleicher Raumcode, "
        "alle starten IN-Flight - ihr seht euch als Flugzeuge mit "
        "Namen. F5-F8 = Kurz-Chat. Kein Server, kein Konto.":
        mi==2?
        "Direkt-IP: IP des anderen PCs eintragen, gleicher Raumcode. "
        "Internet: Der Host braucht UDP-Port 7777 im Router "
        "freigegeben, sonst kommt nichts an.":
        "Multiplayer aus: normaler Solo-Flug. LAN geht jederzeit "
        "im Spiel mit Taste L an.");
      setStatus(h,"Multiplayer: "+MP_MODES[mi].first+".");
    }
    else if(id==101){refresh(h);setStatus(h,"Listen neu geladen.");}
    else if(id==102){
      std::string name="instanz-"+std::to_string(GetTickCount()%100000);
      std::error_code ec;
      fs::create_directories(exeDir()+"\\instanzen\\"+name,ec);
      refresh(h,name);
      setStatus(h,"Neue Instanz erstellt: "+name);
    }
    else if(id==103){
      std::string p=exeDir()+"\\mods";
      ShellExecuteA(NULL,"open",p.c_str(),NULL,NULL,SW_SHOWNORMAL);
      setStatus(h,"Mods-Ordner geoeffnet. Neuer Mod = Ordner mit mod.json, dann Neu laden.");
    }
    else if(id==200&&code==CBN_SELCHANGE)applyEdition(h,true);
    else if(id==201&&code==CBN_SELCHANGE)loadInstanceSettings(h);
    else if(id==206&&code==CBN_SELCHANGE){
      bool endless=comboIndex(hWelt)==1;
      setModDesc(h,endless?
        "Unendliche Welt: prozedurales Chunk-Streaming mit Ozeanen, "
        "Bergen und Staedten - Heimat-Flughafen in der Mitte, "
        "dahinter geht es endlos weiter. Im Spiel auch mit U "
        "umschaltbar.":
        "Klassische Welt: feste 18x18 km mit Bahn 09, Stadt, See "
        "und Bergen wie immer.");
      setStatus(h,endless?"Welt: Unendlich. Bereit zum Starten!"
                         :"Welt: Klassisch. Bereit zum Starten!");
    }
    else if(id==207&&code==CBN_SELCHANGE){
      bool on=comboIndex(hWinter)==0;
      setModDesc(h,on?
        "Winter/Weihnachten AN: Schnee-Landschaft, Weihnachtsbaum "
        "mit Lichtern, Schneemaenner und Geschenke am Flughafen.":
        "Winter/Weihnachten AUS: keine Schnee-Deko, kein Baum, "
        "normale Landschaft. Im Spiel auch im Menue umschaltbar.");
      setStatus(h,on?"Winter: AN. Bereit zum Starten!"
                    :"Winter: AUS. Bereit zum Starten!");
    }
    else if(id==208&&code==CBN_SELCHANGE){
      setModDesc(h,
        "Wetter ist bewusst leicht: wenige Regen-/Schnee-Partikel, "
        "Sicht bleibt gut. Im Spiel auch im Menue umschaltbar.");
      setStatus(h,"Wetter: "+WEATHERS[comboIndex(hWetter)].first+
                  ". Bereit zum Starten!");
    }
    else if(id==204&&code==LBN_SELCHANGE){
      int caret=(int)SendMessageA(hMods,LB_GETCARETINDEX,0,0);
      if(caret>=0&&caret<(int)mods.size()){
        bool on=SendMessageA(hMods,LB_GETSEL,caret,0)>0;
        setModDesc(h,mods[caret].name+(on?" (aktiv): ":" (aus): ")+mods[caret].desc);
      }
      invalidateLogical(h,{CARD_X,CARD_Y+Y_MOD_L-4,
                           CARD_X+CARD_W,CARD_Y+Y_MOD_L+24});
    }
    return 0;}
  case WM_DESTROY:
    KillTimer(h,1);
    introAudioStop();
    if(gameProcess)CloseHandle(gameProcess);
    DeleteObject(fTitle);DeleteObject(fSub);DeleteObject(fLabel);
    DeleteObject(fBtn);DeleteObject(fSmall);DeleteObject(fTiny);
    DeleteObject(fHuge);DeleteObject(fSplash);
    if(fCtrlLabel)DeleteObject(fCtrlLabel);
    if(fCtrlBtn)DeleteObject(fCtrlBtn);
    if(fCtrlSmall)DeleteObject(fCtrlSmall);
    PostQuitMessage(0);return 0;
  }
  return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){
  makeDpiAware();
  startTick=GetTickCount();
  INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_STANDARD_CLASSES};
  InitCommonControlsEx(&icc);
  fTitle=CreateFontA(64,0,0,0,FW_BLACK,0,0,0,DEFAULT_CHARSET,0,0,
                     CLEARTYPE_QUALITY,0,"Segoe UI");
  fSub=CreateFontA(23,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,
                   CLEARTYPE_QUALITY,0,"Segoe UI");
  fLabel=CreateFontA(19,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,
                     CLEARTYPE_QUALITY,0,"Segoe UI");
  fBtn=CreateFontA(27,0,0,0,FW_BLACK,0,0,0,DEFAULT_CHARSET,0,0,
                   CLEARTYPE_QUALITY,0,"Segoe UI");
  fSmall=CreateFontA(17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                     CLEARTYPE_QUALITY,0,"Segoe UI");
  fTiny=CreateFontA(16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                    CLEARTYPE_QUALITY,0,"Segoe UI");
  fHuge=CreateFontA(96,0,0,0,FW_BLACK,0,0,0,DEFAULT_CHARSET,0,0,
                    CLEARTYPE_QUALITY,0,"Segoe UI");
  // Splash-Text: fett, kursiv, -12 Grad gedreht (Escapement 120)
  fSplash=CreateFontA(30,0,120,120,FW_BLACK,TRUE,0,0,DEFAULT_CHARSET,0,0,
                      CLEARTYPE_QUALITY,0,"Segoe UI");
  WNDCLASSA wc={};wc.lpfnWndProc=WndProc;wc.hInstance=hi;
  wc.hCursor=LoadCursor(NULL,IDC_ARROW);
  wc.lpszClassName="INFlightLauncher";
  RegisterClassA(&wc);
  // Start wie Fortnite: erst kleines Intro-Fenster mit Musik,
  // danach Vollbild-Launcher (endIntro). ESC = Fenster zurueck.
  RECT rc={0,0,780,500};
  DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
  AdjustWindowRect(&rc,style,FALSE);
  int ww=rc.right-rc.left,wh=rc.bottom-rc.top;
  int sx=(GetSystemMetrics(SM_CXSCREEN)-ww)/2,sy=(GetSystemMetrics(SM_CYSCREEN)-wh)/2;
  if(sx<0)sx=0;if(sy<0)sy=0;
  HWND h=CreateWindowA(wc.lpszClassName,
    DEV_LAUNCHER?"IN-Flight V2 Beta DevLauncher - 808 FORGE"
                :"IN-Flight V2 Beta Launcher - 808 FORGE",
    style,sx,sy,ww,wh,NULL,NULL,hi,NULL);
  if(!h)return 1;
  // Controls ohne WS_VISIBLE: sie erscheinen erst nach dem Intro
  // (endIntro zeigt alle aus allControls).
  auto combo=[&](int y,int id){
    HWND c=CreateWindowA("COMBOBOX","",
      WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,
      LX,CARD_Y+y,CW,280,h,(HMENU)(INT_PTR)id,hi,NULL);
    SendMessageA(c,WM_SETFONT,(WPARAM)fLabel,TRUE);
    SendMessageA(c,CB_SETITEMHEIGHT,-1,30);
    allControls.push_back(c);
    ctrlRects.push_back({c,LX,CARD_Y+y,CW,30,280});
    return c;
  };
  auto comboHalf=[&](int x,int y,int id){ // halbe Breite
    HWND c=CreateWindowA("COMBOBOX","",
      WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,
      x,CARD_Y+y,202,280,h,(HMENU)(INT_PTR)id,hi,NULL);
    SendMessageA(c,WM_SETFONT,(WPARAM)fLabel,TRUE);
    SendMessageA(c,CB_SETITEMHEIGHT,-1,30);
    allControls.push_back(c);
    ctrlRects.push_back({c,x,CARD_Y+y,202,30,280});
    return c;
  };
  auto editHalf=[&](int x,int y,int id,const char*def){
    HWND c=CreateWindowA("EDIT",def,
      WS_CHILD|WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
      x,CARD_Y+y,202,30,h,(HMENU)(INT_PTR)id,hi,NULL);
    SendMessageA(c,WM_SETFONT,(WPARAM)fLabel,TRUE);
    allControls.push_back(c);
    ctrlRects.push_back({c,x,CARD_Y+y,202,30,0});
    return c;
  };
  hEd=combo(Y_ED,200);
  fillComboPairs(hEd,EDITIONS);
  hInst=combo(Y_INST,201);
  hRend=combo(Y_REND,202);
  fillComboPairs(hRend,RENDERERS);
  hShader=comboHalf(LX,Y_SH,209);
  fillComboPairs(hShader,SHADERS);
  hWelt=comboHalf(LX+212,Y_SH,206);
  fillComboPairs(hWelt,WORLDS);
  hGfx=comboHalf(LX,Y_GFX,205);
  hRes=comboHalf(LX+212,Y_GFX,203);
  fillComboPairs(hRes,RESOLUTIONS);
  hWinter=comboHalf(LX,Y_WX,207);
  fillComboPairs(hWinter,WINTERS);
  hWetter=comboHalf(LX+212,Y_WX,208);
  fillComboPairs(hWetter,WEATHERS);
  hMp=comboHalf(LX,Y_MP,210);
  fillComboPairs(hMp,MP_MODES);
  hName=editHalf(LX+212,Y_MP,211,"MANUEL808");
  hRoom=editHalf(LX,Y_ROOM,212,"808");
  hIp=editHalf(LX+212,Y_ROOM,213,"");
  hMods=CreateWindowA("LISTBOX","",
    WS_CHILD|LBS_MULTIPLESEL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|
    WS_VSCROLL|WS_TABSTOP,
    LX,CARD_Y+Y_MOD,CW,MOD_H,h,(HMENU)(INT_PTR)204,hi,NULL);
  allControls.push_back(hMods);
  ctrlRects.push_back({hMods,LX,CARD_Y+Y_MOD,CW,MOD_H,0});
  SendMessageA(hMods,WM_SETFONT,(WPARAM)fLabel,TRUE);
  SendMessageA(hMods,LB_SETITEMHEIGHT,0,26);
  auto button=[&](const char*t,int x,int y,int bw,int bh,int id){
    HWND b=CreateWindowA("BUTTON",t,
      WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,
      x,CARD_Y+y,bw,bh,h,(HMENU)(INT_PTR)id,hi,NULL);
    allControls.push_back(b);
    ctrlRects.push_back({b,x,CARD_Y+y,bw,bh,0});
    SendMessageA(b,WM_SETFONT,(WPARAM)fBtn,TRUE);
    WNDPROC old=(WNDPROC)SetWindowLongPtrA(b,GWLP_WNDPROC,(LONG_PTR)ButtonProc);
    if(!oldButtonProc)oldButtonProc=old;
    return b;
  };
  // Start-Zeile: SPIEL STARTEN breit + UPDATE (Setup/ZIP) daneben,
  // kleine Reihe darunter (101-104) bleibt unveraendert.
  hStart=button("SPIEL STARTEN",LX,Y_START,CW-144,START_H,100);
  button("UPDATE",LX+CW-134,Y_START,134,START_H,105);
  {
    int bw=(CW-30)/4;
    button("Neu laden",LX,Y_SMALL,bw,SMALL_H,101);
    button("Neue Instanz",LX+bw+10,Y_SMALL,bw,SMALL_H,102);
    button("Mods-Ordner",LX+2*(bw+10),Y_SMALL,bw,SMALL_H,103);
    button("Deinstallieren",LX+3*(bw+10),Y_SMALL,bw,SMALL_H,104);
  }
  if(DEV_LAUNCHER)
    // Nur DevLauncher: grosser orangefarbener INSTALLER-ERSTELLEN-
    // Knopf links auf der Szene (ueber den Editionen-Karten).
    // Normaler Launcher (Freunde) hat diesen Knopf nicht.
    button("INSTALLER ERSTELLEN",26,462-CARD_Y,300,48,106);
  refresh(h);
  ShowWindow(h,SW_SHOW);
  UpdateWindow(h);
  introAudioStart(); // Musik im kleinen Intro-Fenster (M = stumm)
  SetTimer(h,1,16,NULL); // Animation ~60 fps
  MSG msg;
  while(GetMessageA(&msg,NULL,0,0)){
    // ESC/Alt+Enter/F11/M auch abfangen, wenn ein Feld Fokus hat
    if(msg.message==WM_SYSKEYDOWN&&msg.wParam==VK_RETURN){
      if(!introDone)endIntro(h);
      else setLauncherFullscreen(h,!launcherFullscreen);
      continue;
    }
    if(msg.message==WM_KEYDOWN&&introDone
       &&msg.wParam==VK_ESCAPE&&launcherFullscreen){
      setLauncherFullscreen(h,false);continue;
    }
    if(msg.message==WM_KEYDOWN&&introDone&&msg.wParam==VK_F11){
      setLauncherFullscreen(h,!launcherFullscreen);continue;
    }
    if(msg.message==WM_KEYDOWN&&!introDone&&msg.wParam=='M'){
      introMuted=!introMuted;InvalidateRect(h,NULL,FALSE);continue;
    }
    TranslateMessage(&msg);DispatchMessage(&msg);
  }
  return 0;
}
