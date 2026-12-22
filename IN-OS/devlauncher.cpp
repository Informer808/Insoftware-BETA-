// IN-OS DevLauncher - Informer808 / 808 FORGE (nur fuer Manuel)
// ---------------------------------------------------------------
// IN-OS selbst ist nativ C++/Win32 und startet DIREKT ueber
// IN-OS.exe (erster Start: Setup-Assistent, danach Login).
// Dieser DevLauncher ist NICHT der Startweg und hat bewusst
// KEINEN Start-Button. Er ist nur Manuels Werkzeug:
//   "INSTALLER ERSTELLEN" (gross, orange) -> make_installer.bat
//      versteckt ausfuehren, eigenes Fenster mit Prozent/
//      Schritten/Log statt Terminal; vorhandene IN-OS-Setup.exe
//      wird automatisch aktualisiert (Umbenennen-Trick, auch
//      wenn sie laeuft). Freunde bekommen nur diese Setup.exe,
//      nie den DevLauncher.
//   "UPDATE (ZIP / SETUP)" -> neue IN-OS-Setup.exe oder Update-
//      ZIP waehlen; ZIP wird per PowerShell Expand-Archive ueber
//      den eigenen Ordner entpackt, Daten\ bleibt erhalten,
//      alte Reste (normaler Launcher / HTML-system-Ordner aus
//      frueheren Versionen) werden entfernt, Fortschrittsfenster
//      mit Prozent statt Terminal, danach startet der
//      DevLauncher neu.
//   "DEINSTALLIEREN" -> 2x Bestaetigung, loescht nur den eigenen
//      Programm-/Installationsordner inkl. Daten\, uebergeordneter
//      Ordner und ZIP bleiben, Verknuepfungen werden entfernt,
//      System-Ordner wie Downloads/Desktop/Windows nie.
// Auto-Update-Pruefung beim Start (Hintergrund, nur hier im
// DevLauncher): (a) neuere IN-OS-Setup.exe lokal in Downloads/
// Desktop/eigenem Ordner (Build-Marker "INOS_BUILD_MARKER=<build>"
// als Klartext in der Setup.exe), (b) https://informer808.de/
// inos/update.json (WinINet, nur HTTPS, nur dieser Host; JSON
// {build,version,datei,groesse,sha256}, Download nach Downloads
// mit Groessen- + SHA256-Pruefung). Immer erst fragen; Nein
// merken (update-dismissed.txt), aus per keine-update-pruefung.txt.
// Ehrlich: Freunde haben keinen DevLauncher und updaten einfach
// per neuer IN-OS-Setup.exe + "Aktualisieren" im Setup-Fenster.
// Fuer Internet-Updates muss Manuel nur einmal Setup.exe +
// update.json in den Ordner inos/ auf informer808.de hochladen,
// kein neuer Server (siehe README.txt).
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
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <utility>
#include <filesystem>
#include <cmath>
#include <cstdio>
#include "version.h"
namespace fs=std::filesystem;
// Diese Datei baut nur noch den DevLauncher (build_all.bat /
// build_devlauncher.bat setzen -DINOS_DEV_LAUNCHER). Es gibt
// keinen normalen Launcher mehr als Startweg.
static const bool DEV_LAUNCHER=true;

static void makeDpiAware(){
  HMODULE u=GetModuleHandleA("user32.dll");
  if(!u)return;
  typedef BOOL (WINAPI *Pfn)(void);
  Pfn fn=(Pfn)GetProcAddress(u,"SetProcessDPIAware");
  if(fn)fn();
}

// ---------------- Layout ----------------
static const int W=980,H=620;
static const int CARD_X=556,CARD_Y=24,CARD_W=400,CARD_H=H-48;
static const int BTN_X=CARD_X+32,BTN_W=CARD_W-64;
static HWND hUpdate=NULL,hUninstall=NULL,hDev=NULL;
static std::string status="Bereit. IN-OS startest du direkt ueber "
  "IN-OS.exe - hier nur Installer erstellen, Update, Deinstallieren.";
static int hoverId=0;
static bool hoverClose=false;
static RECT closeRect(){return {W-58,14,W-14,58};}
static bool inCloseRect(int x,int y){
  RECT r=closeRect();
  return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;
}
static WNDPROC oldButtonProc=NULL;
static HFONT fTitle=NULL,fSub=NULL,fLabel=NULL,fBtn=NULL,fSmall=NULL;
static HFONT fTiny=NULL,fHuge=NULL;
static DWORD startTick=0;

// ---------------- kleine Helfer ----------------
static std::string exeDir(){
  char buf[MAX_PATH]={0};GetModuleFileNameA(NULL,buf,MAX_PATH-1);
  std::string s=buf;size_t p=s.find_last_of("\\/");
  return p==std::string::npos?std::string("."):s.substr(0,p);
}
static std::string exeName(){
  char buf[MAX_PATH]={0};GetModuleFileNameA(NULL,buf,MAX_PATH-1);
  std::string s=buf;size_t p=s.find_last_of("\\/");
  return p==std::string::npos?s:s.substr(p+1);
}
static std::string readFile(const std::string& p){
  std::ifstream f(p);if(!f)return "";
  std::stringstream ss;ss<<f.rdbuf();return ss.str();
}
static std::string jsonString(const std::string& js,const std::string& key){
  std::string pat="\""+key+"\"";
  size_t p=js.find(pat);if(p==std::string::npos)return "";
  p=js.find(':',p+pat.size());if(p==std::string::npos)return "";
  p=js.find('"',p);if(p==std::string::npos)return "";
  size_t e=js.find('"',p+1);if(e==std::string::npos)return "";
  return js.substr(p+1,e-p-1);
}
static std::string trim(const std::string& s){
  size_t a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
  return a==std::string::npos?"":s.substr(a,b-a+1);
}
static std::string normPathLower(std::string p){
  for(char&c:p){if(c=='/')c='\\';
    if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');}
  while(p.size()>3&&p.back()=='\\')p.pop_back();
  return p;
}
static void setStatus(HWND h,const std::string& s){
  status=s;
  if(h)InvalidateRect(h,NULL,FALSE);
}
static std::string powershellExe(){
  char sysDir[MAX_PATH]={0};
  if(GetSystemDirectoryA(sysDir,MAX_PATH-1))
    return std::string(sysDir)+"\\WindowsPowerShell\\v1.0\\powershell.exe";
  return "powershell.exe";
}
static bool runHidden(const std::string& cmd,const std::string& workDir){
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char> buf(cmd.begin(),cmd.end());buf.push_back(0);
  if(!CreateProcessA(NULL,buf.data(),NULL,NULL,FALSE,CREATE_NO_WINDOW,
                     NULL,workDir.empty()?NULL:workDir.c_str(),&si,&pi))
    return false;
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  return true;
}
static bool writeTempScript(const std::string& name,const char* content,
                            std::string& outPath){
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir))return false;
  outPath=std::string(tempDir)+name
         +std::to_string(GetCurrentProcessId())+".ps1";
  std::ofstream sf(outPath,std::ios::binary);
  if(!sf)return false;
  sf<<content;
  return sf.good();
}

