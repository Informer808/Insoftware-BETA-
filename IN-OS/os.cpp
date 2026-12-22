// IN-OS 1.1 - natives Betriebssystem in C++ / Win32 (808 FORGE)
// ---------------------------------------------------------------
// Komplett native Windows-Oberflaeche: Desktop, Taskleiste,
// Startmenue, Fenster und Programme sind echtes C++/Win32/GDI,
// kein Browser, kein Edge/Chrome-App-Modus, kein HTML-Desktop.
// IN-OS.exe ist der Einstieg (kein Launcher noetig). Beim ersten
// Start kommt der Setup-Assistent (eigenes Konto erstellen, kein
// voreingestelltes Konto, kein automatisches Anmelden), danach
// der normale Login-Bildschirm.
//
// Eigenes Fenstersystem: Apps laufen als eigene IN-OS-Fenster
// innerhalb des Hauptfensters (eigene Titelleisten, Ziehen,
// Minimieren/Maximieren/Schliessen, Fokus, Taskleiste), nicht als
// neue originale Windows-Fenster. Der IN-Browser bettet die in
// Windows vorhandene WebBrowser-Engine (IWebBrowser2) intern ein;
// fehlt sie, gibt es eine klare Meldung statt Standardbrowser.
//
// Ehrliche Grenzen: Die interne Browser-Engine ist die alte
// Windows-Komponente, moderne Seiten koennen scheitern.
// IN-Mail ist lokal ohne Mailserver, und
// Windows-Programme: Konsolen-Ausgabe in IN-OS, GUI-Fenster
// werden wenn moeglich in IN-OS eingebettet, sonst ehrlicher
// Fallback als Windows-Fenster. Store-Apps nur bereits
// installierte, kein Download/keine Umgehung. BlockWelt (blockwelt.cpp) ist natives
// OpenGL mit eigenen Texturen; Original-Texturen nur per Import
// aus der eigenen Minecraft-Installation.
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
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wininet.h>
#include <mmsystem.h>
#include <exdisp.h>
#include <oleidl.h>
#include <psapi.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cwctype>
#include "version.h"
#include "blockwelt.h"

// ---------------- Einstellungen / Persistenz ----------------
struct Einstellungen {
  std::wstring benutzer;
  std::wstring passwort;
  bool setupFertig = false;
  int hintergrund = 0;
  COLORREF akzent = RGB(56, 189, 248);
  bool hell = false;
  std::wstring sprache = L"Deutsch";
  std::wstring zeitzone = L"Europe/Berlin";
  bool uhr12 = false;
  std::set<std::string> installiert;
  std::wstring githubBesitzer;
  std::wstring githubRepo;
  bool updateAuto = true;
  bool benachrichtigungen = true;
  int lautstaerke = 80;
};
static Einstellungen g_set;
static std::wstring g_exeDir, g_datenDir;
static HINSTANCE g_inst = nullptr;
static HWND g_main = nullptr;

static std::wstring exeDirW() {
  wchar_t buf[MAX_PATH] = {0};
  GetModuleFileNameW(nullptr, buf, MAX_PATH - 1);
  std::wstring s = buf;
  size_t p = s.find_last_of(L"\\/");
  return p == std::wstring::npos ? std::wstring(L".") : s.substr(0, p);
}
static bool dirExistsW(const std::wstring& p) {
  DWORD a = GetFileAttributesW(p.c_str());
  return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static bool fileExistsW(const std::wstring& p) {
  DWORD a = GetFileAttributesW(p.c_str());
  return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
static std::string wideToUtf8(const std::wstring& w) {
  if (w.empty()) return "";
  int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
  std::string s(n, 0);
  WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
  return s;
}
static std::wstring utf8ToWide(const std::string& s) {
  if (s.empty()) return L"";
  int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
  if (n <= 0) {
    n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
  }
  std::wstring w(n, 0);
  MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
  return w;
}
static std::string wideToAnsi(const std::wstring& w) {
  if (w.empty()) return "";
  int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
  std::string s(n, 0);
  WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
  return s;
}
static bool readFileUtf8(const std::wstring& path, std::wstring& out) {
  HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) return false;
  DWORD size = GetFileSize(f, nullptr);
  if (size == INVALID_FILE_SIZE || size > 16 * 1024 * 1024) { CloseHandle(f); return false; }
  std::string data(size, 0);
  DWORD done = 0;
  BOOL ok = size == 0 || ReadFile(f, &data[0], size, &done, nullptr);
  CloseHandle(f);
  if (!ok) return false;
  data.resize(done);
  if (data.size() >= 3 && (unsigned char)data[0] == 0xEF &&
      (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF)
    data.erase(0, 3);
  out = utf8ToWide(data);
  return true;
}
static bool writeFileUtf8(const std::wstring& path, const std::wstring& text) {
  std::string data = wideToUtf8(text);
  HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                         CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) return false;
  DWORD done = 0;
  BOOL ok = data.empty() || WriteFile(f, data.data(), (DWORD)data.size(), &done, nullptr);
  CloseHandle(f);
  return ok && done == data.size();
}
static std::wstring trimW(const std::wstring& s) {
  size_t a = s.find_first_not_of(L" \t\r\n");
  if (a == std::wstring::npos) return L"";
  size_t b = s.find_last_not_of(L" \t\r\n");
  return s.substr(a, b - a + 1);
}
static std::wstring lowerW(std::wstring s) {
  for (auto& c : s) c = (wchar_t)towlower(c);
  return s;
}
static std::vector<std::wstring> splitLines(const std::wstring& s) {
  std::vector<std::wstring> out;
  std::wstring cur;
  for (wchar_t c : s) {
    if (c == L'\n') { out.push_back(cur); cur.clear(); }
    else if (c != L'\r') cur += c;
  }
  out.push_back(cur);
  return out;
}
static std::wstring settingsPath() { return g_datenDir + L"\\inos-einstellungen.txt"; }
static void settingsSave() {
  std::wstring t;
  t += L"benutzer=" + g_set.benutzer + L"\r\n";
  t += L"passwort=" + g_set.passwort + L"\r\n";
  t += std::wstring(L"setupFertig=") + (g_set.setupFertig ? L"1" : L"0") + L"\r\n";
  t += L"hintergrund=" + std::to_wstring(g_set.hintergrund) + L"\r\n";
  wchar_t buf[32];
  swprintf(buf, 32, L"akzent=%06X\r\n", (unsigned)g_set.akzent);
  t += buf;
  t += std::wstring(L"hell=") + (g_set.hell ? L"1" : L"0") + L"\r\n";
  t += L"sprache=" + g_set.sprache + L"\r\n";
  t += L"zeitzone=" + g_set.zeitzone + L"\r\n";
  t += std::wstring(L"uhr12=") + (g_set.uhr12 ? L"1" : L"0") + L"\r\n";
  t += L"installiert=";
  bool first = true;
  for (auto& id : g_set.installiert) {
    if (!first) t += L",";
    t += utf8ToWide(id);
    first = false;
  }
  t += L"\r\n";
  t += L"githubBesitzer=" + g_set.githubBesitzer + L"\r\n";
  t += L"githubRepo=" + g_set.githubRepo + L"\r\n";
  t += std::wstring(L"updateAuto=") + (g_set.updateAuto ? L"1" : L"0") + L"\r\n";
  t += std::wstring(L"benachrichtigungen=") + (g_set.benachrichtigungen ? L"1" : L"0") + L"\r\n";
  t += L"lautstaerke=" + std::to_wstring(g_set.lautstaerke) + L"\r\n";
  writeFileUtf8(settingsPath(), t);
}
static void settingsLoad() {
  std::wstring t;
  if (!readFileUtf8(settingsPath(), t)) return;
  for (auto& line : splitLines(t)) {
    size_t eq = line.find(L'=');
    if (eq == std::wstring::npos) continue;
    std::wstring k = trimW(line.substr(0, eq));
    std::wstring v = line.substr(eq + 1);
    if (k == L"benutzer") g_set.benutzer = v;
    else if (k == L"passwort") g_set.passwort = v;
    else if (k == L"setupFertig") g_set.setupFertig = trimW(v) == L"1";
    else if (k == L"hintergrund") g_set.hintergrund = _wtoi(v.c_str());
    else if (k == L"akzent") g_set.akzent = (COLORREF)wcstoul(v.c_str(), nullptr, 16);
    else if (k == L"hell") g_set.hell = trimW(v) == L"1";
    else if (k == L"sprache") g_set.sprache = v;
    else if (k == L"zeitzone") g_set.zeitzone = trimW(v);
    else if (k == L"uhr12") g_set.uhr12 = trimW(v) == L"1";
    else if (k == L"githubBesitzer") g_set.githubBesitzer = trimW(v);
    else if (k == L"githubRepo") g_set.githubRepo = trimW(v);
    else if (k == L"updateAuto") g_set.updateAuto = trimW(v) == L"1";
    else if (k == L"benachrichtigungen") g_set.benachrichtigungen = trimW(v) == L"1";
    else if (k == L"lautstaerke") g_set.lautstaerke = std::max(0, std::min(100, _wtoi(v.c_str())));
    else if (k == L"installiert") {
      size_t pos = 0;
      while (pos <= v.size()) {
        size_t comma = v.find(L',', pos);
        std::wstring id = trimW(v.substr(pos, comma == std::wstring::npos ? std::wstring::npos : comma - pos));
        if (!id.empty()) g_set.installiert.insert(wideToUtf8(id));
        if (comma == std::wstring::npos) break;
        pos = comma + 1;
      }
    }
  }
  if (g_set.benutzer.empty()) g_set.setupFertig = false;
}

// ---------------- Aussehen ----------------
struct Hintergrund { const wchar_t* name; COLORREF oben; COLORREF unten; bool hellText; };
static const Hintergrund HINTERGRUENDE[] = {
  {L"Tiefsee-Nacht", RGB(16, 36, 84), RGB(5, 9, 20), false},
  {L"Polarlicht", RGB(8, 62, 58), RGB(3, 10, 18), false},
  {L"Sonnenuntergang", RGB(88, 36, 110), RGB(14, 8, 30), false},
  {L"Weltraum", RGB(24, 22, 72), RGB(3, 6, 16), false},
  {L"Ozean", RGB(6, 78, 128), RGB(4, 22, 38), false},
  {L"Beere", RGB(104, 24, 110), RGB(16, 6, 24), false},
  {L"Graphit", RGB(42, 52, 68), RGB(8, 10, 16), false},
  {L"Hell & Klar", RGB(186, 226, 252), RGB(226, 232, 244), true},
};
static const int HINTERGRUND_ANZAHL = 8;
struct Akzent { const wchar_t* name; COLORREF farbe; };
static const Akzent AKZENTE[] = {
  {L"808-Blau", RGB(56, 189, 248)}, {L"Violett", RGB(167, 139, 250)},
  {L"Mint", RGB(52, 211, 153)}, {L"Pink", RGB(244, 114, 182)},
  {L"Gold", RGB(251, 191, 36)}, {L"Rot", RGB(248, 113, 113)},
  {L"Türkis", RGB(34, 211, 238)}, {L"Orange", RGB(251, 146, 60)},
};
static const int AKZENT_ANZAHL = 8;
static COLORREF mixColor(COLORREF a, COLORREF b, double t) {
  int r = (int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t);
  int g = (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t);
  int bl = (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t);
  return RGB(r, g, bl);
}
static HFONT makeFont(int px, bool bold) {
  return CreateFontW(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}
static HFONT g_font = nullptr, g_fontBold = nullptr, g_fontBig = nullptr, g_fontHuge = nullptr;
static void fillRectC(HDC dc, RECT r, COLORREF c) {
  HBRUSH b = CreateSolidBrush(c);
  FillRect(dc, &r, b);
  DeleteObject(b);
}
static void fillRound(HDC dc, RECT r, int rad, COLORREF c) {
  HBRUSH b = CreateSolidBrush(c);
  HPEN pen = CreatePen(PS_SOLID, 1, c);
  HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
  RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
  SelectObject(dc, ob); SelectObject(dc, op);
  DeleteObject(b); DeleteObject(pen);
}
static void strokeRound(HDC dc, RECT r, int rad, COLORREF c, int w) {
  HPEN pen = CreatePen(PS_SOLID, w, c);
  HGDIOBJ op = SelectObject(dc, pen);
  HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
  RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
  SelectObject(dc, op); SelectObject(dc, ob);
  DeleteObject(pen);
}
static void drawTextW2(HDC dc, int x, int y, const std::wstring& t, HFONT f, COLORREF c) {
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, c);
  HGDIOBJ of = SelectObject(dc, f);
  TextOutW(dc, x, y, t.c_str(), (int)t.size());
  SelectObject(dc, of);
}
static void drawCenter(HDC dc, int cx, int y, const std::wstring& t, HFONT f, COLORREF c) {
  SIZE sz = {0, 0};
  HGDIOBJ of = SelectObject(dc, f);
  GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &sz);
  SelectObject(dc, of);
  drawTextW2(dc, cx - sz.cx / 2, y, t, f, c);
}
static void drawGradient(HDC dc, RECT r, COLORREF oben, COLORREF unten) {
  int h = r.bottom - r.top;
  if (h <= 0) return;
  for (int y = 0; y < h; y += 2) {
    double t = (double)y / h;
    RECT line = {r.left, r.top + y, r.right, r.top + y + 2};
    fillRectC(dc, line, mixColor(oben, unten, t * t * (3 - 2 * t)));
  }
}

// ---------------- Uhr / Zeitzone ----------------
static int letzterSonntag(int jahr, int monat) {
  static const int tage[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  int letzter = tage[monat - 1];
  if (monat == 2 && ((jahr % 4 == 0 && jahr % 100 != 0) || jahr % 400 == 0)) letzter = 29;
  static const int off[] = {0,3,2,5,0,3,5,1,4,6,2,4};
  int y = jahr - (monat < 3 ? 1 : 0);
  int wd = (y + y/4 - y/100 + y/400 + off[monat-1] + letzter) % 7;
  return letzter - wd;
}
static void jetztInZeitzone(SYSTEMTIME& out) {
  SYSTEMTIME utc;
  GetSystemTime(&utc);
  int offsetMin = 0;
  const std::wstring& tz = g_set.zeitzone;
  if (tz == L"Europe/Berlin" || tz == L"Europe/Vienna" || tz == L"Europe/Zurich" ||
      tz == L"Europe/London") {
    int basis = (tz == L"Europe/London") ? 0 : 60;
    int jahr = utc.wYear;
    bool sommer = false;
    int m = utc.wMonth, d = utc.wDay, h = utc.wHour;
    if (m > 3 && m < 10) sommer = true;
    else if (m == 3) sommer = (d > letzterSonntag(jahr, 3)) ||
                              (d == letzterSonntag(jahr, 3) && h >= 1);
    else if (m == 10) sommer = (d < letzterSonntag(jahr, 10)) ||
                               (d == letzterSonntag(jahr, 10) && h < 1);
    offsetMin = basis + (sommer ? 60 : 0);
  }
  FILETIME ft;
  SystemTimeToFileTime(&utc, &ft);
  ULARGE_INTEGER u;
  u.LowPart = ft.dwLowDateTime; u.HighPart = ft.dwHighDateTime;
  u.QuadPart += (ULONGLONG)(offsetMin * 60) * 10000000ULL;
  ft.dwLowDateTime = u.LowPart; ft.dwHighDateTime = u.HighPart;
  FileTimeToSystemTime(&ft, &out);
}
static std::wstring uhrText() {
  SYSTEMTIME st; jetztInZeitzone(st);
  wchar_t buf[32];
  if (g_set.uhr12) {
    int h = st.wHour % 12; if (h == 0) h = 12;
    swprintf(buf, 32, L"%02d:%02d %s", h, st.wMinute, st.wHour >= 12 ? L"PM" : L"AM");
  } else {
    swprintf(buf, 32, L"%02d:%02d", st.wHour, st.wMinute);
  }
  return buf;
}
static std::wstring datumText(bool lang) {
  static const wchar_t* tage[] = {L"Sonntag", L"Montag", L"Dienstag", L"Mittwoch",
                                  L"Donnerstag", L"Freitag", L"Samstag"};
  static const wchar_t* tageKurz[] = {L"So", L"Mo", L"Di", L"Mi", L"Do", L"Fr", L"Sa"};
  static const wchar_t* monate[] = {L"Januar", L"Februar", L"März", L"April", L"Mai", L"Juni",
                                    L"Juli", L"August", L"September", L"Oktober", L"November", L"Dezember"};
  SYSTEMTIME st; jetztInZeitzone(st);
  wchar_t buf[96];
  if (lang)
    swprintf(buf, 96, L"%s, %d. %s %d", tage[st.wDayOfWeek], st.wDay,
             monate[st.wMonth - 1], st.wYear);
  else
    swprintf(buf, 96, L"%s, %02d.%02d.%d", tageKurz[st.wDayOfWeek], st.wDay, st.wMonth, st.wYear);
  return buf;
}

// ---------------- Apps ----------------
struct AppDef {
  const char* id;
  const wchar_t* titel;
  const wchar_t* symbol;
  COLORREF farbe;
  bool store;
  const wchar_t* beschreibung;
};
static const AppDef APPS[] = {
  {"dateien", L"Dateien", L"📁", RGB(251,191,36), false, L"Deine Dateien im Daten-Ordner"},
  {"editor", L"Editor", L"📝", RGB(96,165,250), false, L"Textdateien schreiben und speichern (.txt bleibt .txt)"},
  {"browser", L"IN-Browser", L"🌐", RGB(56,189,248), false, L"Webseiten intern in IN-OS öffnen (Tabs, Verlauf, Lesezeichen)"},
  {"mail", L"IN-Mail", L"✉", RGB(244,114,182), false, L"Dein lokales Postfach (offline, ohne Mailserver)"},
  {"store", L"IN-Store", L"🛍", RGB(52,211,153), false, L"Apps und Spiele installieren"},
  {"code", L"IN-Code", L"</>", RGB(167,139,250), false, L"IN-Sprache: deutsch und einfach programmieren"},
  {"ki", L"808-KI", L"🤖", RGB(34,211,238), false, L"Offline-KI auf deinem PC, ohne API-Key"},
  {"terminal", L"Terminal", L">_", RGB(74,222,128), false, L"Befehle tippen wie ein Profi"},
  {"rechner", L"Rechner", L"🧮", RGB(251,146,60), false, L"Rechnen mit allen Grundrechenarten"},
  {"zeichnen", L"Zeichnen", L"🎨", RGB(248,113,113), false, L"Malen und als Bild speichern"},
  {"musik", L"Musik", L"🎵", RGB(192,132,252), false, L"Klänge und eine kleine Melodie"},
  {"uhr", L"Uhr", L"🕘", RGB(148,197,255), false, L"Uhr, Stoppuhr und Timer"},
  {"windows", L"Windows-Programm", L"🪟", RGB(125,211,252), false, L".exe auswählen, prüfen und mit Windows öffnen"},
  {"einstellungen", L"Einstellungen", L"⚙", RGB(148,163,184), false, L"System, Anzeige, Benutzer, Apps, Update, Info"},
  {"taskmanager", L"Task-Manager", L"📊", RGB(96,165,250), false, L"Laufende IN-OS-Apps, CPU und Speicher"},
  {"zwischenablage", L"Zwischenablage", L"📋", RGB(253,224,71), false, L"Text in der Zwischenablage ansehen und leeren"},
  {"blockwelt", L"BlockWelt", L"⛏", RGB(74,222,128), true, L"Voxel-Spiel wie Minecraft: bauen, abbauen, erkunden (eigene Texturen, Import aus deiner Minecraft-Installation möglich)"},
  {"snake", L"Snake 808", L"🐍", RGB(52,211,153), true, L"Der Klassiker: Äpfel fressen, länger werden"},
  {"rennen", L"Turbo Rennen", L"🏎", RGB(248,113,113), true, L"Ausweichen und Punkte sammeln"},
  {"zahlen", L"Zahlenraten", L"🎲", RGB(251,191,36), true, L"Rate die Zahl zwischen 1 und 100"},
  {"notizen", L"Notizen", L"🗒", RGB(253,224,71), true, L"Kurze Notizen, die gespeichert bleiben"},
  {"passwort", L"Passwort-Generator", L"🔑", RGB(251,146,60), true, L"Sichere Passwörter erzeugen und kopieren"},
};
static const int APP_ANZAHL = (int)(sizeof(APPS) / sizeof(APPS[0]));
static const AppDef* appDef(const std::string& id) {
  for (auto& a : APPS) if (id == a.id) return &a;
  return nullptr;
}
static bool appSichtbar(const AppDef& a) {
  return !a.store || g_set.installiert.count(a.id) > 0;
}

// ---------------- Steuerelemente ----------------
enum {
  ID_SETUP_BACK = 1001, ID_SETUP_NEXT, ID_SETUP_USER, ID_SETUP_PW1, ID_SETUP_PW2,
  ID_SETUP_BG, ID_SETUP_AKZENT, ID_SETUP_HELL, ID_SETUP_SPRACHE, ID_SETUP_TZ,
  ID_SETUP_UHR12, ID_LOGIN_PW, ID_LOGIN_BTN,
  ID_START_SEARCH, ID_START_LIST, ID_POWER_LOGOUT, ID_POWER_RESTART, ID_POWER_OFF,
  ID_PROMPT_EDIT, ID_PROMPT_OK, ID_PROMPT_CANCEL,
  ID_APP_BASE = 2000
};
static HWND makeCtrl(HWND parent, const wchar_t* cls, const std::wstring& text,
                     DWORD style, int x, int y, int w, int h, int id) {
  HWND c = CreateWindowExW(0, cls, text.c_str(), WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, parent, (HMENU)(INT_PTR)id, g_inst, nullptr);
  SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
  return c;
}
static HWND makeButton(HWND parent, const std::wstring& text, int x, int y, int w, int h, int id) {
  HWND c = makeCtrl(parent, L"BUTTON", text, BS_OWNERDRAW | WS_TABSTOP, x, y, w, h, id);
  SendMessageW(c, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
  return c;
}
static HWND makeEdit(HWND parent, const std::wstring& text, int x, int y, int w, int h,
                     int id, DWORD extra = 0) {
  return makeCtrl(parent, L"EDIT", text,
                  WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL | extra, x, y, w, h, id);
}
static HWND makeLabel(HWND parent, const std::wstring& text, int x, int y, int w, int h, int id = -1) {
  return makeCtrl(parent, L"STATIC", text, SS_LEFT, x, y, w, h, id);
}
static HWND makeCombo(HWND parent, int x, int y, int w, int h, int id) {
  return makeCtrl(parent, L"COMBOBOX", L"",
                  CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, x, y, w, h, id);
}
static HWND makeList(HWND parent, int x, int y, int w, int h, int id) {
  return makeCtrl(parent, L"LISTBOX", L"",
                  WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY, x, y, w, h, id);
}
static HWND makeCheck(HWND parent, const std::wstring& text, int x, int y, int w, int h,
                      int id, bool checked) {
  HWND c = makeCtrl(parent, L"BUTTON", text, BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, h, id);
  SendMessageW(c, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
  return c;
}
static std::wstring ctrlText(HWND parent, int id) {
  HWND c = GetDlgItem(parent, id);
  if (!c) return L"";
  int n = GetWindowTextLengthW(c);
  std::wstring s(n + 1, 0);
  GetWindowTextW(c, &s[0], n + 1);
  s.resize(n);
  return s;
}
static void setCtrlText(HWND parent, int id, const std::wstring& t) {
  HWND c = GetDlgItem(parent, id);
  if (c) SetWindowTextW(c, t.c_str());
}
static bool ctrlChecked(HWND parent, int id) {
  HWND c = GetDlgItem(parent, id);
  return c && SendMessageW(c, BM_GETCHECK, 0, 0) == BST_CHECKED;
}
static void clearChildren(HWND parent) {
  HWND child = GetWindow(parent, GW_CHILD);
  while (child) {
    HWND next = GetWindow(child, GW_HWNDNEXT);
    DestroyWindow(child);
    child = next;
  }
}
static void paintOwnerButton(LPDRAWITEMSTRUCT d) {
  wchar_t buf[256] = {0};
  GetWindowTextW(d->hwndItem, buf, 255);
  bool pressed = (d->itemState & ODS_SELECTED) != 0;
  bool disabled = (d->itemState & ODS_DISABLED) != 0;
  std::wstring text = buf;
  bool primary = text.find(L"Weiter") != std::wstring::npos ||
                 text.find(L"Fertig") != std::wstring::npos ||
                 text.find(L"Anmelden") != std::wstring::npos ||
                 text.find(L"Starten") != std::wstring::npos ||
                 text.find(L"Installieren") != std::wstring::npos ||
                 text.find(L"Senden") != std::wstring::npos ||
                 text.find(L"Ausführen") != std::wstring::npos ||
                 text.find(L"Speichern") != std::wstring::npos ||
                 text == L"OK";
  bool danger = text.find(L"öschen") != std::wstring::npos ||
                text.find(L"Deinstallieren") != std::wstring::npos ||
                text.find(L"Zurücksetzen") != std::wstring::npos;
  COLORREF bg, fg;
  if (disabled) { bg = RGB(90, 100, 115); fg = RGB(200, 205, 215); }
  else if (primary) { bg = pressed ? mixColor(g_set.akzent, RGB(0,0,0), 0.25) : g_set.akzent; fg = RGB(255,255,255); }
  else if (danger) { bg = pressed ? RGB(150, 30, 30) : RGB(190, 45, 45); fg = RGB(255,255,255); }
  else if (g_set.hell) { bg = pressed ? RGB(203, 220, 240) : RGB(226, 236, 248); fg = RGB(15, 30, 50); }
  else { bg = pressed ? RGB(38, 62, 96) : RGB(30, 48, 78); fg = RGB(235, 244, 255); }
  RECT r = d->rcItem;
  fillRound(d->hDC, r, 14, bg);
  strokeRound(d->hDC, r, 14, mixColor(bg, RGB(255,255,255), 0.35), 1);
  SetBkMode(d->hDC, TRANSPARENT);
  SetTextColor(d->hDC, fg);
  HGDIOBJ of = SelectObject(d->hDC, g_fontBold);
  DrawTextW(d->hDC, buf, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
  SelectObject(d->hDC, of);
}
static LRESULT ctlColor(HDC dc, bool edit) {
  if (g_set.hell) {
    SetTextColor(dc, RGB(15, 30, 50));
    SetBkColor(dc, edit ? RGB(255,255,255) : RGB(232, 240, 250));
    static HBRUSH bHell = CreateSolidBrush(RGB(232, 240, 250));
    static HBRUSH bWeiss = CreateSolidBrush(RGB(255, 255, 255));
    return (LRESULT)(edit ? bWeiss : bHell);
  }
  SetTextColor(dc, RGB(235, 244, 255));
  SetBkColor(dc, edit ? RGB(16, 28, 50) : RGB(22, 36, 62));
  static HBRUSH bDunkel = CreateSolidBrush(RGB(22, 36, 62));
  static HBRUSH bEdit = CreateSolidBrush(RGB(16, 28, 50));
  return (LRESULT)(edit ? bEdit : bDunkel);
}

// ---------------- Ausdruck-Auswertung (Rechner/IN-Sprache/KI) ----------------
struct Wert {
  bool istText = false;
  double zahl = 0;
  std::wstring text;
  static Wert vonZahl(double z) { Wert w; w.zahl = z; return w; }
  static Wert vonText(const std::wstring& t) { Wert w; w.istText = true; w.text = t; return w; }
  std::wstring alsText() const {
    if (istText) return text;
    if (zahl == (long long)zahl && std::fabs(zahl) < 1e15)
      return std::to_wstring((long long)zahl);
    wchar_t buf[64];
    swprintf(buf, 64, L"%.10g", zahl);
    std::wstring s = buf;
    for (auto& c : s) if (c == L'.') c = L',';
    return s;
  }
  double alsZahl() const {
    if (!istText) return zahl;
    std::wstring t = text;
    for (auto& c : t) if (c == L',') c = L'.';
    return wcstod(t.c_str(), nullptr);
  }
  bool alsBool() const { return istText ? !text.empty() : zahl != 0; }
};
struct Parser {
  std::wstring s;
  size_t pos = 0;
  std::map<std::wstring, Wert>* vars = nullptr;
  std::wstring fehler;
  Parser(const std::wstring& text, std::map<std::wstring, Wert>* v) : s(text), vars(v) {}
  void leer() { while (pos < s.size() && iswspace(s[pos])) pos++; }
  bool zeichen(wchar_t c) {
    leer();
    if (pos < s.size() && s[pos] == c) { pos++; return true; }
    return false;
  }
  bool wort(const wchar_t* w) {
    leer();
    size_t n = wcslen(w);
    if (s.compare(pos, n, w) == 0 &&
        (pos + n >= s.size() || !(iswalnum(s[pos + n]) || s[pos + n] == L'_'))) {
      pos += n; return true;
    }
    return false;
  }
  Wert ausdruck() { return oder(); }
  Wert oder() {
    Wert a = und();
    while (wort(L"oder")) { Wert b = und(); a = Wert::vonZahl((a.alsBool() || b.alsBool()) ? 1 : 0); }
    return a;
  }
  Wert und() {
    Wert a = vergleich();
    while (wort(L"und")) { Wert b = vergleich(); a = Wert::vonZahl((a.alsBool() && b.alsBool()) ? 1 : 0); }
    return a;
  }
  Wert vergleich() {
    Wert a = summe();
    leer();
    std::wstring op;
    if (s.compare(pos, 2, L">=") == 0 || s.compare(pos, 2, L"<=") == 0 ||
        s.compare(pos, 2, L"!=") == 0 || s.compare(pos, 2, L"==") == 0) {
      op = s.substr(pos, 2); pos += 2;
    } else if (pos < s.size() && (s[pos] == L'>' || s[pos] == L'<' || s[pos] == L'=')) {
      op = s.substr(pos, 1); pos++;
    } else return a;
    Wert b = summe();
    bool r = false;
    if (a.istText || b.istText) {
      if (op == L"=" || op == L"==") r = a.alsText() == b.alsText();
      else if (op == L"!=") r = a.alsText() != b.alsText();
      else if (op == L">") r = a.alsText() > b.alsText();
      else if (op == L"<") r = a.alsText() < b.alsText();
      else if (op == L">=") r = a.alsText() >= b.alsText();
      else if (op == L"<=") r = a.alsText() <= b.alsText();
    } else {
      double x = a.zahl, y = b.zahl;
      if (op == L"=" || op == L"==") r = x == y;
      else if (op == L"!=") r = x != y;
      else if (op == L">") r = x > y;
      else if (op == L"<") r = x < y;
      else if (op == L">=") r = x >= y;
      else if (op == L"<=") r = x <= y;
    }
    return Wert::vonZahl(r ? 1 : 0);
  }
  Wert summe() {
    Wert a = produkt();
    for (;;) {
      if (zeichen(L'+')) {
        Wert b = produkt();
        if (a.istText || b.istText) a = Wert::vonText(a.alsText() + b.alsText());
        else a = Wert::vonZahl(a.zahl + b.zahl);
      } else if (zeichen(L'-')) {
        Wert b = produkt();
        a = Wert::vonZahl(a.alsZahl() - b.alsZahl());
      } else break;
    }
    return a;
  }
  Wert produkt() {
    Wert a = potenz();
    for (;;) {
      if (zeichen(L'*') || zeichen(L'x') && false) {
        Wert b = potenz(); a = Wert::vonZahl(a.alsZahl() * b.alsZahl());
      } else if (zeichen(L'/') || zeichen(L'÷')) {
        Wert b = potenz();
        if (b.alsZahl() == 0) { fehler = L"Durch 0 kann man nicht teilen."; return Wert::vonZahl(0); }
        a = Wert::vonZahl(a.alsZahl() / b.alsZahl());
      } else if (zeichen(L'%')) {
        Wert b = potenz();
        if (b.alsZahl() == 0) { fehler = L"Durch 0 kann man nicht teilen."; return Wert::vonZahl(0); }
        a = Wert::vonZahl(fmod(a.alsZahl(), b.alsZahl()));
      } else break;
    }
    return a;
  }
  Wert potenz() {
    Wert a = faktor();
    if (zeichen(L'^')) {
      Wert b = potenz();
      return Wert::vonZahl(pow(a.alsZahl(), b.alsZahl()));
    }
    return a;
  }
  Wert faktor() {
    leer();
    if (zeichen(L'-')) { Wert a = faktor(); return Wert::vonZahl(-a.alsZahl()); }
    if (zeichen(L'+')) return faktor();
    if (wort(L"nicht")) { Wert a = faktor(); return Wert::vonZahl(a.alsBool() ? 0 : 1); }
    if (zeichen(L'(')) {
      Wert a = ausdruck();
      if (!zeichen(L')')) fehler = L"Es fehlt eine schließende Klammer ).";
      return a;
    }
    if (pos < s.size() && (s[pos] == L'"' || s[pos] == L'\'')) {
      wchar_t q = s[pos++];
      std::wstring t;
      while (pos < s.size() && s[pos] != q) t += s[pos++];
      if (pos < s.size()) pos++;
      else fehler = L"Es fehlt ein schließendes Anführungszeichen.";
      return Wert::vonText(t);
    }
    if (pos < s.size() && (iswdigit(s[pos]) || s[pos] == L'.' || s[pos] == L',')) {
      size_t start = pos;
      bool punkt = false;
      while (pos < s.size() && (iswdigit(s[pos]) || ((s[pos] == L'.' || s[pos] == L',') && !punkt))) {
        if (s[pos] == L'.' || s[pos] == L',') punkt = true;
        pos++;
      }
      std::wstring num = s.substr(start, pos - start);
      for (auto& c : num) if (c == L',') c = L'.';
      return Wert::vonZahl(wcstod(num.c_str(), nullptr));
    }
    if (pos < s.size() && (iswalpha(s[pos]) || s[pos] == L'_')) {
      size_t start = pos;
      while (pos < s.size() && (iswalnum(s[pos]) || s[pos] == L'_')) pos++;
      std::wstring name = s.substr(start, pos - start);
      if (name == L"wahr") return Wert::vonZahl(1);
      if (name == L"falsch") return Wert::vonZahl(0);
      if (name == L"zufall") {
        Wert maxW = Wert::vonZahl(100);
        if (zeichen(L'(')) { maxW = ausdruck(); zeichen(L')'); }
        int m = (int)maxW.alsZahl(); if (m < 1) m = 1;
        return Wert::vonZahl(1 + rand() % m);
      }
      if (vars) {
        auto it = vars->find(name);
        if (it != vars->end()) return it->second;
      }
      fehler = L"Die Variable „" + name + L"“ gibt es noch nicht. Lege sie erst an, z. B. setze " + name + L" auf 0";
      return Wert::vonZahl(0);
    }
    fehler = L"Hier fehlt ein Wert (Zahl, Text oder Variable).";
    if (pos < s.size()) pos++;
    return Wert::vonZahl(0);
  }
  bool fertig() { leer(); return pos >= s.size(); }
};
static bool rechneText(const std::wstring& text, double& ergebnis, std::wstring& fehler) {
  std::wstring t = text;
  // x als Mal-Zeichen zwischen Zahlen erlauben
  for (size_t i = 1; i + 1 < t.size(); i++)
    if ((t[i] == L'x' || t[i] == L'X') && iswdigit(t[i-1]) && iswdigit(t[i+1])) t[i] = L'*';
  Parser p(t, nullptr);
  Wert w = p.ausdruck();
  if (!p.fehler.empty()) { fehler = p.fehler; return false; }
  if (!p.fertig()) { fehler = L"Das habe ich nicht verstanden."; return false; }
  ergebnis = w.alsZahl();
  return true;
}

// ---------------- Eingabe-Dialog (modal, nativ) ----------------
struct PromptData { std::wstring label, wert; bool ok = false; };
static LRESULT CALLBACK PromptProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  PromptData* d = (PromptData*)GetWindowLongPtrW(h, GWLP_USERDATA);
  switch (m) {
    case WM_CREATE: {
      CREATESTRUCTW* cs = (CREATESTRUCTW*)l;
      d = (PromptData*)cs->lpCreateParams;
      SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)d);
      makeLabel(h, d->label, 18, 14, 360, 40);
      HWND e = makeEdit(h, d->wert, 18, 58, 360, 30, ID_PROMPT_EDIT);
      makeButton(h, L"OK", 198, 102, 84, 36, ID_PROMPT_OK);
      makeButton(h, L"Abbrechen", 292, 102, 86, 36, ID_PROMPT_CANCEL);
      SetFocus(e);
      SendMessageW(e, EM_SETSEL, 0, -1);
      return 0;
    }
    case WM_COMMAND:
      if (LOWORD(w) == ID_PROMPT_OK) {
        d->wert = ctrlText(h, ID_PROMPT_EDIT);
        d->ok = true;
        DestroyWindow(h);
      } else if (LOWORD(w) == ID_PROMPT_CANCEL) DestroyWindow(h);
      return 0;
    case WM_KEYDOWN:
      if (w == VK_RETURN) SendMessageW(h, WM_COMMAND, ID_PROMPT_OK, 0);
      if (w == VK_ESCAPE) DestroyWindow(h);
      return 0;
    case WM_DRAWITEM: paintOwnerButton((LPDRAWITEMSTRUCT)l); return TRUE;
    case WM_CTLCOLOREDIT: return ctlColor((HDC)w, true);
    case WM_CTLCOLORSTATIC: return ctlColor((HDC)w, false);
    case WM_ERASEBKGND: {
      RECT r; GetClientRect(h, &r);
      fillRectC((HDC)w, r, g_set.hell ? RGB(232,240,250) : RGB(22,36,62));
      return 1;
    }
  }
  return DefWindowProcW(h, m, w, l);
}
static bool promptText(HWND owner, const std::wstring& titel, const std::wstring& label,
                       std::wstring& wert) {
  PromptData d;
  d.label = label; d.wert = wert;
  RECT orc = {0,0,800,600};
  if (owner) GetWindowRect(owner, &orc);
  int x = (orc.left + orc.right) / 2 - 200;
  int y = (orc.top + orc.bottom) / 2 - 90;
  HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"INOSPrompt", titel.c_str(),
                           WS_POPUP | WS_CAPTION | WS_SYSMENU,
                           x, y, 412, 190, owner, nullptr, g_inst, &d);
  if (!h) return false;
  if (owner) EnableWindow(owner, FALSE);
  ShowWindow(h, SW_SHOWNORMAL);
  UpdateWindow(h);
  MSG msg;
  while (IsWindow(h) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN &&
        GetDlgCtrlID(msg.hwnd) == ID_PROMPT_EDIT) {
      SendMessageW(h, WM_COMMAND, ID_PROMPT_OK, 0);
      continue;
    }
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  if (owner) { EnableWindow(owner, TRUE); SetForegroundWindow(owner); }
  if (d.ok) wert = d.wert;
  return d.ok;
}

