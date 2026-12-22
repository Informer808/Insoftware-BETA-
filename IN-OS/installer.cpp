// IN-OS Setup - kleiner Installer im Postman-Stil (808 FORGE)
// -------------------------------------------------------------
// Kleines, ruhiges Fenster (540x460), weiss/orange, ein Knopf,
// Fortschritt mit Prozent + Schritten, Schliessen-X - wie die
// Installer grosser Apps (Postman & Co.): Installation OHNE
// Admin-Rechte in den Benutzerordner
// (%LOCALAPPDATA%\Programs\IN-OS), Desktop- (abschaltbar) und
// Startmenue-Verknuepfung, Deinstallieren-Eintrag, danach direkt
// IN-OS.exe starten (kein Launcher als Startweg).
//
// Die eigentlichen Dateien stecken komprimiert IN dieser .exe
// (payload.h, wird von make_installer.bat erzeugt) - die Setup-
// Datei ist also EINE Datei zum Weitergeben an Freunde, kein
// Entpacken, kein Compiler beim Installieren noetig. Der
// DevLauncher ist bewusst NICHT im Payload (nur fuer Manuel).
//
// Vorhandene Installation wird erkannt -> "Aktualisieren".
// Der Ordner Daten\ (Benutzerdateien, Einstellungen, Konto) bleibt bei
// einem Update erhalten. Laufende .exen werden per Umbenennen
// ersetzt (geht unter Windows auch, wenn sie gerade laufen).
//
// Der Build-Marker unten steht als Klartext in der .exe, damit
// der IN-OS-DevLauncher erkennt, ob dieses Setup neuer ist
// (lokal in Downloads/Desktop oder per update.json auf
// informer808.de) - sie fragen dann erst, bevor sie updaten.
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <fstream>
#include <cstdio>

// Erzeugt von make_installer.ps1: PAYLOAD_ZIP[] + PAYLOAD_ZIP_SIZE
#include "payload.h"
#include "version.h"

// Build-Marker: NICHT aendern/loeschen (DevLauncher sucht danach).
// Wird unten in der Fusszeile angezeigt, damit er sicher in der
// .exe landet und nicht wegoptimiert wird.
static const char INOS_MARKER[]="INOS_BUILD_MARKER=2026122204";

static const int W=540,H=460;
static const COLORREF ORANGE=RGB(255,108,55);   // Postman-Orange
static const COLORREF ORANGE_D=RGB(232,88,38);
static const COLORREF INK=RGB(33,33,33);
static const COLORREF GRAY=RGB(107,107,107);
static const COLORREF BG=RGB(247,247,247);
static const COLORREF LINE=RGB(230,230,230);

static HWND g_hwnd=nullptr;
static int g_state=0;          // 0 bereit, 1 installiert, 2 fertig, 3 Fehler
static int g_progress=0;       // 0..100 (Anzeige, weich nachgezogen)
static int g_progressGoal=0;
static bool g_desktop=true;    // Desktop-Verknuepfung anlegen
static bool g_hoverMain=false,g_hoverClose=false,g_hoverCheck=false;
static std::string g_dest;     // Installationsordner
static std::string g_error;
static bool g_already=false;   // schon installiert -> Aktualisieren
static std::string g_step="";  // aktueller Status-Schritt (Fenster)

static void makeDpiAware(){
  HMODULE u=GetModuleHandleA("user32.dll");
  if(!u)return;
  typedef BOOL (WINAPI *Pfn)(void);
  Pfn fn=(Pfn)GetProcAddress(u,"SetProcessDPIAware");
  if(fn)fn();
}
static std::string envVar(const char* name){
  char buf[1024]={0};
  DWORD n=GetEnvironmentVariableA(name,buf,sizeof(buf));
  return n?std::string(buf):std::string();
}
static bool fileExists(const std::string& p){
  DWORD a=GetFileAttributesA(p.c_str());
  return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
}
static std::string psQuote(const std::string& s){
  std::string r="'";
  for(char c:s){ if(c=='\'')r+="''"; else r+=c; }
  return r+"'";
}