// ---------------- Deinstallieren (Sicherheitspruefung) ----------------
// Darf dieser Ordner deinstalliert werden? Nur der eigene IN-OS-
// Ordner mit Marker-Dateien - nie Laufwerk/Root/System/Benutzer-
// ordner/Downloads/Desktop selbst. Der uebergeordnete Ordner
// (z. B. "extrahiert") und eine ZIP daneben bleiben stehen, weil
// exakt nur dieser eine Ordner geloescht wird. (Wie IN-Flight.)
static bool uninstallPathSafe(const std::string& dirRaw,
                              const std::string& profileRaw,
                              bool hasMarkers,std::string& reason){
  std::string dir=normPathLower(dirRaw);
  std::string profile=normPathLower(profileRaw);
  if(!hasMarkers){reason="Marker-Dateien (os.cpp + devlauncher.cpp + build_all.bat oder IN-OS.exe) fehlen";return false;}
  if(dir.size()<6||dir[1]!=':'||dir[2]!='\\'){
    reason="Kein normaler Windows-Ordnerpfad";return false;}
  if(dir.find('"')!=std::string::npos||dir.find('%')!=std::string::npos){
    reason="Pfad enthaelt unzulaessige Zeichen";return false;}
  int depth=0;for(char c:dir)if(c=='\\')depth++;
  std::string base=dir.substr(dir.find_last_of('\\')+1);
  const char* generic[]={"extrahiert","extracted","downloads",
    "desktop","documents","users","windows","programme","spiele",
    "games","temp","tmp","programs"};
  for(const char*g:generic)
    if(base==g){reason="Generischer Ordnername - IN-OS muss in "
                       "seinem eigenen Unterordner liegen";return false;}
  if(depth<2&&base.find("in-os")==std::string::npos
     &&base.find("inos")==std::string::npos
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
static bool hasInosMarkers(const std::string& dir){
  std::error_code ec;
  bool sources=fs::exists(dir+"\\os.cpp",ec)
            &&fs::exists(dir+"\\devlauncher.cpp",ec)
            &&fs::exists(dir+"\\build_all.bat",ec);
  bool installed=fs::exists(dir+"\\IN-OS.exe",ec);
  // Alte Installationen (HTML-Version mit system-Ordner und
  // normalem Launcher) trotzdem erkennen, damit Update/
  // Deinstallieren sie sauber uebernehmen bzw. entfernen.
  bool oldInstalled=fs::is_directory(dir+"\\system",ec)
                 &&(fs::exists(dir+"\\IN-OS-Launcher.exe",ec)
                    ||fs::exists(dir+"\\version.txt",ec));
  return sources||installed||oldInstalled;
}
static void uninstallInos(HWND h){
  std::string dir=exeDir();
  std::error_code ec;
  bool markers=hasInosMarkers(dir);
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
        "IN-OS deinstallieren",MB_ICONWARNING);
      return;
    }
  }}catch(...){}
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string reason;
  if(!uninstallPathSafe(dir,profile,markers,reason)){
    std::string msg="Deinstallieren abgebrochen (Sicherheit): "+reason
      +".\n\nOrdner: "+dir
      +"\n\nEs wurde NICHTS geloescht. IN-OS muss in seinem eigenen "
        "Ordner liegen (mit os.cpp + devlauncher.cpp + "
        "build_all.bat oder IN-OS.exe), nicht direkt in "
        "Downloads/Desktop/Root.";
    MessageBoxA(h,msg.c_str(),"IN-OS deinstallieren",MB_ICONERROR);
    return;
  }
  std::string parent=dir;
  size_t slash=parent.find_last_of("\\/");
  if(slash!=std::string::npos)parent=parent.substr(0,slash);
  std::string msg=
    "IN-OS wirklich deinstallieren?\n\n"
    "GELOESCHT wird nur dieser Ordner mit allem darin (IN-OS, "
    "DevLauncher UND der Ordner Daten mit deinen IN-OS-Dateien, "
    "Einstellungen und deinem Konto):\n"+dir+
    "\n\nSTEHEN BLEIBEN:\n- der uebergeordnete Ordner: "+parent+
    "\n- eine ZIP-Datei daneben (falls vorhanden)\n"
    "- alles ausserhalb dieses Ordners\n\n"
    "Desktop- und Startmenue-Verknuepfungen werden entfernt.\n"
    "Das kann nicht rueckgaengig gemacht werden.";
  int answer=MessageBoxA(h,msg.c_str(),"IN-OS deinstallieren",
                         MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
  if(answer!=IDYES)return;
  int answer2=MessageBoxA(h,
    "Wirklich sicher? Der Ordner oben wird komplett geloescht, "
    "inkl. deiner IN-OS-Dateien in Daten.",
    "IN-OS deinstallieren",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
  if(answer2!=IDYES)return;
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir)){
    MessageBoxA(h,"TEMP-Ordner nicht gefunden - nichts geloescht.",
                "IN-OS deinstallieren",MB_ICONERROR);
    return;
  }
  std::string batch=std::string(tempDir)+"inos-deinstall-"
                   +std::to_string(GetCurrentProcessId())+".bat";
  {
    std::ofstream bf(batch);
    if(!bf){
      MessageBoxA(h,"Deinstall-Batch konnte nicht geschrieben werden "
                    "- nichts geloescht.",
                  "IN-OS deinstallieren",MB_ICONERROR);
      return;
    }
    bf<<"@echo off\r\n"
      <<"rem IN-OS Deinstallation: nur der eigene Ordner.\r\n"
      <<"rem Marker-Check: ohne IN-OS-Dateien wird NICHTS geloescht.\r\n"
      <<"if not exist \""<<dir<<"\\IN-OS.exe\" if not exist \""
      <<dir<<"\\os.cpp\" goto ende\r\n"
      <<"del /q \"%USERPROFILE%\\Desktop\\IN-OS.lnk\" 2>nul\r\n"
      <<"rmdir /s /q \"%APPDATA%\\Microsoft\\Windows\\Start Menu\\"
        "Programs\\IN-OS\" 2>nul\r\n"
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
  if(!runHidden(cmd,tempDir)){
    MessageBoxA(h,"Deinstallation konnte nicht gestartet werden "
                  "- nichts geloescht.",
                "IN-OS deinstallieren",MB_ICONERROR);
    return;
  }
  MessageBoxA(h,"Deinstallation laeuft: Der DevLauncher schliesst sich "
                "jetzt, danach wird nur der IN-OS-Ordner geloescht. "
                "Uebergeordneter Ordner und ZIP bleiben stehen.\n\n"
                "Falls IN-OS noch offen ist, es bitte schliessen, "
                "damit alles geloescht werden kann.",
              "IN-OS deinstallieren",MB_ICONINFORMATION);
  DestroyWindow(h);
}