// ---------------- Hauptfenster: Boot / Setup / Login / Desktop ----------------
enum class Zustand { Boot, Setup, Login, Desktop, PowerAnim, Aus };
static Zustand g_zustand = Zustand::Boot;
static DWORD g_bootStart = 0;
static int g_setupSchritt = 0;
static Einstellungen g_entwurf;
static std::wstring g_entwurfPw1, g_entwurfPw2;
static bool g_entwurfPwWeg = false;
static std::wstring g_setupFehler;
static std::wstring g_loginFehler;
static int g_desktopSel = 0;
static bool g_startOffen = false;
static int g_powerId = 0;
static DWORD g_powerStart = 0;
static const int TITLE_H = 42;
static HWND g_focusApp = nullptr;
static void bringAppToFront(HWND win);
static void notify(const std::wstring& titel, const std::wstring& text);
static void updatePruefen(bool manuell);
static bool g_updateGeprueft = false;
static HWND g_startWin = nullptr;
static const int TASKBAR_H = 58;

struct Laufend { HWND hwnd; std::string appId; std::wstring titel; };
static std::vector<Laufend> g_laufend;
static void openApp(const std::string& id);
static void closeAllApps();
static void desktopRefresh() { if (g_main) InvalidateRect(g_main, nullptr, FALSE); }

static std::vector<const AppDef*> sichtbareApps() {
  std::vector<const AppDef*> out;
  for (auto& a : APPS) if (appSichtbar(a)) out.push_back(&a);
  return out;
}

// ---------------- Desktop-Elemente (Apps + echte Dateien) ----------------
struct DesktopItem {
  bool istDatei = false;
  bool istOrdner = false;
  std::string appId;
  std::wstring pfad;   // bei Dateien: voller Pfad
  std::wstring label;
  std::wstring symbol;
  COLORREF farbe = RGB(96,165,250);
  int x = 16, y = 14;
};
static std::vector<DesktopItem> g_desktop;
static bool g_dragAktiv = false;
static bool g_dragBewegt = false;
static int g_dragIdx = -1;
static POINT g_dragStart = {0,0};
static POINT g_dragOffset = {0,0};
static DWORD g_lastClickTick = 0;
static POINT g_lastClickPos = {-1000,-1000};
static int g_lastClickIdx = -1;
static DWORD g_lastDoppelTick = 0;
static int g_lastDoppelIdx = -1;
static std::wstring desktopDir() { return g_datenDir + L"\\Desktop"; }
static std::wstring desktopKey(const DesktopItem& it) {
  return it.istDatei ? L"datei:" + it.label : L"app:" + utf8ToWide(it.appId);
}
static void desktopPositionenSpeichern() {
  std::wstring t;
  for (auto& it : g_desktop)
    t += desktopKey(it) + L"=" + std::to_wstring(it.x) + L"," + std::to_wstring(it.y) + L"\r\n";
  writeFileUtf8(g_datenDir + L"\\desktop-positionen.txt", t);
}
static void desktopRefreshItems() {
  CreateDirectoryW(desktopDir().c_str(), nullptr);
  // Beim allerersten Mal eine Willkommens-Datei auf den Desktop legen
  std::wstring willkommen = desktopDir() + L"\\Willkommen.txt";
  if (!fileExistsW(willkommen) && !fileExistsW(g_datenDir + L"\\desktop-positionen.txt"))
    writeFileUtf8(willkommen,
      L"Willkommen auf deinem IN-OS-Desktop! 👋\n\n"
      L"- Icons kannst du mit der Maus verschieben, die Positionen bleiben gespeichert.\n"
      L"- Doppelklick öffnet Programme und Dateien.\n"
      L"- Rechtsklick auf den Desktop: neue Datei, neuer Ordner, Einstellungen.\n"
      L"- Rechtsklick auf eine Datei: öffnen, umbenennen, löschen.\n"
      L"- Dateien in diesem Ordner (Daten\\Desktop) erscheinen hier auf dem Desktop.\n");
  std::map<std::wstring, POINT> pos;
  std::wstring t;
  if (readFileUtf8(g_datenDir + L"\\desktop-positionen.txt", t)) {
    for (auto& line : splitLines(t)) {
      size_t eq = line.find(L'='), comma = line.find(L',', eq == std::wstring::npos ? 0 : eq);
      if (eq == std::wstring::npos || comma == std::wstring::npos) continue;
      pos[line.substr(0, eq)] = {_wtoi(line.substr(eq + 1, comma - eq - 1).c_str()),
                                 _wtoi(line.substr(comma + 1).c_str())};
    }
  }
  RECT client = {0,0,1280,800};
  if (g_main) GetClientRect(g_main, &client);
  int hoehe = std::max(108, (int)client.bottom - TASKBAR_H - 24);
  int proSpalte = std::max(1, hoehe / 108);
  std::vector<DesktopItem> neu;
  int idx = 0;
  auto platz = [&](DesktopItem& it) {
    auto f = pos.find(desktopKey(it));
    if (f != pos.end()) { it.x = f->second.x; it.y = f->second.y; }
    else {
      it.x = 16 + (idx / proSpalte) * 104;
      it.y = 14 + (idx % proSpalte) * 108;
    }
    it.x = std::max(4, std::min(it.x, std::max(4, (int)client.right - 104)));
    it.y = std::max(4, std::min(it.y, std::max(4, (int)client.bottom - TASKBAR_H - 104)));
    idx++;
    neu.push_back(it);
  };
  for (auto* a : sichtbareApps()) {
    DesktopItem it;
    it.appId = a->id; it.label = a->titel; it.symbol = a->symbol; it.farbe = a->farbe;
    platz(it);
  }
  WIN32_FIND_DATAW fd;
  HANDLE find = FindFirstFileW((desktopDir() + L"\\*").c_str(), &fd);
  std::vector<std::wstring> namen;
  if (find != INVALID_HANDLE_VALUE) {
    do {
      std::wstring name = fd.cFileName;
      if (name == L"." || name == L"..") continue;
      namen.push_back(name + ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? L"\x01" : L""));
    } while (FindNextFileW(find, &fd));
    FindClose(find);
  }
  std::sort(namen.begin(), namen.end());
  for (auto& eintrag : namen) {
    bool ordner = !eintrag.empty() && eintrag.back() == L'\x01';
    std::wstring name = ordner ? eintrag.substr(0, eintrag.size() - 1) : eintrag;
    DesktopItem it;
    it.istDatei = true; it.istOrdner = ordner;
    it.pfad = desktopDir() + L"\\" + name;
    it.label = name;
    std::wstring low = lowerW(name);
    if (ordner) { it.symbol = L"📁"; it.farbe = RGB(251,191,36); }
    else if (low.size() > 4 && low.substr(low.size()-4) == L".exe") { it.symbol = L"🪟"; it.farbe = RGB(125,211,252); }
    else if (low.size() > 4 && (low.substr(low.size()-4) == L".bmp" || low.substr(low.size()-4) == L".png" ||
             low.substr(low.size()-4) == L".jpg")) { it.symbol = L"🖼"; it.farbe = RGB(244,114,182); }
    else { it.symbol = L"📄"; it.farbe = RGB(226,232,240); }
    platz(it);
  }
  g_desktop = neu;
  if (g_desktopSel >= (int)g_desktop.size()) g_desktopSel = std::max(0, (int)g_desktop.size() - 1);
}
static RECT desktopItemRect(const DesktopItem& it) {
  return {it.x, it.y, it.x + 96, it.y + 100};
}
static int desktopItemAt(int x, int y) {
  POINT pt = {x, y};
  for (int i = (int)g_desktop.size() - 1; i >= 0; i--) {
    RECT r = desktopItemRect(g_desktop[i]);
    if (PtInRect(&r, pt)) return i;
  }
  return -1;
}
static void openEditorFile(const std::wstring& path);
static void desktopItemOeffnen(int idx) {
  if (idx < 0 || idx >= (int)g_desktop.size()) return;
  DesktopItem it = g_desktop[idx];
  if (!it.istDatei) { openApp(it.appId); return; }
  if (it.istOrdner) { openApp("dateien"); return; }
  std::wstring low = lowerW(it.label);
  auto endet = [&](const wchar_t* e) {
    size_t n = wcslen(e);
    return low.size() > n && low.substr(low.size() - n) == e;
  };
  if (endet(L".txt") || endet(L".md") || endet(L".insprache") || endet(L".inapp"))
    openEditorFile(it.pfad);
  else if (endet(L".exe")) {
    if (MessageBoxW(g_main,
          L"Dieses Windows-Programm öffnen?\n\nIn der App „Windows-Programm“ "
          L"kannst du es auch in IN-OS einbetten. Mit OK startet es als "
          L"echtes Windows-Fenster.",
          it.label.c_str(), MB_OKCANCEL | MB_ICONQUESTION) == IDOK)
      ShellExecuteW(g_main, L"open", it.pfad.c_str(), nullptr, desktopDir().c_str(), SW_SHOWNORMAL);
  } else {
    ShellExecuteW(g_main, L"open", it.pfad.c_str(), nullptr, desktopDir().c_str(), SW_SHOWNORMAL);
  }
}
static bool desktopNameOk(const std::wstring& name) {
  return !trimW(name).empty() &&
         name.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos;
}

// ---------------- Benachrichtigungen ----------------
struct NotizToast { std::wstring titel, text; DWORD bis; };
static std::vector<NotizToast> g_toasts;
static void notify(const std::wstring& titel, const std::wstring& text) {
  if (!g_set.benachrichtigungen) return;
  g_toasts.push_back({titel, text, GetTickCount() + 6000});
  if (g_toasts.size() > 3) g_toasts.erase(g_toasts.begin());
  if (g_main) InvalidateRect(g_main, nullptr, FALSE);
}

static RECT startRect(RECT client) {
  int w = 440, h = 540;
  return {12, client.bottom - TASKBAR_H - h - 10, 12 + w, client.bottom - TASKBAR_H - 10};
}
static void paintBackground(HDC dc, RECT r) {
  const Hintergrund& bg = HINTERGRUENDE[((g_set.hintergrund % HINTERGRUND_ANZAHL) + HINTERGRUND_ANZAHL) % HINTERGRUND_ANZAHL];
  drawGradient(dc, r, bg.oben, bg.unten);
  // Sterne / Punkte, deterministisch
  unsigned int seed = 808808;
  for (int i = 0; i < 130; i++) {
    seed = seed * 1103515245u + 12345u; int x = r.left + (int)((seed >> 16) % std::max(1, (int)(r.right - r.left)));
    seed = seed * 1103515245u + 12345u; int y = r.top + (int)((seed >> 16) % std::max(1, (int)(r.bottom - r.top)));
    seed = seed * 1103515245u + 12345u; int br = 90 + (int)((seed >> 16) % 140);
    COLORREF c = bg.hellText ? mixColor(bg.oben, RGB(255,255,255), 0.5)
                             : RGB(br, br, 255);
    fillRectC(dc, {x, y, x + 2, y + 2}, c);
  }
  // Akzent-Glow unten links
  for (int i = 6; i >= 1; i--) {
    RECT e = {r.left - 160 - i * 24, r.bottom - 320 - i * 24,
              r.left + 240 + i * 24, r.bottom + 80 + i * 24};
    HBRUSH b = CreateSolidBrush(mixColor(bg.unten, g_set.akzent, 0.05 + 0.03 * (6 - i)));
    HPEN pen = CreatePen(PS_SOLID, 1, mixColor(bg.unten, g_set.akzent, 0.05 + 0.03 * (6 - i)));
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
    Ellipse(dc, e.left, e.top, e.right, e.bottom);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(pen);
  }
}
static COLORREF textFarbe() {
  const Hintergrund& bg = HINTERGRUENDE[((g_set.hintergrund % HINTERGRUND_ANZAHL) + HINTERGRUND_ANZAHL) % HINTERGRUND_ANZAHL];
  return bg.hellText ? RGB(15, 30, 50) : RGB(245, 250, 255);
}
static COLORREF dimFarbe() {
  const Hintergrund& bg = HINTERGRUENDE[((g_set.hintergrund % HINTERGRUND_ANZAHL) + HINTERGRUND_ANZAHL) % HINTERGRUND_ANZAHL];
  return bg.hellText ? RGB(71, 85, 105) : RGB(168, 182, 200);
}
static COLORREF panelFarbe() {
  return g_set.hell ? RGB(240, 246, 255) : RGB(22, 36, 62);
}
static void paintAvatar(HDC dc, int cx, int cy, int radius, const std::wstring& name) {
  RECT e = {cx - radius, cy - radius, cx + radius, cy + radius};
  HBRUSH b = CreateSolidBrush(g_set.akzent);
  HPEN pen = CreatePen(PS_SOLID, 2, mixColor(g_set.akzent, RGB(255,255,255), 0.4));
  HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
  Ellipse(dc, e.left, e.top, e.right, e.bottom);
  SelectObject(dc, ob); SelectObject(dc, op);
  DeleteObject(b); DeleteObject(pen);
  std::wstring initial = name.empty() ? L"?" : std::wstring(1, (wchar_t)towupper(name[0]));
  SIZE sz = {0,0};
  HGDIOBJ of = SelectObject(dc, g_fontHuge);
  GetTextExtentPoint32W(dc, initial.c_str(), 1, &sz);
  SelectObject(dc, of);
  drawTextW2(dc, cx - sz.cx / 2, cy - sz.cy / 2, initial, g_fontHuge, RGB(255,255,255));
}

// ----- Setup -----
static const wchar_t* SETUP_TITEL[] = {
  L"Willkommen", L"Benutzername", L"Passwort", L"Aussehen",
  L"Sprache & Zeit", L"Zusammenfassung"
};
static void setupControls();
static void loginControls();
static void desktopControls();
static void setZustand(Zustand z) {
  g_zustand = z;
  clearChildren(g_main);
  g_startOffen = false;
  g_startWin = nullptr;
  if (z == Zustand::Setup) setupControls();
  else if (z == Zustand::Login) loginControls();
  else if (z == Zustand::Desktop) { desktopRefreshItems(); desktopControls(); }
  InvalidateRect(g_main, nullptr, TRUE);
}
static RECT cardRect(RECT client, int w, int h) {
  int x = (client.right - w) / 2, y = (client.bottom - h) / 2;
  if (y < 10) y = 10;
  return {x, y, x + w, y + h};
}
static void setupControls() {
  RECT client; GetClientRect(g_main, &client);
  RECT card = cardRect(client, 660, 600);
  int x = card.left + 44, w = 660 - 88;
  int y = card.top + 150;
  auto label = [&](const std::wstring& t, int yy, int hh = 24) {
    makeLabel(g_main, t, x, yy, w, hh);
  };
  if (g_setupSchritt == 0) {
    label(L"Willkommen bei IN-OS! 👋", y, 30);
    makeLabel(g_main,
      L"Das ist dein eigenes Betriebssystem von 808 FORGE, nativ in C++.\n\n"
      L"In ein paar Schritten richtest du es ein: dein Benutzername, ein Passwort "
      L"(wenn du willst), Aussehen, Sprache und Zeitzone.\n\n"
      L"Du bist noch nicht angemeldet und es gibt kein voreingestelltes Konto – "
      L"du erstellst jetzt dein eigenes. Alles bleibt lokal auf diesem PC.\n\n"
      L"Nach dem Setup meldest du dich ganz normal mit deinem neuen Konto an. "
      L"Das Setup kommt danach nicht wieder – nur nach einem Zurücksetzen.",
      x, y + 42, w, 240);
  } else if (g_setupSchritt == 1) {
    label(L"Wie heißt du?", y, 30);
    label(L"Dieser Name steht auf dem Login-Bildschirm und im Startmenü. "
          L"Du kannst ihn später in den Einstellungen ändern.", y + 38, 44);
    HWND e = makeEdit(g_main, g_entwurf.benutzer, x, y + 190, w, 36, ID_SETUP_USER);
    SendMessageW(e, EM_SETLIMITTEXT, 30, 0);
    SetFocus(e);
  } else if (g_setupSchritt == 2) {
    label(L"Passwort (optional)", y, 30);
    label(L"Mit Passwort musst du es bei jedem Anmelden eingeben. Ohne Passwort "
          L"geht Anmelden mit einem Klick. Ehrlich: Das Passwort wird nur lokal "
          L"und unverschlüsselt gespeichert – nimm kein Passwort, das du auch "
          L"woanders benutzt.", y + 38, 66);
    label(g_set.passwort.empty() ? L"Neues Passwort (leer = kein Passwort)"
                                 : L"Neues Passwort (leer = altes behalten)", y + 118);
    makeEdit(g_main, g_entwurfPw1, x, y + 146, w, 36, ID_SETUP_PW1, ES_PASSWORD);
    label(L"Passwort wiederholen", y + 196);
    makeEdit(g_main, g_entwurfPw2, x, y + 224, w, 36, ID_SETUP_PW2, ES_PASSWORD);
    if (!g_set.passwort.empty())
      makeCheck(g_main, L"Altes Passwort entfernen", x, y + 276, w, 28, ID_SETUP_HELL, g_entwurfPwWeg);
  } else if (g_setupSchritt == 3) {
    label(L"So soll IN-OS aussehen", y, 30);
    label(L"Hintergrund", y + 44);
    HWND bg = makeCombo(g_main, x, y + 72, w, 220, ID_SETUP_BG);
    for (int i = 0; i < HINTERGRUND_ANZAHL; i++)
      SendMessageW(bg, CB_ADDSTRING, 0, (LPARAM)HINTERGRUENDE[i].name);
    SendMessageW(bg, CB_SETCURSEL, g_entwurf.hintergrund, 0);
    label(L"Akzentfarbe", y + 122);
    HWND ak = makeCombo(g_main, x, y + 150, w, 220, ID_SETUP_AKZENT);
    int akSel = 0;
    for (int i = 0; i < AKZENT_ANZAHL; i++) {
      SendMessageW(ak, CB_ADDSTRING, 0, (LPARAM)AKZENTE[i].name);
      if (AKZENTE[i].farbe == g_entwurf.akzent) akSel = i;
    }
    SendMessageW(ak, CB_SETCURSEL, akSel, 0);
    makeCheck(g_main, L"Helles Design (Fenster und Menüs hell statt dunkel)",
              x, y + 208, w, 30, ID_SETUP_HELL, g_entwurf.hell);
    label(L"Alles kannst du später in den Einstellungen ändern.", y + 252);
  } else if (g_setupSchritt == 4) {
    label(L"Sprache & Zeit", y, 30);
    label(L"Sprache", y + 44);
    HWND sp = makeCombo(g_main, x, y + 72, w, 120, ID_SETUP_SPRACHE);
    SendMessageW(sp, CB_ADDSTRING, 0, (LPARAM)L"Deutsch");
    SendMessageW(sp, CB_SETCURSEL, 0, 0);
    label(L"IN-OS spricht aktuell Deutsch. Weitere Sprachen gibt es noch nicht.", y + 118, 40);
    label(L"Zeitzone", y + 166);
    HWND tz = makeCombo(g_main, x, y + 194, w, 200, ID_SETUP_TZ);
    static const wchar_t* zonen[][2] = {
      {L"Europe/Berlin", L"Berlin (Deutschland)"}, {L"Europe/Vienna", L"Wien (Österreich)"},
      {L"Europe/Zurich", L"Zürich (Schweiz)"}, {L"Europe/London", L"London"},
      {L"UTC", L"UTC (Weltzeit)"}};
    int sel = 0;
    for (int i = 0; i < 5; i++) {
      SendMessageW(tz, CB_ADDSTRING, 0, (LPARAM)zonen[i][1]);
      if (g_entwurf.zeitzone == zonen[i][0]) sel = i;
    }
    SendMessageW(tz, CB_SETCURSEL, sel, 0);
    makeCheck(g_main, L"12-Stunden-Uhr (mit AM/PM)", x, y + 244, w, 30,
              ID_SETUP_UHR12, g_entwurf.uhr12);
  } else {
    label(L"Alles richtig?", y, 30);
    std::wstring pw = !g_entwurfPw1.empty() ? L"gesetzt (neu)"
      : (g_entwurfPwWeg ? L"kein Passwort"
         : (!g_set.passwort.empty() ? L"gesetzt (übernommen)" : L"kein Passwort"));
    std::wstring sum =
      L"Benutzername:  " + trimW(g_entwurf.benutzer) + L"\n"
      L"Passwort:  " + pw + L"\n"
      L"Hintergrund:  " + HINTERGRUENDE[g_entwurf.hintergrund % HINTERGRUND_ANZAHL].name + L"\n"
      L"Design:  " + (g_entwurf.hell ? L"Hell" : L"Dunkel") + L"\n"
      L"Sprache:  Deutsch\n"
      L"Zeitzone:  " + g_entwurf.zeitzone + L"\n"
      L"Uhr:  " + (g_entwurf.uhr12 ? L"12 Stunden (AM/PM)" : L"24 Stunden") + L"\n\n"
      L"Danach kommt der Login-Bildschirm – dort meldest du dich mit "
      L"deinem neuen Konto an.";
    makeLabel(g_main, sum, x, y + 44, w, 260);
  }
  if (!g_setupFehler.empty())
    makeLabel(g_main, L"⚠ " + g_setupFehler, x, card.bottom - 108, w, 28);
  HWND back = makeButton(g_main, L"← Zurück", x, card.bottom - 70, 140, 44, ID_SETUP_BACK);
  EnableWindow(back, g_setupSchritt > 0);
  makeButton(g_main, g_setupSchritt == 5 ? L"✓ Fertig – zum Login" : L"Weiter →",
             card.right - 44 - 210, card.bottom - 70, 210, 44, ID_SETUP_NEXT);
}
static void setupSammeln() {
  if (g_setupSchritt == 1) g_entwurf.benutzer = ctrlText(g_main, ID_SETUP_USER);
  else if (g_setupSchritt == 2) {
    g_entwurfPw1 = ctrlText(g_main, ID_SETUP_PW1);
    g_entwurfPw2 = ctrlText(g_main, ID_SETUP_PW2);
    if (!g_set.passwort.empty()) g_entwurfPwWeg = ctrlChecked(g_main, ID_SETUP_HELL);
  } else if (g_setupSchritt == 3) {
    HWND bg = GetDlgItem(g_main, ID_SETUP_BG);
    HWND ak = GetDlgItem(g_main, ID_SETUP_AKZENT);
    if (bg) g_entwurf.hintergrund = (int)SendMessageW(bg, CB_GETCURSEL, 0, 0);
    if (ak) {
      int i = (int)SendMessageW(ak, CB_GETCURSEL, 0, 0);
      if (i >= 0 && i < AKZENT_ANZAHL) g_entwurf.akzent = AKZENTE[i].farbe;
    }
    g_entwurf.hell = ctrlChecked(g_main, ID_SETUP_HELL);
    // Vorschau sofort übernehmen (noch nicht speichern)
    g_set.hintergrund = g_entwurf.hintergrund;
    g_set.akzent = g_entwurf.akzent;
    g_set.hell = g_entwurf.hell;
  } else if (g_setupSchritt == 4) {
    static const wchar_t* zonen[] = {L"Europe/Berlin", L"Europe/Vienna",
                                     L"Europe/Zurich", L"Europe/London", L"UTC"};
    HWND tz = GetDlgItem(g_main, ID_SETUP_TZ);
    if (tz) {
      int i = (int)SendMessageW(tz, CB_GETCURSEL, 0, 0);
      if (i >= 0 && i < 5) g_entwurf.zeitzone = zonen[i];
    }
    g_entwurf.uhr12 = ctrlChecked(g_main, ID_SETUP_UHR12);
  }
}
static void setupWeiter() {
  setupSammeln();
  g_setupFehler.clear();
  if (g_setupSchritt == 1) {
    std::wstring name = trimW(g_entwurf.benutzer);
    if (name.empty()) g_setupFehler = L"Bitte einen Benutzernamen eingeben.";
    else if (name.size() > 30) g_setupFehler = L"Der Name ist zu lang (höchstens 30 Zeichen).";
    else g_entwurf.benutzer = name;
  } else if (g_setupSchritt == 2) {
    if (!g_entwurfPw1.empty() && g_entwurfPw1 != g_entwurfPw2)
      g_setupFehler = L"Die beiden Passwörter stimmen nicht überein.";
    else if (!g_entwurfPw1.empty() && g_entwurfPwWeg)
      g_setupFehler = L"Bitte nur eins: neues Passwort eingeben oder altes entfernen.";
  }
  if (!g_setupFehler.empty()) { setZustand(Zustand::Setup); return; }
  if (g_setupSchritt < 5) {
    g_setupSchritt++;
    setZustand(Zustand::Setup);
    return;
  }
  // Fertig: Konto erstellen, dann normaler Login (nicht direkt Desktop)
  g_set.benutzer = trimW(g_entwurf.benutzer);
  if (!g_entwurfPw1.empty()) g_set.passwort = g_entwurfPw1;
  else if (g_entwurfPwWeg) g_set.passwort.clear();
  g_set.hintergrund = g_entwurf.hintergrund;
  g_set.akzent = g_entwurf.akzent;
  g_set.hell = g_entwurf.hell;
  g_set.sprache = L"Deutsch";
  g_set.zeitzone = g_entwurf.zeitzone;
  g_set.uhr12 = g_entwurf.uhr12;
  g_set.setupFertig = true;
  settingsSave();
  g_loginFehler.clear();
  setZustand(Zustand::Login);
}
static void setupStart() {
  g_entwurf = g_set;
  if (g_entwurf.benutzer == L"Manuel") g_entwurf.benutzer.clear(); // kein Standardname
  g_entwurfPw1.clear(); g_entwurfPw2.clear(); g_entwurfPwWeg = false;
  g_setupFehler.clear();
  g_setupSchritt = 0;
  setZustand(Zustand::Setup);
}

// ----- Login -----
static void loginControls() {
  RECT client; GetClientRect(g_main, &client);
  RECT card = cardRect(client, 420, 470);
  int x = card.left + 60, w = 300;
  if (!g_set.passwort.empty()) {
    makeLabel(g_main, L"Passwort", x, card.top + 252, w, 24);
    HWND e = makeEdit(g_main, L"", x, card.top + 280, w, 38, ID_LOGIN_PW, ES_PASSWORD);
    SetFocus(e);
  }
  if (!g_loginFehler.empty())
    makeLabel(g_main, L"⚠ " + g_loginFehler, x, card.top + 330, w, 28);
  makeButton(g_main, L"Anmelden", x, card.bottom - 78, w, 48, ID_LOGIN_BTN);
}
static void anmelden() {
  if (!g_set.setupFertig) { setupStart(); return; }
  if (!g_set.passwort.empty() && ctrlText(g_main, ID_LOGIN_PW) != g_set.passwort) {
    g_loginFehler = L"Falsches Passwort. Versuch es noch einmal.";
    setZustand(Zustand::Login);
    return;
  }
  g_loginFehler.clear();
  setZustand(Zustand::Desktop);
  notify(L"Willkommen, " + g_set.benutzer + L"! 👋", L"IN-OS ist bereit. Rechtsklick auf den Desktop für neue Dateien.");
  if (g_set.updateAuto && !g_updateGeprueft) {
    g_updateGeprueft = true;
    updatePruefen(false);
  }
}

// ----- Desktop / Startmenü -----
static void powerAktion(int id);
static void startMenuFilter();
static void startMenuOpenSelected();
static LRESULT CALLBACK StartProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_PAINT: {
      PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
      RECT r; GetClientRect(h, &r);
      fillRound(dc, r, 22, panelFarbe());
      strokeRound(dc, r, 22, mixColor(panelFarbe(), textFarbe(), 0.35), 1);
      paintAvatar(dc, 46, 42, 26, g_set.benutzer);
      drawTextW2(dc, 86, 20, g_set.benutzer, g_fontBold, textFarbe());
      drawTextW2(dc, 86, 46, L"IN-OS " + utf8ToWide(INOS_VERSION) + L" · 808 FORGE", g_font, dimFarbe());
      EndPaint(h, &ps);
      return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_DRAWITEM: paintOwnerButton((LPDRAWITEMSTRUCT)l); return TRUE;
    case WM_CTLCOLOREDIT: return ctlColor((HDC)w, true);
    case WM_CTLCOLORLISTBOX: return ctlColor((HDC)w, true);
    case WM_CTLCOLORBTN: return ctlColor((HDC)w, false);
    case WM_CTLCOLORSTATIC: {
      HDC dc = (HDC)w;
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, g_set.hell ? RGB(15,30,50) : RGB(235,244,255));
      static HBRUSH bH = CreateSolidBrush(RGB(240,246,255));
      static HBRUSH bD = CreateSolidBrush(RGB(22,36,62));
      return (LRESULT)(g_set.hell ? bH : bD);
    }
    case WM_COMMAND: {
      int id = LOWORD(w), code = HIWORD(w);
      if (id == ID_POWER_LOGOUT || id == ID_POWER_RESTART || id == ID_POWER_OFF)
        powerAktion(id);
      else if (id == ID_START_SEARCH && code == EN_CHANGE) startMenuFilter();
      else if (id == ID_START_LIST && code == LBN_DBLCLK) startMenuOpenSelected();
      return 0;
    }
    case WM_DESTROY:
      if (g_startWin == h) g_startWin = nullptr;
      return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