// ---------------- Installation (Worker-Thread) ----------------
static DWORD WINAPI installThread(LPVOID){
  std::string temp=envVar("TEMP");
  if(temp.empty())temp=envVar("TMP");
  std::string zip=temp+"\\IN-OS-Setup-payload.zip";
  std::string script=temp+"\\IN-OS-Setup-install.ps1";
  auto fail=[&](const std::string& msg)->DWORD{
    g_error=msg; g_state=3;
    if(g_hwnd)InvalidateRect(g_hwnd,nullptr,TRUE);
    return 1;
  };
  // 1) Payload-ZIP aus der .exe in Temp schreiben
  g_progressGoal=12; g_step="Dateien werden vorbereitet ...";
  {
    std::ofstream f(zip,std::ios::binary);
    if(!f)return fail("Konnte Temp-Datei nicht schreiben.");
    f.write((const char*)PAYLOAD_ZIP,(std::streamsize)PAYLOAD_ZIP_SIZE);
    if(!f)return fail("Konnte Temp-Datei nicht schreiben.");
  }
  // 2) PowerShell-Skript: entpacken, Daten\ behalten,
  //    Verknuepfungen + Deinstallieren-Eintrag anlegen.
  g_progressGoal=25; g_step="Deine Daten werden gesichert ...";
  std::string ps;
  ps+="$ErrorActionPreference='Stop'\r\n";
  ps+="$zip="+psQuote(zip)+"\r\n";
  ps+="$dest="+psQuote(g_dest)+"\r\n";
  ps+="$desktop="+std::string(g_desktop?"$true":"$false")+"\r\n";
  ps+=R"PS(
$backup=$null
# Benutzerdaten (Ordner Daten) sichern: bleiben beim
# Aktualisieren erhalten, neue Standard-Dateien kommen dazu.
if(Test-Path -LiteralPath (Join-Path $dest 'Daten')){
  $backup=Join-Path $env:TEMP 'IN-OS-Daten-backup'
  if(Test-Path -LiteralPath $backup){Remove-Item -LiteralPath $backup -Recurse -Force}
  Copy-Item -LiteralPath (Join-Path $dest 'Daten') -Destination $backup -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $dest | Out-Null
# Laeuft IN-OS/DevLauncher noch, ist die .exe gesperrt: alte .exe
# umbenennen (geht unter Windows auch laufend), neue entpacken,
# alte danach loeschen. Bei Fehler: alte wieder zurueckbenennen.
$renamed=@()
foreach($exeName in @('IN-OS.exe','IN-OS-Launcher.exe','IN-OS-DevLauncher.exe')){
  $exePath=Join-Path $dest $exeName
  if(Test-Path -LiteralPath $exePath -PathType Leaf){
    $alt=$exePath+'.alt-'+[Guid]::NewGuid().ToString('N')+'.exe'
    try{Move-Item -LiteralPath $exePath -Destination $alt -Force
        $renamed+=@{Old=$exePath;Alt=$alt}}catch{}
  }
}
try{
  Expand-Archive -LiteralPath $zip -DestinationPath $dest -Force
}catch{
  foreach($r in $renamed){
    if((Test-Path -LiteralPath $r.Alt) -and -not (Test-Path -LiteralPath $r.Old)){
      Move-Item -LiteralPath $r.Alt -Destination $r.Old -Force
    }
  }
  throw
}
foreach($r in $renamed){
  Remove-Item -LiteralPath $r.Alt -Force -ErrorAction SilentlyContinue
}
# Alte Reste frueherer Versionen entfernen (Daten\ bleibt!):
# normaler Launcher und HTML-system-Ordner werden nicht mehr
# gebraucht - IN-OS ist nativ C++ und startet direkt ueber
# IN-OS.exe bzw. die Verknuepfung.
$oldLauncher=Join-Path $dest 'IN-OS-Launcher.exe'
if(Test-Path -LiteralPath $oldLauncher){
  Remove-Item -LiteralPath $oldLauncher -Force -ErrorAction SilentlyContinue
}
$oldSystem=Join-Path $dest 'system'
if(Test-Path -LiteralPath $oldSystem){
  Remove-Item -LiteralPath $oldSystem -Recurse -Force -ErrorAction SilentlyContinue
}
foreach($oldFile in @('launcher.cpp','build_launcher.bat')){
  $oldPath=Join-Path $dest $oldFile
  if(Test-Path -LiteralPath $oldPath){
    Remove-Item -LiteralPath $oldPath -Force -ErrorAction SilentlyContinue
  }
}
Get-ChildItem -LiteralPath $dest -Filter '*.alt-*.exe' -ErrorAction SilentlyContinue |
  Remove-Item -Force -ErrorAction SilentlyContinue
if($backup -and (Test-Path -LiteralPath $backup)){
  New-Item -ItemType Directory -Force -Path (Join-Path $dest 'Daten') | Out-Null
  Copy-Item -Path (Join-Path $backup '*') -Destination (Join-Path $dest 'Daten') -Recurse -Force
  Remove-Item -LiteralPath $backup -Recurse -Force
}
)PS";
  ps+="@('IN-OS "+std::string(INOS_VERSION)
     +" - installiert/aktualisiert: '+(Get-Date -Format 'yyyy-MM-dd HH:mm'),"
       "'version="+std::string(INOS_VERSION)+"',"
       "'build="+std::to_string(INOS_BUILD)+"') | "
       "Set-Content -LiteralPath (Join-Path $dest 'version.txt') "
       "-Encoding ASCII\r\n";
  ps+=R"PS(
$osExe=Join-Path $dest 'IN-OS.exe'
if(-not (Test-Path -LiteralPath $osExe)){throw 'IN-OS.exe fehlt nach dem Entpacken.'}
$ws=New-Object -ComObject WScript.Shell
function Make-Shortcut($path,$target,$workdir){
  $s=$ws.CreateShortcut($path)
  $s.TargetPath=$target
  $s.WorkingDirectory=$workdir
  $s.Description='IN-OS 1.1 - 808 FORGE'
  $s.Save()
}
if($desktop){
  Make-Shortcut (Join-Path ([Environment]::GetFolderPath('Desktop')) 'IN-OS.lnk') $osExe $dest
}
$startMenu=Join-Path ([Environment]::GetFolderPath('Programs')) 'IN-OS'
New-Item -ItemType Directory -Force -Path $startMenu | Out-Null
Make-Shortcut (Join-Path $startMenu 'IN-OS.lnk') $osExe $dest
$uninstall=Join-Path $dest 'Deinstallieren.bat'
@"
@echo off
title IN-OS deinstallieren
echo IN-OS wird entfernt (inkl. Ordner Daten mit deinen IN-OS-Dateien) ...
timeout /t 1 /nobreak >nul
del /q "%USERPROFILE%\Desktop\IN-OS.lnk" 2>nul
rmdir /s /q "%APPDATA%\Microsoft\Windows\Start Menu\Programs\IN-OS" 2>nul
cd /d "%TEMP%"
start "" /min cmd /c "timeout /t 1 /nobreak >nul & rmdir /s /q ""$dest"""
echo Fertig.
"@ | Set-Content -LiteralPath $uninstall -Encoding ASCII
Make-Shortcut (Join-Path $startMenu 'IN-OS deinstallieren.lnk') $uninstall $dest
Remove-Item -LiteralPath $zip -Force -ErrorAction SilentlyContinue
)PS";
  {
    std::ofstream f(script,std::ios::binary);
    if(!f)return fail("Konnte Installations-Skript nicht schreiben.");
    f<<ps;
  }
  // 3) Skript versteckt ausfuehren, Fortschritt weich mitziehen
  g_progressGoal=55; g_step=g_already?"Vorhandene Installation wird aktualisiert ...":"Dateien werden entpackt ...";
  std::string cmd="powershell.exe -NoProfile -ExecutionPolicy Bypass -File \""+script+"\"";
  STARTUPINFOA si={}; si.cb=sizeof(si);
  si.dwFlags=STARTF_USESHOWWINDOW; si.wShowWindow=SW_HIDE;
  PROCESS_INFORMATION pi={};
  std::string cmdCopy=cmd;
  if(!CreateProcessA(nullptr,&cmdCopy[0],nullptr,nullptr,FALSE,
                     CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))
    return fail("PowerShell konnte nicht gestartet werden.");
  while(WaitForSingleObject(pi.hProcess,120)==WAIT_TIMEOUT){
    if(g_progressGoal<92)g_progressGoal+=2;
    if(g_hwnd)InvalidateRect(g_hwnd,nullptr,FALSE);
  }
  DWORD code=1; GetExitCodeProcess(pi.hProcess,&code);
  CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
  DeleteFileA(script.c_str());
  if(code!=0)
    return fail("Installation fehlgeschlagen (Code "+std::to_string((unsigned long)code)+
                "). Ist genug Speicherplatz frei?");
  g_progressGoal=100; g_step="Fertig!";
  g_state=2;
  if(g_hwnd)InvalidateRect(g_hwnd,nullptr,TRUE);
  return 0;
}