// ---------------- Update: Setup.exe / ZIP ----------------
static long long parseBuildAfter(const std::string& s,size_t pos){
  while(pos<s.size()&&!(s[pos]>='0'&&s[pos]<='9'))pos++;
  long long v=0;bool any=false;
  while(pos<s.size()&&s[pos]>='0'&&s[pos]<='9'){
    v=v*10+(s[pos]-'0');pos++;any=true;
    if(v>999999999999LL)return 0;
  }
  return any?v:0;
}
static long long jsonBuildNumber(const std::string& js){
  size_t p=js.find("\"build\"");
  if(p==std::string::npos)return 0;
  p=js.find(':',p);
  return p==std::string::npos?0:parseBuildAfter(js,p+1);
}
// Build-Marker in der Setup.exe suchen ("INOS_BUILD_MARKER=<build>"
// steht als Klartext im Installer und wird von
// make_update_manifest.ps1 zusaetzlich ans Dateiende gehaengt).
static long long setupMarkerBuild(const std::string& path){
  std::ifstream f(path,std::ios::binary|std::ios::ate);
  if(!f)return 0;
  std::streamoff sz=f.tellg();
  if(sz<1024||sz>300LL*1024*1024)return 0;
  f.seekg(0);
  std::string buf((size_t)sz,'\0');
  f.read(&buf[0],sz);
  const std::string key="INOS_BUILD_MARKER=";
  long long best=0;
  size_t p=0;
  while((p=buf.find(key,p))!=std::string::npos){
    long long b=parseBuildAfter(buf,p+key.size());
    if(b>best)best=b;
    p+=key.size();
  }
  return best;
}
static bool validSetupFile(const std::string& path,std::string& reason){
  std::error_code ec;
  auto sz=fs::file_size(path,ec);
  if(ec||sz<50000||sz>300ull*1024*1024){
    reason="Datei zu klein/gross fuer ein IN-OS-Setup";return false;}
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
// aktualisiert sie, Daten\ bleibt). DevLauncher schliesst sich.
static void runSetupInstaller(HWND h,const std::string& setup){
  std::string dir=setup;
  size_t slash=dir.find_last_of("\\/");
  dir=slash==std::string::npos?exeDir():dir.substr(0,slash);
  HINSTANCE r=ShellExecuteA(h,"open",setup.c_str(),NULL,
                            dir.c_str(),SW_SHOWNORMAL);
  if((INT_PTR)r<=32){
    MessageBoxA(h,("Setup konnte nicht gestartet werden:\n"+setup+
                   "\n\nNichts veraendert.").c_str(),
                "IN-OS Update",MB_ICONERROR);
    return;
  }
  setStatus(h,"Setup laeuft - dort Aktualisieren klicken. "
              "DevLauncher schliesst sich ...");
  DestroyWindow(h);
}
// ZIP grob pruefen: PK-Signatur + IN-OS-Marker-Namen in der Datei
// (Central Directory enthaelt die Dateinamen im Klartext). Die
// genaue Traversal-Pruefung macht das Update-Skript vor dem
// Entpacken noch einmal Eintrag fuer Eintrag.
static bool checkUpdateZip(const std::string& path,std::string& error){
  std::ifstream f(path,std::ios::binary|std::ios::ate);
  if(!f){error="ZIP nicht lesbar";return false;}
  std::streamoff sz=f.tellg();
  if(sz<1024||sz>500LL*1024*1024){error="ZIP zu klein/gross";return false;}
  f.seekg(0);
  std::string buf((size_t)sz,'\0');
  f.read(&buf[0],sz);
  if(buf.size()<2||buf[0]!='P'||buf[1]!='K'){
    error="Keine ZIP-Datei (PK fehlt)";return false;}
  bool marker=buf.find("os.cpp")!=std::string::npos
           ||buf.find("devlauncher.cpp")!=std::string::npos
           ||buf.find("IN-OS.exe")!=std::string::npos;
  if(!marker){
    error="Keine IN-OS-Dateien in der ZIP (os.cpp / "
          "devlauncher.cpp / IN-OS.exe fehlen)";
    return false;
  }
  return true;
}

// ZIP-Update-Skript: eigenes Fenster mit Prozent + Schritten + Log
// (kein Terminal). Wartet aufs DevLauncher-Ende, prueft jeden
// ZIP-Eintrag (kein .., keine absoluten Pfade), sichert den
// Daten-Ordner, entpackt per Expand-Archive in einen Staging-
// Ordner, kopiert ueber den eigenen Ordner, entfernt alte Reste
// (normaler Launcher / HTML-system-Ordner), stellt den Daten-
// Ordner wieder her, baut neu falls die ZIP nur Quellen
// enthaelt und startet den DevLauncher neu.
static const char* UPDATE_PS_SCRIPT=R"INOS_PS(
param([string]$Dir,[string]$Zip,[int]$DevLauncherPid,[string]$DevLauncherExe)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$form=New-Object System.Windows.Forms.Form
$form.Text='IN-OS Update - 808 FORGE'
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
$lblTitle.Text='IN-OS UPDATE';$lblTitle.AutoSize=$true
$lblTitle.Font=New-Object System.Drawing.Font('Segoe UI',19,[System.Drawing.FontStyle]::Bold)
$lblTitle.Location=New-Object System.Drawing.Point(24,16)
$form.Controls.Add($lblTitle)
$lblPct=New-Object System.Windows.Forms.Label
$lblPct.Text='0 %';$lblPct.AutoSize=$true
$lblPct.Font=New-Object System.Drawing.Font('Segoe UI',26,[System.Drawing.FontStyle]::Bold)
$lblPct.ForeColor=[System.Drawing.Color]::FromArgb(120,220,255)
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
$script:stepNames=@('ZIP pruefen (keine gefaehrlichen Pfade)','Deine Daten sichern (Ordner Daten)',
 'ZIP entpacken (Expand-Archive)','Neue Dateien in den IN-OS-Ordner kopieren',
 'Daten wiederherstellen','Neu bauen falls noetig (build_all.bat)','Fertig - DevLauncher startet neu')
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
$script:curIdx=0
function Step($pct,$idx,$msg){
  if($pct -gt $bar.Value){$bar.Value=[Math]::Min(100,[int]$pct)}
  $lblPct.Text=([string]$bar.Value)+' %'
  if($msg){$lblStep.Text=$msg;$txtLog.AppendText($msg+"`r`n")}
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
$stage=Join-Path $env:TEMP ('inos-update-stage-'+$PID)
$backup=Join-Path $env:TEMP ('inos-update-daten-'+$PID)
try{
  Step 5 0 'Warte, bis der DevLauncher geschlossen ist ...'
  $waited=0
  while((Get-Process -Id $DevLauncherPid -ErrorAction SilentlyContinue) -and $waited -lt 60){
    Start-Sleep -Milliseconds 500;$waited++
    [System.Windows.Forms.Application]::DoEvents()
  }
  Step 12 0 'ZIP-Eintraege werden geprueft ...'
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $za=[System.IO.Compression.ZipFile]::OpenRead($Zip)
  try{
    foreach($e in $za.Entries){
      $n=$e.FullName.Replace('\','/')
      if($n -match '(^|/)\.\.(/|$)' -or $n.StartsWith('/') -or $n -match '^[A-Za-z]:'){
        throw ('Gefaehrlicher Pfad in der ZIP: '+$e.FullName)
      }
    }
  }finally{$za.Dispose()}
  Step 22 1 'Deine Daten (Ordner Daten) werden gesichert ...'
  $daten=Join-Path $Dir 'Daten'
  if(Test-Path -LiteralPath $daten){
    if(Test-Path -LiteralPath $backup){Remove-Item -LiteralPath $backup -Recurse -Force}
    Copy-Item -LiteralPath $daten -Destination $backup -Recurse -Force
  }
  Step 38 2 'ZIP wird entpackt ...'
  if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Recurse -Force}
  New-Item -ItemType Directory -Force -Path $stage | Out-Null
  Expand-Archive -LiteralPath $Zip -DestinationPath $stage -Force
  # Wurzel finden: Dateien direkt in der ZIP oder in einem Ordner
  $root=$stage
  if(-not (Test-Path -LiteralPath (Join-Path $root 'os.cpp')) -and
     -not (Test-Path -LiteralPath (Join-Path $root 'IN-OS.exe'))){
    $subs=@(Get-ChildItem -LiteralPath $stage -Directory)
    foreach($s in $subs){
      if((Test-Path -LiteralPath (Join-Path $s.FullName 'os.cpp')) -or
         (Test-Path -LiteralPath (Join-Path $s.FullName 'IN-OS.exe'))){
        $root=$s.FullName;break
      }
    }
  }
  if(-not (Test-Path -LiteralPath (Join-Path $root 'os.cpp')) -and
     -not (Test-Path -LiteralPath (Join-Path $root 'IN-OS.exe'))){
    throw 'In der ZIP wurden keine IN-OS-Dateien gefunden (os.cpp / IN-OS.exe).'
  }
  $hasExe=Test-Path -LiteralPath (Join-Path $root 'IN-OS.exe')
  Step 55 3 'Neue Dateien werden kopiert (Daten bleibt) ...'
  Get-ChildItem -LiteralPath $root -Force | Where-Object { $_.Name -ne 'Daten' } |
    ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $Dir -Recurse -Force }
  # Alte Reste frueherer Versionen entfernen (Daten bleibt!):
  # normaler Launcher und HTML-system-Ordner werden nicht mehr
  # gebraucht, IN-OS startet direkt ueber IN-OS.exe.
  $oldLauncher=Join-Path $Dir 'IN-OS-Launcher.exe'
  if(Test-Path -LiteralPath $oldLauncher){Remove-Item -LiteralPath $oldLauncher -Force -ErrorAction SilentlyContinue}
  $oldSystem=Join-Path $Dir 'system'
  if(Test-Path -LiteralPath $oldSystem){Remove-Item -LiteralPath $oldSystem -Recurse -Force -ErrorAction SilentlyContinue}
  foreach($oldFile in @('launcher.cpp','build_launcher.bat')){
    $oldPath=Join-Path $Dir $oldFile
    if(Test-Path -LiteralPath $oldPath){Remove-Item -LiteralPath $oldPath -Force -ErrorAction SilentlyContinue}
  }
  Step 70 4 'Deine Daten werden wiederhergestellt ...'
  if(Test-Path -LiteralPath $backup){
    New-Item -ItemType Directory -Force -Path $daten | Out-Null
    Copy-Item -Path (Join-Path $backup '*') -Destination $daten -Recurse -Force
    Remove-Item -LiteralPath $backup -Recurse -Force
  }
  if(-not $hasExe){
    Step 80 5 'ZIP enthielt nur Quellen - build_all.bat baut neu ...'
    $wrap=Join-Path $env:TEMP ('inos-update-build-'+$PID+'.cmd')
    "@echo off`r`necho.|call build_all.bat`r`nexit /b %errorlevel%" |
      Set-Content -LiteralPath $wrap -Encoding ASCII
    $bp=Start-Process -FilePath 'cmd.exe' -ArgumentList @('/c',('"'+$wrap+'"')) `
      -WorkingDirectory $Dir -WindowStyle Hidden -PassThru -Wait
    if($bp.ExitCode -ne 0){throw 'build_all.bat ist fehlgeschlagen - bitte von Hand ausfuehren.'}
  }else{
    Step 88 5 'Fertige .exe-Dateien waren in der ZIP - kein Bauen noetig.'
  }
  if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage -Recurse -Force}
  Step 100 6 'Update fertig! Der DevLauncher startet neu.'
  $devPath=Join-Path $Dir $DevLauncherExe
  if(-not (Test-Path -LiteralPath $devPath)){
    $devPath=Join-Path $Dir 'IN-OS-DevLauncher.exe'
  }
  if(Test-Path -LiteralPath $devPath){
    Start-Process -FilePath $devPath -WorkingDirectory $Dir
  }
}catch{
  $lblStep.Text='Fehler: '+$_.Exception.Message
  $lblStep.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  $lblPct.ForeColor=[System.Drawing.Color]::FromArgb(255,120,110)
  $txtLog.AppendText(('FEHLER: '+$_.Exception.Message+"`r`n"))
  $txtLog.AppendText("Deine Daten (Ordner Daten) wurden nicht geloescht.`r`n")
}
$btnClose.Text='Schliessen';$btnClose.Enabled=$true
$script:canClose=$true
[System.Windows.Forms.Application]::Run($form)
try{Remove-Item -LiteralPath $PSCommandPath -Force -ErrorAction SilentlyContinue}catch{}
)INOS_PS";

static void updateInos(HWND h){
  std::string dir=exeDir();
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string downloads=std::string(profile)+"\\Downloads";
  std::string parent=dir;
  size_t slash=parent.find_last_of("\\/");
  if(slash!=std::string::npos&&slash>2)parent=parent.substr(0,slash);
  std::error_code ec0;
  std::string initialDir=fs::is_directory(downloads,ec0)?downloads:parent;
  // Dateidialog: comdlg32 dynamisch laden (keine Extra-Linker-Lib)
  HMODULE dlg=LoadLibraryA("comdlg32.dll");
  typedef BOOL (WINAPI *PfnGetOpenFileNameA)(LPOPENFILENAMEA);
  PfnGetOpenFileNameA getOpenFile=dlg?(PfnGetOpenFileNameA)
    GetProcAddress(dlg,"GetOpenFileNameA"):NULL;
  if(!getOpenFile){
    MessageBoxA(h,"Dateidialog nicht verfuegbar (comdlg32.dll). "
                  "Nichts veraendert.",
                "IN-OS Update",MB_ICONERROR);
    return;
  }
  char fileBuf[MAX_PATH]={0};
  char filter[]="IN-OS Update: Setup.exe oder ZIP (*.exe;*.zip)\0*.exe;*.zip\0"
                "IN-OS-Setup.exe (*.exe)\0*.exe\0"
                "Update-ZIP (*.zip)\0*.zip\0"
                "Alle Dateien (*.*)\0*.*\0\0";
  char dlgTitle[]="Neues IN-OS-Setup (oder Update-ZIP) waehlen";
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
    std::string reason;
    if(!validSetupFile(chosen,reason)){
      MessageBoxA(h,("Das ist kein gueltiges IN-OS-Setup: "+reason
        +"\n\nDatei: "+chosen+"\n\nEs wurde NICHTS veraendert.").c_str(),
        "IN-OS Update",MB_ICONERROR);
      return;
    }
    long long build=setupMarkerBuild(chosen);
    std::string base=chosenLower.substr(chosenLower.find_last_of('\\')+1);
    bool looksLikeSetup=(base.find("in-os")!=std::string::npos
                      ||base.find("inos")!=std::string::npos)
                     &&base.find("setup")!=std::string::npos;
    if(build==0&&!looksLikeSetup){
      MessageBoxA(h,("Diese .exe sieht nicht nach IN-OS-Setup aus "
        "(Name und Build-Marker fehlen):\n"+chosen+
        "\n\nBitte die neue IN-OS-Setup.exe waehlen. "
        "Nichts veraendert.").c_str(),
        "IN-OS Update",MB_ICONERROR);
      return;
    }
    std::string msg=
      "IN-OS mit diesem Installer updaten?\n\nSetup: "+chosen+"\n"
      +(build>0
        ?"Setup-Build: "+std::to_string(build)
         +"  (installiert: "+std::to_string(INOS_BUILD)+")\n"
        :"Setup-Build: unbekannt (Setup ohne Marker)\n")
      +"\nSo laeuft es:\n"
       "- Das Setup-Fenster oeffnet sich (Postman-Stil): dort "
       "Aktualisieren klicken, Fortschritt mit Prozent.\n"
       "- Deine Daten (Ordner Daten) bleiben.\n"
       "- Danach im Setup direkt IN-OS starten.";
    if(build>0&&build<=INOS_BUILD)
      msg+="\n\nACHTUNG: Dieses Setup ist NICHT neuer als deine "
           "installierte Version.";
    int answer=MessageBoxA(h,msg.c_str(),"IN-OS Update",
                           MB_YESNO|MB_ICONQUESTION
                           |(build>0&&build<=INOS_BUILD
                             ?MB_DEFBUTTON2:MB_DEFBUTTON1));
    if(answer!=IDYES){setStatus(h,"Update abgebrochen.");return;}
    runSetupInstaller(h,chosen);
    return;
  }
  if(!isZip){
    MessageBoxA(h,"Bitte die neue IN-OS-Setup.exe oder eine "
                  "Update-ZIP waehlen. Nichts veraendert.",
                "IN-OS Update",MB_ICONERROR);
    return;
  }
  // ZIP-Weg: erst Zielordner-Sicherheit + ZIP-Inhalt pruefen.
  std::string reason;
  if(!uninstallPathSafe(dir,profile,hasInosMarkers(dir),reason)){
    MessageBoxA(h,("Update abgebrochen (Sicherheit): "+reason
      +".\n\nOrdner: "+dir
      +"\n\nEs wurde NICHTS veraendert. IN-OS muss in seinem "
        "eigenen Ordner liegen.").c_str(),
      "IN-OS Update",MB_ICONERROR);
    return;
  }
  std::string zipError;
  if(!checkUpdateZip(chosen,zipError)){
    MessageBoxA(h,("Update abgebrochen: "+zipError
      +"\n\nZIP: "+chosen+"\n\nEs wurde NICHTS veraendert.").c_str(),
      "IN-OS Update",MB_ICONERROR);
    setStatus(h,"Update-ZIP abgelehnt: "+zipError);
    return;
  }
  std::string msg=
    "IN-OS aus dieser ZIP updaten?\n\nZIP: "+chosen+
    "\n\nSo laeuft es:\n"
    "- Der DevLauncher schliesst sich und startet danach neu, "
    "damit auch er selbst ersetzt werden kann.\n"
    "- Ein Update-Fenster mit Prozent + Schritten entpackt die ZIP "
    "(Expand-Archive, kein Terminal) und kopiert die neuen "
    "Dateien in:\n"+dir+
    "\n- Deine Daten (Ordner Daten) bleiben "
    "erhalten.\n"
    "- Enthielt die ZIP nur Quellen, baut build_all.bat neu.\n"
    "- IN-OS vorher bitte schliessen (Herunterfahren in IN-OS).";
  int answer=MessageBoxA(h,msg.c_str(),"IN-OS Update",
                         MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);
  if(answer!=IDYES){setStatus(h,"Update abgebrochen.");return;}
  std::string script;
  if(!writeTempScript("inos-update-",UPDATE_PS_SCRIPT,script)){
    MessageBoxA(h,"Update-Skript konnte nicht geschrieben werden "
                  "- nichts veraendert.",
                "IN-OS Update",MB_ICONERROR);
    return;
  }
  char tempDir[MAX_PATH]={0};GetTempPathA(MAX_PATH-1,tempDir);
  std::string cmd="\""+powershellExe()+"\" -NoProfile -WindowStyle Hidden "
                  "-ExecutionPolicy Bypass -File \""+script
                  +"\" -Dir \""+dir+"\" -Zip \""+chosen
                  +"\" -DevLauncherPid "
                  +std::to_string(GetCurrentProcessId())
                  +" -DevLauncherExe \""+exeName()+"\"";
  if(!runHidden(cmd,tempDir)){
    MessageBoxA(h,"Update konnte nicht gestartet werden - "
                  "nichts veraendert.",
                "IN-OS Update",MB_ICONERROR);
    return;
  }
  setStatus(h,"Update laeuft im eigenen Fenster. DevLauncher "
              "schliesst sich und startet danach neu ...");
  DestroyWindow(h);
}

// ---------------- Auto-Update (lokal + informer808.de) ----------------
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
// --- WinINet dynamisch laden (wininet.lib ist zwar verlinkt, so
// bleibt der Code aber wie in der IN-Flight-Vorlage robust) ---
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
// Nur HTTPS und nur Manuels eigene Website - sonst nichts.
static bool httpsHostAllowed(const std::string& url){
  if(url.rfind("https://",0)!=0)return false;
  std::string rest=url.substr(8);
  size_t slash=rest.find('/');
  std::string host=normPathLower(rest.substr(0,slash));
  return host=="informer808.de"||host=="www.informer808.de";
}
static bool fetchUrlText(const std::string& url,std::string& out){
  WinInet wi;if(!wi.load())return false;
  HINET ses=wi.open("IN-OS-DevLauncher/1.0",1,NULL,NULL,0);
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
static std::string sha256OfFile(const std::string& path){
  char tempDir[MAX_PATH]={0};
  if(!GetTempPathA(MAX_PATH-1,tempDir))return "";
  std::string outFile=std::string(tempDir)+"inos-hash-"
                     +std::to_string(GetCurrentProcessId())+".txt";
  std::string esc;
  for(char c:path){if(c=='\'')esc+="''";else esc+=c;}
  std::string cmd="powershell.exe -NoProfile -Command \""
    "(Get-FileHash -Algorithm SHA256 -LiteralPath '"+esc+"').Hash\" > \""
    +outFile+"\"";
  STARTUPINFOA si={};si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::vector<char> cb(cmd.begin(),cmd.end());cb.push_back(0);
  if(!CreateProcessA(NULL,cb.data(),NULL,NULL,FALSE,CREATE_NO_WINDOW,
                     NULL,NULL,&si,&pi))return "";
  WaitForSingleObject(pi.hProcess,30000);
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  std::string h=trim(readFile(outFile));
  DeleteFileA(outFile.c_str());
  for(char&c:h)if(c>='A'&&c<='Z')c=(char)(c-'A'+'a');
  return h.size()==64?h:std::string();
}
static bool downloadSetup(const FoundUpdate& u,std::string& outPath,
                          std::string& error){
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string dl=std::string(profile)+"\\Downloads";
  std::error_code ec;
  if(!fs::is_directory(dl,ec))dl=exeDir();
  outPath=dl+"\\IN-OS-Setup.exe";
  std::string tmp=outPath+".download";
  WinInet wi;
  if(!wi.load()){error="wininet.dll nicht verfuegbar";return false;}
  HINET ses=wi.open("IN-OS-DevLauncher/1.0",1,NULL,NULL,0);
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
    if(total>300LL*1024*1024){ok=false;break;}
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
  long long marker=setupMarkerBuild(tmp);
  if(marker>0&&marker!=u.build){
    DeleteFileA(tmp.c_str());
    error="Build-Marker der heruntergeladenen Datei passt nicht";
    return false;
  }
  if(!MoveFileExA(tmp.c_str(),outPath.c_str(),
                  MOVEFILE_REPLACE_EXISTING|MOVEFILE_COPY_ALLOWED)){
    std::string alt=dl+"\\IN-OS-Setup-neu.exe";
    if(!MoveFileExA(tmp.c_str(),alt.c_str(),
                    MOVEFILE_REPLACE_EXISTING|MOVEFILE_COPY_ALLOWED)){
      error="Setup konnte nicht in Downloads gelegt werden";return false;
    }
    outPath=alt;
  }
  return true;
}
static void scanLocalUpdates(FoundUpdate& best){
  char profile[MAX_PATH]={0};
  GetEnvironmentVariableA("USERPROFILE",profile,MAX_PATH-1);
  std::string dir=exeDir();
  std::vector<std::string> dirs={dir,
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
      if(low.rfind("in-os-setup",0)==0
         &&low.size()>4&&low.substr(low.size()-4)==".exe"){
        build=setupMarkerBuild(path);setupPath=path;
      }else if(low=="inos-update.json"||low=="update.json"){
        std::string js=readFile(path);
        build=jsonBuildNumber(js);
        std::string fn=jsonString(js,"datei");
        if(fn.empty())fn=jsonString(js,"setup");
        if(fn.empty())fn=jsonString(js,"file");
        if(fn.find('\\')==std::string::npos
           &&fn.find('/')==std::string::npos&&!fn.empty())
          setupPath=d+"\\"+fn;
      }
      if(build>INOS_BUILD&&build>best.build&&!setupPath.empty()){
        std::string reason;
        if(!validSetupFile(setupPath,reason))continue;
        best=FoundUpdate();
        best.online=false;best.build=build;best.path=setupPath;
        best.version=INOS_VERSION;
        best.source="gefunden in "+d;
      }
    }
  }
}
static void scanOnlineUpdate(FoundUpdate& best){
  const char* manifest="https://informer808.de/inos/update.json";
  std::string js;
  if(!fetchUrlText(manifest,js))return;
  long long build=jsonBuildNumber(js);
  if(build<=INOS_BUILD||build<best.build)return;
  std::string url=jsonString(js,"datei");
  if(url.empty())url=jsonString(js,"setup_url");
  if(url.empty())url=jsonString(js,"url");
  if(url.empty())url="IN-OS-Setup.exe";
  if(url.rfind("https://",0)!=0){ // relativ zum Manifest
    std::string base=manifest;
    url=base.substr(0,base.find_last_of('/')+1)+url;
  }
  if(!httpsHostAllowed(url))return;
  FoundUpdate cand;
  cand.online=true;cand.build=build;cand.url=url;
  cand.version=jsonString(js,"version");
  if(cand.version.empty())cand.version=INOS_VERSION;
  cand.sha256=jsonString(js,"sha256");
  size_t sp=js.find("\"groesse\"");
  if(sp==std::string::npos)sp=js.find("\"size\"");
  if(sp!=std::string::npos){
    sp=js.find(':',sp);
    if(sp!=std::string::npos)cand.size=parseBuildAfter(js,sp+1);
  }
  cand.source="von informer808.de";
  best=cand;
}
static DWORD WINAPI autoUpdateThread(LPVOID param){
  HWND h=(HWND)param;
  Sleep(1200); // erst DevLauncher zeigen, dann fragen
  FoundUpdate best;
  scanLocalUpdates(best);
  scanOnlineUpdate(best); // nur neuer als lokal gewinnt
  if(best.build>INOS_BUILD&&best.build>dismissedBuild()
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
    "Ein IN-OS-Update ist verfuegbar!\n\n"
    "Installiert: "+std::string(INOS_VERSION)+" (Build "
    +std::to_string(INOS_BUILD)+")\n"
    "Neu: "+u->version+" (Build "+std::to_string(u->build)+") "
    +u->source+"\n\n"
    +(u->online
      ?"Soll der DevLauncher das neue Setup jetzt herunterladen "
       "(nach Downloads) und das Update starten?\n"
      :"Soll das Update aus dieser Setup-Datei jetzt starten?\n"
       +u->path+"\n")
    +"\nDeine Daten (Ordner Daten) bleiben erhalten. "
     "Freunde updaten einfach per neuer IN-OS-Setup.exe und "
     "Aktualisieren im Setup - sie haben keinen DevLauncher.\n"
     "Nein = diese Version nicht mehr fragen "
     "(manuell geht immer ueber den UPDATE-Knopf).";
  int a=MessageBoxA(h,msg.c_str(),"IN-OS Update verfuegbar",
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
                  "IN-OS Update",MB_ICONERROR);}
  }else{
    runSetupInstaller(h,u->path);
  }
  delete u;
}

// ---------------- Installer erstellen (nur DevLauncher) ----------------
// Startet make_installer.bat VERSTECKT (keine Konsole): Ein eigenes
// Fortschrittsfenster (PowerShell/WinForms in %TEMP%) zeigt Prozent,
// Balken, Status-Schritte und Log und liest dafuer das Build-Log
// mit. Existiert IN-OS-Setup.exe schon, wird sie automatisch
// AKTUALISIERT (ueberschrieben, auch wenn sie gerade laeuft -
// make_installer.bat benennt die alte .exe dann um), kein Fehler.
static const char* INSTALLER_PS_SCRIPT=R"INOS_PS(
param([string]$Dir)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$setup=Join-Path $Dir 'IN-OS-Setup.exe'
$existed=Test-Path -LiteralPath $setup -PathType Leaf
$form=New-Object System.Windows.Forms.Form
$form.Text='IN-OS Installer erstellen - 808 FORGE'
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
$lblStep.Text=if($existed){'Vorhandene IN-OS-Setup.exe wird aktualisiert ...'}else{'IN-OS-Setup.exe wird erstellt ...'}
$lblStep.Size=New-Object System.Drawing.Size(520,26)
$lblStep.Location=New-Object System.Drawing.Point(24,62)
$form.Controls.Add($lblStep)
$bar=New-Object System.Windows.Forms.ProgressBar
$bar.Minimum=0;$bar.Maximum=100;$bar.Value=0
$bar.Size=New-Object System.Drawing.Size(520,26)
$bar.Location=New-Object System.Drawing.Point(24,92)
$form.Controls.Add($bar)
$script:stepNames=@('Pruefen (vorhandene Setup.exe?)','IN-OS bauen (IN-OS.exe, nativ C++)',
 'DevLauncher bauen (nur Manuel)','Dateien packen (native Version, kein HTML)',
 'IN-OS-Setup.exe bauen','Alte Setup.exe ersetzen / aktualisieren','Fertig')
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
$log=Join-Path $env:TEMP ('inos-installer-'+$PID+'.log')
$errLog=Join-Path $env:TEMP ('inos-installer-'+$PID+'-err.log')
$wrap=Join-Path $env:TEMP ('inos-installer-'+$PID+'.cmd')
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
        if($ln -match 'Baue IN-OS-DevLauncher\.exe') {Step 44 2 'DevLauncher (nur Manuel) wird gebaut ...'}
        elseif($ln -match 'Baue IN-OS\.exe') {Step 18 1 'IN-OS.exe (nativ C++) wird gebaut ...'}
        elseif($ln -match 'Packe Dateien') {Step 64 3 'Dateien werden gepackt ...'}
        elseif($ln -match 'Payload gepackt') {Step 74 4 'Payload fertig, Setup.exe wird gebaut ...'}
        elseif($ln -match 'Baue IN-OS-Setup\.exe') {Step 84 4 'IN-OS-Setup.exe wird gebaut ...'}
        elseif($ln -match 'Aktualisiere vorhandene|Ersetze laufende') {Step 94 5 'Alte Setup.exe wird ersetzt ...'}
        elseif($ln -match 'FERTIG: IN-OS-Setup') {Step 98 5 'Fast fertig ...'}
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
  if(-not (Test-Path -LiteralPath $setup -PathType Leaf)){throw 'IN-OS-Setup.exe fehlt nach dem Bauen.'}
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
)INOS_PS";
static void createInstaller(HWND h){
  if(!DEV_LAUNCHER)return; // nur DevLauncher (nur fuer Manuel)
  std::string dir=exeDir();
  std::string bat=dir+"\\make_installer.bat";
  std::error_code ec;
  if(!fs::exists(bat,ec)){
    MessageBoxA(h,("make_installer.bat nicht gefunden:\n"+bat+
      "\n\nDer DevLauncher muss im IN-OS-Ordner liegen (neben "
      "os.cpp/devlauncher.cpp), damit er den Installer bauen kann.").c_str(),
      "IN-OS DevLauncher",MB_ICONERROR);
    return;
  }
  bool existed=fs::exists(dir+"\\IN-OS-Setup.exe",ec);
  std::string msg=existed?
    "IN-OS-Setup.exe ist schon da - sie wird jetzt AUTOMATISCH "
    "AKTUALISIERT (ueberschrieben, kein Fehler, auch wenn sie "
    "gerade offen ist).\n\n":
    "IN-OS-Setup.exe jetzt erstellen?\n\n";
  msg+="Ein eigenes Fenster mit Prozent + Fortschrittsbalken "
    "zeigt alles (kein Terminal):\n"
    "1. IN-OS.exe (nativ C++) + DevLauncher werden frisch gebaut\n"
    "2. IN-OS.exe und die Quellen werden in EINE Setup.exe "
    "gebuendelt (kein HTML, kein normaler Launcher)\n"
    "3. Fertig: IN-OS-Setup.exe liegt in diesem Ordner\n\n"
    "Diese eine Datei kannst du Freunden schicken - Doppelklick, "
    "Installieren/Aktualisieren, fertig. Danach starten sie "
    "IN-OS direkt ueber die Verknuepfung (erster Start: "
    "Setup-Assistent, dann Login). Der DevLauncher ist nicht "
    "darin, deine Daten (Ordner Daten) auch nicht.\n\n"
    "Das Bauen dauert ein paar Minuten.";
  int answer=MessageBoxA(h,msg.c_str(),
    existed?"IN-OS DevLauncher - Setup aktualisieren"
           :"IN-OS DevLauncher - Installer erstellen",
    MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON1);
  if(answer!=IDYES){setStatus(h,"Installer erstellen abgebrochen.");return;}
  std::string script;
  if(!writeTempScript("inos-installer-",INSTALLER_PS_SCRIPT,script)){
    MessageBoxA(h,"Installer-Skript konnte nicht geschrieben werden.",
      "IN-OS DevLauncher",MB_ICONERROR);
    return;
  }
  char tempDir[MAX_PATH]={0};GetTempPathA(MAX_PATH-1,tempDir);
  std::string cmd="\""+powershellExe()+"\" -NoProfile -WindowStyle Hidden "
                  "-ExecutionPolicy Bypass -File \""+script
                  +"\" -Dir \""+dir+"\"";
  if(!runHidden(cmd,tempDir)){
    MessageBoxA(h,"Installer-Fenster konnte nicht gestartet werden.",
      "IN-OS DevLauncher",MB_ICONERROR);
    return;
  }
  setStatus(h,existed?
    "Setup.exe wird aktualisiert (Fortschrittsfenster). Danach "
    "IN-OS-Setup.exe an Freunde schicken.":
    "Installer wird erstellt (Fortschrittsfenster). Danach "
    "IN-OS-Setup.exe an Freunde schicken.");
}

// ---------------- Zeichnen (Liquid Glass) ----------------
static COLORREF mix(COLORREF a,COLORREF b,double t){
  if(t<0)t=0;if(t>1)t=1;
  return RGB((int)(GetRValue(a)+(GetRValue(b)-GetRValue(a))*t),
             (int)(GetGValue(a)+(GetGValue(b)-GetGValue(a))*t),
             (int)(GetBValue(a)+(GetBValue(b)-GetBValue(a))*t));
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
static void text(HDC dc,int x,int y,const char* s,HFONT f,COLORREF col){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,col);
  HGDIOBJ of=SelectObject(dc,f);
  RECT rc={x,y,x+900,y+80};
  DrawTextA(dc,s,-1,&rc,DT_LEFT|DT_SINGLELINE|DT_NOCLIP);
  SelectObject(dc,of);
}
static void textCenter(HDC dc,int cx,int y,const char* s,HFONT f,COLORREF col){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,col);
  HGDIOBJ of=SelectObject(dc,f);
  RECT rc={cx-500,y,cx+500,y+120};
  DrawTextA(dc,s,-1,&rc,DT_CENTER|DT_SINGLELINE|DT_NOCLIP);
  SelectObject(dc,of);
}
static void poly(HDC dc,POINT* pts,int n,COLORREF fill,COLORREF pen=CLR_INVALID){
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
static void lineC(HDC dc,int x0,int y0,int x1,int y1,COLORREF col,int w=1){
  HPEN pen=CreatePen(PS_SOLID,w,col);
  HGDIOBJ op=SelectObject(dc,pen);
  MoveToEx(dc,x0,y0,NULL);LineTo(dc,x1,y1);
  SelectObject(dc,op);DeleteObject(pen);
}
static void softShadow(HDC dc,RECT rc,int rad,int depth=5){
  for(int i=depth;i>=1;i--){
    int o=i*2;
    fillRound(dc,{rc.left+o/2,rc.top+o,rc.right+o/2,rc.bottom+o},rad,
              mix(RGB(4,12,26),RGB(30,58,92),1.0-(double)i/(depth+1)));
  }
}
// Liquid-Glass-Panel: Verlauf, helle Oberkante, Glas-Schimmer,
// Doppel-Rahmen (wie IN-Flight-Launcher).
static void glassPanel(HDC dc,RECT rc,int rad,COLORREF top,COLORREF bot,
                       COLORREF border,int bw=1){
  softShadow(dc,rc,rad,4);
  HRGN rgn=CreateRoundRectRgn(rc.left,rc.top,rc.right+1,rc.bottom+1,rad,rad);
  SelectClipRgn(dc,rgn);
  int hh=rc.bottom-rc.top;if(hh<1)hh=1;
  for(int y=rc.top;y<rc.bottom;y+=2){
    double t=(double)(y-rc.top)/hh;
    double tt=t*t*(3-2*t);
    fillRectC(dc,{rc.left,y,rc.right,y+2},mix(top,bot,tt));
  }
  int sx=rc.left+(rc.right-rc.left)/4;
  int sw=(rc.right-rc.left)/3+30;
  POINT sh[]={{sx,rc.bottom},{sx+sw/2,rc.top},
              {sx+sw,rc.top},{sx+sw/2,rc.bottom}};
  poly(dc,sh,4,mix(top,RGB(255,255,255),0.13));
  POINT sh2[]={{sx+sw+14,rc.bottom},{sx+sw+14+sw/4,rc.top},
               {sx+sw+14+sw/3,rc.top},{sx+sw+14+sw/6,rc.bottom}};
  poly(dc,sh2,4,mix(top,RGB(255,255,255),0.07));
  fillRectC(dc,{rc.left+rad/2,rc.top+1,rc.right-rad/2,rc.top+3},
            mix(top,RGB(255,255,255),0.55));
  fillRectC(dc,{rc.left+rad/2,rc.bottom-3,rc.right-rad/2,rc.bottom-1},
            mix(bot,RGB(0,0,0),0.35));
  SelectClipRgn(dc,NULL);DeleteObject(rgn);
  strokeRound(dc,rc,rad,border,bw);
  strokeRound(dc,{rc.left+1,rc.top+1,rc.right-1,rc.bottom-1},rad>2?rad-2:rad,
              mix(border,RGB(255,255,255),0.35),1);
}
static void textShadow(HDC dc,int x,int y,const char* s,HFONT f,COLORREF col){
  text(dc,x+2,y+2,s,f,RGB(3,10,22));
  text(dc,x+1,y+1,s,f,mix(col,RGB(3,10,22),0.55));
  text(dc,x,y,s,f,col);
}
static void badge(HDC dc,int x,int y,int w,int h,const char* label,
                  COLORREF fill,COLORREF fg){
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
  ell(dc,x+8,y+h/2-3,x+14,y+h/2+3,fg);
  textCenter(dc,x+w/2+7,y+(h-20)/2,label,fTiny,fg);
}
// Kleines Glas-Fenster als Logo (Desktop-Fenster mit Dock)
static void drawLogoWindow(HDC dc,int x,int y,int w,int h){
  glassPanel(dc,{x,y,x+w,y+h},18,RGB(40,110,190),RGB(14,44,96),
             RGB(140,210,255),2);
  // Titelleiste mit drei Punkten
  lineC(dc,x+14,y+34,x+w-14,y+34,RGB(160,220,255),2);
  ell(dc,x+16,y+14,x+28,y+26,RGB(255,110,90));
  ell(dc,x+34,y+14,x+46,y+26,RGB(255,200,80));
  ell(dc,x+52,y+14,x+64,y+26,RGB(90,235,160));
  // App-Kacheln
  const COLORREF cols[6]={RGB(0,170,255),RGB(255,140,40),RGB(90,235,160),
                          RGB(190,120,255),RGB(255,210,80),RGB(255,110,160)};
  for(int i=0;i<6;i++){
    int cx=x+22+(i%3)*((w-44)/3),cy=y+52+(i/3)*((h-110)/2);
    int cw=(w-44)/3-12,ch=(h-110)/2-12;
    fillRound(dc,{cx,cy,cx+cw,cy+ch},10,mix(cols[i],RGB(10,28,54),0.25));
    fillRound(dc,{cx+4,cy+4,cx+cw-4,cy+ch/2},8,mix(cols[i],RGB(255,255,255),0.35));
  }
  // Dock unten
  fillRound(dc,{x+30,y+h-34,x+w-30,y+h-12},11,RGB(16,44,86));
  for(int i=0;i<4;i++){
    int cx=x+w/2-52+i*30;
    ell(dc,cx,y+h-29,cx+16,y+h-13,cols[i]);
  }
}
static void paint(HWND h){
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
  HDC mem=CreateCompatibleDC(dc);
  HBITMAP bmp=CreateCompatibleBitmap(dc,W,H);
  HGDIOBJ oldBmp=SelectObject(mem,bmp);
  DWORD now=GetTickCount();
  // Dunkler Verlauf (Nacht-Blau -> Tiefblau)
  for(int y=0;y<H;y+=2){
    double t=(double)y/H;
    fillRectC(mem,{0,y,W,y+2},
              mix(RGB(6,16,38),RGB(16,52,104),t*t*(3-2*t)));
  }
  // Sterne (deterministisch, leicht funkelnd)
  unsigned int seed=808808;
  for(int i=0;i<150;i++){
    seed=seed*1103515245u+12345u;int sx=(int)((seed>>16)%W);
    seed=seed*1103515245u+12345u;int sy=(int)((seed>>16)%(H-80));
    seed=seed*1103515245u+12345u;int br=90+(int)((seed>>16)%140);
    if(((now/700)+i)%7==0)br=255;
    ell(mem,sx,sy,sx+2,sy+2,RGB(br,br,255));
  }
  // Glow-Kreise (Aurora)
  for(int i=6;i>=1;i--)
    ell(mem,60-i*22,300-i*22,340+i*22,580+i*22,
        mix(RGB(10,34,72),RGB(0,120,200),0.10+0.05*(6-i)));
  // Linke Seite: Marke + Titel + Logo-Fenster
  badge(mem,44,40,170,30,"808 FORGE - DEV",RGB(242,108,26),
        RGB(255,255,255));
  textShadow(mem,42,86,"IN-OS",fHuge,RGB(255,255,255));
  text(mem,46,172,"Dein eigenes Betriebssystem - nativ in C++",
       fSub,RGB(170,215,255));
  char ver[128];
  std::snprintf(ver,sizeof(ver),"Version %s  (%s)  -  Build %lld",
                INOS_VERSION,INOS_BUILD_SHORT,(long long)INOS_BUILD);
  text(mem,46,200,ver,fSmall,RGB(130,180,230));
  drawLogoWindow(mem,70,248,360,270);
  text(mem,46,H-44,"Informer808 - 808 FORGE",fTiny,RGB(110,160,210));
  // Glas-Karte rechts mit den Buttons
  glassPanel(mem,{CARD_X,CARD_Y,CARD_X+CARD_W,CARD_Y+CARD_H},22,
             RGB(26,64,118),RGB(10,30,62),RGB(110,190,255),1);
  textCenter(mem,CARD_X+CARD_W/2,CARD_Y+26,"IN-OS DevLauncher",
             fTitle,RGB(255,255,255));
  textCenter(mem,CARD_X+CARD_W/2,CARD_Y+62,
             "Nur fuer Manuel - Installer, Update, Deinstallieren",
             fSmall,RGB(165,210,250));
  lineC(mem,BTN_X,CARD_Y+96,BTN_X+BTN_W,CARD_Y+96,RGB(90,160,230),1);
  textCenter(mem,CARD_X+CARD_W/2,386,
             "IN-OS starten: direkt IN-OS.exe doppelklicken",
             fSmall,RGB(165,210,250));
  textCenter(mem,CARD_X+CARD_W/2,412,
             "(erster Start: Setup-Assistent, danach Login)",
             fTiny,RGB(130,180,230));
  // Status unten in der Karte (2 Zeilen Platz)
  {
    RECT rc={BTN_X,H-118,BTN_X+BTN_W,H-58};
    SetBkMode(mem,TRANSPARENT);
    SetTextColor(mem,RGB(190,228,255));
    HGDIOBJ of=SelectObject(mem,fSmall);
    DrawTextA(mem,status.c_str(),-1,&rc,
              DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    SelectObject(mem,of);
  }
  textCenter(mem,CARD_X+CARD_W/2,H-52,
             "Freunde updaten per neuer Setup.exe (Aktualisieren)",
             fTiny,RGB(110,160,210));
  // Schliessen-X oben rechts (immer sichtbar)
  {
    RECT r=closeRect();
    if(hoverClose)fillRound(mem,r,12,RGB(190,44,44));
    else fillRound(mem,r,12,RGB(16,44,86));
    strokeRound(mem,r,12,hoverClose?RGB(255,170,160):RGB(110,190,255),1);
    lineC(mem,r.left+15,r.top+15,r.right-15,r.bottom-15,RGB(255,255,255),3);
    lineC(mem,r.right-15,r.top+15,r.left+15,r.bottom-15,RGB(255,255,255),3);
  }
  BitBlt(dc,0,0,W,H,mem,0,0,SRCCOPY);
  SelectObject(mem,oldBmp);DeleteObject(bmp);DeleteDC(mem);
  EndPaint(h,&ps);
}
static void drawButton(LPDRAWITEMSTRUCT d){
  HDC dc=d->hDC;RECT rc=d->rcItem;
  bool pressed=(d->itemState&ODS_SELECTED)!=0;
  bool danger=d->CtlID==104; // Deinstallieren = rot
  bool update=d->CtlID==105; // Update = gruen
  bool devBtn=d->CtlID==106; // Installer erstellen = Postman-Orange
  bool hover=hoverId==(int)d->CtlID&&!pressed;
  DWORD nowB=GetTickCount();(void)nowB;
  COLORREF acc=RGB(0,170,255); // 808-Blau
  fillRound(dc,rc,18,RGB(12,30,56));
  RECT in={rc.left+2,rc.top+2,rc.right-2,rc.bottom-2};
  {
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
    if(hover)
      fillRound(dc,{in.left+18,in.bottom-6,in.right-18,in.bottom-3},2,
                update?RGB(120,255,180):acc);
  }
  char buf[128]={0};GetWindowTextA(d->hwndItem,buf,127);
  SetBkMode(dc,TRANSPARENT);
  HFONT useFont=devBtn?fBtn:fLabel;
  HGDIOBJ of=SelectObject(dc,useFont);
  RECT rcS=rc;rcS.left+=1;rcS.top+=2;rcS.right+=1;rcS.bottom+=2;
  SetTextColor(dc,RGB(6,24,48));
  DrawTextA(dc,buf,-1,&rcS,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  SetTextColor(dc,RGB(255,255,255));
  DrawTextA(dc,buf,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  SelectObject(dc,of);
}

// ---------------- Fenster ----------------
static LRESULT CALLBACK ButtonProc(HWND h,UINT m,WPARAM w,LPARAM l){
  int id=GetDlgCtrlID(h);
  if(m==WM_MOUSEMOVE&&hoverId!=id){
    hoverId=id;
    TRACKMOUSEEVENT tme={sizeof(tme),TME_LEAVE,h,0};
    TrackMouseEvent(&tme);
    InvalidateRect(h,NULL,FALSE);
  }
  if(m==WM_MOUSELEAVE&&hoverId==id){hoverId=0;InvalidateRect(h,NULL,FALSE);}
  if(m==WM_SETCURSOR){SetCursor(LoadCursorA(NULL,IDC_HAND));return TRUE;}
  return CallWindowProcA(oldButtonProc,h,m,w,l);
}
static HFONT makeFont(int px,bool bold){
  return CreateFontA(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
    DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
    CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
}
static HWND makeButton(HWND parent,const char* label,int id,
                       int x,int y,int w,int hgt){
  HWND b=CreateWindowA("BUTTON",label,
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,x,y,w,hgt,
    parent,(HMENU)(INT_PTR)id,NULL,NULL);
  oldButtonProc=(WNDPROC)SetWindowLongPtrA(b,GWLP_WNDPROC,
                                           (LONG_PTR)ButtonProc);
  return b;
}
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
  case WM_PAINT:paint(h);return 0;
  case WM_UPDATE_FOUND:handleFoundUpdate(h,(FoundUpdate*)l);return 0;
  case WM_UPDATE_DOWNLOADED:{
    DownloadResult* r=(DownloadResult*)l;
    if(r&&r->ok)runSetupInstaller(h,r->path);
    else if(r){
      MessageBoxA(h,("Update-Download fehlgeschlagen: "+r->error+
                     "\n\nNichts veraendert.").c_str(),
                  "IN-OS Update",MB_ICONERROR);
      setStatus(h,"Update-Download fehlgeschlagen.");
    }
    delete r;
    return 0;}
  case WM_DRAWITEM:
    drawButton((LPDRAWITEMSTRUCT)l);return TRUE;
  case WM_TIMER:
    // Sterne funkeln + Button-Glow: nur Karte/Buttons schonen
    InvalidateRect(h,NULL,FALSE);
    if(hDev)InvalidateRect(hDev,NULL,FALSE);
    if(hUpdate)InvalidateRect(hUpdate,NULL,FALSE);
    if(hUninstall)InvalidateRect(hUninstall,NULL,FALSE);
    return 0;
  case WM_LBUTTONDOWN:{
    int mx=(short)LOWORD(l),my=(short)HIWORD(l);
    if(inCloseRect(mx,my)){DestroyWindow(h);return 0;}
    SendMessageA(h,WM_NCLBUTTONDOWN,HTCAPTION,0); // Fenster ziehen
    return 0;}
  case WM_MOUSEMOVE:{
    int mx=(short)LOWORD(l),my=(short)HIWORD(l);
    bool hc=inCloseRect(mx,my);
    if(hc!=hoverClose){hoverClose=hc;InvalidateRect(h,NULL,FALSE);}
    if(hc)SetCursor(LoadCursorA(NULL,IDC_HAND));
    return 0;}
  case WM_COMMAND:{
    int id=LOWORD(w);
    if(id==105)updateInos(h);
    else if(id==106)createInstaller(h); // nur DevLauncher
    else if(id==104)uninstallInos(h);
    return 0;}
  case WM_KEYDOWN:
    if(w==VK_ESCAPE){DestroyWindow(h);return 0;}
    return DefWindowProcA(h,m,w,l);
  case WM_DESTROY:PostQuitMessage(0);return 0;
  }
  return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int){
  makeDpiAware();
  INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_STANDARD_CLASSES};
  InitCommonControlsEx(&icc);
  startTick=GetTickCount();
  fHuge=makeFont(76,true);
  fTitle=makeFont(28,true);
  fSub=makeFont(17,false);
  fBtn=makeFont(20,true);
  fLabel=makeFont(16,true);
  fSmall=makeFont(14,false);
  fTiny=makeFont(12,true);
  WNDCLASSA wc={};
  wc.lpfnWndProc=WndProc;wc.hInstance=inst;
  wc.lpszClassName="INOSDevLauncher";
  wc.hCursor=LoadCursorA(NULL,IDC_ARROW);
  wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
  RegisterClassA(&wc);
  int sx=GetSystemMetrics(SM_CXSCREEN),sy=GetSystemMetrics(SM_CYSCREEN);
  HWND h=CreateWindowExA(WS_EX_APPWINDOW,wc.lpszClassName,
    "IN-OS DevLauncher - 808 FORGE (nur Manuel)",
    WS_POPUP|WS_BORDER|WS_SYSMENU|WS_CLIPCHILDREN,(sx-W)/2,(sy-H)/2,W,H,
    NULL,NULL,inst,NULL);
  if(!h)return 1;
  // Buttons in der Glas-Karte: bewusst KEIN Start-Button -
  // IN-OS startet direkt ueber IN-OS.exe, nicht ueber einen
  // Launcher. INSTALLER ERSTELLEN gross und orange.
  hDev=makeButton(h,"INSTALLER ERSTELLEN",106,BTN_X,150,BTN_W,72);
  hUpdate=makeButton(h,"UPDATE (ZIP / SETUP)",105,BTN_X,238,BTN_W,54);
  hUninstall=makeButton(h,"DEINSTALLIEREN",104,BTN_X,308,BTN_W,54);
  ShowWindow(h,SW_SHOWNORMAL);UpdateWindow(h);
  SetTimer(h,1,900,NULL);
  startAutoUpdateCheck(h);
  MSG msg;
  while(GetMessageA(&msg,NULL,0,0)>0){
    TranslateMessage(&msg);DispatchMessageA(&msg);
  }
  return 0;
}