static void startMenuControls() {
  RECT client; GetClientRect(g_main, &client);
  RECT r = startRect(client);
  g_startWin = CreateWindowExW(0, L"INOSStart", L"Start", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                               r.left, r.top, r.right - r.left, r.bottom - r.top,
                               g_main, nullptr, g_inst, nullptr);
  if (!g_startWin) return;
  makeEdit(g_startWin, L"", 20, 86, 400, 34, ID_START_SEARCH);
  HWND list = makeList(g_startWin, 20, 130, 400, 300, ID_START_LIST);
  for (auto* a : sichtbareApps())
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(std::wstring(a->symbol) + L"  " + a->titel).c_str());
  for (auto& it : g_desktop) if (it.istDatei)
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(it.symbol + L"  " + it.label).c_str());
  makeButton(g_startWin, L"Abmelden", 20, 478, 126, 42, ID_POWER_LOGOUT);
  makeButton(g_startWin, L"Neustart", 156, 478, 126, 42, ID_POWER_RESTART);
  makeButton(g_startWin, L"Aus", 292, 478, 128, 42, ID_POWER_OFF);
  SetWindowPos(g_startWin, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
  SetFocus(GetDlgItem(g_startWin, ID_START_SEARCH));
}
static void desktopControls() {
  if (g_startOffen) startMenuControls();
}
static void startMenuToggle() {
  g_startOffen = !g_startOffen;
  if (g_startWin && IsWindow(g_startWin)) DestroyWindow(g_startWin);
  g_startWin = nullptr;
  if (g_startOffen) { desktopRefreshItems(); startMenuControls(); }
  InvalidateRect(g_main, nullptr, FALSE);
}
static void startMenuFilter() {
  if (!g_startWin) return;
  std::wstring q = lowerW(trimW(ctrlText(g_startWin, ID_START_SEARCH)));
  HWND list = GetDlgItem(g_startWin, ID_START_LIST);
  if (!list) return;
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  for (auto* a : sichtbareApps()) {
    if (q.empty() || lowerW(a->titel).find(q) != std::wstring::npos)
      SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(std::wstring(a->symbol) + L"  " + a->titel).c_str());
  }
  for (auto& it : g_desktop) if (it.istDatei) {
    if (q.empty() || lowerW(it.label).find(q) != std::wstring::npos)
      SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(it.symbol + L"  " + it.label).c_str());
  }
}
static void startMenuOpenSelected() {
  if (!g_startWin) return;
  HWND list = GetDlgItem(g_startWin, ID_START_LIST);
  if (!list) return;
  int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
  if (sel < 0) return;
  wchar_t buf[256] = {0};
  SendMessageW(list, LB_GETTEXT, sel, (LPARAM)buf);
  std::wstring text = buf;
  for (int i = 0; i < (int)g_desktop.size(); i++) {
    if (g_desktop[i].istDatei && text.find(g_desktop[i].label) != std::wstring::npos) {
      startMenuToggle();
      desktopItemOeffnen(i);
      return;
    }
  }
  for (auto* a : sichtbareApps()) {
    if (text.find(a->titel) != std::wstring::npos) {
      std::string id = a->id;
      startMenuToggle();
      openApp(id);
      return;
    }
  }
}
static void paintMain(HWND h) {
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(h, &ps);
  RECT client; GetClientRect(h, &client);
  HDC mem = CreateCompatibleDC(dc);
  HBITMAP bmp = CreateCompatibleBitmap(dc, client.right, client.bottom);
  HGDIOBJ ob = SelectObject(mem, bmp);
  paintBackground(mem, client);
  COLORREF fg = textFarbe(), dim = dimFarbe();
  if (g_zustand == Zustand::Boot) {
    drawCenter(mem, client.right / 2, client.bottom / 2 - 110, L"808", g_fontHuge, fg);
    drawCenter(mem, client.right / 2, client.bottom / 2 - 34, L"I N - O S", g_fontBig, fg);
    DWORD elapsed = GetTickCount() - g_bootStart;
    int pct = (int)std::min<DWORD>(100, elapsed * 100 / 1100);
    RECT bar = {client.right / 2 - 150, client.bottom / 2 + 40, client.right / 2 + 150, client.bottom / 2 + 48};
    fillRound(mem, bar, 4, mixColor(panelFarbe(), fg, 0.25));
    RECT fill = bar; fill.right = bar.left + (bar.right - bar.left) * pct / 100;
    fillRound(mem, fill, 4, g_set.akzent);
    drawCenter(mem, client.right / 2, client.bottom / 2 + 64, L"IN-OS wird gestartet …", g_font, dim);
  } else if (g_zustand == Zustand::Setup) {
    RECT card = cardRect(client, 660, 600);
    fillRound(mem, card, 26, panelFarbe());
    strokeRound(mem, card, 26, mixColor(panelFarbe(), fg, 0.35), 1);
    drawCenter(mem, client.right / 2, card.top + 26, L"808 FORGE", g_fontBold, g_set.akzent);
    drawCenter(mem, client.right / 2, card.top + 54, L"IN-OS einrichten", g_fontBig, fg);
    RECT bar = {card.left + 44, card.top + 104, card.right - 44, card.top + 112};
    fillRound(mem, bar, 4, mixColor(panelFarbe(), fg, 0.22));
    RECT fill = bar;
    fill.right = bar.left + (bar.right - bar.left) * (g_setupSchritt + 1) / 6;
    fillRound(mem, fill, 4, g_set.akzent);
    drawCenter(mem, client.right / 2, card.top + 120,
               L"Schritt " + std::to_wstring(g_setupSchritt + 1) + L" von 6 · " + SETUP_TITEL[g_setupSchritt],
               g_font, dim);
    if (g_setupSchritt == 1)
      paintAvatar(mem, client.right / 2, card.top + 300, 42,
                  trimW(ctrlText(g_main, ID_SETUP_USER)).empty() ? g_entwurf.benutzer
                                                                 : ctrlText(g_main, ID_SETUP_USER));
  } else if (g_zustand == Zustand::Login) {
    RECT card = cardRect(client, 420, 470);
    fillRound(mem, card, 26, panelFarbe());
    strokeRound(mem, card, 26, mixColor(panelFarbe(), fg, 0.35), 1);
    paintAvatar(mem, client.right / 2, card.top + 104, 52, g_set.benutzer);
    drawCenter(mem, client.right / 2, card.top + 176, g_set.benutzer, g_fontBig, fg);
    drawCenter(mem, client.right / 2, card.top + 216,
               g_set.passwort.empty() ? L"Anmelden mit einem Klick" : L"Passwort eingeben und anmelden",
               g_font, dim);
    drawTextW2(mem, 44, client.bottom - 118, uhrText(), g_fontHuge, fg);
    drawTextW2(mem, 46, client.bottom - 52, datumText(true), g_font, dim);
  } else if (g_zustand == Zustand::PowerAnim) {
    // Eigene Shutdown-/Neustart-Animation (wie WebOS-Idee, eigenes Design)
    fillRectC(mem, client, RGB(4, 8, 18));
    DWORD elapsed = GetTickCount() - g_powerStart;
    double t = std::min(1.0, elapsed / 2200.0);
    std::wstring text = g_powerId == ID_POWER_OFF ? L"Wird heruntergefahren"
                      : g_powerId == ID_POWER_RESTART ? L"Wird neu gestartet"
                      : L"Wird abgemeldet";
    drawCenter(mem, client.right / 2, client.bottom / 2 - 120, L"808", g_fontHuge, g_set.akzent);
    drawCenter(mem, client.right / 2, client.bottom / 2 - 40, text, g_fontBig, RGB(245,250,255));
    // Drehende Punkte
    for (int i = 0; i < 8; i++) {
      double winkel = elapsed / 180.0 + i * 3.14159265 / 4;
      int px = client.right / 2 + (int)(std::cos(winkel) * 34);
      int py = client.bottom / 2 + 36 + (int)(std::sin(winkel) * 34);
      int r = 4 + (i % 3);
      RECT e = {px - r, py - r, px + r, py + r};
      HBRUSH b = CreateSolidBrush(mixColor(RGB(4,8,18), g_set.akzent, 0.35 + 0.08 * i));
      HPEN pen = CreatePen(PS_SOLID, 1, g_set.akzent);
      HGDIOBJ obb = SelectObject(mem, b), opp = SelectObject(mem, pen);
      Ellipse(mem, e.left, e.top, e.right, e.bottom);
      SelectObject(mem, obb); SelectObject(mem, opp);
      DeleteObject(b); DeleteObject(pen);
    }
    RECT bar = {client.right / 2 - 170, client.bottom / 2 + 110, client.right / 2 + 170, client.bottom / 2 + 118};
    fillRound(mem, bar, 4, RGB(30, 44, 70));
    RECT fill = bar; fill.right = bar.left + (int)((bar.right - bar.left) * t);
    fillRound(mem, fill, 4, g_set.akzent);
    drawCenter(mem, client.right / 2, client.bottom / 2 + 134,
               L"Bitte einen Moment warten …", g_font, RGB(168,182,200));
  } else if (g_zustand == Zustand::Aus) {
    drawCenter(mem, client.right / 2, client.bottom / 2 - 90, L"IN-OS ist heruntergefahren.", g_fontBig, fg);
    RECT e = {client.right / 2 - 46, client.bottom / 2 - 20, client.right / 2 + 46, client.bottom / 2 + 72};
    HBRUSH b = CreateSolidBrush(panelFarbe());
    HPEN pen = CreatePen(PS_SOLID, 2, g_set.akzent);
    HGDIOBJ obb = SelectObject(mem, b), opp = SelectObject(mem, pen);
    Ellipse(mem, e.left, e.top, e.right, e.bottom);
    SelectObject(mem, obb); SelectObject(mem, opp);
    DeleteObject(b); DeleteObject(pen);
    drawCenter(mem, client.right / 2, client.bottom / 2 + 2, L"⏻", g_fontHuge, g_set.akzent);
    drawCenter(mem, client.right / 2, client.bottom / 2 + 92, L"Zum Einschalten klicken", g_font, dim);
  } else if (g_zustand == Zustand::Desktop) {
    // Desktop-Icons (Apps + Dateien, frei verschiebbar)
    if (g_desktop.empty()) desktopRefreshItems();
    for (int i = 0; i < (int)g_desktop.size(); i++) {
      RECT r = desktopItemRect(g_desktop[i]);
      if (i == g_desktopSel) {
        fillRound(mem, r, 16, mixColor(panelFarbe(), g_set.akzent, 0.35));
        strokeRound(mem, r, 16, g_set.akzent, 2);
      }
      RECT icon = {r.left + 22, r.top + 8, r.right - 22, r.top + 60};
      fillRound(mem, icon, 16, g_desktop[i].farbe);
      drawCenter(mem, (r.left + r.right) / 2, r.top + 20, g_desktop[i].symbol, g_fontBig, RGB(255,255,255));
      RECT label = {r.left + 2, r.top + 64, r.right - 2, r.bottom};
      SetBkMode(mem, TRANSPARENT);
      SetTextColor(mem, fg);
      HGDIOBJ of = SelectObject(mem, g_font);
      DrawTextW(mem, g_desktop[i].label.c_str(), -1, &label, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
      SelectObject(mem, of);
    }
    // Taskleiste
    RECT tb = {10, client.bottom - TASKBAR_H + 6, client.right - 10, client.bottom - 8};
    fillRound(mem, tb, 18, panelFarbe());
    strokeRound(mem, tb, 18, mixColor(panelFarbe(), fg, 0.35), 1);
    RECT start = {tb.left + 10, tb.top + 6, tb.left + 74, tb.bottom - 6};
    fillRound(mem, start, 13, g_startOffen ? g_set.akzent : mixColor(panelFarbe(), g_set.akzent, 0.35));
    drawCenter(mem, (start.left + start.right) / 2, start.top + 7, L"808", g_fontBold, RGB(255,255,255));
    int x = tb.left + 92;
    for (auto& lauf : g_laufend) {
      if (!IsWindow(lauf.hwnd)) continue;
      RECT b = {x, tb.top + 6, x + 168, tb.bottom - 6};
      bool aktiv = g_focusApp == lauf.hwnd && IsWindowVisible(lauf.hwnd);
      fillRound(mem, b, 13, aktiv ? mixColor(panelFarbe(), g_set.akzent, 0.45)
                                  : mixColor(panelFarbe(), fg, 0.12));
      std::wstring t = lauf.titel;
      if (t.size() > 18) t = t.substr(0, 17) + L"…";
      drawCenter(mem, (b.left + b.right) / 2, b.top + 8, t, g_font, fg);
      x += 178;
      if (x > tb.right - 220) break;
    }
    // Lautstärke + Power + Uhr rechts
    RECT vol = {tb.right - 252, tb.top + 6, tb.right - 206, tb.bottom - 6};
    fillRound(mem, vol, 13, mixColor(panelFarbe(), fg, 0.12));
    drawCenter(mem, (vol.left + vol.right) / 2, vol.top + 7, L"🔊", g_font, fg);
    RECT power = {tb.right - 198, tb.top + 6, tb.right - 152, tb.bottom - 6};
    fillRound(mem, power, 13, mixColor(panelFarbe(), RGB(248,113,113), 0.30));
    drawCenter(mem, (power.left + power.right) / 2, power.top + 7, L"⏻", g_fontBold, RGB(255,255,255));
    drawTextW2(mem, tb.right - 140, tb.top + 4, uhrText(), g_fontBold, fg);
    drawTextW2(mem, tb.right - 140, tb.top + 26, datumText(false), g_font, dim);
    // Benachrichtigungen unten rechts über der Taskleiste
    int toastY = client.bottom - TASKBAR_H - 16;
    for (int i = (int)g_toasts.size() - 1; i >= 0; i--) {
      RECT tr = {client.right - 372, toastY - 86, client.right - 16, toastY};
      fillRound(mem, tr, 16, panelFarbe());
      strokeRound(mem, tr, 16, g_set.akzent, 1);
      drawTextW2(mem, tr.left + 16, tr.top + 10, g_toasts[i].titel, g_fontBold, fg);
      RECT tt = {tr.left + 16, tr.top + 36, tr.right - 16, tr.bottom - 8};
      SetBkMode(mem, TRANSPARENT); SetTextColor(mem, dim);
      HGDIOBJ of2 = SelectObject(mem, g_font);
      DrawTextW(mem, g_toasts[i].text.c_str(), -1, &tt, DT_WORDBREAK | DT_NOPREFIX);
      SelectObject(mem, of2);
      toastY -= 96;
    }
  }
  BitBlt(dc, 0, 0, client.right, client.bottom, mem, 0, 0, SRCCOPY);
  SelectObject(mem, ob);
  DeleteObject(bmp);
  DeleteDC(mem);
  EndPaint(h, &ps);
}
static void powerAktion(int id) {
  // Erst Animation, dann Zielzustand (Timer in MainProc schaltet um).
  // So geht Herunterfahren/Neustart/Abmelden immer sichtbar und sauber.
  closeAllApps();
  g_startOffen = false;
  clearChildren(g_main);
  g_startWin = nullptr;
  g_focusApp = nullptr;
  g_powerId = id;
  g_powerStart = GetTickCount();
  g_zustand = Zustand::PowerAnim;
  InvalidateRect(g_main, nullptr, TRUE);
}
static LRESULT CALLBACK MainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CREATE:
      SetTimer(h, 1, 250, nullptr);
      return 0;
    case WM_TIMER: {
      // Benachrichtigungen ablaufen lassen
      size_t toastVorher = g_toasts.size();
      DWORD jetztTick = GetTickCount();
      g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(),
                     [&](const NotizToast& t) { return jetztTick > t.bis; }),
                     g_toasts.end());
      if (g_toasts.size() != toastVorher) InvalidateRect(h, nullptr, FALSE);
      if (g_zustand == Zustand::PowerAnim) {
        InvalidateRect(h, nullptr, FALSE);
        if (GetTickCount() - g_powerStart > 2300) {
          if (g_powerId == ID_POWER_OFF) setZustand(Zustand::Aus);
          else if (g_powerId == ID_POWER_RESTART) {
            g_bootStart = GetTickCount();
            setZustand(Zustand::Boot);
          } else {
            g_loginFehler.clear();
            setZustand(Zustand::Login);
          }
        }
        return 0;
      }
      if (g_zustand == Zustand::Boot) {
        InvalidateRect(h, nullptr, FALSE);
        if (GetTickCount() - g_bootStart > 1150) {
          if (g_set.setupFertig) setZustand(Zustand::Login);
          else setupStart();
        }
      } else {
        // Geschlossene App-Fenster aus der Taskleiste entfernen
        size_t vorher = g_laufend.size();
        g_laufend.erase(std::remove_if(g_laufend.begin(), g_laufend.end(),
                        [](const Laufend& x) { return !IsWindow(x.hwnd); }),
                        g_laufend.end());
        if (g_zustand == Zustand::Desktop || g_zustand == Zustand::Login ||
            g_laufend.size() != vorher)
          InvalidateRect(h, nullptr, FALSE);
      }
      return 0;
    }
    case WM_PAINT: paintMain(h); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
      if (g_zustand == Zustand::Setup || g_zustand == Zustand::Login) {
        clearChildren(h);
        if (g_zustand == Zustand::Setup) setupControls();
        else loginControls();
      } else if (g_zustand == Zustand::Desktop) {
        desktopRefreshItems();
        if (g_startWin && IsWindow(g_startWin)) {
          RECT client; GetClientRect(h, &client);
          RECT r = startRect(client);
          MoveWindow(g_startWin, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
          SetWindowPos(g_startWin, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        }
      }
      InvalidateRect(h, nullptr, TRUE);
      return 0;
    case WM_DRAWITEM: paintOwnerButton((LPDRAWITEMSTRUCT)l); return TRUE;
    case WM_CTLCOLOREDIT: return ctlColor((HDC)w, true);
    case WM_CTLCOLORLISTBOX: return ctlColor((HDC)w, true);
    case WM_CTLCOLORSTATIC: {
      // Labels auf Karten: Panel-Farbe, sonst transparent über Desktop
      HDC dc = (HDC)w;
      SetBkMode(dc, TRANSPARENT);
      bool aufKarte = g_zustand == Zustand::Setup || g_zustand == Zustand::Login;
      SetTextColor(dc, aufKarte ? (g_set.hell ? RGB(15,30,50) : RGB(235,244,255)) : textFarbe());
      static HBRUSH bPanelHell = CreateSolidBrush(RGB(240,246,255));
      static HBRUSH bPanelDunkel = CreateSolidBrush(RGB(22,36,62));
      if (aufKarte) return (LRESULT)(g_set.hell ? bPanelHell : bPanelDunkel);
      return (LRESULT)GetStockObject(NULL_BRUSH);
    }
    case WM_CTLCOLORBTN: return ctlColor((HDC)w, false);
    case WM_COMMAND: {
      int id = LOWORD(w), code = HIWORD(w);
      if (id == ID_SETUP_NEXT) setupWeiter();
      else if (id == ID_SETUP_BACK) {
        setupSammeln();
        if (g_setupSchritt > 0) { g_setupSchritt--; g_setupFehler.clear(); setZustand(Zustand::Setup); }
      } else if (id == ID_LOGIN_BTN) anmelden();
      else if (id == ID_POWER_LOGOUT || id == ID_POWER_RESTART || id == ID_POWER_OFF)
        powerAktion(id);
      else if (id == ID_START_SEARCH && code == EN_CHANGE) startMenuFilter();
      else if (id == ID_START_LIST && code == LBN_DBLCLK) startMenuOpenSelected();
      else if ((id == ID_SETUP_BG || id == ID_SETUP_AKZENT || id == ID_SETUP_HELL) &&
               g_zustand == Zustand::Setup && g_setupSchritt == 3 &&
               (code == CBN_SELCHANGE || code == BN_CLICKED)) {
        setupSammeln();
        InvalidateRect(h, nullptr, FALSE);
      }
      return 0;
    }
    case WM_LBUTTONDOWN: {
      int x = (short)LOWORD(l), y = (short)HIWORD(l);
      RECT client; GetClientRect(h, &client);
      if (g_zustand == Zustand::Aus) {
        RECT e = {client.right / 2 - 46, client.bottom / 2 - 20,
                  client.right / 2 + 46, client.bottom / 2 + 72};
        POINT pt = {x, y};
        if (PtInRect(&e, pt)) { g_bootStart = GetTickCount(); setZustand(Zustand::Boot); }
        return 0;
      }
      if (g_zustand != Zustand::Desktop) return 0;
      SetFocus(h);
      POINT pt = {x, y};
      // Taskleiste
      RECT tb = {10, client.bottom - TASKBAR_H + 6, client.right - 10, client.bottom - 8};
      if (y >= tb.top && y <= tb.bottom) {
        RECT start = {tb.left + 10, tb.top + 6, tb.left + 74, tb.bottom - 6};
        if (PtInRect(&start, pt)) { startMenuToggle(); return 0; }
        RECT vol = {tb.right - 252, tb.top + 6, tb.right - 206, tb.bottom - 6};
        if (PtInRect(&vol, pt)) { openApp("einstellungen"); return 0; }
        RECT power = {tb.right - 198, tb.top + 6, tb.right - 152, tb.bottom - 6};
        if (PtInRect(&power, pt)) {
          HMENU menu = CreatePopupMenu();
          AppendMenuW(menu, MF_STRING, ID_POWER_LOGOUT, L"Abmelden");
          AppendMenuW(menu, MF_STRING, ID_POWER_RESTART, L"Neustart");
          AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
          AppendMenuW(menu, MF_STRING, ID_POWER_OFF, L"Herunterfahren");
          POINT sp = {power.left, power.top};
          ClientToScreen(h, &sp);
          int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_BOTTOMALIGN,
                                   sp.x, sp.y, 0, h, nullptr);
          DestroyMenu(menu);
          if (cmd) powerAktion(cmd);
          return 0;
        }
        RECT clock = {tb.right - 144, tb.top, tb.right - 6, tb.bottom};
        if (PtInRect(&clock, pt)) { openApp("uhr"); return 0; }
        int bx = tb.left + 92;
        for (auto& lauf : g_laufend) {
          if (!IsWindow(lauf.hwnd)) continue;
          RECT b = {bx, tb.top + 6, bx + 168, tb.bottom - 6};
          if (PtInRect(&b, pt)) {
            if (!IsWindowVisible(lauf.hwnd)) {
              ShowWindow(lauf.hwnd, SW_SHOW);
              bringAppToFront(lauf.hwnd);
            } else if (g_focusApp == lauf.hwnd) {
              ShowWindow(lauf.hwnd, SW_HIDE); // minimieren ins eigene System
              g_focusApp = nullptr;
            } else bringAppToFront(lauf.hwnd);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
          }
          bx += 178;
          if (bx > tb.right - 480) break;
        }
        return 0;
      }
      if (g_startOffen) { startMenuToggle(); return 0; }
      int idx = desktopItemAt(x, y);
      DWORD jetzt = GetTickCount();
      bool doppel = idx >= 0 && idx == g_lastClickIdx &&
                    jetzt - g_lastClickTick < 450 &&
                    std::abs(x - g_lastClickPos.x) < 8 && std::abs(y - g_lastClickPos.y) < 8;
      g_lastClickTick = jetzt; g_lastClickPos = pt; g_lastClickIdx = idx;
      if (doppel) { g_lastDoppelTick = jetzt; g_lastDoppelIdx = idx; desktopItemOeffnen(idx); return 0; }
      if (idx >= 0) {
        g_desktopSel = idx;
        g_dragAktiv = true; g_dragBewegt = false; g_dragIdx = idx;
        g_dragStart = pt;
        g_dragOffset = {x - g_desktop[idx].x, y - g_desktop[idx].y};
        SetCapture(h);
      } else {
        g_desktopSel = -1;
      }
      InvalidateRect(h, nullptr, FALSE);
      return 0;
    }
    case WM_MOUSEMOVE: {
      if (g_dragAktiv && g_dragIdx >= 0 && g_dragIdx < (int)g_desktop.size() &&
          (w & MK_LBUTTON)) {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        if (std::abs(x - g_dragStart.x) > 4 || std::abs(y - g_dragStart.y) > 4)
          g_dragBewegt = true;
        if (g_dragBewegt) {
          RECT client; GetClientRect(h, &client);
          g_desktop[g_dragIdx].x = std::max(4, std::min(x - g_dragOffset.x,
                                            std::max(4, (int)client.right - 100)));
          g_desktop[g_dragIdx].y = std::max(4, std::min(y - g_dragOffset.y,
                                            std::max(4, (int)client.bottom - TASKBAR_H - 104)));
          InvalidateRect(h, nullptr, FALSE);
        }
      }
      return 0;
    }
    case WM_LBUTTONUP: {
      if (g_dragAktiv) {
        if (g_dragBewegt) desktopPositionenSpeichern();
        g_dragAktiv = false; g_dragIdx = -1;
        ReleaseCapture();
        InvalidateRect(h, nullptr, FALSE);
      }
      return 0;
    }
    case WM_LBUTTONDBLCLK: {
      if (g_zustand != Zustand::Desktop || g_startOffen) return 0;
      int idx = desktopItemAt((short)LOWORD(l), (short)HIWORD(l));
      if (idx >= 0 && idx == g_lastDoppelIdx &&
          GetTickCount() - g_lastDoppelTick < 600) return 0; // schon manuell geöffnet
      if (idx >= 0) { g_desktopSel = idx; desktopItemOeffnen(idx); }
      return 0;
    }
    case WM_RBUTTONDOWN: {
      if (g_zustand != Zustand::Desktop) return 0;
      int x = (short)LOWORD(l), y = (short)HIWORD(l);
      int idx = desktopItemAt(x, y);
      if (idx >= 0) g_desktopSel = idx;
      InvalidateRect(h, nullptr, FALSE);
      HMENU menu = CreatePopupMenu();
      if (idx >= 0) {
        AppendMenuW(menu, MF_STRING, 1, L"Öffnen");
        if (g_desktop[idx].istDatei) {
          AppendMenuW(menu, MF_STRING, 10, L"Umbenennen");
          AppendMenuW(menu, MF_STRING, 11, L"Löschen");
          AppendMenuW(menu, MF_STRING, 12, L"Pfad kopieren");
        }
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
      }
      AppendMenuW(menu, MF_STRING, 20, L"Neue Textdatei auf dem Desktop");
      AppendMenuW(menu, MF_STRING, 21, L"Neuer Ordner auf dem Desktop");
      AppendMenuW(menu, MF_STRING, 2, L"Desktop aktualisieren");
      AppendMenuW(menu, MF_STRING, 3, L"Einstellungen");
      AppendMenuW(menu, MF_STRING, 4, L"IN-Store öffnen");
      AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
      AppendMenuW(menu, MF_STRING, 5, L"Über IN-OS");
      POINT pt = {x, y};
      ClientToScreen(h, &pt);
      int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN, pt.x, pt.y, 0, h, nullptr);
      DestroyMenu(menu);
      if (cmd == 1 && idx >= 0) desktopItemOeffnen(idx);
      else if (cmd == 10 && idx >= 0) {
        std::wstring name = g_desktop[idx].label;
        if (promptText(h, L"Umbenennen", L"Neuer Name:", name) && desktopNameOk(name)) {
          std::wstring ziel = desktopDir() + L"\\" + trimW(name);
          if (MoveFileW(g_desktop[idx].pfad.c_str(), ziel.c_str())) {
            desktopRefreshItems(); desktopPositionenSpeichern();
          } else MessageBoxW(h, L"Umbenennen ging nicht (Name schon vergeben?).",
                             L"Desktop", MB_OK | MB_ICONWARNING);
        } else if (!trimW(name).empty())
          MessageBoxW(h, L"Dieser Name geht nicht (keine Zeichen wie \\ / : * ?).",
                      L"Desktop", MB_OK | MB_ICONWARNING);
      } else if (cmd == 11 && idx >= 0) {
        if (MessageBoxW(h, (L"Wirklich löschen?\n" + g_desktop[idx].pfad).c_str(),
                        L"Löschen", MB_YESNO | MB_ICONWARNING) == IDYES) {
          if (g_desktop[idx].istOrdner) RemoveDirectoryW(g_desktop[idx].pfad.c_str());
          else DeleteFileW(g_desktop[idx].pfad.c_str());
          desktopRefreshItems(); desktopPositionenSpeichern();
        }
      } else if (cmd == 12 && idx >= 0) {
        if (OpenClipboard(h)) {
          EmptyClipboard();
          std::wstring pfad = g_desktop[idx].pfad;
          HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (pfad.size() + 1) * sizeof(wchar_t));
          if (mem) {
            wchar_t* ziel = (wchar_t*)GlobalLock(mem);
            wcscpy(ziel, pfad.c_str());
            GlobalUnlock(mem);
            SetClipboardData(CF_UNICODETEXT, mem);
          }
          CloseClipboard();
          notify(L"Pfad kopiert 📋", g_desktop[idx].label);
        }
      } else if (cmd == 20 || cmd == 21) {
        std::wstring name = cmd == 20 ? L"Neue Datei.txt" : L"Neuer Ordner";
        if (promptText(h, cmd == 20 ? L"Neue Textdatei" : L"Neuer Ordner",
                       cmd == 20 ? L"Dateiname:" : L"Ordnername:", name) &&
            desktopNameOk(name)) {
          name = trimW(name);
          if (cmd == 20 && lowerW(name).find(L".txt") == std::wstring::npos) name += L".txt";
          std::wstring pfad = desktopDir() + L"\\" + name;
          bool ok = cmd == 20 ? writeFileUtf8(pfad, L"")
                              : CreateDirectoryW(pfad.c_str(), nullptr) != FALSE;
          if (ok) { desktopRefreshItems(); notify(L"Desktop", name + L" erstellt."); }
          else MessageBoxW(h, L"Erstellen ging nicht (Name schon vergeben?).",
                           L"Desktop", MB_OK | MB_ICONWARNING);
        }
      }
      else if (cmd == 2) { desktopRefreshItems(); InvalidateRect(h, nullptr, TRUE); }
      else if (cmd == 3) openApp("einstellungen");
      else if (cmd == 4) openApp("store");
      else if (cmd == 5)
        MessageBoxW(h, (L"IN-OS " + utf8ToWide(INOS_VERSION) + L" von 808 FORGE (Informer808).\n"
                       L"Nativ in C++/Win32 mit eigenem Fenstersystem – Desktop, "
                       L"Taskleiste, Startmenü und Fenster sind von IN-OS selbst gebaut.\n"
                       L"Alles läuft lokal auf deinem PC.").c_str(),
                    L"Über IN-OS", MB_OK | MB_ICONINFORMATION);
      InvalidateRect(h, nullptr, FALSE);
      return 0;
    }
    case WM_KEYDOWN: {
      if (g_zustand == Zustand::Desktop) {
        if (w == VK_RETURN && g_desktopSel >= 0 && g_desktopSel < (int)g_desktop.size())
          desktopItemOeffnen(g_desktopSel);
        else if (w == VK_DOWN) g_desktopSel = std::min((int)g_desktop.size() - 1, g_desktopSel + 1);
        else if (w == VK_UP) g_desktopSel = std::max(0, g_desktopSel - 1);
        else if (w == VK_DELETE && g_desktopSel >= 0 &&
                 g_desktopSel < (int)g_desktop.size() && g_desktop[g_desktopSel].istDatei) {
          int idx = g_desktopSel;
          if (MessageBoxW(h, (L"Wirklich löschen?\n" + g_desktop[idx].pfad).c_str(),
                          L"Löschen", MB_YESNO | MB_ICONWARNING) == IDYES) {
            if (g_desktop[idx].istOrdner) RemoveDirectoryW(g_desktop[idx].pfad.c_str());
            else DeleteFileW(g_desktop[idx].pfad.c_str());
            desktopRefreshItems(); desktopPositionenSpeichern();
          }
        }
        else if (w == VK_F5) desktopRefreshItems();
        else if (w == VK_ESCAPE && g_startOffen) startMenuToggle();
        InvalidateRect(h, nullptr, FALSE);
      } else if (w == VK_RETURN) {
        if (g_zustand == Zustand::Setup) setupWeiter();
        else if (g_zustand == Zustand::Login) anmelden();
      }
      return 0;
    }
    case WM_APP + 10: { // Update-Ergebnis aus dem Thread
      struct UpdateInfoFwd;
      // Behandlung in update.cpp-Teil unten über globale Daten
      extern void updateErgebnisVerarbeiten(HWND, LPARAM);
      updateErgebnisVerarbeiten(h, l);
      return 0;
    }
    case WM_CLOSE:
      // IN-OS-Fenster schließen = herunterfahren-Ansicht, nicht Prozess killen
      if (g_zustand == Zustand::Desktop || g_zustand == Zustand::Login) {
        powerAktion(ID_POWER_OFF);
        return 0;
      }
      if (g_zustand == Zustand::PowerAnim || g_zustand == Zustand::Aus)
        return 0;
      DestroyWindow(h);
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(h, m, w, l);
}