// ---------------- Zeichnen ----------------
static HFONT font(int px,bool bold){
  return CreateFontA(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
    DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
    CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
}
static void text(HDC dc,const std::string& s,int x,int y,int px,bool bold,
                 COLORREF col,UINT align=DT_LEFT){
  HFONT f=font(px,bold),old=(HFONT)SelectObject(dc,f);
  SetTextColor(dc,col); SetBkMode(dc,TRANSPARENT);
  RECT r={x,y,W-40,y+px+10};
  if(align==DT_CENTER)r.left=0,r.right=W;
  if(align==DT_RIGHT)r.left=0,r.right=x;
  DrawTextA(dc,s.c_str(),-1,&r,align|DT_SINGLELINE|DT_NOPREFIX);
  SelectObject(dc,old); DeleteObject(f);
}
static RECT mainBtnRect(){ return {170,356,370,404}; }
static RECT closeRect(){ return {W-44,10,W-14,40}; }
static RECT checkRect(){ return {64,238,340,262}; }

static void paint(HWND h){
  PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps);
  HDC mem=CreateCompatibleDC(dc);
  HBITMAP bmp=CreateCompatibleBitmap(dc,W,H);
  HGDIOBJ oldBmp=SelectObject(mem,bmp);
  // Hintergrund + weisse Karte
  HBRUSH bg=CreateSolidBrush(BG); RECT all={0,0,W,H};
  FillRect(mem,&all,bg); DeleteObject(bg);
  HBRUSH white=CreateSolidBrush(RGB(255,255,255));
  HPEN linePen=CreatePen(PS_SOLID,1,LINE);
  SelectObject(mem,white); SelectObject(mem,linePen);
  RoundRect(mem,24,24,W-24,H-24,14,14);
  DeleteObject(white); DeleteObject(linePen);

  // Logo: oranges Quadrat mit weissem Fenster (Betriebssystem)
  HBRUSH ob=CreateSolidBrush(ORANGE); HPEN op=CreatePen(PS_SOLID,1,ORANGE);
  SelectObject(mem,ob); SelectObject(mem,op);
  RoundRect(mem,64,58,128,122,16,16);
  DeleteObject(ob); DeleteObject(op);
  // Fenster: weisser Rahmen, Titelleiste mit drei Punkten, Dock unten
  HPEN wp=CreatePen(PS_SOLID,3,RGB(255,255,255));
  SelectObject(mem,wp);
  SelectObject(mem,GetStockObject(NULL_BRUSH));
  RoundRect(mem,78,74,114,106,6,6);
  MoveToEx(mem,78,84,nullptr); LineTo(mem,114,84);
  DeleteObject(wp);
  HBRUSH wb=CreateSolidBrush(RGB(255,255,255));
  HPEN np=CreatePen(PS_SOLID,1,RGB(255,255,255));
  SelectObject(mem,wb); SelectObject(mem,np);
  Ellipse(mem,82,77,87,82); Ellipse(mem,90,77,95,82);
  RoundRect(mem,84,110,108,114,2,2); // Dock-Strich
  DeleteObject(wb); DeleteObject(np);

  text(mem,"IN-OS",146,62,30,true,INK);
  text(mem,std::string(INOS_VERSION)+" ("+INOS_BUILD_SHORT+")  -  808 FORGE",148,98,14,false,GRAY);
  // Schliessen-X
  text(mem,"x",W-14,12,16,false,g_hoverClose?ORANGE_D:GRAY,DT_RIGHT);

  if(g_state==0){
    text(mem,g_already?"IN-OS ist schon installiert.":"Bereit zur Installation",
         64,146,16,true,INK);
    text(mem,g_already?"Aktualisieren: neue Version drauf, deine Daten (Ordner Daten) bleiben."
                       :"Ohne Admin-Rechte, wie bei Postman. Dauert nur kurz.",
         64,170,13,false,GRAY);
    char mb[64];
    std::snprintf(mb,sizeof(mb),"Setup-Groesse: %.1f MB",
                  PAYLOAD_ZIP_SIZE/1048576.0);
    text(mem,mb,64,192,13,false,GRAY);
    text(mem,"Ziel: "+g_dest,64,212,12,false,GRAY);
    // Checkbox Desktop-Verknuepfung
    HPEN cp=CreatePen(PS_SOLID,1,g_hoverCheck?ORANGE:RGB(190,190,190));
    HBRUSH cb=CreateSolidBrush(g_desktop?ORANGE:RGB(255,255,255));
    SelectObject(mem,cp); SelectObject(mem,cb);
    RoundRect(mem,64,240,84,260,5,5);
    DeleteObject(cp); DeleteObject(cb);
    // Haken als weisser Strich
    if(g_desktop){
      HPEN hp=CreatePen(PS_SOLID,2,RGB(255,255,255));
      SelectObject(mem,hp);
      MoveToEx(mem,68,250,nullptr); LineTo(mem,73,255); LineTo(mem,81,244);
      DeleteObject(hp);
    }
    text(mem,"Verknuepfung auf dem Desktop",94,241,13,false,INK);
  }else if(g_state==1){
    text(mem,g_already?"IN-OS wird aktualisiert ...":"IN-OS wird installiert ...",
         64,146,16,true,INK);
    text(mem,g_step.empty()?"Bitte kurz warten.":g_step,64,170,13,false,GRAY);
  }else if(g_state==2){
    text(mem,g_already?"Fertig! IN-OS ist aktualisiert.":"Fertig! IN-OS ist installiert.",
         64,146,16,true,INK);
    text(mem,"Verknuepfung liegt auf dem Desktop und im Startmenue.",64,170,13,false,GRAY);
    text(mem,g_already?"Deine Daten und dein Konto bleiben erhalten."
                       :"Erster Start: Setup-Assistent, danach Login.",
         64,192,13,false,GRAY);
    text(mem,"Ziel: "+g_dest,64,214,12,false,GRAY);
  }else{
    text(mem,"Etwas ist schiefgelaufen.",64,146,16,true,RGB(200,40,40));
    text(mem,g_error,64,170,13,false,GRAY);
  }

  // Status-Schritte + Fortschrittsbalken + Prozent gross
  if(g_state==1||g_state==2){
    static const char* steps[4]={
      "Deine Daten sichern (Ordner Daten bleibt)",
      "Dateien entpacken / aktualisieren",
      "Verknuepfungen + Startmenue",
      "Fertig - bereit zum Starten"};
    int active=g_progress<25?0:(g_progress<70?1:(g_progress<100?2:3));
    if(g_state==2)active=4;
    for(int i=0;i<4;i++){
      int y=206+i*24;
      bool done=i<active,cur=i==active;
      HBRUSH dot=CreateSolidBrush(done?RGB(34,170,92):cur?ORANGE:RGB(205,205,205));
      HPEN dp=CreatePen(PS_SOLID,1,done?RGB(34,170,92):cur?ORANGE:RGB(205,205,205));
      SelectObject(mem,dot);SelectObject(mem,dp);
      Ellipse(mem,64,y+2,80,y+18);
      DeleteObject(dot);DeleteObject(dp);
      if(done){ // Haken
        HPEN hp=CreatePen(PS_SOLID,2,RGB(255,255,255));
        SelectObject(mem,hp);
        MoveToEx(mem,67,y+10,nullptr);LineTo(mem,71,y+14);LineTo(mem,77,y+6);
        DeleteObject(hp);
      }
      text(mem,steps[i],92,y,13,cur,cur?INK:GRAY);
    }
    RECT bar={64,308,W-64,322};
    HBRUSH bb=CreateSolidBrush(LINE); HPEN bp=CreatePen(PS_SOLID,1,LINE);
    SelectObject(mem,bb); SelectObject(mem,bp);
    RoundRect(mem,bar.left,bar.top,bar.right,bar.bottom,7,7);
    int fw=(int)((bar.right-bar.left)*g_progress/100.0);
    if(fw>10){
      HBRUSH fb=CreateSolidBrush(ORANGE); HPEN fp=CreatePen(PS_SOLID,1,ORANGE);
      SelectObject(mem,fb); SelectObject(mem,fp);
      RoundRect(mem,bar.left,bar.top,bar.left+fw,bar.bottom,7,7);
      DeleteObject(fb); DeleteObject(fp);
    }
    DeleteObject(bb); DeleteObject(bp);
    char pct[16]; std::snprintf(pct,sizeof(pct),"%d %%",g_progress);
    text(mem,pct,W-64,262,26,true,ORANGE_D,DT_RIGHT);
  }

  // Haupt-Knopf (orange, rund) bzw. deaktiviert beim Installieren
  RECT b=mainBtnRect();
  bool enabled=(g_state!=1);
  COLORREF bc=!enabled?RGB(220,220,220):(g_hoverMain?ORANGE_D:ORANGE);
  HBRUSH bb2=CreateSolidBrush(bc); HPEN bp2=CreatePen(PS_SOLID,1,bc);
  SelectObject(mem,bb2); SelectObject(mem,bp2);
  RoundRect(mem,b.left,b.top,b.right,b.bottom,10,10);
  DeleteObject(bb2); DeleteObject(bp2);
  const char* label=g_state==0?(g_already?"Aktualisieren":"Installieren")
                   :g_state==1?(g_already?"Aktualisiere ...":"Installiere ...")
                   :g_state==2?"IN-OS starten":"Erneut versuchen";
  // Knopf-Text mittig
  {
    HFONT f=font(16,true),old=(HFONT)SelectObject(mem,f);
    SetTextColor(mem,RGB(255,255,255)); SetBkMode(mem,TRANSPARENT);
    DrawTextA(mem,label,-1,&b,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    SelectObject(mem,old); DeleteObject(f);
  }
  // Fusszeile mit Build (referenziert den Marker, s. oben)
  std::string marker=INOS_MARKER;
  std::string build=marker.substr(marker.find('=')+1);
  text(mem,"808 FORGE - Informer808 - Build "+build,W/2,H-52,11,false,GRAY,DT_CENTER);

  BitBlt(dc,0,0,W,H,mem,0,0,SRCCOPY);
  SelectObject(mem,oldBmp); DeleteObject(bmp); DeleteDC(mem);
  EndPaint(h,&ps);
}

static bool inRect(const RECT& r,int x,int y){
  return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;
}
static LRESULT CALLBACK wndProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
    case WM_PAINT: paint(h); return 0;
    case WM_TIMER:
      if(g_progress<g_progressGoal){
        g_progress+=2; if(g_progress>g_progressGoal)g_progress=g_progressGoal;
        InvalidateRect(h,nullptr,FALSE);
      }
      return 0;
    case WM_MOUSEMOVE:{
      int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
      bool hm=inRect(mainBtnRect(),x,y)&&g_state!=1;
      bool hc=inRect(closeRect(),x,y);
      bool hk=g_state==0&&inRect(checkRect(),x,y);
      if(hm!=g_hoverMain||hc!=g_hoverClose||hk!=g_hoverCheck){
        g_hoverMain=hm;g_hoverClose=hc;g_hoverCheck=hk;
        InvalidateRect(h,nullptr,FALSE);
      }
      SetCursor(LoadCursorA(nullptr,(hm||hc||hk)?IDC_HAND:IDC_ARROW));
      return 0;
    }
    case WM_LBUTTONDOWN:{
      int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
      if(inRect(closeRect(),x,y)){ if(g_state!=1)DestroyWindow(h); return 0; }
      if(g_state==0&&inRect(checkRect(),x,y)){
        g_desktop=!g_desktop; InvalidateRect(h,nullptr,FALSE); return 0;
      }
      if(inRect(mainBtnRect(),x,y)){
        if(g_state==0||g_state==3){
          g_state=1; g_progress=0; g_progressGoal=5; g_error.clear();
          InvalidateRect(h,nullptr,TRUE);
          HANDLE t=CreateThread(nullptr,0,installThread,nullptr,0,nullptr);
          if(t)CloseHandle(t);
        }else if(g_state==2){
          std::string exe=g_dest+"\\IN-OS.exe";
          ShellExecuteA(h,"open",exe.c_str(),nullptr,g_dest.c_str(),SW_SHOWNORMAL);
          DestroyWindow(h);
        }
        return 0;
      }
      // Fenster am oberen Bereich ziehen (rahmenlos wie Postman)
      if(y<140)SendMessageA(h,WM_NCLBUTTONDOWN,HTCAPTION,0);
      return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcA(h,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int){
  makeDpiAware();
  std::string local=envVar("LOCALAPPDATA");
  if(local.empty())local=envVar("USERPROFILE")+"\\AppData\\Local";
  g_dest=local+"\\Programs\\IN-OS";
  // Vorhandene Installation erkennen (auch alte Version mit
  // normalem Launcher / nur version.txt): dann automatisch
  // Aktualisieren anbieten, Daten\ bleibt erhalten.
  g_already=fileExists(g_dest+"\\IN-OS.exe")
         || fileExists(g_dest+"\\IN-OS-Launcher.exe")
         || fileExists(g_dest+"\\version.txt");

  WNDCLASSA wc={};
  wc.lpfnWndProc=wndProc; wc.hInstance=inst;
  wc.lpszClassName="INOSSetup";
  wc.hCursor=LoadCursorA(nullptr,IDC_ARROW);
  wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
  RegisterClassA(&wc);
  int sx=GetSystemMetrics(SM_CXSCREEN),sy=GetSystemMetrics(SM_CYSCREEN);
  HWND h=CreateWindowExA(WS_EX_APPWINDOW,wc.lpszClassName,"IN-OS Setup",
    WS_POPUP|WS_BORDER|WS_SYSMENU,(sx-W)/2,(sy-H)/2,W,H,
    nullptr,nullptr,inst,nullptr);
  if(!h)return 1;
  g_hwnd=h;
  ShowWindow(h,SW_SHOWNORMAL); UpdateWindow(h);
  SetTimer(h,1,40,nullptr);
  MSG msg;
  while(GetMessageA(&msg,nullptr,0,0)>0){
    TranslateMessage(&msg); DispatchMessageA(&msg);
  }
  return 0;
}