// ---------------- App-Fenster (native Fenster) ----------------
struct AppState {
  std::string id;
  std::wstring path;      // aktueller Ordner / Datei / exe
  std::wstring text;      // Anzeige-Text / Ausdruck / Ziel
  std::vector<std::wstring> items;
  std::vector<POINT> punkte;
  std::vector<RECT> hindernisse;
  int a = 0, b = 0, c = 0, d = 0;
  bool flag = false;
  COLORREF farbe = RGB(30, 30, 30);
  HBITMAP bmp = nullptr;
  POINT last = {0, 0};
  bool drawing = false;
  DWORD startTick = 0;
  int stretchId = -1;
  int stretchTop = 0;
  HWND eingebettet = nullptr; // fremdes GUI-Fenster in IN-OS eingebettet
  DWORD eingebettetPid = 0;
  bool eingebettetEigen = false; // BlockWelt: beim Schliessen mit zerstoeren
  std::wstring titel;
  bool minimiert = false;
  bool maximiert = false;
  RECT restoreRect = {0,0,0,0};
  int dragMode = 0; // 1=ziehen, 2=Groesse aendern
  POINT dragStart = {0,0};
  RECT winStart = {0,0,0,0};
  std::vector<IWebBrowser2*> browserTabs;
  std::vector<HWND> browserHosts;
  std::vector<std::wstring> browserUrls;
  int browserAktiv = -1;
  int updateProzent = 0;
  std::wstring updateStatus;
};
static int g_appVersatz = 0;
static void buildDateien(HWND, AppState*);
static void buildEditor(HWND, AppState*);
static void buildBrowser(HWND, AppState*);
static void buildMail(HWND, AppState*);
static void buildStore(HWND, AppState*);
static void buildCode(HWND, AppState*);
static void buildKi(HWND, AppState*);
static void buildTerminal(HWND, AppState*);
static void buildRechner(HWND, AppState*);
static void buildZeichnen(HWND, AppState*);
static void buildMusik(HWND, AppState*);
static void buildUhr(HWND, AppState*);
static void buildWindows(HWND, AppState*);
static void buildEinstellungen(HWND, AppState*);
static void buildSnake(HWND, AppState*);
static void buildRennen(HWND, AppState*);
static void buildZahlen(HWND, AppState*);
static void buildNotizen(HWND, AppState*);
static void buildPasswort(HWND, AppState*);
static void buildTaskmanager(HWND, AppState*);
static void buildZwischenablage(HWND, AppState*);
static void appCommand(HWND, AppState*, int, int);
static void appTimer(HWND, AppState*);
static void appPaint(HWND, AppState*, HDC, RECT);
static void appMouse(HWND, AppState*, int, int, bool, bool);
static void appKey(HWND, AppState*, WPARAM);

static void bringAppToFront(HWND win) {
  if (!win || !IsWindow(win)) return;
  if (!IsWindowVisible(win)) ShowWindow(win, SW_SHOW);
  SetWindowPos(win, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  g_focusApp = win;
  for (auto& lauf : g_laufend)
    if (IsWindow(lauf.hwnd)) InvalidateRect(lauf.hwnd, nullptr, FALSE);
  if (g_startWin && IsWindow(g_startWin))
    SetWindowPos(g_startWin, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
  desktopRefresh();
}
static BOOL CALLBACK shiftChildProc(HWND child, LPARAM param) {
  if (GetParent(child) != (HWND)param) return TRUE; // nur direkte Kinder
  RECT r;
  GetWindowRect(child, &r);
  POINT pt = {r.left, r.top};
  ScreenToClient(GetParent(child), &pt);
  SetWindowPos(child, nullptr, pt.x, pt.y + TITLE_H, 0, 0,
               SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  return TRUE;
}
static void shiftControlsUnderTitle(HWND win, AppState* st) {
  EnumChildWindows(win, shiftChildProc, (LPARAM)win);
  if (st && st->stretchId > 0) st->stretchTop += TITLE_H;
}
static void appMaxToggle(HWND h, AppState* st) {
  if (!st) return;
  RECT client; GetClientRect(g_main, &client);
  if (!st->maximiert) {
    GetWindowRect(h, &st->restoreRect);
    POINT pt = {st->restoreRect.left, st->restoreRect.top};
    ScreenToClient(g_main, &pt);
    st->restoreRect.right -= st->restoreRect.left - pt.x;
    st->restoreRect.bottom -= st->restoreRect.top - pt.y;
    st->restoreRect.left = pt.x; st->restoreRect.top = pt.y;
    MoveWindow(h, 0, 0, client.right, std::max(200, (int)client.bottom - TASKBAR_H), TRUE);
    st->maximiert = true;
  } else {
    RECT r = st->restoreRect;
    if (r.right - r.left < 300) r = {80, 60, 980, 680};
    MoveWindow(h, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
    st->maximiert = false;
  }
  bringAppToFront(h);
  InvalidateRect(h, nullptr, TRUE);
}
static HWND createAppWindow(const std::string& id, const std::wstring& titel,
                            int w, int h, AppState* state) {
  g_appVersatz = (g_appVersatz + 36) % 220;
  RECT client; GetClientRect(g_main, &client);
  int desktopH = std::max(240, (int)client.bottom - TASKBAR_H);
  w = std::min(w, std::max(360, (int)client.right - 24));
  h = std::min(h + TITLE_H, std::max(300, desktopH - 16));
  int x = std::max(8, ((int)client.right - w) / 2 + g_appVersatz - 110);
  int y = std::max(8, (desktopH - h) / 2 + g_appVersatz / 2 - 40);
  x = std::min(x, std::max(8, (int)client.right - w - 8));
  y = std::min(y, std::max(8, desktopH - h - 8));
  if (state) state->titel = titel;
  // Eigenes IN-OS-Fenster: Kindfenster im Hauptfenster, eigene
  // Titelleiste (AppProc malt sie), kein Windows-Overlapped-Fenster.
  HWND win = CreateWindowExW(0, L"INOSApp", titel.c_str(),
                             WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                             x, y, w, h, g_main, nullptr, g_inst, state);
  if (!win) { delete state; return nullptr; }
  g_laufend.push_back({win, id, titel});
  bringAppToFront(win);
  UpdateWindow(win);
  return win;
}
static void openApp(const std::string& id) {
  const AppDef* def = appDef(id);
  if (!def) return;
  if (def->store && !g_set.installiert.count(id)) {
    MessageBoxW(g_main, L"Diese App ist noch nicht installiert.\n"
                        L"Installiere sie zuerst im IN-Store.",
                def->titel, MB_OK | MB_ICONINFORMATION);
    openApp("store");
    return;
  }
  for (auto& lauf : g_laufend) {
    if (lauf.appId == id && IsWindow(lauf.hwnd)) {
      bringAppToFront(lauf.hwnd);
      return;
    }
  }
  if (id == "blockwelt") {
    AppState* bst = new AppState();
    bst->id = id;
    HWND frame = createAppWindow(id, def->titel, 1024, 680, bst);
    if (!frame) return;
    HWND win = BlockWeltOpen(frame, wideToAnsi(g_datenDir));
    if (win) {
      SetParent(win, frame);
      LONG style = GetWindowLongW(win, GWL_STYLE);
      SetWindowLongW(win, GWL_STYLE,
                     (style & ~(WS_OVERLAPPEDWINDOW | WS_POPUP)) |
                     WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS);
      RECT fr; GetClientRect(frame, &fr);
      MoveWindow(win, 0, TITLE_H, fr.right, std::max(120, (int)fr.bottom - TITLE_H), TRUE);
      bst->eingebettet = win;
      bst->eingebettetEigen = true;
      bringAppToFront(frame);
      SetFocus(win);
    }
    return;
  }
  AppState* st = new AppState();
  st->id = id;
  int w = 900, h = 620;
  if (id == "rechner") { w = 380; h = 560; }
  else if (id == "zahlen" || id == "passwort" || id == "musik" || id == "uhr") { w = 520; h = 520; }
  else if (id == "snake" || id == "rennen") { w = 640; h = 640; }
  HWND win = createAppWindow(id, def->titel, w, h, st);
  if (!win) return;
  if (id == "dateien") buildDateien(win, st);
  else if (id == "editor") buildEditor(win, st);
  else if (id == "browser") buildBrowser(win, st);
  else if (id == "mail") buildMail(win, st);
  else if (id == "store") buildStore(win, st);
  else if (id == "code") buildCode(win, st);
  else if (id == "ki") buildKi(win, st);
  else if (id == "terminal") buildTerminal(win, st);
  else if (id == "rechner") buildRechner(win, st);
  else if (id == "zeichnen") buildZeichnen(win, st);
  else if (id == "musik") buildMusik(win, st);
  else if (id == "uhr") buildUhr(win, st);
  else if (id == "windows") buildWindows(win, st);
  else if (id == "einstellungen") buildEinstellungen(win, st);
  else if (id == "snake") buildSnake(win, st);
  else if (id == "rennen") buildRennen(win, st);
  else if (id == "zahlen") buildZahlen(win, st);
  else if (id == "notizen") buildNotizen(win, st);
  else if (id == "passwort") buildPasswort(win, st);
  else if (id == "taskmanager") buildTaskmanager(win, st);
  else if (id == "zwischenablage") buildZwischenablage(win, st);
  shiftControlsUnderTitle(win, st);
  InvalidateRect(win, nullptr, TRUE);
}
static void openEditorFile(const std::wstring& path) {
  for (auto& lauf : g_laufend) {
    if (lauf.appId == "editor" && IsWindow(lauf.hwnd)) {
      AppState* st = (AppState*)GetWindowLongPtrW(lauf.hwnd, GWLP_USERDATA);
      if (st) {
        st->path = path;
        std::wstring inhalt;
        readFileUtf8(path, inhalt);
        setCtrlText(lauf.hwnd, ID_APP_BASE + 2, inhalt);
        setCtrlText(lauf.hwnd, ID_APP_BASE + 1, path);
      }
      bringAppToFront(lauf.hwnd);
      return;
    }
  }
  AppState* st = new AppState();
  st->id = "editor";
  st->path = path;
  HWND win = createAppWindow("editor", L"Editor", 900, 620, st);
  if (win) { buildEditor(win, st); shiftControlsUnderTitle(win, st); }
}
static void closeAllApps() {
  std::vector<HWND> wins;
  for (auto& lauf : g_laufend) if (IsWindow(lauf.hwnd)) wins.push_back(lauf.hwnd);
  g_laufend.clear();
  for (HWND win : wins) DestroyWindow(win);
}
static void paintTitleBar(HWND h, AppState* st, HDC dc, RECT r) {
  bool aktiv = g_focusApp == h;
  COLORREF bar = aktiv ? mixColor(panelFarbe(), g_set.akzent, 0.38) : panelFarbe();
  RECT tb = {0, 0, r.right, TITLE_H};
  fillRectC(dc, tb, bar);
  fillRectC(dc, {0, TITLE_H - 1, r.right, TITLE_H}, mixColor(bar, g_set.akzent, 0.5));
  const AppDef* def = st ? appDef(st->id) : nullptr;
  if (def) {
    RECT icon = {10, 7, 38, 35};
    fillRound(dc, icon, 8, def->farbe);
    drawCenter(dc, 24, 11, def->symbol, g_font, RGB(255,255,255));
  }
  std::wstring titel = st && !st->titel.empty() ? st->titel : L"IN-OS";
  drawTextW2(dc, 48, 11, titel, g_fontBold,
             g_set.hell ? RGB(15,30,50) : RGB(245,250,255));
  const wchar_t* symbole[3] = {L"—", L"▢", L"✕"};
  for (int i = 0; i < 3; i++) {
    RECT b = {r.right - 46 * (3 - i), 0, r.right - 46 * (2 - i), TITLE_H};
    if (i == 2) fillRectC(dc, b, RGB(190, 40, 50));
    drawCenter(dc, (b.left + b.right) / 2, 10,
               (i == 1 && st && st->maximiert) ? L"❐" : symbole[i],
               g_fontBold, RGB(255,255,255));
  }
  // Resize-Griff unten rechts
  for (int i = 0; i < 3; i++) {
    int o = 5 + i * 5;
    HPEN pen = CreatePen(PS_SOLID, 2, mixColor(bar, g_set.akzent, 0.7));
    HGDIOBJ op = SelectObject(dc, pen);
    MoveToEx(dc, r.right - o, r.bottom - 3, nullptr);
    LineTo(dc, r.right - 3, r.bottom - o);
    SelectObject(dc, op);
    DeleteObject(pen);
  }
  // Fensterrahmen
  strokeRound(dc, {0, 0, r.right, r.bottom}, 2,
              aktiv ? g_set.akzent : mixColor(panelFarbe(), textFarbe(), 0.3), aktiv ? 2 : 1);
}
static LRESULT CALLBACK AppProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  AppState* st = (AppState*)GetWindowLongPtrW(h, GWLP_USERDATA);
  switch (m) {
    case WM_CREATE: {
      CREATESTRUCTW* cs = (CREATESTRUCTW*)l;
      st = (AppState*)cs->lpCreateParams;
      SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)st);
      SetTimer(h, 1, 50, nullptr);
      return 0;
    }
    case WM_TIMER:
      if (st) appTimer(h, st);
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(h, &ps);
      RECT r; GetClientRect(h, &r);
      fillRectC(dc, r, g_set.hell ? RGB(232,240,250) : RGB(22,36,62));
      if (st) {
        RECT cr = {0, 0, r.right, std::max(0, (int)r.bottom - TITLE_H)};
        HRGN clip = CreateRectRgn(0, TITLE_H, r.right, r.bottom);
        SelectClipRgn(dc, clip);
        SetViewportOrgEx(dc, 0, TITLE_H, nullptr);
        appPaint(h, st, dc, cr);
        SetViewportOrgEx(dc, 0, 0, nullptr);
        SelectClipRgn(dc, nullptr);
        DeleteObject(clip);
        paintTitleBar(h, st, dc, r);
      }
      EndPaint(h, &ps);
      return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
      if (st && st->stretchId > 0) {
        HWND c = GetDlgItem(h, st->stretchId);
        if (c) MoveWindow(c, 14, st->stretchTop, LOWORD(l) - 28,
                          std::max(60, (int)HIWORD(l) - st->stretchTop - 14), TRUE);
      }
      if (st && st->eingebettet && IsWindow(st->eingebettet)) {
        RECT r; GetClientRect(h, &r);
        int top = st->id == "blockwelt" ? TITLE_H : 118 + TITLE_H;
        MoveWindow(st->eingebettet, 0, top, (int)r.right,
                   std::max(80, (int)r.bottom - top), TRUE);
      }
      if (st && st->id == "browser") {
        RECT r; GetClientRect(h, &r);
        for (HWND host : st->browserHosts)
          if (host && IsWindow(host))
            MoveWindow(host, 0, 132 + TITLE_H, (int)r.right,
                       std::max(80, (int)r.bottom - 132 - TITLE_H), TRUE);
      }
      InvalidateRect(h, nullptr, FALSE);
      return 0;
    case WM_COMMAND:
      if (st) appCommand(h, st, LOWORD(w), HIWORD(w));
      return 0;
    case WM_DRAWITEM: paintOwnerButton((LPDRAWITEMSTRUCT)l); return TRUE;
    case WM_CTLCOLOREDIT: return ctlColor((HDC)w, true);
    case WM_CTLCOLORLISTBOX: return ctlColor((HDC)w, true);
    case WM_CTLCOLORSTATIC: {
      HDC dc = (HDC)w;
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, g_set.hell ? RGB(15,30,50) : RGB(235,244,255));
      static HBRUSH bHell = CreateSolidBrush(RGB(232,240,250));
      static HBRUSH bDunkel = CreateSolidBrush(RGB(22,36,62));
      return (LRESULT)(g_set.hell ? bHell : bDunkel);
    }
    case WM_CTLCOLORBTN: return ctlColor((HDC)w, false);
    case WM_PARENTNOTIFY:
      if (LOWORD(w) == WM_LBUTTONDOWN || LOWORD(w) == WM_RBUTTONDOWN)
        bringAppToFront(h);
      return 0;
    case WM_SETFOCUS:
      g_focusApp = h;
      InvalidateRect(h, nullptr, FALSE);
      desktopRefresh();
      return 0;
    case WM_LBUTTONDBLCLK: {
      int x = (short)LOWORD(l), y = (short)HIWORD(l);
      RECT r; GetClientRect(h, &r);
      if (y < TITLE_H && x < r.right - 138) { appMaxToggle(h, st); return 0; }
      return 0;
    }
    case WM_LBUTTONDOWN: {
      bringAppToFront(h);
      int x = (short)LOWORD(l), y = (short)HIWORD(l);
      RECT r; GetClientRect(h, &r);
      if (st && y < TITLE_H) {
        if (x >= r.right - 46) { DestroyWindow(h); return 0; }
        if (x >= r.right - 92) { appMaxToggle(h, st); return 0; }
        if (x >= r.right - 138) {
          st->minimiert = true;
          ShowWindow(h, SW_HIDE);
          g_focusApp = nullptr;
          desktopRefresh();
          return 0;
        }
        if (!st->maximiert) {
          st->dragMode = 1;
          POINT pt = {x, y};
          ClientToScreen(h, &pt);
          st->dragStart = pt;
          GetWindowRect(h, &st->winStart);
          POINT tl = {st->winStart.left, st->winStart.top};
          ScreenToClient(g_main, &tl);
          st->winStart.right -= st->winStart.left - tl.x;
          st->winStart.bottom -= st->winStart.top - tl.y;
          st->winStart.left = tl.x; st->winStart.top = tl.y;
          SetCapture(h);
        }
        return 0;
      }
      if (st && !st->maximiert &&
          (x >= r.right - 14 || y >= r.bottom - 14)) {
        st->dragMode = 2;
        POINT pt = {x, y};
        ClientToScreen(h, &pt);
        st->dragStart = pt;
        GetWindowRect(h, &st->winStart);
        POINT tl = {st->winStart.left, st->winStart.top};
        ScreenToClient(g_main, &tl);
        st->winStart.right -= st->winStart.left - tl.x;
        st->winStart.bottom -= st->winStart.top - tl.y;
        st->winStart.left = tl.x; st->winStart.top = tl.y;
        SetCapture(h);
        return 0;
      }
      SetFocus(h);
      if (st && y >= TITLE_H) appMouse(h, st, x, y - TITLE_H, true, false);
      return 0;
    }
    case WM_MOUSEMOVE: {
      if (st && st->dragMode && (w & MK_LBUTTON)) {
        POINT pt = {(short)LOWORD(l), (short)HIWORD(l)};
        ClientToScreen(h, &pt);
        int dx = pt.x - st->dragStart.x, dy = pt.y - st->dragStart.y;
        RECT client; GetClientRect(g_main, &client);
        int desktopH = std::max(240, (int)client.bottom - TASKBAR_H);
        if (st->dragMode == 1) {
          int nw = st->winStart.right - st->winStart.left;
          int nx = std::max(-nw + 140, std::min(st->winStart.left + dx,
                                                std::max(0, (int)client.right - 90)));
          int ny = std::max(0, std::min(st->winStart.top + dy, desktopH - 50));
          MoveWindow(h, nx, ny, nw, st->winStart.bottom - st->winStart.top, TRUE);
        } else {
          int nw = std::max(380, (int)(st->winStart.right - st->winStart.left + dx));
          int nh = std::max(320, (int)(st->winStart.bottom - st->winStart.top + dy));
          nw = std::min(nw, std::max(380, (int)client.right - st->winStart.left));
          nh = std::min(nh, std::max(320, desktopH - st->winStart.top));
          MoveWindow(h, st->winStart.left, st->winStart.top, nw, nh, TRUE);
        }
        return 0;
      }
      if (st && (w & MK_LBUTTON)) {
        int y = (short)HIWORD(l);
        if (y >= TITLE_H) appMouse(h, st, (short)LOWORD(l), y - TITLE_H, false, true);
      }
      return 0;
    }
    case WM_LBUTTONUP:
      if (st) {
        if (st->dragMode) { st->dragMode = 0; ReleaseCapture(); }
        st->drawing = false;
      }
      return 0;
    case WM_KEYDOWN:
      if (st) appKey(h, st, w);
      return 0;
    case WM_HSCROLL: {
      if (st && st->id == "einstellungen" && st->a == 0) {
        HWND vol = GetDlgItem(h, ID_APP_BASE + 2);
        if (vol && (HWND)l == vol) {
          int v = (int)SendMessageW(vol, TBM_GETPOS, 0, 0);
          g_set.lautstaerke = std::max(0, std::min(100, v));
          DWORD wert = (DWORD)(g_set.lautstaerke * 65535 / 100);
          waveOutSetVolume((HWAVEOUT)(INT_PTR)WAVE_MAPPER, wert | (wert << 16));
        }
      }
      return 0;
    }
    case WM_APP + 12: { // Update-Fortschritt (w=Prozent, l=MB)
      if (st && st->id == "update") {
        st->updateProzent = (int)w;
        st->updateStatus = L"Update wird heruntergeladen … " +
                           std::to_wstring((long long)l) + L" MB";
        setCtrlText(h, ID_APP_BASE + 1, st->updateStatus);
        InvalidateRect(h, nullptr, FALSE);
      }
      return 0;
    }
    case WM_APP + 11: { // Update-Download fertig (w: 1=ok)
      if (st && st->id == "update") {
        st->updateProzent = w ? 100 : st->updateProzent;
        st->updateStatus = w ? L"Download fertig. ✓" : L"Download fehlgeschlagen. ⚠";
        setCtrlText(h, ID_APP_BASE + 1, st->updateStatus + L"\n" + st->path);
        InvalidateRect(h, nullptr, FALSE);
        if (w) {
          std::wstring low = lowerW(st->path);
          bool exe = low.size() > 4 && low.substr(low.size() - 4) == L".exe";
          if (MessageBoxW(h,
                exe ? L"Update heruntergeladen. Jetzt installieren?\n"
                      L"Im Setup-Fenster dann „Aktualisieren“ klicken, "
                      L"Daten und Einstellungen bleiben."
                    : L"Update heruntergeladen (ZIP). Ordner öffnen?\n"
                      L"Entpacke die ZIP über den IN-OS-Ordner (Daten\\ behalten) "
                      L"und klicke build_all.bat.",
                L"IN-OS Update", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            if (exe) ShellExecuteW(h, L"open", st->path.c_str(), nullptr,
                                   g_datenDir.c_str(), SW_SHOWNORMAL);
            else ShellExecuteW(h, L"open", (g_datenDir + L"\\Updates").c_str(),
                               nullptr, nullptr, SW_SHOWNORMAL);
          }
        }
      }
      return 0;
    }
    case WM_DESTROY: {
      KillTimer(h, 1);
      g_laufend.erase(std::remove_if(g_laufend.begin(), g_laufend.end(),
                      [&](const Laufend& x) { return x.hwnd == h; }),
                      g_laufend.end());
      if (g_focusApp == h) g_focusApp = nullptr;
      if (st) {
        for (auto* tab : st->browserTabs) if (tab) tab->Release();
        st->browserTabs.clear();
        if (st->eingebettet && st->eingebettetEigen && IsWindow(st->eingebettet)) {
          DestroyWindow(st->eingebettet);
          st->eingebettet = nullptr;
        } else if (st->eingebettet && IsWindow(st->eingebettet)) {
          // Fremdes Fenster wieder loesen statt es mit zu killen
          SetParent(st->eingebettet, nullptr);
          LONG style = GetWindowLongW(st->eingebettet, GWL_STYLE);
          SetWindowLongW(st->eingebettet, GWL_STYLE,
                         (style & ~WS_CHILD) | WS_OVERLAPPEDWINDOW);
          ShowWindow(st->eingebettet, SW_SHOWNORMAL);
        }
        if (st->bmp) DeleteObject(st->bmp);
        delete st;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
      }
      desktopRefresh();
      return 0;
    }
  }
  return DefWindowProcW(h, m, w, l);
}
static void appendOutput(HWND h, int id, const std::wstring& text) {
  HWND c = GetDlgItem(h, id);
  if (!c) return;
  int len = GetWindowTextLengthW(c);
  SendMessageW(c, EM_SETSEL, len, len);
  std::wstring t = text;
  // Edit-Control will CRLF
  std::wstring out;
  for (size_t i = 0; i < t.size(); i++) {
    if (t[i] == L'\n' && (i == 0 || t[i-1] != L'\r')) out += L"\r\n";
    else out += t[i];
  }
  SendMessageW(c, EM_REPLACESEL, FALSE, (LPARAM)out.c_str());
  SendMessageW(c, EM_SCROLLCARET, 0, 0);
}
static std::wstring editTextCrlfZuLf(const std::wstring& s) {
  std::wstring out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == L'\r' && i + 1 < s.size() && s[i+1] == L'\n') continue;
    out += s[i];
  }
  return out;
}

// ---------------- Dateien / Editor ----------------
static void dateienRefresh(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 2);
  if (!list) return;
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  st->items.clear();
  setCtrlText(h, ID_APP_BASE + 1, st->path);
  std::vector<std::wstring> ordner, dateien;
  WIN32_FIND_DATAW fd;
  HANDLE find = FindFirstFileW((st->path + L"\\*").c_str(), &fd);
  if (find != INVALID_HANDLE_VALUE) {
    do {
      std::wstring name = fd.cFileName;
      if (name == L"." || name == L"..") continue;
      if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ordner.push_back(name);
      else dateien.push_back(name);
    } while (FindNextFileW(find, &fd));
    FindClose(find);
  }
  std::sort(ordner.begin(), ordner.end());
  std::sort(dateien.begin(), dateien.end());
  for (auto& n : ordner) {
    st->items.push_back(L"D:" + n);
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(L"📁  " + n).c_str());
  }
  for (auto& n : dateien) {
    st->items.push_back(L"F:" + n);
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)(L"📄  " + n).c_str());
  }
  if (st->items.empty())
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)L"(leer)");
}
static void buildDateien(HWND h, AppState* st) {
  st->path = g_datenDir;
  makeEdit(h, st->path, 14, 12, 730, 32, ID_APP_BASE + 1);
  makeButton(h, L"Gehe zu", 752, 12, 122, 32, ID_APP_BASE + 12);
  makeButton(h, L"⬆ Zurück", 14, 42, 110, 38, ID_APP_BASE + 3);
  makeButton(h, L"Öffnen", 132, 42, 110, 38, ID_APP_BASE + 4);
  makeButton(h, L"Neue Textdatei", 250, 42, 150, 38, ID_APP_BASE + 5);
  makeButton(h, L"Neuer Ordner", 408, 42, 140, 38, ID_APP_BASE + 6);
  makeButton(h, L"Löschen", 556, 42, 110, 38, ID_APP_BASE + 7);
  makeButton(h, L"Aktualisieren", 674, 42, 140, 38, ID_APP_BASE + 8);
  makeButton(h, L"Umbenennen", 14, 88, 150, 36, ID_APP_BASE + 9);
  makeButton(h, L"Pfad kopieren", 172, 88, 160, 36, ID_APP_BASE + 10);
  makeButton(h, L"Eigenschaften", 340, 88, 160, 36, ID_APP_BASE + 11);
  makeLabel(h, L"Doppelklick öffnet Ordner/Dateien. Pfade nur innerhalb von Daten\\.", 512, 94, 360, 24);
  makeList(h, 14, 132, 860, 440, ID_APP_BASE + 2);
  st->stretchId = ID_APP_BASE + 2; st->stretchTop = 132;
  dateienRefresh(h, st);
}
static void dateienOeffnen(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 2);
  int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
  if (sel < 0 || sel >= (int)st->items.size()) return;
  std::wstring eintrag = st->items[sel];
  std::wstring name = eintrag.substr(2);
  std::wstring voll = st->path + L"\\" + name;
  if (eintrag[0] == L'D') { st->path = voll; dateienRefresh(h, st); return; }
  std::wstring low = lowerW(name);
  if (low.size() > 4 && (low.substr(low.size() - 4) == L".txt" ||
                         low.substr(low.size() - 4) == L".md" ||
                         low.find(L".insprache") != std::wstring::npos)) {
    openEditorFile(voll);
    return;
  }
  if (low.size() > 4 && low.substr(low.size() - 4) == L".exe") {
    if (MessageBoxW(h, L"Dieses Windows-Programm mit Windows öffnen?\n"
                       L"Es läuft dann als echtes Windows-Fenster. "
                       L"In der App „Windows-Programm“ kannst du es auch "
                       L"in IN-OS einbetten oder Konsolen-Ausgaben hier sehen.",
                    L"Windows-Programm", MB_YESNO | MB_ICONQUESTION) == IDYES)
      ShellExecuteW(h, L"open", voll.c_str(), nullptr, st->path.c_str(), SW_SHOWNORMAL);
    return;
  }
  ShellExecuteW(h, L"open", voll.c_str(), nullptr, st->path.c_str(), SW_SHOWNORMAL);
}
static void buildEditor(HWND h, AppState* st) {
  makeLabel(h, st->path.empty() ? L"Neues Dokument" : st->path, 14, 12, 860, 24, ID_APP_BASE + 1);
  makeButton(h, L"Neu", 14, 42, 90, 38, ID_APP_BASE + 3);
  makeButton(h, L"Öffnen", 112, 42, 110, 38, ID_APP_BASE + 4);
  makeButton(h, L"Speichern", 230, 42, 130, 38, ID_APP_BASE + 5);
  makeButton(h, L"Speichern unter", 368, 42, 170, 38, ID_APP_BASE + 6);
  HWND e = makeEdit(h, L"", 14, 92, 860, 480, ID_APP_BASE + 2,
                    ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN);
  st->stretchId = ID_APP_BASE + 2; st->stretchTop = 92;
  if (!st->path.empty()) {
    std::wstring inhalt;
    if (readFileUtf8(st->path, inhalt)) {
      // LF -> CRLF fürs Edit-Control
      std::wstring crlf;
      for (wchar_t c : inhalt) { if (c == L'\n') crlf += L"\r\n"; else if (c != L'\r') crlf += c; }
      SetWindowTextW(e, crlf.c_str());
    }
  } else {
    SetWindowTextW(e, L"Schreib hier deinen Text …\r\n");
  }
  SetFocus(e);
}
static bool dateiDialog(HWND h, bool speichern, std::wstring& pfad) {
  wchar_t buf[MAX_PATH] = {0};
  if (!pfad.empty()) wcsncpy(buf, pfad.c_str(), MAX_PATH - 1);
  OPENFILENAMEW ofn = {};
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = h;
  ofn.lpstrFilter = L"Textdateien (*.txt)\0*.txt\0Alle Dateien (*.*)\0*.*\0";
  ofn.lpstrFile = buf;
  ofn.nMaxFile = MAX_PATH;
  ofn.lpstrInitialDir = g_datenDir.c_str();
  ofn.lpstrDefExt = L"txt";
  ofn.Flags = OFN_PATHMUSTEXIST | (speichern ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
  BOOL ok = speichern ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
  if (ok) pfad = buf;
  return ok != FALSE;
}

// ---------------- Browser / Store / Einstellungen ----------------
// ---------------- IN-Browser (interne Engine) ----------------
// Die Seite laeuft INTERN im IN-OS-Fenster: eingebettete
// Windows-WebBrowser-Komponente (IWebBrowser2) ueber AtlAxWin,
// mit eigener IN-OS-Oberflaeche (Tabs/Adressleiste/Verlauf/
// Lesezeichen). Kein Windows-Standardbrowser. Fehlt die Engine,
// gibt es eine klare Meldung statt heimlichem Ausweichen.
typedef BOOL (WINAPI *AtlAxWinInitFn)();
typedef HRESULT (WINAPI *AtlAxGetControlFn)(HWND, IUnknown**);
static bool browserEngineInit() {
  static int stand = -1;
  if (stand >= 0) return stand == 1;
  HMODULE dll = LoadLibraryW(L"atl.dll");
  if (!dll) { stand = 0; return false; }
  auto init = (AtlAxWinInitFn)GetProcAddress(dll, "AtlAxWinInit");
  stand = (init && init()) ? 1 : 0;
  return stand == 1;
}
static std::wstring browserUrlMachen(const std::wstring& eingabeRaw) {
  std::wstring eingabe = trimW(eingabeRaw);
  if (eingabe.empty()) return L"about:blank";
  if (eingabe.rfind(L"http://", 0) == 0 || eingabe.rfind(L"https://", 0) == 0 ||
      eingabe.rfind(L"about:", 0) == 0)
    return eingabe;
  if (eingabe.find(L'.') != std::wstring::npos && eingabe.find(L' ') == std::wstring::npos)
    return L"https://" + eingabe;
  std::wstring q;
  for (wchar_t c : eingabe) {
    if (c == L' ') q += L'+';
    else if (c == L'&') q += L"%26";
    else if (c == L'#') q += L"%23";
    else q += c;
  }
  return L"https://duckduckgo.com/?q=" + q;
}
static void browserVerlaufMerken(const std::wstring& url) {
  std::wstring alt;
  readFileUtf8(g_datenDir + L"\\browser-verlauf.txt", alt);
  writeFileUtf8(g_datenDir + L"\\browser-verlauf.txt", url + L"\n" + alt);
}
static void browserTabZeigen(HWND h, AppState* st) {
  for (int i = 0; i < (int)st->browserHosts.size(); i++)
    if (st->browserHosts[i] && IsWindow(st->browserHosts[i]))
      ShowWindow(st->browserHosts[i], i == st->browserAktiv ? SW_SHOW : SW_HIDE);
  HWND combo = GetDlgItem(h, ID_APP_BASE + 13);
  if (combo) {
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < (int)st->browserUrls.size(); i++)
      SendMessageW(combo, CB_ADDSTRING, 0,
                   (LPARAM)(L"Tab " + std::to_wstring(i + 1) + L": " + st->browserUrls[i]).c_str());
    if (st->browserAktiv >= 0) SendMessageW(combo, CB_SETCURSEL, st->browserAktiv, 0);
  }
  if (st->browserAktiv >= 0 && st->browserAktiv < (int)st->browserUrls.size())
    setCtrlText(h, ID_APP_BASE + 5, st->browserUrls[st->browserAktiv]);
  InvalidateRect(h, nullptr, FALSE);
}
static bool browserTabErstellen(HWND h, AppState* st, const std::wstring& urlRaw) {
  if ((int)st->browserTabs.size() >= 6) {
    MessageBoxW(h, L"Mehr als 6 Tabs gehen in IN-OS nicht. Schließe erst einen Tab.",
                L"IN-Browser", MB_OK | MB_ICONINFORMATION);
    return false;
  }
  if (!browserEngineInit()) {
    setCtrlText(h, ID_APP_BASE + 12,
      L"⚠ Interne Browser-Engine (atl.dll/WebBrowser) fehlt auf diesem Windows. "
      L"IN-OS öffnet die Seite NICHT heimlich im Standardbrowser. "
      L"Installiere die Microsoft Edge WebView2 Runtime bzw. repariere Windows-Komponenten.");
    return false;
  }
  HMODULE dll = GetModuleHandleW(L"atl.dll");
  auto getControl = dll ? (AtlAxGetControlFn)GetProcAddress(dll, "AtlAxGetControl") : nullptr;
  if (!getControl) return false;
  RECT r; GetClientRect(h, &r);
  HWND host = CreateWindowExW(0, L"AtlAxWin",
                              L"{8856F961-340A-11D0-A96B-00C04FD705A2}",
                              WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                              0, 132, std::max(200, (int)r.right),
                              std::max(120, (int)r.bottom - TITLE_H - 132),
                              h, nullptr, g_inst, nullptr);
  if (!host) return false;
  IUnknown* unk = nullptr;
  if (FAILED(getControl(host, &unk)) || !unk) { DestroyWindow(host); return false; }
  IWebBrowser2* wb = nullptr;
  HRESULT hr = unk->QueryInterface(IID_IWebBrowser2, (void**)&wb);
  unk->Release();
  if (FAILED(hr) || !wb) { DestroyWindow(host); return false; }
  wb->put_Silent(VARIANT_TRUE);
  std::wstring url = browserUrlMachen(urlRaw);
  st->browserTabs.push_back(wb);
  st->browserHosts.push_back(host);
  st->browserUrls.push_back(url);
  st->browserAktiv = (int)st->browserTabs.size() - 1;
  BSTR b = SysAllocString(url.c_str());
  VARIANT leer; VariantInit(&leer);
  wb->Navigate(b, &leer, &leer, &leer, &leer);
  SysFreeString(b);
  browserVerlaufMerken(url);
  browserTabZeigen(h, st);
  return true;
}
static void browserNavigieren(HWND h, AppState* st, const std::wstring& eingabe) {
  if (st->browserAktiv < 0 || st->browserAktiv >= (int)st->browserTabs.size()) {
    browserTabErstellen(h, st, eingabe);
    return;
  }
  std::wstring url = browserUrlMachen(eingabe);
  st->browserUrls[st->browserAktiv] = url;
  BSTR b = SysAllocString(url.c_str());
  VARIANT leer; VariantInit(&leer);
  st->browserTabs[st->browserAktiv]->Navigate(b, &leer, &leer, &leer, &leer);
  SysFreeString(b);
  browserVerlaufMerken(url);
  browserTabZeigen(h, st);
}
static void buildBrowser(HWND h, AppState* st) {
  makeCombo(h, 14, 10, 250, 200, ID_APP_BASE + 13);
  makeButton(h, L"+ Neuer Tab", 272, 10, 130, 34, ID_APP_BASE + 7);
  makeButton(h, L"Tab schließen", 410, 10, 150, 34, ID_APP_BASE + 8);
  makeLabel(h, L"Intern in IN-OS · Engine: Windows WebBrowser (modernere Seiten können scheitern)",
            572, 16, 320, 24, ID_APP_BASE + 12);
  makeButton(h, L"◀", 14, 52, 44, 38, ID_APP_BASE + 1);
  makeButton(h, L"▶", 64, 52, 44, 38, ID_APP_BASE + 2);
  makeButton(h, L"⟳", 114, 52, 44, 38, ID_APP_BASE + 3);
  makeButton(h, L"⌂", 164, 52, 44, 38, ID_APP_BASE + 4);
  makeEdit(h, L"https://duckduckgo.com/", 218, 52, 520, 38, ID_APP_BASE + 5);
  makeButton(h, L"Öffnen", 746, 52, 128, 38, ID_APP_BASE + 6);
  makeButton(h, L"★ Lesezeichen", 14, 96, 160, 32, ID_APP_BASE + 9);
  HWND bm = makeCombo(h, 182, 96, 380, 220, ID_APP_BASE + 10);
  std::wstring marks;
  if (readFileUtf8(g_datenDir + L"\\browser-lesezeichen.txt", marks)) {
    for (auto& line : splitLines(marks))
      if (!trimW(line).empty())
        SendMessageW(bm, CB_ADDSTRING, 0, (LPARAM)trimW(line).c_str());
  }
  makeButton(h, L"Verlauf", 570, 96, 120, 32, ID_APP_BASE + 11);
  makeButton(h, L"Informer808", 698, 96, 176, 32, ID_APP_BASE + 14);
  browserTabErstellen(h, st, L"https://duckduckgo.com/");
  SetFocus(GetDlgItem(h, ID_APP_BASE + 5));
}
static void storeRefresh(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 1);
  if (!list) return;
  int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  st->items.clear();
  for (auto& a : APPS) {
    if (!a.store) continue;
    st->items.push_back(utf8ToWide(a.id));
    std::wstring zeile = std::wstring(a.symbol) + L"  " + a.titel +
      (g_set.installiert.count(a.id) ? L"   ✓ installiert" : L"");
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)zeile.c_str());
  }
  if (sel < 0) sel = 0;
  SendMessageW(list, LB_SETCURSEL, sel, 0);
  // Detail
  if (sel >= 0 && sel < (int)st->items.size()) {
    const AppDef* a = appDef(wideToUtf8(st->items[sel]));
    if (a) setCtrlText(h, ID_APP_BASE + 2,
                       std::wstring(a->titel) + L"\n\n" + a->beschreibung);
  }
}
static void buildStore(HWND h, AppState* st) {
  makeLabel(h, L"IN-Store – Apps und Spiele für IN-OS", 14, 12, 700, 28);
  makeList(h, 14, 48, 420, 430, ID_APP_BASE + 1);
  HWND detail = makeEdit(h, L"", 452, 48, 420, 300, ID_APP_BASE + 2,
                         ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  (void)detail;
  makeButton(h, L"Installieren", 452, 364, 200, 44, ID_APP_BASE + 3);
  makeButton(h, L"Öffnen", 662, 364, 200, 44, ID_APP_BASE + 4);
  makeButton(h, L"Deinstallieren", 452, 418, 200, 44, ID_APP_BASE + 5);
  makeLabel(h, L"BlockWelt bringt eigene Texturen mit. Original-Minecraft-Texturen "
               L"werden nicht heruntergeladen – im Spiel mit Taste T aus deiner "
               L"eigenen Minecraft-Installation importieren.",
            14, 492, 850, 60);
  storeRefresh(h, st);
}
static void deinstallieren(HWND h) {
  if (MessageBoxW(h,
        L"IN-OS wirklich deinstallieren?\n\n"
        L"Gelöscht werden nur die Programmdateien im IN-OS-Ordner "
        L"(IN-OS.exe, DevLauncher, Quellen, Pakete) und die Verknüpfungen.\n"
        L"Dein Daten-Ordner, der übergeordnete Ordner und eine ZIP-Datei "
        L"bleiben stehen.", L"IN-OS deinstallieren",
        MB_YESNO | MB_ICONWARNING) != IDYES) return;
  if (MessageBoxW(h, L"Wirklich sicher? IN-OS schließt sich danach.",
                  L"IN-OS deinstallieren", MB_YESNO | MB_ICONWARNING) != IDYES) return;
  if (!fileExistsW(g_exeDir + L"\\IN-OS.exe")) {
    MessageBoxW(h, L"IN-OS.exe wurde im Programmordner nicht gefunden. "
                   L"Aus Sicherheit wird nichts gelöscht.",
                L"Deinstallieren", MB_OK | MB_ICONERROR);
    return;
  }
  wchar_t temp[MAX_PATH] = {0};
  GetTempPathW(MAX_PATH, temp);
  std::wstring batch = std::wstring(temp) + L"inos-deinstallieren.bat";
  auto esc = [](std::wstring v) {
    std::wstring out;
    for (wchar_t c : v) { if (c == L'%') out += L"%%"; else out += c; }
    return out;
  };
  std::wstring dir = esc(g_exeDir);
  std::wstring script =
    L"@echo off\r\n"
    L"ping -n 3 127.0.0.1 >nul\r\n"
    L"cd /d \"" + dir + L"\"\r\n"
    L"del /q \"IN-OS.exe\" \"IN-OS-DevLauncher.exe\" \"IN-OS-Setup.exe\" "
    L"\"os.cpp\" \"blockwelt.cpp\" \"blockwelt.h\" \"devlauncher.cpp\" "
    L"\"installer.cpp\" \"version.h\" \"build.bat\" \"build_all.bat\" "
    L"\"build_devlauncher.bat\" \"make_installer.bat\" \"make_installer.ps1\" "
    L"\"make_update_manifest.ps1\" \"inos-update.json\" \"README.txt\" 2>nul\r\n"
    L"rmdir /s /q \"Pakete\" 2>nul\r\n"
    L"rmdir /s /q \"system\" 2>nul\r\n"
    L"del /q \"%USERPROFILE%\\Desktop\\IN-OS.lnk\" 2>nul\r\n"
    L"del /q \"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs\\IN-OS.lnk\" 2>nul\r\n"
    L"del /q \"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs\\IN-OS deinstallieren.lnk\" 2>nul\r\n"
    L"rmdir \"" + dir + L"\" 2>nul\r\n"
    L"del /q \"%~f0\"\r\n";
  if (!writeFileUtf8(batch, script)) {
    MessageBoxW(h, L"Deinstallieren konnte nicht vorbereitet werden.",
                L"Deinstallieren", MB_OK | MB_ICONERROR);
    return;
  }
  ShellExecuteW(nullptr, L"open", L"cmd.exe",
                (L"/c \"" + batch + L"\"").c_str(), temp, SW_HIDE);
  closeAllApps();
  DestroyWindow(g_main);
}
static void buildEinstellungen(HWND h, AppState* st) {
  // Erweiterte Einstellungen mit Kategorien links
  makeLabel(h, L"Einstellungen", 24, 14, 220, 30);
  HWND nav = makeList(h, 24, 52, 220, 500, ID_APP_BASE + 100);
  static const wchar_t* seiten[] = {L"🖥  System", L"🎨  Anzeige", L"👤  Benutzer",
                                    L"📦  Apps", L"🔄  Update", L"ℹ  Info"};
  for (auto* t : seiten) SendMessageW(nav, LB_ADDSTRING, 0, (LPARAM)t);
  SendMessageW(nav, LB_SETCURSEL, st->a, 0);
  int x = 272, w = 560;
  if (st->a == 0) {
    makeLabel(h, L"System", x, 14, w, 30);
    MEMORYSTATUSEX mem = {}; mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);
    wchar_t info[512];
    swprintf(info, 512,
             L"IN-OS %s (Build %s) · 808 FORGE\n"
             L"Windows-Speicher: %llu MB frei von %llu MB\n"
             L"Programmordner: %s\nDatenordner: %s",
             utf8ToWide(INOS_VERSION).c_str(), utf8ToWide(INOS_BUILD_SHORT).c_str(),
             (unsigned long long)(mem.ullAvailPhys / 1048576),
             (unsigned long long)(mem.ullTotalPhys / 1048576),
             g_exeDir.c_str(), g_datenDir.c_str());
    makeLabel(h, info, x, 52, w, 96);
    makeLabel(h, L"Lautstärke (Windows)", x, 160, w, 24);
    HWND vol = makeCtrl(h, TRACKBAR_CLASSW, L"", TBS_HORZ | WS_TABSTOP,
                        x, 188, w, 36, ID_APP_BASE + 2);
    SendMessageW(vol, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(vol, TBM_SETPOS, TRUE, g_set.lautstaerke);
    makeLabel(h, L"Helligkeit (Bildschirm-Gamma, wirkt auf ganz Windows)", x, 236, w, 24);
    HWND hell = makeCtrl(h, TRACKBAR_CLASSW, L"", TBS_HORZ | WS_TABSTOP,
                         x, 264, w, 36, ID_APP_BASE + 4);
    SendMessageW(hell, TBM_SETRANGE, TRUE, MAKELPARAM(40, 130));
    SendMessageW(hell, TBM_SETPOS, TRUE, 100);
    makeButton(h, L"Helligkeit anwenden", x, 308, 240, 40, ID_APP_BASE + 5);
    makeButton(h, L"Helligkeit zurücksetzen", x + 256, 308, 260, 40, ID_APP_BASE + 15);
    makeCheck(h, L"Benachrichtigungen anzeigen", x, 364, w, 30,
              ID_APP_BASE + 3, g_set.benachrichtigungen);
    makeButton(h, L"Task-Manager öffnen", x, 412, 260, 44, ID_APP_BASE + 6);
    makeButton(h, L"Zwischenablage öffnen", x + 276, 412, 260, 44, ID_APP_BASE + 7);
    makeButton(h, L"Speichern", x, 476, 200, 44, ID_APP_BASE + 9);
  } else if (st->a == 1) {
    makeLabel(h, L"Anzeige & Personalisierung", x, 14, w, 30);
    makeLabel(h, L"Hintergrund", x, 56, w, 24);
    HWND bg = makeCombo(h, x, 84, w, 220, ID_APP_BASE + 4);
    for (int i = 0; i < HINTERGRUND_ANZAHL; i++)
      SendMessageW(bg, CB_ADDSTRING, 0, (LPARAM)HINTERGRUENDE[i].name);
    SendMessageW(bg, CB_SETCURSEL, g_set.hintergrund, 0);
    makeLabel(h, L"Akzentfarbe", x, 134, w, 24);
    HWND ak = makeCombo(h, x, 162, w, 220, ID_APP_BASE + 5);
    int sel = 0;
    for (int i = 0; i < AKZENT_ANZAHL; i++) {
      SendMessageW(ak, CB_ADDSTRING, 0, (LPARAM)AKZENTE[i].name);
      if (AKZENTE[i].farbe == g_set.akzent) sel = i;
    }
    SendMessageW(ak, CB_SETCURSEL, sel, 0);
    makeCheck(h, L"Helles Design", x, 212, 260, 30, ID_APP_BASE + 6, g_set.hell);
    makeCheck(h, L"12-Stunden-Uhr", x + 280, 212, 260, 30, ID_APP_BASE + 7, g_set.uhr12);
    makeLabel(h, L"Sprache: Deutsch (weitere Sprachen gibt es noch nicht)", x, 256, w, 24);
    makeLabel(h, L"Zeitzone", x, 292, w, 24);
    HWND tz = makeCombo(h, x, 320, w, 200, ID_APP_BASE + 8);
    static const wchar_t* zonen[][2] = {
      {L"Europe/Berlin", L"Berlin (Deutschland)"}, {L"Europe/Vienna", L"Wien (Österreich)"},
      {L"Europe/Zurich", L"Zürich (Schweiz)"}, {L"Europe/London", L"London"},
      {L"UTC", L"UTC (Weltzeit)"}};
    int tzSel = 0;
    for (int i = 0; i < 5; i++) {
      SendMessageW(tz, CB_ADDSTRING, 0, (LPARAM)zonen[i][1]);
      if (g_set.zeitzone == zonen[i][0]) tzSel = i;
    }
    SendMessageW(tz, CB_SETCURSEL, tzSel, 0);
    makeButton(h, L"Speichern", x, 386, 200, 44, ID_APP_BASE + 9);
  } else if (st->a == 2) {
    makeLabel(h, L"Benutzer", x, 14, w, 30);
    makeLabel(h, L"Benutzername", x, 56, w, 24);
    makeEdit(h, g_set.benutzer, x, 84, w, 38, ID_APP_BASE + 1);
    makeLabel(h, L"Neues Passwort (leer = unverändert, nur lokal/unverschlüsselt)", x, 138, w, 24);
    makeEdit(h, L"", x, 166, w, 38, ID_APP_BASE + 2, ES_PASSWORD);
    makeCheck(h, L"Passwort entfernen", x, 218, w, 30, ID_APP_BASE + 3, false);
    makeButton(h, L"Speichern", x, 268, 200, 44, ID_APP_BASE + 9);
  } else if (st->a == 3) {
    makeLabel(h, L"Apps", x, 14, w, 30);
    HWND list = makeList(h, x, 56, w, 330, ID_APP_BASE + 1);
    st->items.clear();
    for (auto& a : APPS) {
      st->items.push_back(utf8ToWide(a.id));
      std::wstring zeile = std::wstring(a.symbol) + L"  " + a.titel +
        (a.store ? (g_set.installiert.count(a.id) ? L"   ✓ installiert" : L"   (im IN-Store)")
                 : L"   (System-App)");
      SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)zeile.c_str());
    }
    SendMessageW(list, LB_SETCURSEL, 0, 0);
    makeButton(h, L"Öffnen", x, 402, 170, 44, ID_APP_BASE + 4);
    makeButton(h, L"Deinstallieren", x + 186, 402, 200, 44, ID_APP_BASE + 5);
    makeButton(h, L"IN-Store öffnen", x + 402, 402, 170, 44, ID_APP_BASE + 6);
    makeLabel(h, L"System-Apps kann man nicht deinstallieren, Store-Apps schon. "
                 L"IN-OS selbst deinstallierst du unter Info.", x, 462, w, 48);
  } else if (st->a == 4) {
    makeLabel(h, L"Update", x, 14, w, 30);
    makeLabel(h,
      L"IN-OS prüft selbst auf Updates und meldet „Update verfügbar“ wie Windows. "
      L"Heruntergeladen und installiert wird erst nach deiner Erlaubnis, mit "
      L"Prozentanzeige im eigenen Fenster.\n\n"
      L"GitHub-Quelle (optional): Trage Besitzer und Repo ein, dann prüft IN-OS "
      L"die GitHub-Releases dieses Repos. Lege dort eine IN-OS-Setup.exe als "
      L"Release-Datei ab. Ohne Eintrag prüft IN-OS informer808.de/inos/update.json.",
      x, 52, w, 132);
    makeLabel(h, L"GitHub-Besitzer (z. B. Informer808)", x, 196, 270, 24);
    makeLabel(h, L"GitHub-Repo (z. B. IN-OS)", x + 290, 196, 270, 24);
    makeEdit(h, g_set.githubBesitzer, x, 224, 270, 38, ID_APP_BASE + 1);
    makeEdit(h, g_set.githubRepo, x + 290, 224, 270, 38, ID_APP_BASE + 2);
    makeCheck(h, L"Automatisch nach dem Anmelden prüfen", x, 278, w, 30,
              ID_APP_BASE + 3, g_set.updateAuto);
    makeButton(h, L"Speichern", x, 326, 180, 44, ID_APP_BASE + 9);
    makeButton(h, L"Jetzt auf Updates prüfen", x + 196, 326, 300, 44, ID_APP_BASE + 4);
    makeLabel(h, L"Aktuelle Version: IN-OS " + utf8ToWide(INOS_VERSION) +
                 L" (Build " + utf8ToWide(INOS_BUILD_SHORT) + L")",
              x, 392, w, 24, ID_APP_BASE + 5);
  } else {
    makeLabel(h, L"Info", x, 14, w, 30);
    makeLabel(h,
      L"IN-OS " + utf8ToWide(INOS_VERSION) + L" (Build " + utf8ToWide(INOS_BUILD_SHORT) +
      L") · 808 FORGE / Informer808\n"
      L"Nativ in C++/Win32 mit eigenem Fenstersystem.\n"
      L"Gestartet wird IN-OS direkt über IN-OS.exe, ohne Launcher.\n\n"
      L"Zurücksetzen löscht Konto und Einstellungen, danach kommt wieder "
      L"das komplette Setup. Deine Dateien im Daten-Ordner bleiben.",
      x, 56, w, 150);
    makeButton(h, L"IN-OS zurücksetzen", x, 226, 280, 46, ID_APP_BASE + 10);
    makeLabel(h, L"IN-OS deinstallieren", x, 306, w, 28);
    makeLabel(h, L"Löscht nur die Programmdateien im IN-OS-Ordner und die "
                 L"Verknüpfungen. Daten-Ordner, übergeordneter Ordner und "
                 L"ZIP bleiben stehen.", x, 338, w, 52);
    makeButton(h, L"🗑  IN-OS deinstallieren", x, 402, 320, 50, ID_APP_BASE + 11);
  }
}

// ---------------- IN-Mail (lokal) ----------------
struct Mail { std::wstring ordner, von, an, betreff, text; bool gelesen = false; };
static std::wstring mailEscape(const std::wstring& s) {
  std::wstring out;
  for (wchar_t c : s) {
    if (c == L'\\') out += L"\\\\";
    else if (c == L'\t') out += L"\\t";
    else if (c == L'\n') out += L"\\n";
    else if (c == L'\r') {}
    else out += c;
  }
  return out;
}
static std::wstring mailUnescape(const std::wstring& s) {
  std::wstring out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == L'\\' && i + 1 < s.size()) {
      i++;
      if (s[i] == L't') out += L'\t';
      else if (s[i] == L'n') out += L'\n';
      else out += s[i];
    } else out += s[i];
  }
  return out;
}
static std::wstring mailAdresse() {
  std::wstring name = lowerW(trimW(g_set.benutzer));
  std::wstring lokal;
  for (wchar_t c : name) {
    if (c == L'ä') lokal += L"ae";
    else if (c == L'ö') lokal += L"oe";
    else if (c == L'ü') lokal += L"ue";
    else if (c == L'ß') lokal += L"ss";
    else if (iswalnum(c)) lokal += c;
    else if (!lokal.empty() && lokal.back() != L'.') lokal += L'.';
  }
  while (!lokal.empty() && lokal.back() == L'.') lokal.pop_back();
  if (lokal.empty()) lokal = L"benutzer";
  return lokal + L"@in-mail.local";
}
static std::vector<Mail> mailLaden() {
  std::vector<Mail> mails;
  std::wstring t;
  if (readFileUtf8(g_datenDir + L"\\inos-mail.txt", t)) {
    for (auto& line : splitLines(t)) {
      if (trimW(line).empty()) continue;
      std::vector<std::wstring> f;
      size_t pos = 0;
      while (true) {
        size_t tab = line.find(L'\t', pos);
        f.push_back(mailUnescape(line.substr(pos, tab == std::wstring::npos ? std::wstring::npos : tab - pos)));
        if (tab == std::wstring::npos) break;
        pos = tab + 1;
      }
      if (f.size() >= 6) mails.push_back({f[0], f[1], f[2], f[3], f[4], f[5] == L"1"});
    }
    return mails;
  }
  Mail willkommen;
  willkommen.ordner = L"eingang";
  willkommen.von = L"team@in-mail.local";
  willkommen.an = mailAdresse();
  willkommen.betreff = L"Willkommen bei IN-Mail! ✉";
  willkommen.text = L"Hallo " + g_set.benutzer + L"!\n\n"
    L"willkommen in deinem eigenen IN-OS. IN-Mail ist dein lokales Postfach.\n\n"
    L"Ehrlich gesagt: Ins echte Internet kann IN-Mail nicht senden. Dafür "
    L"bräuchte man einen Mailserver mit eigener Domain. Deine lokale Post "
    L"funktioniert dafür komplett offline und gehört nur dir.\n\n"
    L"Viel Spaß mit IN-OS!\nDein 808-FORGE-Team";
  mails.push_back(willkommen);
  return mails;
}
static void mailSpeichern(const std::vector<Mail>& mails) {
  std::wstring t;
  for (auto& m : mails) {
    t += mailEscape(m.ordner) + L"\t" + mailEscape(m.von) + L"\t" +
         mailEscape(m.an) + L"\t" + mailEscape(m.betreff) + L"\t" +
         mailEscape(m.text) + L"\t" + (m.gelesen ? L"1" : L"0") + L"\r\n";
  }
  writeFileUtf8(g_datenDir + L"\\inos-mail.txt", t);
}
static void mailRefresh(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 2);
  if (!list) return;
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  st->items.clear();
  auto mails = mailLaden();
  std::wstring ordner = st->text.empty() ? L"eingang" : st->text;
  for (int i = 0; i < (int)mails.size(); i++) {
    if (mails[i].ordner != ordner) continue;
    st->items.push_back(std::to_wstring(i));
    std::wstring zeile = (mails[i].gelesen ? L"" : L"● ") + mails[i].betreff +
                         L"  —  " + (ordner == L"gesendet" ? mails[i].an : mails[i].von);
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)zeile.c_str());
  }
  if (st->items.empty())
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)L"(keine Nachrichten)");
  setCtrlText(h, ID_APP_BASE + 1, L"Dein Konto: " + mailAdresse() + L"  ·  Ordner: " + ordner);
}
static void buildMail(HWND h, AppState* st) {
  st->text = L"eingang";
  makeLabel(h, L"", 14, 12, 850, 24, ID_APP_BASE + 1);
  makeButton(h, L"Posteingang", 14, 42, 140, 38, ID_APP_BASE + 3);
  makeButton(h, L"Gesendet", 162, 42, 120, 38, ID_APP_BASE + 4);
  makeButton(h, L"Papierkorb", 290, 42, 130, 38, ID_APP_BASE + 5);
  makeButton(h, L"Neue Mail", 428, 42, 130, 38, ID_APP_BASE + 6);
  makeButton(h, L"Löschen", 566, 42, 110, 38, ID_APP_BASE + 7);
  makeList(h, 14, 92, 850, 170, ID_APP_BASE + 2);
  makeEdit(h, L"", 14, 274, 850, 150, ID_APP_BASE + 8,
           ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  makeLabel(h, L"An:", 14, 438, 40, 24);
  makeEdit(h, mailAdresse(), 56, 434, 300, 34, ID_APP_BASE + 9);
  makeLabel(h, L"Betreff:", 368, 438, 70, 24);
  makeEdit(h, L"", 442, 434, 300, 34, ID_APP_BASE + 10);
  makeButton(h, L"Senden", 752, 434, 112, 38, ID_APP_BASE + 11);
  makeEdit(h, L"", 14, 480, 850, 92, ID_APP_BASE + 12,
           ES_MULTILINE | WS_VSCROLL | ES_WANTRETURN);
  mailRefresh(h, st);
}

// ---------------- Windows-Programm / Store-Import / Kompatibilität ----------------
static std::wstring peInfo(const std::wstring& path, bool& istGui, bool& ok) {
  istGui = true; ok = false;
  HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) return L"Datei konnte nicht gelesen werden.";
  std::vector<unsigned char> buf(4096);
  DWORD done = 0;
  ReadFile(f, buf.data(), (DWORD)buf.size(), &done, nullptr);
  CloseHandle(f);
  buf.resize(done);
  if (buf.size() < 64 || buf[0] != 'M' || buf[1] != 'Z')
    return L"Das ist keine Windows-.exe (kein MZ-Header).";
  unsigned peOff = *(unsigned*)(buf.data() + 0x3C);
  if (peOff + 24 > buf.size() || memcmp(buf.data() + peOff, "PE\0\0", 4) != 0)
    return L"PE-Header nicht gefunden (kein echtes Windows-Programm?).";
  unsigned short machine = *(unsigned short*)(buf.data() + peOff + 4);
  unsigned short optSize = *(unsigned short*)(buf.data() + peOff + 20);
  unsigned short subsystem = 0;
  if (peOff + 24 + 68 + 2 <= buf.size())
    subsystem = *(unsigned short*)(buf.data() + peOff + 24 + 68);
  (void)optSize;
  istGui = subsystem != 3; // 3 = Konsole
  ok = true;
  std::wstring arch = machine == 0x8664 ? L"64-bit (x64)"
                    : machine == 0x14c ? L"32-bit (x86)"
                    : machine == 0xAA64 ? L"ARM64" : L"unbekannte Architektur";
  return L"Echtes Windows-Programm: " + arch + L", " +
         (istGui ? L"Fenster-Programm (GUI)" : L"Konsolen-Programm") + L".";
}
static void windowsStoreListe(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 2);
  if (!list) return;
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  st->items.clear();
  // Nur bereits installierte Store-Apps auf diesem PC (App-Execution-Aliase).
  // Nichts wird heruntergeladen oder am Microsoft Store vorbei beschafft.
  wchar_t local[MAX_PATH] = {0};
  GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH - 1);
  std::wstring dir = std::wstring(local) + L"\\Microsoft\\WindowsApps";
  WIN32_FIND_DATAW fd;
  HANDLE find = FindFirstFileW((dir + L"\\*.exe").c_str(), &fd);
  if (find != INVALID_HANDLE_VALUE) {
    do {
      if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
      std::wstring voll = dir + L"\\" + fd.cFileName;
      st->items.push_back(voll);
      SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)fd.cFileName);
    } while (FindNextFileW(find, &fd));
    FindClose(find);
  }
  if (st->items.empty())
    SendMessageW(list, LB_ADDSTRING, 0,
                 (LPARAM)L"(keine installierten Store-Apps gefunden)");
}
static void buildWindows(HWND h, AppState* st) {
  makeLabel(h, L"Windows-Programm auswählen und in IN-OS ausführen", 14, 12, 850, 28);
  makeButton(h, L".exe auswählen …", 14, 46, 190, 42, ID_APP_BASE + 3);
  makeButton(h, L"Installierte Store-Apps laden", 212, 46, 270, 42, ID_APP_BASE + 4);
  makeLabel(h, L"Noch kein Programm ausgewählt.", 14, 98, 850, 44, ID_APP_BASE + 1);
  makeList(h, 14, 146, 850, 150, ID_APP_BASE + 2);
  makeButton(h, L"In IN-OS ausführen", 14, 308, 230, 46, ID_APP_BASE + 5);
  makeButton(h, L"Fenster lösen", 252, 308, 170, 46, ID_APP_BASE + 6);
  makeButton(h, L"Mit Windows öffnen", 430, 308, 220, 46, ID_APP_BASE + 7);
  makeEdit(h, L"", 14, 366, 850, 200, ID_APP_BASE + 8,
           ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  setCtrlText(h, ID_APP_BASE + 8,
    L"So funktioniert es ehrlich:\r\n"
    L"• Konsolen-Programme laufen in einer Kompatibilitäts-Schicht: IN-OS startet sie "
    L"versteckt, fängt ihre Ausgabe ab und zeigt sie hier im Fenster.\r\n"
    L"• Fenster-Programme werden nach dem Start in dieses IN-OS-Fenster eingebettet "
    L"(ihr echtes Windows-Fenster wird in IN-OS hineingeholt). Das klappt bei vielen "
    L"Programmen, aber nicht bei allen – manche Spiele/Store-Apps verweigern das.\r\n"
    L"• Microsoft-Store-Apps werden NICHT heruntergeladen oder am Store vorbei "
    L"beschafft. Du kannst nur Apps auswählen, die schon auf deinem PC installiert sind.\r\n"
    L"• Eine echte virtuelle Maschine mit eigenem Windows ist das nicht – dafür "
    L"bräuchte man ein komplettes Windows in einer VM. Wenn Einbetten nicht geht, "
    L"meldet IN-OS das klar und fragt, ob es das Programm normal mit Windows öffnen soll.");
  (void)st;
}
struct FensterSuche { DWORD pid; HWND gefunden; };
static BOOL CALLBACK fensterSucheProc(HWND win, LPARAM l) {
  FensterSuche* s = (FensterSuche*)l;
  DWORD pid = 0;
  GetWindowThreadProcessId(win, &pid);
  if (pid == s->pid && IsWindowVisible(win) && GetWindow(win, GW_OWNER) == nullptr) {
    wchar_t titel[256] = {0};
    GetWindowTextW(win, titel, 255);
    if (titel[0]) { s->gefunden = win; return FALSE; }
  }
  return TRUE;
}
static void windowsAusfuehren(HWND h, AppState* st) {
  if (st->path.empty() || !fileExistsW(st->path)) {
    MessageBoxW(h, L"Bitte zuerst ein Programm auswählen (.exe oder installierte Store-App).",
                L"Windows-Programm", MB_OK | MB_ICONINFORMATION);
    return;
  }
  bool istGui = true, ok = false;
  std::wstring info = peInfo(st->path, istGui, ok);
  if (!ok) {
    MessageBoxW(h, info.c_str(), L"Windows-Programm", MB_OK | MB_ICONERROR);
    return;
  }
  if (!istGui) {
    // Konsolen-Programm: Ausgabe abfangen und in IN-OS zeigen
    SECURITY_ATTRIBUTES sa = {sizeof(sa), nullptr, TRUE};
    HANDLE readPipe = nullptr, writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) {
      MessageBoxW(h, L"Kompatibilitäts-Schicht konnte nicht starten.", L"Windows-Programm",
                  MB_OK | MB_ICONERROR);
      return;
    }
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {};
    std::wstring cmd = L"\"" + st->path + L"\"";
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(0);
    std::wstring dir = st->path.substr(0, st->path.find_last_of(L"\\/"));
    BOOL gestartet = CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr, TRUE,
                                    CREATE_NO_WINDOW, nullptr, dir.c_str(), &si, &pi);
    CloseHandle(writePipe);
    if (!gestartet) {
      CloseHandle(readPipe);
      MessageBoxW(h, L"Programm konnte nicht gestartet werden.", L"Windows-Programm",
                  MB_OK | MB_ICONERROR);
      return;
    }
    setCtrlText(h, ID_APP_BASE + 8, L"▶ Läuft in IN-OS (Kompatibilität): " + st->path + L"\r\n\r\n");
    std::string ausgabe;
    char buf[4096];
    DWORD gelesen = 0;
    DWORD start = GetTickCount();
    while (ReadFile(readPipe, buf, sizeof(buf), &gelesen, nullptr) && gelesen > 0) {
      ausgabe.append(buf, gelesen);
      if (ausgabe.size() > 200000) break;
      if (GetTickCount() - start > 15000) {
        TerminateProcess(pi.hProcess, 0);
        ausgabe += "\n[Nach 15 Sekunden gestoppt - Programm lief zu lange.]";
        break;
      }
    }
    CloseHandle(readPipe);
    WaitForSingleObject(pi.hProcess, 2000);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    appendOutput(h, ID_APP_BASE + 8, utf8ToWide(ausgabe));
    appendOutput(h, ID_APP_BASE + 8,
                 L"\n[Programm beendet, Code " + std::to_wstring(code) + L"]\n");
    return;
  }
  // GUI-Programm: starten und Fenster in IN-OS einbetten
  if (st->eingebettet && IsWindow(st->eingebettet)) {
    MessageBoxW(h, L"Es läuft schon ein eingebettetes Programm. Bitte erst „Fenster lösen“.",
                L"Windows-Programm", MB_OK | MB_ICONINFORMATION);
    return;
  }
  STARTUPINFOW si = {};
  si.cb = sizeof(si);
  PROCESS_INFORMATION pi = {};
  std::wstring cmd = L"\"" + st->path + L"\"";
  std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
  cmdBuf.push_back(0);
  std::wstring dir = st->path.substr(0, st->path.find_last_of(L"\\/"));
  if (!CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr, FALSE, 0,
                      nullptr, dir.c_str(), &si, &pi)) {
    // Store-Aliase starten manchmal nur über ShellExecute
    HINSTANCE r = ShellExecuteW(h, L"open", st->path.c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
      MessageBoxW(h, L"Programm konnte nicht gestartet werden.", L"Windows-Programm",
                  MB_OK | MB_ICONERROR);
      return;
    }
    setCtrlText(h, ID_APP_BASE + 8,
      L"Das Programm wurde gestartet, aber IN-OS konnte seine Prozess-ID nicht "
      L"bekommen (typisch bei Store-Apps). Es läuft als eigenes Windows-Fenster. "
      L"Einbetten geht dann nicht – das ist eine Grenze dieser App, kein IN-OS-Fehler.");
    return;
  }
  CloseHandle(pi.hThread);
  HWND gefunden = nullptr;
  for (int i = 0; i < 50 && !gefunden; i++) {
    WaitForInputIdle(pi.hProcess, 200);
    FensterSuche suche = {pi.dwProcessId, nullptr};
    EnumWindows(fensterSucheProc, (LPARAM)&suche);
    gefunden = suche.gefunden;
    if (!gefunden) Sleep(120);
    DWORD code = 0;
    if (GetExitCodeProcess(pi.hProcess, &code) && code != STILL_ACTIVE) break;
  }
  CloseHandle(pi.hProcess);
  if (!gefunden) {
    if (MessageBoxW(h, L"Das Programm läuft, aber sein Fenster ließ sich nicht in "
                       L"IN-OS einbetten (manche Programme/Store-Apps verhindern das).\n\n"
                       L"Es läuft jetzt als normales Windows-Fenster weiter. "
                       L"Soll IN-OS es in den Vordergrund holen?",
                    L"Windows-Programm", MB_YESNO | MB_ICONQUESTION) == IDYES) {
      FensterSuche suche = {pi.dwProcessId, nullptr};
      EnumWindows(fensterSucheProc, (LPARAM)&suche);
      if (suche.gefunden) SetForegroundWindow(suche.gefunden);
    }
    setCtrlText(h, ID_APP_BASE + 8,
      L"Einbetten nicht möglich für: " + st->path +
      L"\r\nDas Programm läuft als eigenes Windows-Fenster (Fallback, ehrlich gemeldet).");
    return;
  }
  LONG style = GetWindowLongW(gefunden, GWL_STYLE);
  SetWindowLongW(gefunden, GWL_STYLE,
                 (style & ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME)) | WS_CHILD);
  SetParent(gefunden, h);
  RECT r; GetClientRect(h, &r);
  MoveWindow(gefunden, 0, 118 + TITLE_H, (int)r.right, std::max(80, (int)r.bottom - 118 - TITLE_H), TRUE);
  ShowWindow(gefunden, SW_SHOWNORMAL);
  st->eingebettet = gefunden;
  st->eingebettetPid = pi.dwProcessId;
  // Ausgabe-Feld ausblenden, eingebettetes Fenster zeigt sich darunter
  ShowWindow(GetDlgItem(h, ID_APP_BASE + 8), SW_HIDE);
  ShowWindow(GetDlgItem(h, ID_APP_BASE + 2), SW_HIDE);
  setCtrlText(h, ID_APP_BASE + 1,
              L"▶ Läuft in IN-OS eingebettet: " + st->path +
              L"  ·  „Fenster lösen“ gibt es wieder frei.");
}

// ---------------- IN-Code / 808-KI / Terminal ----------------
static void buildCode(HWND h, AppState* st) {
  (void)st;
  makeLabel(h, L"IN-Sprache – deutsch und einfach. Beispiel wählen oder selbst schreiben:", 14, 12, 850, 24);
  HWND combo = makeCombo(h, 14, 42, 300, 200, ID_APP_BASE + 3);
  SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"Hallo sagen");
  SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"Zählen und rechnen");
  SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"Wenn-dann Entscheidung");
  SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"Zufalls-Sterne");
  SendMessageW(combo, CB_SETCURSEL, 0, 0);
  makeButton(h, L"Beispiel laden", 322, 42, 160, 38, ID_APP_BASE + 4);
  makeButton(h, L"▶ Ausführen", 490, 42, 160, 38, ID_APP_BASE + 5);
  makeButton(h, L"Als App verpacken (.inapp)", 658, 42, 220, 38, ID_APP_BASE + 6);
  HWND e = makeEdit(h,
    L"# Mein erstes IN-Sprache-Programm\r\n"
    L"frage \"Wie heißt du?\" in name\r\n"
    L"zeige \"Hallo \" + name + \"! 👋\"\r\n"
    L"wiederhole 3 mal\r\n"
    L"  zeige \"⭐ IN-OS ist cool!\"\r\n"
    L"ende\r\n",
    14, 92, 850, 300, ID_APP_BASE + 1,
    ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN);
  makeLabel(h, L"Ausgabe:", 14, 402, 200, 24);
  makeEdit(h, L"", 14, 430, 850, 140, ID_APP_BASE + 2,
           ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  SetFocus(e);
}
struct CodeAusfuehrer {
  HWND fenster;
  int outputId;
  std::map<std::wstring, Wert> vars;
  int schritte = 0;
  std::wstring fehler;
  void ausgabe(const std::wstring& t) { appendOutput(fenster, outputId, t + L"\n"); }
  // Findet zu einem Blockanfang das passende sonst/ende auf gleicher Ebene.
  int findeBlockEnde(const std::vector<std::wstring>& zeilen, int start, bool& hatSonst, int& sonstZeile) {
    int tiefe = 0;
    hatSonst = false; sonstZeile = -1;
    for (int i = start; i < (int)zeilen.size(); i++) {
      std::wstring z = lowerW(trimW(zeilen[i]));
      if (z.rfind(L"wenn ", 0) == 0 || z.rfind(L"wiederhole", 0) == 0 ||
          z.rfind(L"solange ", 0) == 0 || z.rfind(L"funktion ", 0) == 0) tiefe++;
      else if (z == L"sonst" && tiefe == 1) { hatSonst = true; sonstZeile = i; }
      else if (z == L"ende") {
        tiefe--;
        if (tiefe == 0) return i;
      }
    }
    return -1;
  }
  bool block(const std::vector<std::wstring>& zeilen, int von, int bis) {
    for (int i = von; i < bis; i++) {
      if (!fehler.empty()) return false;
      if (++schritte > 20000) {
        fehler = L"Stopp! Das Programm läuft zu lange (über 20000 Schritte). "
                 L"Vielleicht eine Endlos-Schleife?";
        return false;
      }
      std::wstring roh = trimW(zeilen[i]);
      if (roh.empty() || roh[0] == L'#') continue;
      std::wstring z = lowerW(roh);
      auto restNach = [&](const wchar_t* wort) {
        return trimW(roh.substr(wcslen(wort)));
      };
      if (z.rfind(L"zeige", 0) == 0 && (z.size() == 5 || iswspace(z[5]))) {
        Parser p(restNach(L"zeige"), &vars);
        Wert w = p.ausdruck();
        if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
        ausgabe(w.alsText());
      } else if (z.rfind(L"setze ", 0) == 0) {
        std::wstring rest = restNach(L"setze");
        size_t auf = lowerW(rest).find(L" auf ");
        size_t gleich = rest.find(L'=');
        std::wstring name, ausdruckText;
        if (auf != std::wstring::npos) {
          name = trimW(rest.substr(0, auf));
          ausdruckText = rest.substr(auf + 5);
        } else if (gleich != std::wstring::npos) {
          name = trimW(rest.substr(0, gleich));
          ausdruckText = rest.substr(gleich + 1);
        } else {
          fehler = L"Zeile " + std::to_wstring(i + 1) +
                   L": So geht es: setze punkte auf 0";
          return false;
        }
        Parser p(ausdruckText, &vars);
        Wert w = p.ausdruck();
        if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
        vars[name] = w;
      } else if (z.rfind(L"frage ", 0) == 0) {
        std::wstring rest = restNach(L"frage");
        size_t inPos = lowerW(rest).rfind(L" in ");
        if (inPos == std::wstring::npos) {
          fehler = L"Zeile " + std::to_wstring(i + 1) +
                   L": So geht es: frage \"Wie heißt du?\" in name";
          return false;
        }
        Parser p(rest.substr(0, inPos), &vars);
        Wert frage = p.ausdruck();
        std::wstring name = trimW(rest.substr(inPos + 4));
        std::wstring antwort;
        if (!promptText(fenster, L"IN-Sprache fragt", frage.alsText(), antwort))
          antwort = L"";
        std::wstring aTrim = trimW(antwort);
        wchar_t* ende = nullptr;
        std::wstring num = aTrim;
        for (auto& c : num) if (c == L',') c = L'.';
        double zahl = wcstod(num.c_str(), &ende);
        if (!aTrim.empty() && ende && *ende == 0) vars[name] = Wert::vonZahl(zahl);
        else vars[name] = Wert::vonText(antwort);
      } else if (z.rfind(L"wenn ", 0) == 0) {
        bool hatSonst; int sonstZeile;
        int endeZeile = findeBlockEnde(zeilen, i, hatSonst, sonstZeile);
        if (endeZeile < 0) {
          fehler = L"Zeile " + std::to_wstring(i + 1) +
                   L": Jedes „wenn“ braucht am Schluss ein „ende“.";
          return false;
        }
        std::wstring bedText = restNach(L"wenn");
        std::wstring bedLow = lowerW(bedText);
        size_t dann = bedLow.rfind(L" dann");
        if (dann != std::wstring::npos) bedText = bedText.substr(0, dann);
        Parser p(bedText, &vars);
        Wert bed = p.ausdruck();
        if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
        if (bed.alsBool()) {
          if (!block(zeilen, i + 1, hatSonst ? sonstZeile : endeZeile)) return false;
        } else if (hatSonst) {
          if (!block(zeilen, sonstZeile + 1, endeZeile)) return false;
        }
        i = endeZeile;
      } else if (z.rfind(L"wiederhole", 0) == 0) {
        bool hatSonst; int sonstZeile;
        int endeZeile = findeBlockEnde(zeilen, i, hatSonst, sonstZeile);
        if (endeZeile < 0) {
          fehler = L"Zeile " + std::to_wstring(i + 1) +
                   L": Jede Schleife braucht ein „ende“.";
          return false;
        }
        std::wstring rest = restNach(L"wiederhole");
        if (lowerW(rest).rfind(L"solange ", 0) == 0) {
          std::wstring bedText = trimW(rest.substr(8));
          while (true) {
            Parser p(bedText, &vars);
            Wert bed = p.ausdruck();
            if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
            if (!bed.alsBool()) break;
            if (!block(zeilen, i + 1, endeZeile)) return false;
            if (++schritte > 20000) { fehler = L"Stopp! Endlos-Schleife?"; return false; }
          }
        } else {
          std::wstring restLow = lowerW(rest);
          size_t mal = restLow.rfind(L" mal");
          std::wstring anzahlText = mal == std::wstring::npos ? rest : rest.substr(0, mal);
          Parser p(anzahlText, &vars);
          Wert n = p.ausdruck();
          if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
          int anzahl = (int)n.alsZahl();
          for (int k = 0; k < anzahl; k++)
            if (!block(zeilen, i + 1, endeZeile)) return false;
        }
        i = endeZeile;
      } else if (z.rfind(L"solange ", 0) == 0) {
        bool hatSonst; int sonstZeile;
        int endeZeile = findeBlockEnde(zeilen, i, hatSonst, sonstZeile);
        if (endeZeile < 0) {
          fehler = L"Zeile " + std::to_wstring(i + 1) +
                   L": Jede Schleife braucht ein „ende“.";
          return false;
        }
        std::wstring bedText = restNach(L"solange");
        while (true) {
          Parser p(bedText, &vars);
          Wert bed = p.ausdruck();
          if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
          if (!bed.alsBool()) break;
          if (!block(zeilen, i + 1, endeZeile)) return false;
          if (++schritte > 20000) { fehler = L"Stopp! Endlos-Schleife?"; return false; }
        }
        i = endeZeile;
      } else if (z == L"ende" || z == L"sonst") {
        fehler = L"Zeile " + std::to_wstring(i + 1) + L": „" + roh +
                 L"“ steht hier allein. Es gehört zu wenn/wiederhole/solange.";
        return false;
      } else {
        // Zuweisung ohne setze: name = ausdruck
        size_t gleich = roh.find(L'=');
        bool nameOk = gleich != std::wstring::npos && gleich > 0;
        if (nameOk) {
          std::wstring name = trimW(roh.substr(0, gleich));
          for (wchar_t c : name) if (!(iswalnum(c) || c == L'_')) nameOk = false;
          if (nameOk && !(gleich + 1 < roh.size() && roh[gleich + 1] == L'=')) {
            Parser p(roh.substr(gleich + 1), &vars);
            Wert w = p.ausdruck();
            if (!p.fehler.empty()) { fehler = L"Zeile " + std::to_wstring(i + 1) + L": " + p.fehler; return false; }
            vars[name] = w;
            continue;
          }
        }
        fehler = L"Zeile " + std::to_wstring(i + 1) + L": Das Wort „" +
                 roh.substr(0, roh.find(L' ')) +
                 L"“ passt hier nicht. Meintest du z. B. „zeige“, „setze“ oder „wenn“?";
        return false;
      }
    }
    return fehler.empty();
  }
};
static void codeAusfuehren(HWND h) {
  setCtrlText(h, ID_APP_BASE + 2, L"");
  std::wstring code = editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 1));
  auto zeilen = splitLines(code);
  CodeAusfuehrer aus;
  aus.fenster = h;
  aus.outputId = ID_APP_BASE + 2;
  if (aus.block(zeilen, 0, (int)zeilen.size()))
    appendOutput(h, ID_APP_BASE + 2, L"\n✓ Programm fertig.\n");
  else
    appendOutput(h, ID_APP_BASE + 2, L"\n⚠ Fehler: " + aus.fehler + L"\n");
}
static void buildKi(HWND h, AppState* st) {
  (void)st;
  makeEdit(h, L"", 14, 14, 850, 440, ID_APP_BASE + 1,
           ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  makeEdit(h, L"", 14, 468, 700, 42, ID_APP_BASE + 2);
  makeButton(h, L"Senden", 726, 468, 138, 42, ID_APP_BASE + 3);
  appendOutput(h, ID_APP_BASE + 1,
    L"🤖 Hallo " + g_set.benutzer + L"! Ich bin die 808-KI – ein kleines Modell, "
    L"das komplett offline auf deinem PC läuft, ohne API-Key.\n"
    L"Frag mich etwas, z. B. „Was kannst du?“, „Was ist 12 mal 8?“ oder "
    L"„Öffne BlockWelt“.\n\n");
  SetFocus(GetDlgItem(h, ID_APP_BASE + 2));
}
static void kiAntwort(HWND h, const std::wstring& frageRaw) {
  std::wstring frage = lowerW(frageRaw);
  auto enthaelt = [&](const wchar_t* w) { return frage.find(w) != std::wstring::npos; };
  std::wstring antwort;
  // Mathe erkennen
  bool matheVersuch = false;
  for (wchar_t c : frage) if (iswdigit(c)) matheVersuch = true;
  if (enthaelt(L"öffne") || enthaelt(L"oeffne") || enthaelt(L"starte")) {
    for (auto& a : APPS) {
      if (frage.find(lowerW(a.titel)) != std::wstring::npos ||
          frage.find(utf8ToWide(a.id)) != std::wstring::npos) {
        antwort = L"Ich öffne " + std::wstring(a.titel) + L" für dich! 🚀";
        appendOutput(h, ID_APP_BASE + 1, L"🤖 " + antwort + L"\n\n");
        openApp(a.id);
        return;
      }
    }
    antwort = L"Welche App soll ich öffnen? Sag z. B. „Öffne Dateien“ oder „Öffne IN-Store“.";
  } else if (enthaelt(L"installier")) {
    antwort = L"Apps installierst du im IN-Store. Ich öffne ihn für dich! 🛍";
    appendOutput(h, ID_APP_BASE + 1, L"🤖 " + antwort + L"\n\n");
    openApp("store");
    return;
  } else if (enthaelt(L"hallo") || enthaelt(L"hi ") || frage == L"hi") {
    antwort = L"Hallo " + g_set.benutzer + L"! 👋 Was soll ich für dich tun?";
  } else if (enthaelt(L"was kannst du") || enthaelt(L"hilfe")) {
    antwort = L"Ich kann Apps öffnen, rechnen, Datum und Uhrzeit sagen, Witze erzählen "
              L"und IN-OS erklären. Ich laufe komplett offline und bin ehrlich kein "
              L"ChatGPT – Wetter und Nachrichten kenne ich nicht.";
  } else if (enthaelt(L"uhr") || enthaelt(L"zeit")) {
    antwort = L"Es ist " + uhrText() + L" Uhr (" + g_set.zeitzone + L").";
  } else if (enthaelt(L"datum") || enthaelt(L"welcher tag")) {
    antwort = L"Heute ist " + datumText(true) + L".";
  } else if (enthaelt(L"witz")) {
    static const wchar_t* witze[] = {
      L"Warum mögen Programmierer den Dunkelmodus? Weil Licht Bugs anzieht! 🐛",
      L"Was sagt ein Bit zum anderen? Wir treffen uns im Bus! 🚌",
      L"Warum ist der Computer so müde? Er hatte zu viele Tabs offen! 😴"};
    antwort = witze[rand() % 3];
  } else if (enthaelt(L"minecraft") || enthaelt(L"blockwelt")) {
    antwort = L"BlockWelt ist unser Voxel-Spiel im IN-Store, nativ in C++/OpenGL. "
              L"Es bringt eigene Texturen mit; Original-Texturen kannst du im Spiel "
              L"mit Taste T aus deiner eigenen Minecraft-Installation importieren. "
              L"Herunterladen tue ich keine fremden Spieldateien.";
  } else if (enthaelt(L"in-sprache") || enthaelt(L"programmieren") || enthaelt(L"code")) {
    antwort = L"IN-Sprache ist deutsch und einfach: zeige \"Hallo\", setze punkte auf 0, "
              L"wiederhole 5 mal … ende. Öffne IN-Code und probiere die Beispiele!";
  } else if (enthaelt(L"wer bist du") || enthaelt(L"dein name")) {
    antwort = L"Ich bin die 808-KI von 808 FORGE – ein kleines Offline-Modell in IN-OS.";
  } else if (enthaelt(L"danke")) {
    antwort = L"Gern geschehen! 😊";
  } else if (matheVersuch) {
    std::wstring ausdruck;
    for (wchar_t c : frageRaw)
      if (iswdigit(c) || c == L'+' || c == L'-' || c == L'*' || c == L'/' ||
          c == L'(' || c == L')' || c == L'.' || c == L',' || c == L'%' || c == L'^')
        ausdruck += c;
    // "12 mal 8" / "12 durch 4"
    std::wstring f2 = frage;
    size_t p;
    if ((p = f2.find(L"mal")) != std::wstring::npos) {
      std::wstring links, rechts;
      for (size_t i = 0; i < p; i++) if (iswdigit(f2[i]) || f2[i] == L',' || f2[i] == L'.') links += f2[i];
      for (size_t i = p + 3; i < f2.size(); i++) if (iswdigit(f2[i]) || f2[i] == L',' || f2[i] == L'.') rechts += f2[i];
      if (!links.empty() && !rechts.empty()) ausdruck = links + L"*" + rechts;
    }
    double ergebnis; std::wstring fehler;
    if (!ausdruck.empty() && rechneText(ausdruck, ergebnis, fehler))
      antwort = L"Das ergibt " + Wert::vonZahl(ergebnis).alsText() + L". 🧮";
    else
      antwort = L"Die Rechnung habe ich nicht verstanden. Schreib z. B. „12 * 8 + 5“.";
  } else {
    antwort = L"Das weiß ich ehrlich nicht – ich bin ein kleines Offline-Modell. "
              L"Frag mich nach Apps, Mathe, Uhrzeit oder einem Witz, oder sag „Hilfe“.";
  }
  appendOutput(h, ID_APP_BASE + 1, L"🤖 " + antwort + L"\n\n");
}
static void buildTerminal(HWND h, AppState* st) {
  (void)st;
  makeEdit(h, L"", 14, 14, 850, 470, ID_APP_BASE + 1,
           ES_MULTILINE | ES_READONLY | WS_VSCROLL);
  makeLabel(h, lowerW(g_set.benutzer) + L"@in-os:~$", 14, 500, 220, 28);
  makeEdit(h, L"", 240, 496, 540, 38, ID_APP_BASE + 2);
  makeButton(h, L"Ausführen", 792, 496, 96, 38, ID_APP_BASE + 3);
  appendOutput(h, ID_APP_BASE + 1,
    L"IN-OS Terminal – tippe „hilfe“ für alle Befehle.\n\n");
  SetFocus(GetDlgItem(h, ID_APP_BASE + 2));
}
static void terminalBefehl(HWND h, const std::wstring& befehlRaw) {
  std::wstring befehl = trimW(befehlRaw);
  std::wstring low = lowerW(befehl);
  appendOutput(h, ID_APP_BASE + 1, L"> " + befehl + L"\n");
  if (low == L"hilfe" || low == L"help") {
    appendOutput(h, ID_APP_BASE + 1,
      L"Befehle: hilfe · datum · uhr · echo <text> · apps · oeffne <app> · "
      L"rechner <ausdruck> · cls · version\n\n");
  } else if (low == L"datum") appendOutput(h, ID_APP_BASE + 1, datumText(true) + L"\n\n");
  else if (low == L"uhr" || low == L"zeit") appendOutput(h, ID_APP_BASE + 1, uhrText() + L" Uhr\n\n");
  else if (low.rfind(L"echo ", 0) == 0) appendOutput(h, ID_APP_BASE + 1, befehl.substr(5) + L"\n\n");
  else if (low == L"apps") {
    std::wstring t;
    for (auto* a : sichtbareApps()) t += std::wstring(a->titel) + L"  ";
    appendOutput(h, ID_APP_BASE + 1, t + L"\n\n");
  } else if (low.rfind(L"oeffne ", 0) == 0 || low.rfind(L"öffne ", 0) == 0) {
    std::wstring name = trimW(low.substr(low.find(L' ') + 1));
    bool gefunden = false;
    for (auto& a : APPS) {
      if (lowerW(a.titel) == name || utf8ToWide(a.id) == name) {
        appendOutput(h, ID_APP_BASE + 1, L"Öffne " + std::wstring(a.titel) + L" …\n\n");
        openApp(a.id);
        gefunden = true;
        break;
      }
    }
    if (!gefunden) appendOutput(h, ID_APP_BASE + 1, L"App nicht gefunden. Tippe „apps“.\n\n");
  } else if (low.rfind(L"rechner ", 0) == 0) {
    double erg; std::wstring fehler;
    if (rechneText(befehl.substr(8), erg, fehler))
      appendOutput(h, ID_APP_BASE + 1, L"= " + Wert::vonZahl(erg).alsText() + L"\n\n");
    else appendOutput(h, ID_APP_BASE + 1, L"Fehler: " + fehler + L"\n\n");
  } else if (low == L"cls" || low == L"clear") {
    setCtrlText(h, ID_APP_BASE + 1, L"");
  } else if (low == L"version") {
    appendOutput(h, ID_APP_BASE + 1,
      L"IN-OS " + utf8ToWide(INOS_VERSION) + L" (Build " + utf8ToWide(INOS_BUILD_SHORT) +
      L") · 808 FORGE · nativ in C++/Win32\nBenutzer: " + g_set.benutzer + L"\n\n");
  } else if (!low.empty()) {
    appendOutput(h, ID_APP_BASE + 1, L"Unbekannter Befehl. Tippe „hilfe“.\n\n");
  }
}

// ---------------- Kleine Programme ----------------
static void buildRechner(HWND h, AppState* st) {
  st->text = L"0";
  makeEdit(h, L"0", 16, 16, 332, 56, ID_APP_BASE + 1, ES_RIGHT | ES_READONLY);
  static const wchar_t* tasten[] = {
    L"C", L"(", L")", L"÷",
    L"7", L"8", L"9", L"×",
    L"4", L"5", L"6", L"−",
    L"1", L"2", L"3", L"+",
    L"0", L",", L"⌫", L"="};
  for (int i = 0; i < 20; i++) {
    int x = 16 + (i % 4) * 86, y = 88 + (i / 4) * 76;
    makeButton(h, tasten[i], x, y, 78, 66, ID_APP_BASE + 10 + i);
  }
}
static void buildZeichnen(HWND h, AppState* st) {
  HDC dc = GetDC(h);
  st->bmp = CreateCompatibleBitmap(dc, 1200, 800);
  HDC mem = CreateCompatibleDC(dc);
  HGDIOBJ ob = SelectObject(mem, st->bmp);
  fillRectC(mem, {0, 0, 1200, 800}, RGB(255,255,255));
  SelectObject(mem, ob);
  DeleteDC(mem);
  ReleaseDC(h, dc);
  st->farbe = RGB(30, 30, 30);
  st->a = 4; // Pinselgröße
  static const COLORREF farben[] = {RGB(30,30,30), RGB(220,38,38), RGB(37,99,235),
                                    RGB(22,163,74), RGB(234,179,8), RGB(168,85,247)};
  static const wchar_t* namen[] = {L"Schwarz", L"Rot", L"Blau", L"Grün", L"Gelb", L"Lila"};
  for (int i = 0; i < 6; i++)
    makeButton(h, namen[i], 14 + i * 92, 12, 86, 38, ID_APP_BASE + 10 + i);
  makeButton(h, L"Dicker", 574, 12, 90, 38, ID_APP_BASE + 20);
  makeButton(h, L"Dünner", 672, 12, 90, 38, ID_APP_BASE + 21);
  makeButton(h, L"Löschen", 14, 58, 110, 38, ID_APP_BASE + 22);
  makeButton(h, L"Als Bild speichern", 132, 58, 200, 38, ID_APP_BASE + 23);
  makeLabel(h, L"Mit der Maus im weißen Feld malen.", 348, 66, 400, 24);
}
static void buildMusik(HWND h, AppState* st) {
  (void)st;
  makeLabel(h, L"Tippe auf die Tasten – jeder Ton klingt echt über den PC-Lautsprecher.", 14, 14, 480, 44);
  static const wchar_t* noten[] = {L"C", L"D", L"E", L"F", L"G", L"A", L"H", L"C'"};
  for (int i = 0; i < 8; i++)
    makeButton(h, noten[i], 14 + (i % 4) * 118, 70 + (i / 4) * 110, 108, 100, ID_APP_BASE + 10 + i);
  makeButton(h, L"▶ Melodie spielen", 14, 310, 240, 48, ID_APP_BASE + 20);
}
static DWORD WINAPI tonThread(LPVOID p) { Beep((int)(INT_PTR)p, 350); return 0; }
static DWORD WINAPI melodieThread(LPVOID) {
  static const int ton[] = {523, 587, 659, 784, 659, 587, 523, 440, 523, 659, 784, 1047};
  for (int f : ton) { Beep(f, 260); Sleep(40); }
  return 0;
}
static void buildUhr(HWND h, AppState* st) {
  st->a = 0; st->flag = false; st->startTick = 0; st->b = 0;
  makeButton(h, L"Stoppuhr Start/Stopp", 24, 220, 220, 46, ID_APP_BASE + 1);
  makeButton(h, L"Stoppuhr Null", 256, 220, 170, 46, ID_APP_BASE + 2);
  makeLabel(h, L"Timer (Minuten):", 24, 300, 160, 28);
  makeEdit(h, L"1", 190, 296, 80, 36, ID_APP_BASE + 3);
  makeButton(h, L"Timer Starten", 282, 296, 170, 42, ID_APP_BASE + 4);
}
static void buildZahlen(HWND h, AppState* st) {
  st->a = 1 + rand() % 100;
  st->b = 0;
  makeLabel(h, L"Ich denke an eine Zahl zwischen 1 und 100. Rate mal!", 24, 24, 460, 44);
  makeEdit(h, L"", 24, 84, 160, 42, ID_APP_BASE + 1);
  makeButton(h, L"Raten", 196, 84, 130, 42, ID_APP_BASE + 2);
  makeButton(h, L"Neues Spiel", 338, 84, 150, 42, ID_APP_BASE + 3);
  makeLabel(h, L"", 24, 146, 460, 80, ID_APP_BASE + 4);
  SetFocus(GetDlgItem(h, ID_APP_BASE + 1));
}
static void buildNotizen(HWND h, AppState* st) {
  (void)st;
  makeList(h, 14, 14, 300, 430, ID_APP_BASE + 1);
  makeEdit(h, L"", 328, 14, 540, 430, ID_APP_BASE + 2,
           ES_MULTILINE | WS_VSCROLL | ES_WANTRETURN);
  makeButton(h, L"Neue Notiz", 14, 458, 140, 42, ID_APP_BASE + 3);
  makeButton(h, L"Speichern", 162, 458, 140, 42, ID_APP_BASE + 4);
  makeButton(h, L"Löschen", 328, 458, 140, 42, ID_APP_BASE + 5);
  // Notizen laden: Titelzeilen in Liste, Inhalt in Datei mit Trennzeichen
  std::wstring t;
  HWND list = GetDlgItem(h, ID_APP_BASE + 1);
  if (readFileUtf8(g_datenDir + L"\\inos-notizen.txt", t) && !trimW(t).empty()) {
    size_t pos = 0;
    while (pos < t.size()) {
      size_t trenner = t.find(L"\n---\n", pos);
      std::wstring notiz = t.substr(pos, trenner == std::wstring::npos ? std::wstring::npos : trenner - pos);
      auto zeilen = splitLines(notiz);
      std::wstring titel = zeilen.empty() ? L"Notiz" : trimW(zeilen[0]);
      if (titel.empty()) titel = L"Notiz";
      if (titel.size() > 36) titel = titel.substr(0, 36) + L"…";
      SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)titel.c_str());
      if (trenner == std::wstring::npos) break;
      pos = trenner + 5;
    }
  }
  if (SendMessageW(list, LB_GETCOUNT, 0, 0) == 0)
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)L"Meine erste Notiz");
}
static std::vector<std::wstring> notizenLaden() {
  std::vector<std::wstring> out;
  std::wstring t;
  if (readFileUtf8(g_datenDir + L"\\inos-notizen.txt", t) && !trimW(t).empty()) {
    size_t pos = 0;
    while (pos < t.size()) {
      size_t trenner = t.find(L"\n---\n", pos);
      out.push_back(t.substr(pos, trenner == std::wstring::npos ? std::wstring::npos : trenner - pos));
      if (trenner == std::wstring::npos) break;
      pos = trenner + 5;
    }
  }
  if (out.empty()) out.push_back(L"Meine erste Notiz\nSchreib hier etwas …");
  return out;
}
static void notizenSpeichern(const std::vector<std::wstring>& notizen) {
  std::wstring t;
  for (size_t i = 0; i < notizen.size(); i++) {
    if (i) t += L"\n---\n";
    t += notizen[i];
  }
  writeFileUtf8(g_datenDir + L"\\inos-notizen.txt", t);
}
static void buildPasswort(HWND h, AppState* st) {
  (void)st;
  makeLabel(h, L"Länge:", 24, 24, 80, 28);
  makeEdit(h, L"16", 110, 20, 80, 36, ID_APP_BASE + 1);
  makeButton(h, L"🎲 Erzeugen", 204, 20, 160, 40, ID_APP_BASE + 2);
  makeEdit(h, L"", 24, 84, 460, 44, ID_APP_BASE + 3, ES_READONLY);
  makeButton(h, L"Kopieren", 24, 144, 160, 44, ID_APP_BASE + 4);
  makeLabel(h, L"Das Passwort wird lokal erzeugt und nirgends hingeschickt.", 24, 206, 460, 44);
}
static void buildSnake(HWND h, AppState* st) {
  st->punkte = {{10, 10}, {9, 10}, {8, 10}};
  st->a = 1; st->b = 0; // Richtung
  st->c = 15; st->d = 10; // Apfel
  st->flag = false; // läuft?
  makeLabel(h, L"Pfeiltasten oder WASD · Leertaste = Start/Pause", 14, 10, 600, 24);
  SetFocus(h);
}
static void buildRennen(HWND h, AppState* st) {
  st->a = 300; // Auto-X
  st->b = 0;   // Punkte
  st->c = 4;   // Tempo
  st->flag = false;
  st->hindernisse.clear();
  makeLabel(h, L"Links/Rechts oder A/D ausweichen · Leertaste = Start/Pause", 14, 10, 600, 24);
  SetFocus(h);
}

// ---------------- App-Aktionen ----------------
static void taskmanagerRefresh(HWND h, AppState* st) {
  HWND list = GetDlgItem(h, ID_APP_BASE + 1);
  if (!list) return;
  int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  st->items.clear();
  for (auto& lauf : g_laufend) {
    if (!IsWindow(lauf.hwnd)) continue;
    st->items.push_back(utf8ToWide(lauf.appId));
    SendMessageW(list, LB_ADDSTRING, 0,
                 (LPARAM)(lauf.titel + (IsWindowVisible(lauf.hwnd) ? L"" : L"  (minimiert)")).c_str());
  }
  if (sel >= 0 && sel < (int)st->items.size()) SendMessageW(list, LB_SETCURSEL, sel, 0);
  MEMORYSTATUSEX mem = {}; mem.dwLength = sizeof(mem);
  GlobalMemoryStatusEx(&mem);
  PROCESS_MEMORY_COUNTERS pmc = {};
  pmc.cb = sizeof(pmc);
  GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
  wchar_t info[384];
  swprintf(info, 384,
           L"IN-OS-Speicher: %llu MB · Windows frei: %llu / %llu MB · "
           L"CPU-Last Windows: %lu %%",
           (unsigned long long)(pmc.WorkingSetSize / 1048576),
           (unsigned long long)(mem.ullAvailPhys / 1048576),
           (unsigned long long)(mem.ullTotalPhys / 1048576),
           (unsigned long)mem.dwMemoryLoad);
  setCtrlText(h, ID_APP_BASE + 4, info);
}
static void buildTaskmanager(HWND h, AppState* st) {
  makeLabel(h, L"Laufende IN-OS-Apps", 14, 12, 700, 28);
  makeList(h, 14, 48, 860, 380, ID_APP_BASE + 1);
  makeButton(h, L"Task beenden", 14, 442, 200, 44, ID_APP_BASE + 2);
  makeButton(h, L"Aktualisieren", 228, 442, 200, 44, ID_APP_BASE + 3);
  makeLabel(h, L"", 14, 500, 860, 28, ID_APP_BASE + 4);
  taskmanagerRefresh(h, st);
}
static void zwischenablageRefresh(HWND h) {
  std::wstring text = L"(leer oder kein Text)";
  if (OpenClipboard(h)) {
    HANDLE daten = GetClipboardData(CF_UNICODETEXT);
    if (daten) {
      wchar_t* p = (wchar_t*)GlobalLock(daten);
      if (p && *p) text = p;
      if (p) GlobalUnlock(daten);
    }
    CloseClipboard();
  }
  std::wstring crlf;
  for (wchar_t c : text) { if (c == L'\n') crlf += L"\r\n"; else if (c != L'\r') crlf += c; }
  setCtrlText(h, ID_APP_BASE + 1, crlf);
}
static void buildZwischenablage(HWND h, AppState* st) {
  (void)st;
  makeLabel(h, L"Text in der Windows-Zwischenablage (Strg+C / Strg+V geht in IN-OS)", 14, 12, 860, 28);
  makeEdit(h, L"", 14, 48, 860, 380, ID_APP_BASE + 1,
           ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN);
  makeButton(h, L"Aktualisieren", 14, 442, 200, 44, ID_APP_BASE + 2);
  makeButton(h, L"Text kopieren", 228, 442, 200, 44, ID_APP_BASE + 3);
  makeButton(h, L"Leeren", 442, 442, 160, 44, ID_APP_BASE + 4);
  zwischenablageRefresh(h);
}
static void appCommand(HWND h, AppState* st, int id, int code) {
  int n = id - ID_APP_BASE;
  if (st->id == "dateien") {
    if (n == 2 && code == LBN_DBLCLK) dateienOeffnen(h, st);
    else if (n == 3) {
      size_t p = st->path.find_last_of(L"\\/");
      if (p != std::wstring::npos && st->path.size() > g_datenDir.size()) {
        st->path = st->path.substr(0, p);
        dateienRefresh(h, st);
      }
    } else if (n == 4) dateienOeffnen(h, st);
    else if (n == 5) {
      std::wstring name = L"Neue Datei.txt";
      if (promptText(h, L"Neue Textdatei", L"Dateiname:", name) && !trimW(name).empty()) {
        name = trimW(name);
        if (lowerW(name).find(L".txt") == std::wstring::npos) name += L".txt";
        writeFileUtf8(st->path + L"\\" + name, L"");
        dateienRefresh(h, st);
      }
    } else if (n == 6) {
      std::wstring name = L"Neuer Ordner";
      if (promptText(h, L"Neuer Ordner", L"Ordnername:", name) && !trimW(name).empty()) {
        CreateDirectoryW((st->path + L"\\" + trimW(name)).c_str(), nullptr);
        dateienRefresh(h, st);
      }
    } else if (n == 7) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 2);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size()) {
        std::wstring name = st->items[sel].substr(2);
        std::wstring voll = st->path + L"\\" + name;
        if (MessageBoxW(h, (L"Wirklich löschen?\n" + voll).c_str(), L"Löschen",
                        MB_YESNO | MB_ICONWARNING) == IDYES) {
          if (st->items[sel][0] == L'D') RemoveDirectoryW(voll.c_str());
          else DeleteFileW(voll.c_str());
          dateienRefresh(h, st);
        }
      }
    } else if (n == 8) dateienRefresh(h, st);
    else if (n == 12) {
      std::wstring ziel = trimW(ctrlText(h, ID_APP_BASE + 1));
      std::wstring lowZiel = lowerW(ziel), lowDaten = lowerW(g_datenDir);
      if (dirExistsW(ziel) && lowZiel.rfind(lowDaten, 0) == 0) {
        st->path = ziel;
        dateienRefresh(h, st);
      } else {
        MessageBoxW(h, L"Dieser Ordner geht nicht. IN-OS-Dateien bleiben ehrlich "
                       L"innerhalb des Daten-Ordners.", L"Dateien",
                    MB_OK | MB_ICONWARNING);
        dateienRefresh(h, st);
      }
    } else if (n == 9 || n == 10 || n == 11) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 2);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel < 0 || sel >= (int)st->items.size()) return;
      std::wstring name = st->items[sel].substr(2);
      std::wstring voll = st->path + L"\\" + name;
      if (n == 9) {
        std::wstring neu = name;
        if (promptText(h, L"Umbenennen", L"Neuer Name:", neu) && desktopNameOk(neu)) {
          if (MoveFileW(voll.c_str(), (st->path + L"\\" + trimW(neu)).c_str()))
            dateienRefresh(h, st);
          else MessageBoxW(h, L"Umbenennen ging nicht.", L"Dateien", MB_OK | MB_ICONWARNING);
        }
      } else if (n == 10) {
        if (OpenClipboard(h)) {
          EmptyClipboard();
          HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (voll.size() + 1) * sizeof(wchar_t));
          if (mem) {
            wchar_t* ziel = (wchar_t*)GlobalLock(mem);
            wcscpy(ziel, voll.c_str());
            GlobalUnlock(mem);
            SetClipboardData(CF_UNICODETEXT, mem);
          }
          CloseClipboard();
          notify(L"Pfad kopiert 📋", name);
        }
      } else {
        WIN32_FILE_ATTRIBUTE_DATA fad = {};
        std::wstring info = name + L"\nPfad: " + voll + L"\n";
        if (GetFileAttributesExW(voll.c_str(), GetFileExInfoStandard, &fad)) {
          ULARGE_INTEGER gr;
          gr.LowPart = fad.nFileSizeLow; gr.HighPart = fad.nFileSizeHigh;
          info += (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    ? L"Typ: Ordner\n"
                    : L"Größe: " + std::to_wstring(gr.QuadPart) + L" Bytes\n";
          SYSTEMTIME stime;
          FileTimeToSystemTime(&fad.ftLastWriteTime, &stime);
          wchar_t buf[96];
          swprintf(buf, 96, L"Geändert: %02d.%02d.%d %02d:%02d (UTC)",
                   stime.wDay, stime.wMonth, stime.wYear, stime.wHour, stime.wMinute);
          info += buf;
        }
        MessageBoxW(h, info.c_str(), L"Eigenschaften", MB_OK | MB_ICONINFORMATION);
      }
    }
  } else if (st->id == "editor") {
    if (n == 3) {
      st->path.clear();
      setCtrlText(h, ID_APP_BASE + 1, L"Neues Dokument");
      setCtrlText(h, ID_APP_BASE + 2, L"");
    } else if (n == 4) {
      std::wstring pfad = st->path;
      if (dateiDialog(h, false, pfad)) {
        st->path = pfad;
        std::wstring inhalt;
        readFileUtf8(pfad, inhalt);
        std::wstring crlf;
        for (wchar_t c : inhalt) { if (c == L'\n') crlf += L"\r\n"; else if (c != L'\r') crlf += c; }
        setCtrlText(h, ID_APP_BASE + 2, crlf);
        setCtrlText(h, ID_APP_BASE + 1, pfad);
      }
    } else if (n == 5 || n == 6) {
      std::wstring pfad = st->path;
      if (n == 6 || pfad.empty()) {
        if (pfad.empty()) pfad = g_datenDir + L"\\Neues Dokument.txt";
        if (!dateiDialog(h, true, pfad)) return;
      }
      if (writeFileUtf8(pfad, editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 2)))) {
        st->path = pfad;
        setCtrlText(h, ID_APP_BASE + 1, pfad);
        MessageBoxW(h, L"Gespeichert. 💾", L"Editor", MB_OK | MB_ICONINFORMATION);
      } else {
        MessageBoxW(h, L"Speichern ging nicht. Ist der Ordner vorhanden?", L"Editor",
                    MB_OK | MB_ICONERROR);
      }
    }
  } else if (st->id == "browser") {
    IWebBrowser2* wb = (st->browserAktiv >= 0 &&
                        st->browserAktiv < (int)st->browserTabs.size())
                       ? st->browserTabs[st->browserAktiv] : nullptr;
    if (n == 6) browserNavigieren(h, st, ctrlText(h, ID_APP_BASE + 5));
    else if (n == 1 && wb) wb->GoBack();
    else if (n == 2 && wb) wb->GoForward();
    else if (n == 3 && wb) wb->Refresh();
    else if (n == 4) browserNavigieren(h, st, L"https://duckduckgo.com/");
    else if (n == 7) browserTabErstellen(h, st, L"https://duckduckgo.com/");
    else if (n == 8 && wb) {
      wb->Stop();
      if (st->browserAktiv < (int)st->browserHosts.size() &&
          IsWindow(st->browserHosts[st->browserAktiv]))
        DestroyWindow(st->browserHosts[st->browserAktiv]);
      wb->Release();
      st->browserTabs.erase(st->browserTabs.begin() + st->browserAktiv);
      st->browserHosts.erase(st->browserHosts.begin() + st->browserAktiv);
      st->browserUrls.erase(st->browserUrls.begin() + st->browserAktiv);
      st->browserAktiv = std::min(st->browserAktiv, (int)st->browserTabs.size() - 1);
      if (st->browserTabs.empty()) browserTabErstellen(h, st, L"about:blank");
      else browserTabZeigen(h, st);
    } else if (n == 9) {
      std::wstring url = trimW(ctrlText(h, ID_APP_BASE + 5));
      if (!url.empty()) {
        std::wstring alt;
        readFileUtf8(g_datenDir + L"\browser-lesezeichen.txt", alt);
        if (alt.find(url) == std::wstring::npos) {
          writeFileUtf8(g_datenDir + L"\browser-lesezeichen.txt", alt + url + L"\n");
          SendMessageW(GetDlgItem(h, ID_APP_BASE + 10), CB_ADDSTRING, 0, (LPARAM)url.c_str());
        }
        notify(L"Lesezeichen gespeichert ★", url);
      }
    } else if (n == 10 && code == CBN_SELCHANGE) {
      HWND combo = GetDlgItem(h, ID_APP_BASE + 10);
      int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
      if (sel >= 0) {
        wchar_t buf[1024] = {0};
        SendMessageW(combo, CB_GETLBTEXT, sel, (LPARAM)buf);
        browserNavigieren(h, st, buf);
      }
    } else if (n == 11) {
      std::wstring pfad = g_datenDir + L"\\browser-verlauf.txt";
      if (!fileExistsW(pfad)) writeFileUtf8(pfad, L"(noch leer)\n");
      openEditorFile(pfad);
    } else if (n == 13 && code == CBN_SELCHANGE) {
      int sel = (int)SendMessageW(GetDlgItem(h, ID_APP_BASE + 13), CB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->browserTabs.size()) {
        st->browserAktiv = sel;
        browserTabZeigen(h, st);
      }
    } else if (n == 14) browserNavigieren(h, st, L"https://informer808.de/");
  } else if (st->id == "store") {
    HWND list = GetDlgItem(h, ID_APP_BASE + 1);
    int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
    if (n == 1 && code == LBN_SELCHANGE) { storeRefresh(h, st); return; }
    if (sel < 0 || sel >= (int)st->items.size()) return;
    std::string appId = wideToUtf8(st->items[sel]);
    const AppDef* a = appDef(appId);
    if (!a) return;
    if (n == 3) {
      g_set.installiert.insert(appId);
      settingsSave();
      storeRefresh(h, st);
      desktopRefresh();
      MessageBoxW(h, (std::wstring(a->titel) + L" ist installiert und liegt jetzt auf dem Desktop.").c_str(),
                  L"IN-Store", MB_OK | MB_ICONINFORMATION);
    } else if (n == 4) {
      if (!g_set.installiert.count(appId)) {
        g_set.installiert.insert(appId);
        settingsSave();
        storeRefresh(h, st);
        desktopRefresh();
      }
      openApp(appId);
    } else if (n == 5) {
      g_set.installiert.erase(appId);
      settingsSave();
      storeRefresh(h, st);
      desktopRefresh();
    }
  } else if (st->id == "einstellungen") {
    if (n == 100 && code == LBN_SELCHANGE) {
      int sel = (int)SendMessageW(GetDlgItem(h, ID_APP_BASE + 100), LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel != st->a) {
        st->a = sel;
        clearChildren(h);
        buildEinstellungen(h, st);
        shiftControlsUnderTitle(h, st);
        InvalidateRect(h, nullptr, TRUE);
      }
      return;
    }
    if (st->a == 0) { // System
      if (n == 3) { g_set.benachrichtigungen = ctrlChecked(h, ID_APP_BASE + 3); settingsSave(); }
      else if (n == 5 || n == 15) {
        int wert = 100;
        if (n == 5) {
          HWND hell = GetDlgItem(h, ID_APP_BASE + 4);
          if (hell) wert = (int)SendMessageW(hell, TBM_GETPOS, 0, 0);
        }
        HDC dc = GetDC(nullptr);
        WORD ramp[3][256];
        for (int i = 0; i < 256; i++) {
          int v = std::max(0, std::min(65535, i * 257 * wert / 100));
          ramp[0][i] = ramp[1][i] = ramp[2][i] = (WORD)v;
        }
        if (!SetDeviceGammaRamp(dc, ramp))
          MessageBoxW(h, L"Helligkeit geht auf diesem Bildschirm/Treiber ehrlich nicht.",
                      L"Einstellungen", MB_OK | MB_ICONWARNING);
        ReleaseDC(nullptr, dc);
      }
      else if (n == 6) openApp("taskmanager");
      else if (n == 7) openApp("zwischenablage");
      else if (n == 9) {
        g_set.benachrichtigungen = ctrlChecked(h, ID_APP_BASE + 3);
        settingsSave();
        MessageBoxW(h, L"Einstellungen gespeichert. ✓", L"Einstellungen",
                    MB_OK | MB_ICONINFORMATION);
      }
    } else if (st->a == 1) { // Anzeige
      if (n == 9) {
        HWND bg = GetDlgItem(h, ID_APP_BASE + 4);
        HWND ak = GetDlgItem(h, ID_APP_BASE + 5);
        HWND tz = GetDlgItem(h, ID_APP_BASE + 8);
        if (bg) g_set.hintergrund = (int)SendMessageW(bg, CB_GETCURSEL, 0, 0);
        if (ak) {
          int i = (int)SendMessageW(ak, CB_GETCURSEL, 0, 0);
          if (i >= 0 && i < AKZENT_ANZAHL) g_set.akzent = AKZENTE[i].farbe;
        }
        g_set.hell = ctrlChecked(h, ID_APP_BASE + 6);
        g_set.uhr12 = ctrlChecked(h, ID_APP_BASE + 7);
        static const wchar_t* zonen[] = {L"Europe/Berlin", L"Europe/Vienna",
                                         L"Europe/Zurich", L"Europe/London", L"UTC"};
        if (tz) {
          int i = (int)SendMessageW(tz, CB_GETCURSEL, 0, 0);
          if (i >= 0 && i < 5) g_set.zeitzone = zonen[i];
        }
        settingsSave();
        desktopRefresh();
        InvalidateRect(h, nullptr, TRUE);
        MessageBoxW(h, L"Einstellungen gespeichert. ✓", L"Einstellungen",
                    MB_OK | MB_ICONINFORMATION);
      }
    } else if (st->a == 2) { // Benutzer
      if (n == 9) {
        std::wstring name = trimW(ctrlText(h, ID_APP_BASE + 1));
        if (name.empty()) {
          MessageBoxW(h, L"Bitte einen Benutzernamen eingeben.", L"Einstellungen",
                      MB_OK | MB_ICONWARNING);
          return;
        }
        g_set.benutzer = name;
        std::wstring pw = ctrlText(h, ID_APP_BASE + 2);
        if (!pw.empty()) g_set.passwort = pw;
        if (ctrlChecked(h, ID_APP_BASE + 3)) g_set.passwort.clear();
        settingsSave();
        desktopRefresh();
        MessageBoxW(h, L"Einstellungen gespeichert. ✓", L"Einstellungen",
                    MB_OK | MB_ICONINFORMATION);
      }
    } else if (st->a == 3) { // Apps
      HWND list = GetDlgItem(h, ID_APP_BASE + 1);
      int sel = list ? (int)SendMessageW(list, LB_GETCURSEL, 0, 0) : -1;
      if (n == 6) openApp("store");
      else if ((n == 4 || n == 5) && sel >= 0 && sel < (int)st->items.size()) {
        std::string appId = wideToUtf8(st->items[sel]);
        const AppDef* a = appDef(appId);
        if (!a) return;
        if (n == 4) {
          if (a->store && !g_set.installiert.count(appId)) {
            g_set.installiert.insert(appId);
            settingsSave(); desktopRefreshItems(); desktopRefresh();
          }
          openApp(appId);
        } else {
          if (!a->store) {
            MessageBoxW(h, L"System-Apps kann man nicht deinstallieren. "
                           L"IN-OS selbst geht unter Info.", L"Apps",
                        MB_OK | MB_ICONINFORMATION);
            return;
          }
          g_set.installiert.erase(appId);
          settingsSave(); desktopRefreshItems(); desktopRefresh();
          clearChildren(h);
          buildEinstellungen(h, st);
          shiftControlsUnderTitle(h, st);
          notify(L"App deinstalliert", a->titel);
        }
      }
    } else if (st->a == 4) { // Update
      auto speichern = [&]() {
        g_set.githubBesitzer = trimW(ctrlText(h, ID_APP_BASE + 1));
        g_set.githubRepo = trimW(ctrlText(h, ID_APP_BASE + 2));
        g_set.updateAuto = ctrlChecked(h, ID_APP_BASE + 3);
        settingsSave();
      };
      if (n == 9) {
        speichern();
        MessageBoxW(h, L"Update-Einstellungen gespeichert. ✓", L"Update",
                    MB_OK | MB_ICONINFORMATION);
      } else if (n == 4) {
        speichern();
        updatePruefen(true);
      }
    } else { // Info
      if (n == 10) {
        if (MessageBoxW(h, L"IN-OS wirklich zurücksetzen?\n\nKonto und Einstellungen "
                           L"werden gelöscht, danach kommt wieder das komplette Setup. "
                           L"Deine Dateien im Daten-Ordner bleiben.",
                        L"Zurücksetzen", MB_YESNO | MB_ICONWARNING) == IDYES) {
          DeleteFileW(settingsPath().c_str());
          Einstellungen frisch;
          g_set = frisch;
          closeAllApps();
          setupStart();
        }
      } else if (n == 11) deinstallieren(h);
    }
  } else if (st->id == "mail") {
    if (n == 3) { st->text = L"eingang"; mailRefresh(h, st); }
    else if (n == 4) { st->text = L"gesendet"; mailRefresh(h, st); }
    else if (n == 5) { st->text = L"papierkorb"; mailRefresh(h, st); }
    else if (n == 2 && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 2);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size()) {
        auto mails = mailLaden();
        int idx = _wtoi(st->items[sel].c_str());
        if (idx >= 0 && idx < (int)mails.size()) {
          mails[idx].gelesen = true;
          mailSpeichern(mails);
          std::wstring body = L"Von: " + mails[idx].von + L"\nAn: " + mails[idx].an +
                              L"\nBetreff: " + mails[idx].betreff + L"\n\n" + mails[idx].text;
          std::wstring crlf;
          for (wchar_t c : body) { if (c == L'\n') crlf += L"\r\n"; else crlf += c; }
          setCtrlText(h, ID_APP_BASE + 8, crlf);
        }
      }
    } else if (n == 6) {
      setCtrlText(h, ID_APP_BASE + 9, mailAdresse());
      setCtrlText(h, ID_APP_BASE + 10, L"");
      setCtrlText(h, ID_APP_BASE + 12, L"");
      SetFocus(GetDlgItem(h, ID_APP_BASE + 10));
    } else if (n == 7) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 2);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size()) {
        auto mails = mailLaden();
        int idx = _wtoi(st->items[sel].c_str());
        if (idx >= 0 && idx < (int)mails.size()) {
          if (mails[idx].ordner == L"papierkorb") mails.erase(mails.begin() + idx);
          else mails[idx].ordner = L"papierkorb";
          mailSpeichern(mails);
          mailRefresh(h, st);
        }
      }
    } else if (n == 11) {
      std::wstring an = trimW(ctrlText(h, ID_APP_BASE + 9));
      std::wstring betreff = trimW(ctrlText(h, ID_APP_BASE + 10));
      std::wstring text = editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 12));
      if (an.empty() || betreff.empty()) {
        MessageBoxW(h, L"Bitte Empfänger und Betreff ausfüllen.", L"IN-Mail",
                    MB_OK | MB_ICONWARNING);
        return;
      }
      auto mails = mailLaden();
      Mail gesendet;
      gesendet.ordner = L"gesendet"; gesendet.von = mailAdresse();
      gesendet.an = an; gesendet.betreff = betreff; gesendet.text = text;
      gesendet.gelesen = true;
      mails.push_back(gesendet);
      if (lowerW(an) == lowerW(mailAdresse())) {
        Mail eingang = gesendet;
        eingang.ordner = L"eingang"; eingang.gelesen = false;
        mails.push_back(eingang);
      }
      mailSpeichern(mails);
      st->text = L"gesendet";
      mailRefresh(h, st);
      MessageBoxW(h, L"Mail lokal gesendet. ✉ (Ins Internet geht IN-Mail ehrlich nicht.)",
                  L"IN-Mail", MB_OK | MB_ICONINFORMATION);
    }
  } else if (st->id == "windows") {
    if (n == 3) {
      wchar_t buf[MAX_PATH] = {0};
      OPENFILENAMEW ofn = {};
      ofn.lStructSize = sizeof(ofn);
      ofn.hwndOwner = h;
      ofn.lpstrFilter = L"Windows-Programme (*.exe)\0*.exe\0Alle Dateien (*.*)\0*.*\0";
      ofn.lpstrFile = buf;
      ofn.nMaxFile = MAX_PATH;
      ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
      if (GetOpenFileNameW(&ofn)) {
        st->path = buf;
        bool gui, ok;
        std::wstring info = peInfo(st->path, gui, ok);
        setCtrlText(h, ID_APP_BASE + 1, st->path + L"\n" + info);
      }
    } else if (n == 4) {
      windowsStoreListe(h, st);
      setCtrlText(h, ID_APP_BASE + 1,
        L"Installierte Store-Apps auf diesem PC (nichts wird heruntergeladen). "
        L"Eine auswählen, dann „In IN-OS ausführen“.");
    } else if (n == 2 && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 2);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size()) {
        st->path = st->items[sel];
        bool gui, ok;
        std::wstring info = peInfo(st->path, gui, ok);
        setCtrlText(h, ID_APP_BASE + 1, st->path + L"\n" + info);
        if (code == LBN_DBLCLK) windowsAusfuehren(h, st);
      }
    } else if (n == 5) {
      windowsAusfuehren(h, st);
    } else if (n == 6) {
      if (st->eingebettet && IsWindow(st->eingebettet)) {
        SetParent(st->eingebettet, nullptr);
        LONG style = GetWindowLongW(st->eingebettet, GWL_STYLE);
        SetWindowLongW(st->eingebettet, GWL_STYLE,
                       (style & ~WS_CHILD) | WS_OVERLAPPEDWINDOW);
        ShowWindow(st->eingebettet, SW_SHOWNORMAL);
        SetForegroundWindow(st->eingebettet);
        st->eingebettet = nullptr;
        ShowWindow(GetDlgItem(h, ID_APP_BASE + 8), SW_SHOW);
        ShowWindow(GetDlgItem(h, ID_APP_BASE + 2), SW_SHOW);
        setCtrlText(h, ID_APP_BASE + 1, L"Fenster gelöst – es läuft jetzt als normales Windows-Fenster.");
      }
    } else if (n == 7) {
      if (st->path.empty()) {
        MessageBoxW(h, L"Bitte zuerst ein Programm auswählen.", L"Windows-Programm",
                    MB_OK | MB_ICONINFORMATION);
        return;
      }
      if (MessageBoxW(h, L"Programm normal mit Windows öffnen (eigenes Windows-Fenster)?",
                      L"Windows-Programm", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        std::wstring dir = st->path.substr(0, st->path.find_last_of(L"\\/"));
        ShellExecuteW(h, L"open", st->path.c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL);
      }
    }
  } else if (st->id == "code") {
    if (n == 4) {
      HWND combo = GetDlgItem(h, ID_APP_BASE + 3);
      int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
      static const wchar_t* beispiele[] = {
        L"# Mein erstes IN-Sprache-Programm\r\nfrage \"Wie heißt du?\" in name\r\n"
        L"zeige \"Hallo \" + name + \"! 👋\"\r\nwiederhole 3 mal\r\n"
        L"  zeige \"⭐ IN-OS ist cool!\"\r\nende\r\n",
        L"setze punkte auf 0\r\nwiederhole 5 mal\r\n  setze punkte auf punkte + 10\r\n"
        L"  zeige \"Punkte: \" + punkte\r\nende\r\nzeige \"Fertig! Gesamt: \" + punkte\r\n",
        L"frage \"Wie alt bist du?\" in alter\r\nwenn alter >= 12 dann\r\n"
        L"  zeige \"Du darfst alles spielen! 🎮\"\r\nsonst\r\n"
        L"  zeige \"Noch ein bisschen warten. 🙂\"\r\nende\r\n",
        L"wiederhole 10 mal\r\n  setze sterne auf zufall(20)\r\n"
        L"  zeige \"Sterne: \" + sterne\r\nende\r\n"};
      if (sel >= 0 && sel < 4) setCtrlText(h, ID_APP_BASE + 1, beispiele[sel]);
    } else if (n == 5) {
      codeAusfuehren(h);
    } else if (n == 6) {
      std::wstring name = L"Meine App";
      if (!promptText(h, L"Als App verpacken", L"Name deiner App:", name) || trimW(name).empty())
        return;
      std::wstring pfad = g_datenDir + L"\\" + trimW(name) + L".inapp";
      if (!dateiDialog(h, true, pfad)) return;
      std::wstring paket = L"INAPP1\nname=" + trimW(name) +
        L"\nversion=1.0\nsprache=IN-Sprache\nautor=" + g_set.benutzer +
        L"\n---CODE---\n" + editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 1));
      if (writeFileUtf8(pfad, paket))
        MessageBoxW(h, (L"App verpackt: " + pfad).c_str(), L"IN-Code",
                    MB_OK | MB_ICONINFORMATION);
    }
  } else if (st->id == "ki") {
    if (n == 3) {
      std::wstring frage = trimW(ctrlText(h, ID_APP_BASE + 2));
      if (frage.empty()) return;
      appendOutput(h, ID_APP_BASE + 1, L"🧑 " + frage + L"\n");
      setCtrlText(h, ID_APP_BASE + 2, L"");
      kiAntwort(h, frage);
    }
  } else if (st->id == "terminal") {
    if (n == 3) {
      std::wstring befehl = ctrlText(h, ID_APP_BASE + 2);
      setCtrlText(h, ID_APP_BASE + 2, L"");
      terminalBefehl(h, befehl);
    }
  } else if (st->id == "rechner") {
    static const wchar_t* tasten[] = {
      L"C", L"(", L")", L"÷", L"7", L"8", L"9", L"×",
      L"4", L"5", L"6", L"−", L"1", L"2", L"3", L"+",
      L"0", L",", L"⌫", L"="};
    if (n >= 10 && n < 30) {
      std::wstring taste = tasten[n - 10];
      if (taste == L"C") st->text = L"0";
      else if (taste == L"⌫") {
        if (st->text.size() > 1) st->text.pop_back();
        else st->text = L"0";
      } else if (taste == L"=") {
        std::wstring ausdruck = st->text;
        for (auto& c : ausdruck) {
          if (c == L'×') c = L'*';
          else if (c == L'÷') c = L'/';
          else if (c == L'−') c = L'-';
        }
        double erg; std::wstring fehler;
        if (rechneText(ausdruck, erg, fehler)) st->text = Wert::vonZahl(erg).alsText();
        else st->text = L"Fehler";
      } else {
        if (st->text == L"0" || st->text == L"Fehler") st->text = taste;
        else st->text += taste;
      }
      setCtrlText(h, ID_APP_BASE + 1, st->text);
    }
  } else if (st->id == "zeichnen") {
    static const COLORREF farben[] = {RGB(30,30,30), RGB(220,38,38), RGB(37,99,235),
                                      RGB(22,163,74), RGB(234,179,8), RGB(168,85,247)};
    if (n >= 10 && n < 16) st->farbe = farben[n - 10];
    else if (n == 20) st->a = std::min(30, st->a + 2);
    else if (n == 21) st->a = std::max(1, st->a - 2);
    else if (n == 22 && st->bmp) {
      HDC dc = GetDC(h);
      HDC mem = CreateCompatibleDC(dc);
      HGDIOBJ ob = SelectObject(mem, st->bmp);
      fillRectC(mem, {0, 0, 1200, 800}, RGB(255,255,255));
      SelectObject(mem, ob);
      DeleteDC(mem);
      ReleaseDC(h, dc);
      InvalidateRect(h, nullptr, FALSE);
    } else if (n == 23 && st->bmp) {
      std::wstring pfad = g_datenDir + L"\\Mein Bild.bmp";
      if (!dateiDialog(h, true, pfad)) return;
      // BMP speichern (24-bit)
      HDC dc = GetDC(h);
      BITMAPINFO bi = {};
      bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
      bi.bmiHeader.biWidth = 1200;
      bi.bmiHeader.biHeight = -800;
      bi.bmiHeader.biPlanes = 1;
      bi.bmiHeader.biBitCount = 24;
      bi.bmiHeader.biCompression = BI_RGB;
      int zeile = ((1200 * 3 + 3) / 4) * 4;
      std::vector<unsigned char> pixel(zeile * 800);
      GetDIBits(dc, st->bmp, 0, 800, pixel.data(), &bi, DIB_RGB_COLORS);
      ReleaseDC(h, dc);
      HANDLE f = CreateFileW(pfad.c_str(), GENERIC_WRITE, 0, nullptr,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (f != INVALID_HANDLE_VALUE) {
        BITMAPFILEHEADER fh = {};
        fh.bfType = 0x4D42;
        fh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
        fh.bfSize = fh.bfOffBits + (DWORD)pixel.size();
        DWORD done = 0;
        WriteFile(f, &fh, sizeof(fh), &done, nullptr);
        WriteFile(f, &bi.bmiHeader, sizeof(BITMAPINFOHEADER), &done, nullptr);
        WriteFile(f, pixel.data(), (DWORD)pixel.size(), &done, nullptr);
        CloseHandle(f);
        MessageBoxW(h, (L"Bild gespeichert: " + pfad).c_str(), L"Zeichnen",
                    MB_OK | MB_ICONINFORMATION);
      }
    }
  } else if (st->id == "musik") {
    static const int freq[] = {523, 587, 659, 698, 784, 880, 988, 1047};
    if (n >= 10 && n < 18) {
      int f = freq[n - 10];
      HANDLE t = CreateThread(nullptr, 0, tonThread, (LPVOID)(INT_PTR)f, 0, nullptr);
      if (t) CloseHandle(t);
    } else if (n == 20) {
      HANDLE t = CreateThread(nullptr, 0, melodieThread, nullptr, 0, nullptr);
      if (t) CloseHandle(t);
    }
  } else if (st->id == "uhr") {
    if (n == 1) {
      if (!st->flag) { st->flag = true; st->startTick = GetTickCount() - st->a; }
      else { st->flag = false; st->a = (int)(GetTickCount() - st->startTick); }
    } else if (n == 2) { st->flag = false; st->a = 0; }
    else if (n == 4) {
      int minuten = _wtoi(ctrlText(h, ID_APP_BASE + 3).c_str());
      if (minuten > 0) {
        st->b = (int)(GetTickCount() + minuten * 60000);
        MessageBoxW(h, L"Timer läuft. ⏰", L"Uhr", MB_OK | MB_ICONINFORMATION);
      }
    }
    InvalidateRect(h, nullptr, FALSE);
  } else if (st->id == "zahlen") {
    if (n == 2) {
      int tipp = _wtoi(ctrlText(h, ID_APP_BASE + 1).c_str());
      st->b++;
      std::wstring msg;
      if (tipp == st->a)
        msg = L"🎉 Richtig! Die Zahl war " + std::to_wstring(st->a) +
              L". Du hast " + std::to_wstring(st->b) + L" Versuche gebraucht.";
      else if (tipp < st->a) msg = L"Zu klein! Versuch " + std::to_wstring(st->b) + L" – höher raten.";
      else msg = L"Zu groß! Versuch " + std::to_wstring(st->b) + L" – niedriger raten.";
      setCtrlText(h, ID_APP_BASE + 4, msg);
      setCtrlText(h, ID_APP_BASE + 1, L"");
      SetFocus(GetDlgItem(h, ID_APP_BASE + 1));
    } else if (n == 3) {
      st->a = 1 + rand() % 100;
      st->b = 0;
      setCtrlText(h, ID_APP_BASE + 4, L"Neues Spiel! Rate eine Zahl zwischen 1 und 100.");
    }
  } else if (st->id == "notizen") {
    auto notizen = notizenLaden();
    HWND list = GetDlgItem(h, ID_APP_BASE + 1);
    int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
    if (n == 1 && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
      if (sel >= 0 && sel < (int)notizen.size()) {
        st->a = sel;
        std::wstring crlf;
        for (wchar_t c : notizen[sel]) { if (c == L'\n') crlf += L"\r\n"; else if (c != L'\r') crlf += c; }
        setCtrlText(h, ID_APP_BASE + 2, crlf);
      }
    } else if (n == 3) {
      notizen.push_back(L"Neue Notiz\nSchreib hier …");
      notizenSpeichern(notizen);
      DestroyWindow(h);
      openApp("notizen");
    } else if (n == 4) {
      int idx = st->a;
      if (idx < 0 || idx >= (int)notizen.size()) idx = 0;
      notizen[idx] = editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 2));
      notizenSpeichern(notizen);
      MessageBoxW(h, L"Notiz gespeichert. 🗒", L"Notizen", MB_OK | MB_ICONINFORMATION);
    } else if (n == 5) {
      int idx = st->a;
      if (idx >= 0 && idx < (int)notizen.size() && notizen.size() > 1) {
        notizen.erase(notizen.begin() + idx);
        notizenSpeichern(notizen);
        DestroyWindow(h);
        openApp("notizen");
      }
    }
  } else if (st->id == "passwort") {
    if (n == 2) {
      int laenge = _wtoi(ctrlText(h, ID_APP_BASE + 1).c_str());
      if (laenge < 4) laenge = 4;
      if (laenge > 64) laenge = 64;
      static const wchar_t* zeichen =
        L"abcdefghjkmnpqrstuvwxyzABCDEFGHJKMNPQRSTUVWXYZ23456789!@#$%&*?";
      std::wstring pw;
      for (int i = 0; i < laenge; i++) pw += zeichen[rand() % wcslen(zeichen)];
      setCtrlText(h, ID_APP_BASE + 3, pw);
    } else if (n == 4) {
      std::wstring pw = ctrlText(h, ID_APP_BASE + 3);
      if (!pw.empty() && OpenClipboard(h)) {
        EmptyClipboard();
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (pw.size() + 1) * sizeof(wchar_t));
        if (mem) {
          wchar_t* ziel = (wchar_t*)GlobalLock(mem);
          wcscpy(ziel, pw.c_str());
          GlobalUnlock(mem);
          SetClipboardData(CF_UNICODETEXT, mem);
        }
        CloseClipboard();
        MessageBoxW(h, L"Passwort kopiert. 🔑", L"Passwort-Generator",
                    MB_OK | MB_ICONINFORMATION);
      }
    }
  } else if (st->id == "taskmanager") {
    if (n == 3) taskmanagerRefresh(h, st);
    else if (n == 2) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 1);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size()) {
        std::string appId = wideToUtf8(st->items[sel]);
        if (appId == "taskmanager") {
          MessageBoxW(h, L"Den Task-Manager beendet man über sein ✕ oben rechts.",
                      L"Task-Manager", MB_OK | MB_ICONINFORMATION);
          return;
        }
        for (auto& lauf : g_laufend)
          if (lauf.appId == appId && IsWindow(lauf.hwnd)) DestroyWindow(lauf.hwnd);
        taskmanagerRefresh(h, st);
        desktopRefresh();
      }
    } else if (n == 1 && code == LBN_DBLCLK) {
      HWND list = GetDlgItem(h, ID_APP_BASE + 1);
      int sel = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
      if (sel >= 0 && sel < (int)st->items.size())
        openApp(wideToUtf8(st->items[sel]));
    }
  } else if (st->id == "zwischenablage") {
    if (n == 2) zwischenablageRefresh(h);
    else if (n == 3) {
      std::wstring text = editTextCrlfZuLf(ctrlText(h, ID_APP_BASE + 1));
      if (OpenClipboard(h)) {
        EmptyClipboard();
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
        if (mem) {
          wchar_t* ziel = (wchar_t*)GlobalLock(mem);
          wcscpy(ziel, text.c_str());
          GlobalUnlock(mem);
          SetClipboardData(CF_UNICODETEXT, mem);
        }
        CloseClipboard();
        notify(L"Text kopiert 📋", L"Jetzt mit Strg+V einfügen.");
      }
    } else if (n == 4) {
      if (OpenClipboard(h)) { EmptyClipboard(); CloseClipboard(); }
      zwischenablageRefresh(h);
    }
  }
}
static void appTimer(HWND h, AppState* st) {
  DWORD jetzt = GetTickCount();
  if (st->id == "snake" && st->flag && jetzt - st->startTick > 150) {
    st->startTick = jetzt;
    POINT kopf = st->punkte[0];
    kopf.x += st->a; kopf.y += st->b;
    bool tot = kopf.x < 0 || kopf.y < 0 || kopf.x >= 24 || kopf.y >= 22;
    for (auto& p : st->punkte) if (p.x == kopf.x && p.y == kopf.y) tot = true;
    if (tot) {
      st->flag = false;
      MessageBoxW(h, (L"Game Over! Punkte: " +
                      std::to_wstring((int)st->punkte.size() - 3) +
                      L"\nLeertaste für neues Spiel.").c_str(),
                  L"Snake 808", MB_OK | MB_ICONINFORMATION);
      st->punkte = {{10, 10}, {9, 10}, {8, 10}};
      st->a = 1; st->b = 0;
    } else {
      st->punkte.insert(st->punkte.begin(), kopf);
      if (kopf.x == st->c && kopf.y == st->d) {
        st->c = rand() % 24; st->d = rand() % 22;
      } else {
        st->punkte.pop_back();
      }
    }
    InvalidateRect(h, nullptr, FALSE);
  } else if (st->id == "rennen" && st->flag && jetzt - st->startTick > 40) {
    st->startTick = jetzt;
    if (GetAsyncKeyState(VK_LEFT) & 0x8000 || GetAsyncKeyState('A') & 0x8000) st->a -= 9;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000 || GetAsyncKeyState('D') & 0x8000) st->a += 9;
    st->a = std::max(150, std::min(450, st->a));
    if (rand() % 22 == 0) {
      int x = 150 + rand() % 300;
      st->hindernisse.push_back({x, -60, x + 54, 0});
    }
    RECT autoRect = {st->a - 27, 470, st->a + 27, 550};
    bool crash = false;
    for (auto& o : st->hindernisse) {
      o.top += st->c + 3; o.bottom += st->c + 3;
      RECT schnitt;
      if (IntersectRect(&schnitt, &autoRect, &o)) crash = true;
    }
    st->hindernisse.erase(std::remove_if(st->hindernisse.begin(), st->hindernisse.end(),
                          [](const RECT& o) { return o.top > 620; }),
                          st->hindernisse.end());
    st->b++;
    if (st->b % 300 == 0) st->c++;
    if (crash) {
      st->flag = false;
      MessageBoxW(h, (L"Crash! 💥 Punkte: " + std::to_wstring(st->b) +
                      L"\nLeertaste für neues Spiel.").c_str(),
                  L"Turbo Rennen", MB_OK | MB_ICONINFORMATION);
      st->hindernisse.clear(); st->b = 0; st->c = 4; st->a = 300;
    }
    InvalidateRect(h, nullptr, FALSE);
  } else if (st->id == "uhr") {
    if (st->b > 0 && (int)jetzt >= st->b) {
      st->b = 0;
      Beep(880, 500); Beep(880, 500);
      MessageBoxW(h, L"⏰ Timer fertig!", L"Uhr", MB_OK | MB_ICONINFORMATION);
    }
    InvalidateRect(h, nullptr, FALSE);
  } else if (st->id == "taskmanager" && jetzt - st->startTick > 1000) {
    st->startTick = jetzt;
    taskmanagerRefresh(h, st);
  } else if (st->id == "windows" && st->eingebettet && !IsWindow(st->eingebettet)) {
    st->eingebettet = nullptr;
    ShowWindow(GetDlgItem(h, ID_APP_BASE + 8), SW_SHOW);
    ShowWindow(GetDlgItem(h, ID_APP_BASE + 2), SW_SHOW);
    setCtrlText(h, ID_APP_BASE + 1, L"Das eingebettete Programm wurde beendet.");
  }
}
static void appPaint(HWND h, AppState* st, HDC dc, RECT r) {
  COLORREF fg = g_set.hell ? RGB(15,30,50) : RGB(235,244,255);
  if (st->id == "snake") {
    fillRectC(dc, {14, 40, 14 + 24 * 24, 40 + 22 * 24}, RGB(10, 26, 18));
    fillRound(dc, {14 + st->c * 24 + 3, 40 + st->d * 24 + 3,
                   14 + st->c * 24 + 21, 40 + st->d * 24 + 21}, 8, RGB(239, 68, 68));
    for (size_t i = 0; i < st->punkte.size(); i++) {
      COLORREF c = i == 0 ? RGB(74, 222, 128) : RGB(34, 197, 94);
      fillRound(dc, {14 + st->punkte[i].x * 24 + 2, 40 + st->punkte[i].y * 24 + 2,
                     14 + st->punkte[i].x * 24 + 22, 40 + st->punkte[i].y * 24 + 22}, 7, c);
    }
    drawTextW2(dc, 14, 578, L"Punkte: " + std::to_wstring((int)st->punkte.size() - 3) +
               (st->flag ? L"" : L"  ·  Leertaste = Start"), g_fontBold, fg);
  } else if (st->id == "rennen") {
    fillRectC(dc, {120, 40, 520, 580}, RGB(30, 34, 44));
    for (int y = 40; y < 580; y += 56) {
      int versatz = st->flag ? (int)(GetTickCount() / 12 % 56) : 0;
      fillRectC(dc, {314, y + versatz - 56, 326, y + versatz - 20}, RGB(250, 204, 21));
    }
    fillRectC(dc, {120, 40, 134, 580}, RGB(220, 38, 38));
    fillRectC(dc, {506, 40, 520, 580}, RGB(220, 38, 38));
    for (auto& o : st->hindernisse) fillRound(dc, o, 10, RGB(96, 165, 250));
    RECT autoRect = {st->a - 27, 470, st->a + 27, 550};
    fillRound(dc, autoRect, 14, RGB(239, 68, 68));
    fillRound(dc, {st->a - 18, 492, st->a + 18, 522}, 8, RGB(186, 230, 253));
    drawTextW2(dc, 14, 590, L"Punkte: " + std::to_wstring(st->b) +
               (st->flag ? L"" : L"  ·  Leertaste = Start"), g_fontBold, fg);
  } else if (st->id == "zeichnen" && st->bmp) {
    HDC mem = CreateCompatibleDC(dc);
    HGDIOBJ ob = SelectObject(mem, st->bmp);
    int w = r.right - 28, hh = r.bottom - 122;
    StretchBlt(dc, 14, 108, w, hh, mem, 0, 0, 1200, 800, SRCCOPY);
    SelectObject(mem, ob);
    DeleteDC(mem);
    strokeRound(dc, {14, 108, 14 + w, 108 + hh}, 4, RGB(120,140,170), 1);
  } else if (st->id == "uhr") {
    drawCenter(dc, r.right / 2, 36, uhrText(), g_fontHuge, fg);
    drawCenter(dc, r.right / 2, 116, datumText(true), g_font, fg);
    int ms = st->flag ? (int)(GetTickCount() - st->startTick) : st->a;
    wchar_t buf[64];
    swprintf(buf, 64, L"Stoppuhr: %02d:%02d,%d", ms / 60000, (ms / 1000) % 60, (ms / 100) % 10);
    drawCenter(dc, r.right / 2, 164, buf, g_fontBig, fg);
    if (st->b > 0) {
      int rest = std::max(0, st->b - (int)GetTickCount()) / 1000;
      swprintf(buf, 64, L"Timer: noch %d:%02d", rest / 60, rest % 60);
      drawCenter(dc, r.right / 2, 380, buf, g_fontBig, g_set.akzent);
    }
  }
  else if (st->id == "update") {
    drawCenter(dc, r.right / 2, 70, L"IN-OS Update", g_fontBig, fg);
    RECT bar = {60, 190, r.right - 60, 222};
    fillRound(dc, bar, 10, mixColor(panelFarbe(), fg, 0.22));
    RECT fill = bar;
    fill.right = bar.left + (bar.right - bar.left) * std::max(0, std::min(100, st->updateProzent)) / 100;
    fillRound(dc, fill, 10, g_set.akzent);
    drawCenter(dc, r.right / 2, 240,
               std::to_wstring(st->updateProzent) + L" %", g_fontBig, fg);
  }
  (void)h;
}
static void appMouse(HWND h, AppState* st, int x, int y, bool down, bool move) {
  if (st->id != "zeichnen" || !st->bmp) return;
  RECT r; GetClientRect(h, &r);
  int w = r.right - 28, hh = r.bottom - 122;
  if (x < 14 || y < 108 || x > 14 + w || y > 108 + hh) return;
  int bx = (x - 14) * 1200 / std::max(1, w);
  int by = (y - 108) * 800 / std::max(1, hh);
  HDC dc = GetDC(h);
  HDC mem = CreateCompatibleDC(dc);
  HGDIOBJ ob = SelectObject(mem, st->bmp);
  HPEN pen = CreatePen(PS_SOLID, st->a, st->farbe);
  HGDIOBJ op = SelectObject(mem, pen);
  if (down) {
    MoveToEx(mem, bx, by, nullptr);
    LineTo(mem, bx + 1, by + 1);
    st->drawing = true;
  } else if (move && st->drawing) {
    MoveToEx(mem, st->last.x, st->last.y, nullptr);
    LineTo(mem, bx, by);
  }
  st->last = {bx, by};
  SelectObject(mem, op);
  DeleteObject(pen);
  SelectObject(mem, ob);
  DeleteDC(mem);
  ReleaseDC(h, dc);
  InvalidateRect(h, nullptr, FALSE);
}
static void appKey(HWND h, AppState* st, WPARAM key) {
  if (st->id == "snake") {
    if (key == VK_SPACE) { st->flag = !st->flag; st->startTick = GetTickCount(); }
    else if ((key == VK_UP || key == 'W') && st->b != 1) { st->a = 0; st->b = -1; }
    else if ((key == VK_DOWN || key == 'S') && st->b != -1) { st->a = 0; st->b = 1; }
    else if ((key == VK_LEFT || key == 'A') && st->a != 1) { st->a = -1; st->b = 0; }
    else if ((key == VK_RIGHT || key == 'D') && st->a != -1) { st->a = 1; st->b = 0; }
    InvalidateRect(h, nullptr, FALSE);
  } else if (st->id == "rennen") {
    if (key == VK_SPACE) { st->flag = !st->flag; st->startTick = GetTickCount(); }
    InvalidateRect(h, nullptr, FALSE);
  }
}


// ---------------- Interne Update-Funktion ----------------
// IN-OS prueft selbst (GitHub Releases, wenn Besitzer/Repo in den
// Einstellungen eingetragen sind, sonst informer808.de/inos/
// update.json), meldet "Update verfuegbar" und laedt erst nach
// Erlaubnis herunter, mit Prozentanzeige im eigenen Fenster.
// Keine Zugangsdaten, kein fest verdrahtetes fremdes Repo.
struct UpdateInfo {
  bool manuell = false;
  bool gefunden = false;
  bool fehler = false;
  std::wstring version;
  std::wstring assetName;
  std::wstring assetUrl;
  std::wstring meldung;
};
static bool g_updateLaeuft = false;
static bool httpGetText(const std::wstring& url, std::string& out) {
  HINTERNET ses = InternetOpenW(L"IN-OS/1.1", INTERNET_OPEN_TYPE_PRECONFIG,
                                nullptr, nullptr, 0);
  if (!ses) return false;
  DWORD timeout = 12000;
  InternetSetOptionW(ses, INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
  InternetSetOptionW(ses, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
  HINTERNET req = InternetOpenUrlW(ses, url.c_str(),
      L"Accept: application/vnd.github+json\r\nUser-Agent: IN-OS\r\n", (DWORD)-1,
      INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE,
      0);
  if (!req) { InternetCloseHandle(ses); return false; }
  char buf[8192];
  DWORD gelesen = 0;
  bool ok = true;
  while (InternetReadFile(req, buf, sizeof(buf), &gelesen) && gelesen > 0) {
    out.append(buf, gelesen);
    if (out.size() > 4 * 1024 * 1024) { ok = false; break; }
  }
  InternetCloseHandle(req);
  InternetCloseHandle(ses);
  return ok && !out.empty();
}
static std::wstring jsonFeld(const std::string& json, const std::string& feld,
                             size_t start = 0) {
  std::string key = "\"" + feld + "\"";
  size_t p = json.find(key, start);
  if (p == std::string::npos) return L"";
  size_t colon = json.find(':', p + key.size());
  if (colon == std::string::npos) return L"";
  size_t q1 = json.find('"', colon);
  if (q1 == std::string::npos) return L"";
  std::string wert;
  for (size_t i = q1 + 1; i < json.size(); i++) {
    if (json[i] == '\\' && i + 1 < json.size()) { wert += json[i + 1]; i++; }
    else if (json[i] == '"') break;
    else wert += json[i];
  }
  return utf8ToWide(wert);
}
static long long jsonZahl(const std::string& json, const std::string& feld) {
  std::string key = "\"" + feld + "\"";
  size_t p = json.find(key);
  if (p == std::string::npos) return 0;
  size_t colon = json.find(':', p + key.size());
  if (colon == std::string::npos) return 0;
  return atoll(json.c_str() + colon + 1);
}
static bool githubNameOk(const std::wstring& n) {
  if (n.empty() || n.size() > 100) return false;
  for (wchar_t c : n)
    if (!iswalnum(c) && c != L'-' && c != L'_' && c != L'.') return false;
  return true;
}
// Versionsvergleich: Tag wie "v1.2", "1.2.3" oder Build "2026122204"
static bool versionNeuer(const std::wstring& tag) {
  long long zahlen[4] = {0,0,0,0};
  int anzahl = 0;
  std::wstring cur;
  auto fertig = [&]() {
    if (!cur.empty() && anzahl < 4) zahlen[anzahl++] = _wtoi64(cur.c_str());
    cur.clear();
  };
  for (wchar_t c : tag) {
    if (iswdigit(c)) cur += c;
    else fertig();
  }
  fertig();
  if (anzahl == 0) return false;
  if (zahlen[0] > 100000000LL) return zahlen[0] > INOS_BUILD; // Build-Nummer
  long long eigen[4] = {0,0,0,0};
  int eigenAnzahl = 0;
  std::wstring cur2;
  std::wstring v = utf8ToWide(INOS_VERSION);
  for (wchar_t c : v) {
    if (iswdigit(c)) cur2 += c;
    else if (!cur2.empty() && eigenAnzahl < 4) { eigen[eigenAnzahl++] = _wtoi64(cur2.c_str()); cur2.clear(); }
  }
  if (!cur2.empty() && eigenAnzahl < 4) eigen[eigenAnzahl++] = _wtoi64(cur2.c_str());
  for (int i = 0; i < 4; i++) {
    if (zahlen[i] != eigen[i]) return zahlen[i] > eigen[i];
  }
  return false;
}
static DWORD WINAPI updateThread(LPVOID param) {
  UpdateInfo* info = (UpdateInfo*)param;
  std::wstring besitzer = g_set.githubBesitzer, repo = g_set.githubRepo;
  if (githubNameOk(besitzer) && githubNameOk(repo)) {
    std::wstring url = L"https://api.github.com/repos/" + besitzer + L"/" + repo +
                       L"/releases/latest";
    std::string json;
    if (!httpGetText(url, json)) {
      info->fehler = true;
      info->meldung = L"GitHub konnte nicht erreicht werden (Internet? Repo-Name richtig? "
                      L"Gibt es schon ein Release?).";
    } else {
      std::wstring tag = jsonFeld(json, "tag_name");
      if (tag.empty()) tag = jsonFeld(json, "name");
      info->version = tag;
      // Bestes Asset: Setup-.exe bevorzugen, sonst ZIP
      std::wstring besteUrl, besterName;
      size_t pos = 0;
      while (true) {
        size_t p = json.find("\"browser_download_url\"", pos);
        if (p == std::string::npos) break;
        std::wstring assetUrl = jsonFeld(json, "browser_download_url", p);
        std::wstring low = lowerW(assetUrl);
        bool exe = low.size() > 4 && low.substr(low.size() - 4) == L".exe";
        bool zip = low.size() > 4 && low.substr(low.size() - 4) == L".zip";
        if (exe || (zip && besteUrl.empty())) {
          besteUrl = assetUrl;
          size_t slash = assetUrl.find_last_of(L'/');
          besterName = slash == std::wstring::npos ? assetUrl : assetUrl.substr(slash + 1);
          if (exe) break;
        }
        pos = p + 10;
      }
      if (!tag.empty() && versionNeuer(tag) && !besteUrl.empty()) {
        info->gefunden = true;
        info->assetUrl = besteUrl;
        info->assetName = besterName;
      } else if (!tag.empty() && versionNeuer(tag)) {
        info->fehler = true;
        info->meldung = L"Es gibt ein neueres Release (" + tag +
                        L"), aber keine Setup.exe/ZIP als Release-Datei.";
      } else {
        info->meldung = L"Du hast die neueste Version (Release: " +
                        (tag.empty() ? std::wstring(L"unbekannt") : tag) + L").";
      }
    }
  } else {
    std::string json;
    if (!httpGetText(L"https://informer808.de/inos/update.json", json)) {
      info->fehler = true;
      info->meldung = L"Update-Server nicht erreichbar. Trage in Einstellungen → Update "
                      L"dein GitHub-Repo ein oder lade Setup.exe + update.json auf "
                      L"informer808.de/inos/ hoch.";
    } else {
      long long build = jsonZahl(json, "build");
      std::wstring datei = jsonFeld(json, "datei");
      if (datei.empty()) datei = L"IN-OS-Setup.exe";
      info->version = jsonFeld(json, "version");
      if (build > INOS_BUILD) {
        info->gefunden = true;
        info->assetName = datei;
        info->assetUrl = L"https://informer808.de/inos/" + datei;
      } else {
        info->meldung = L"Du hast die neueste Version.";
      }
    }
  }
  PostMessageW(g_main, WM_APP + 10, 0, (LPARAM)info);
  return 0;
}
static void updatePruefen(bool manuell) {
  if (g_updateLaeuft) {
    if (manuell) notify(L"Update", L"Die Prüfung läuft schon …");
    return;
  }
  g_updateLaeuft = true;
  UpdateInfo* info = new UpdateInfo();
  info->manuell = manuell;
  if (manuell) notify(L"Update 🔄", L"IN-OS sucht nach Updates …");
  HANDLE t = CreateThread(nullptr, 0, updateThread, info, 0, nullptr);
  if (t) CloseHandle(t);
  else { g_updateLaeuft = false; delete info; }
}
struct DownloadInfo { HWND win; std::wstring url; std::wstring ziel; };
static DWORD WINAPI downloadThread(LPVOID param) {
  DownloadInfo* d = (DownloadInfo*)param;
  bool ok = false;
  HINTERNET ses = InternetOpenW(L"IN-OS/1.1", INTERNET_OPEN_TYPE_PRECONFIG,
                                nullptr, nullptr, 0);
  HINTERNET req = ses ? InternetOpenUrlW(ses, d->url.c_str(),
      L"User-Agent: IN-OS\r\n", (DWORD)-1,
      INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE, 0)
                      : nullptr;
  if (req) {
    DWORD gesamt = 0, groesse = sizeof(gesamt);
    HttpQueryInfoW(req, HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER,
                   &gesamt, &groesse, nullptr);
    HANDLE f = CreateFileW(d->ziel.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
      char buf[65536];
      DWORD gelesen = 0, geschrieben = 0;
      unsigned long long fertigBytes = 0;
      ok = true;
      while (InternetReadFile(req, buf, sizeof(buf), &gelesen) && gelesen > 0) {
        if (!WriteFile(f, buf, gelesen, &geschrieben, nullptr) ||
            geschrieben != gelesen) { ok = false; break; }
        fertigBytes += gelesen;
        if (!IsWindow(d->win)) { ok = false; break; }
        if (gesamt > 0) {
          int pct = (int)std::min<unsigned long long>(
              100, fertigBytes * 100 / gesamt);
          PostMessageW(d->win, WM_APP + 12, (WPARAM)pct,
                       (LPARAM)(fertigBytes / 1048576));
        }
      }
      CloseHandle(f);
      if (fertigBytes == 0) ok = false;
    }
  }
  if (req) InternetCloseHandle(req);
  if (ses) InternetCloseHandle(ses);
  PostMessageW(d->win, WM_APP + 11, ok ? 1 : 0, 0);
  delete d;
  return 0;
}
void updateErgebnisVerarbeiten(HWND h, LPARAM l) {
  UpdateInfo* info = (UpdateInfo*)l;
  g_updateLaeuft = false;
  if (!info) return;
  if (info->gefunden) {
    notify(L"Update verfügbar 🔄",
           L"IN-OS " + info->version + L" ist da. Tippe auf Ja zum Herunterladen.");
    std::wstring frage = L"Update verfügbar! 🎉\n\nNeue Version: " + info->version +
      L"\nDatei: " + info->assetName +
      L"\n\nJetzt herunterladen? Installiert wird erst danach und nur, "
      L"wenn du es erlaubst. Daten und Einstellungen bleiben.";
    if (MessageBoxW(h, frage.c_str(), L"IN-OS Update",
                    MB_YESNO | MB_ICONQUESTION) == IDYES) {
      AppState* st = new AppState();
      st->id = "update";
      CreateDirectoryW((g_datenDir + L"\\Updates").c_str(), nullptr);
      st->path = g_datenDir + L"\\Updates\\" + info->assetName;
      st->updateStatus = L"Download startet …";
      HWND win = createAppWindow("update", L"IN-OS Update", 640, 420, st);
      if (win) {
        makeLabel(win, st->updateStatus, 60, 120, 520, 60, ID_APP_BASE + 1);
        shiftControlsUnderTitle(win, st);
        DownloadInfo* d = new DownloadInfo{win, info->assetUrl, st->path};
        HANDLE t = CreateThread(nullptr, 0, downloadThread, d, 0, nullptr);
        if (t) CloseHandle(t);
        else { delete d; PostMessageW(win, WM_APP + 11, 0, 0); }
      }
    }
  } else if (info->manuell) {
    MessageBoxW(h, info->meldung.empty() ? L"Keine neue Version gefunden."
                                         : info->meldung.c_str(),
                L"IN-OS Update",
                MB_OK | (info->fehler ? MB_ICONWARNING : MB_ICONINFORMATION));
  }
  delete info;
}

// ---------------- Hauptprogramm ----------------
int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
  g_inst = inst;
  srand((unsigned)time(nullptr) ^ GetTickCount());
  g_exeDir = exeDirW();
  g_datenDir = g_exeDir + L"\\Daten";
  CreateDirectoryW(g_datenDir.c_str(), nullptr);
  settingsLoad();

  HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\INOS-808FORGE-1");
  if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
    HWND vorhanden = FindWindowW(L"INOSMain", nullptr);
    if (vorhanden) SetForegroundWindow(vorhanden);
    return 0;
  }
  INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES};
  InitCommonControlsEx(&icc);
  g_font = makeFont(16, false);
  g_fontBold = makeFont(16, true);
  g_fontBig = makeFont(30, true);
  g_fontHuge = makeFont(64, true);

  WNDCLASSW wc = {};
  wc.style = CS_DBLCLKS;
  wc.lpfnWndProc = MainProc;
  wc.hInstance = inst;
  wc.lpszClassName = L"INOSMain";
  wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  wc.hbrBackground = nullptr;
  RegisterClassW(&wc);
  WNDCLASSW ac = {};
  ac.style = CS_DBLCLKS;
  ac.lpfnWndProc = AppProc;
  ac.hInstance = inst;
  ac.lpszClassName = L"INOSApp";
  ac.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  ac.hbrBackground = nullptr;
  RegisterClassW(&ac);
  WNDCLASSW pc = {};
  pc.lpfnWndProc = PromptProc;
  pc.hInstance = inst;
  pc.lpszClassName = L"INOSPrompt";
  pc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  RegisterClassW(&pc);
  WNDCLASSW sc = {};
  sc.style = CS_DBLCLKS;
  sc.lpfnWndProc = StartProc;
  sc.hInstance = inst;
  sc.lpszClassName = L"INOSStart";
  sc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  sc.hbrBackground = nullptr;
  RegisterClassW(&sc);
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  BlockWeltRegister(inst);

  int sw = GetSystemMetrics(SM_CXSCREEN);
  int sh = GetSystemMetrics(SM_CYSCREEN);
  g_main = CreateWindowExW(WS_EX_APPWINDOW, L"INOSMain", L"IN-OS",
                           WS_POPUP | WS_CLIPCHILDREN,
                           0, 0, sw, sh, nullptr, nullptr, inst, nullptr);
  if (!g_main) return 1;
  g_bootStart = GetTickCount();
  g_zustand = Zustand::Boot;
  ShowWindow(g_main, SW_SHOWNORMAL);
  UpdateWindow(g_main);
  SetForegroundWindow(g_main);

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    // Enter in Eingabefeldern: Setup/Login/KI/Terminal/Zahlen/Browser
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
      HWND focus = GetFocus();
      HWND parent = focus ? GetParent(focus) : nullptr;
      int ctrlId = focus ? GetDlgCtrlID(focus) : 0;
      if (parent == g_main && g_zustand == Zustand::Setup) {
        setupWeiter();
        continue;
      }
      if (parent == g_main && g_zustand == Zustand::Login) {
        anmelden();
        continue;
      }
      if (parent && parent != g_main) {
        AppState* st = (AppState*)GetWindowLongPtrW(parent, GWLP_USERDATA);
        if (st && ((st->id == "ki" && ctrlId == ID_APP_BASE + 2) ||
                   (st->id == "terminal" && ctrlId == ID_APP_BASE + 2) ||
                   (st->id == "zahlen" && ctrlId == ID_APP_BASE + 1) ||
                   (st->id == "browser" && ctrlId == ID_APP_BASE + 5) ||
                   (st->id == "dateien" && ctrlId == ID_APP_BASE + 1))) {
          int cmd = st->id == "ki" ? ID_APP_BASE + 3
                  : st->id == "terminal" ? ID_APP_BASE + 3
                  : st->id == "zahlen" ? ID_APP_BASE + 2
                  : st->id == "dateien" ? ID_APP_BASE + 12
                  : ID_APP_BASE + 6;
          SendMessageW(parent, WM_COMMAND, cmd, 0);
          continue;
        }
      }
    }
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return 0;
}
