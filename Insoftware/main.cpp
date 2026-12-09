// =====================================================================
//  INsoftware - virtuelles Betriebssystem als normale Windows-Anwendung
//  Nur Win32 + GDI + C++17 Standardbibliothek. KEINE externen Bibliotheken.
//
//  Bauen (MinGW / g++):
//    g++ main.cpp -o INsoftware.exe -std=c++17 -O2 -mwindows -municode -static -lgdi32 -lcomdlg32 -lshell32 -luser32
//  Bauen (Visual Studio Developer Prompt):
//    cl /EHsc /std:c++17 /O2 main.cpp /link /SUBSYSTEM:WINDOWS
// =====================================================================
#define _CRT_SECURE_NO_WARNINGS
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <ctime>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#endif

// ------------------------------------------------------------ Grundlagen
static HWND g_hwnd = nullptr;
static int g_sw = 1280, g_sh = 720;
static bool g_full = true, g_noSave = false;
static int g_cw = 9, g_lh = 18;
static HFONT fUI, fBig, fMono, fSmall, fHuge;

static const COLORREF C_BG = RGB(18, 20, 28), C_PANEL = RGB(30, 34, 46), C_ACC = RGB(0, 120, 215),
                      C_TXT = RGB(235, 238, 245), C_DIM = RGB(150, 158, 175), C_BTN = RGB(52, 58, 78),
                      C_FIELD = RGB(22, 25, 34), C_RED = RGB(200, 50, 60);

static std::wstring W(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
static std::string U(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
static std::string trimS(std::string s) {
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
    size_t i = 0;
    while (i < s.size() && isspace((unsigned char)s[i])) i++;
    return s.substr(i);
}
static std::string lowerS(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}
static std::wstring lowerW(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}
static RECT RC(int l, int t, int w, int h) { RECT r = {l, t, l + w, t + h}; return r; }
static void fillR(HDC dc, RECT r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
static void frameR(HDC dc, RECT r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FrameRect(dc, &r, b);
    DeleteObject(b);
}
static void lbl(HDC dc, int x, int y, const std::wstring& s, COLORREF c = C_TXT, HFONT f = nullptr) {
    SelectObject(dc, f ? f : fUI);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, x, y, s.c_str(), (int)s.size());
}
static void lblC(HDC dc, RECT r, const std::wstring& s, COLORREF c, HFONT f = nullptr, UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) {
    SelectObject(dc, f ? f : fUI);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s.c_str(), -1, &r, fmt);
}
static std::wstring clipGet() {
    std::wstring r;
    if (OpenClipboard(g_hwnd)) {
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        if (h) {
            wchar_t* p = (wchar_t*)GlobalLock(h);
            if (p) { r = p; GlobalUnlock(h); }
        }
        CloseClipboard();
    }
    return r;
}
static std::wstring clockStr(bool date) {
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t b[64];
    if (date) wsprintfW(b, L"%02d.%02d.%04d", (int)t.wDay, (int)t.wMonth, (int)t.wYear);
    else wsprintfW(b, L"%02d:%02d", (int)t.wHour, (int)t.wMinute);
    return b;
}
static std::wstring fmtSize(uint64_t b) {
    wchar_t buf[64];
    if (b < 1024) wsprintfW(buf, L"%d B", (int)b);
    else if (b < 1024 * 1024) wsprintfW(buf, L"%d KB", (int)(b / 1024));
    else if (b < 1024ull * 1024 * 1024) wsprintfW(buf, L"%d MB", (int)(b / (1024 * 1024)));
    else wsprintfW(buf, L"%d GB", (int)(b / (1024ull * 1024 * 1024)));
    return buf;
}
static std::wstring pickFile(const wchar_t* filter) {
    wchar_t buf[MAX_PATH] = L"";
    OPENFILENAMEW o; ZeroMemory(&o, sizeof o);
    o.lStructSize = sizeof o; o.hwndOwner = g_hwnd; o.lpstrFilter = filter;
    o.lpstrFile = buf; o.nMaxFile = MAX_PATH;
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    if (GetOpenFileNameW(&o)) return buf;
    return L"";
}
static bool hostRead(const std::wstring& p, std::string& out) {
    FILE* f = _wfopen(p.c_str(), L"rb");
    if (!f) return false;
    char tmp[65536]; size_t r;
    out.clear();
    while ((r = fread(tmp, 1, sizeof tmp, f)) > 0) out.append(tmp, r);
    fclose(f);
    return true;
}
static bool hostWrite(const std::wstring& p, const std::string& d) {
    FILE* f = _wfopen(p.c_str(), L"wb");
    if (!f) return false;
    size_t w = fwrite(d.data(), 1, d.size(), f);
    fclose(f);
    return w == d.size();
}
static std::wstring exportDir() {
    wchar_t b[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"USERPROFILE", b, MAX_PATH);
    std::wstring d = (n && n < MAX_PATH) ? std::wstring(b) + L"\\Documents" : L".";
    CreateDirectoryW(d.c_str(), nullptr);
    d += L"\\INsoftware-Export";
    CreateDirectoryW(d.c_str(), nullptr);
    return d;
}

// ------------------------------------------------------------ Dateisystem (INFS)
struct VFS {
    struct Node { bool dir = false; std::string data; };
    std::map<std::string, Node> n;
    uint64_t quota = 0;
    bool dirty = false;
    std::wstring file;

    static std::string par(const std::string& p) {
        size_t i = p.rfind('/');
        if (i == std::string::npos || i == 0) return "/";
        return p.substr(0, i);
    }
    static std::string join(const std::string& d, const std::string& nm) { return d == "/" ? "/" + nm : d + "/" + nm; }
    bool exists(const std::string& p) const { return p == "/" || n.count(p) > 0; }
    bool isDir(const std::string& p) const {
        if (p == "/") return true;
        auto i = n.find(p);
        return i != n.end() && i->second.dir;
    }
    uint64_t used() const {
        uint64_t u = 0;
        for (auto& kv : n) u += kv.first.size() + kv.second.data.size() + 16;
        return u;
    }
    bool mkdir(const std::string& p) {
        if (exists(p) || !isDir(par(p))) return false;
        n[p].dir = true; dirty = true;
        return true;
    }
    void mkdirs(const std::string& p) {
        if (p == "/" || exists(p)) return;
        mkdirs(par(p));
        mkdir(p);
    }
    bool write(const std::string& p, const std::string& d) {
        if (p.empty() || p[0] != '/' || !isDir(par(p))) return false;
        auto it = n.find(p);
        if (it != n.end() && it->second.dir) return false;
        uint64_t old = it != n.end() ? it->second.data.size() : 0;
        uint64_t add = it != n.end() ? 0 : p.size() + 16;
        if (used() - old + d.size() + add > quota) return false;
        n[p].data = d; n[p].dir = false; dirty = true;
        return true;
    }
    bool read(const std::string& p, std::string& out) const {
        auto it = n.find(p);
        if (it == n.end() || it->second.dir) return false;
        out = it->second.data;
        return true;
    }
    void remove(const std::string& p) {
        if (p == "/") return;
        n.erase(p);
        std::string pre = p + "/";
        for (auto it = n.begin(); it != n.end();) {
            if (it->first.compare(0, pre.size(), pre) == 0) it = n.erase(it); else ++it;
        }
        dirty = true;
    }
    std::vector<std::string> list(const std::string& d) const {
        std::vector<std::string> r;
        std::string pre = d == "/" ? "/" : d + "/";
        for (auto& kv : n) {
            const std::string& k = kv.first;
            if (k.size() > pre.size() && k.compare(0, pre.size(), pre) == 0 && k.find('/', pre.size()) == std::string::npos)
                r.push_back(k.substr(pre.size()));
        }
        return r;
    }
    bool save() {
        if (file.empty()) return false;
        std::string buf = "INFS1\n";
        auto p64 = [&](uint64_t v) { buf.append((const char*)&v, 8); };
        auto p32 = [&](uint32_t v) { buf.append((const char*)&v, 4); };
        p64(quota); p32((uint32_t)n.size());
        for (auto& kv : n) {
            buf.push_back(kv.second.dir ? 1 : 0);
            p32((uint32_t)kv.first.size()); buf += kv.first;
            p64(kv.second.data.size()); buf += kv.second.data;
        }
        std::wstring tmp = file + L".tmp";
        if (!hostWrite(tmp, buf)) return false;
        if (!MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) return false;
        dirty = false;
        return true;
    }
    bool load() {
        std::string b;
        if (!hostRead(file, b)) return false;
        if (b.size() < 18 || b.compare(0, 6, "INFS1\n") != 0) return false;
        size_t p = 6;
        auto g64 = [&](uint64_t& v) { if (p + 8 > b.size()) return false; memcpy(&v, &b[p], 8); p += 8; return true; };
        auto g32 = [&](uint32_t& v) { if (p + 4 > b.size()) return false; memcpy(&v, &b[p], 4); p += 4; return true; };
        uint64_t q; uint32_t cnt;
        if (!g64(q) || !g32(cnt)) return false;
        std::map<std::string, Node> m;
        for (uint32_t i = 0; i < cnt; i++) {
            if (p >= b.size()) return false;
            bool dir = b[p++] != 0;
            uint32_t pl; uint64_t dl;
            if (!g32(pl) || p + pl > b.size()) return false;
            std::string path = b.substr(p, pl); p += pl;
            if (!g64(dl) || p + dl > b.size()) return false;
            Node nd; nd.dir = dir; nd.data = b.substr(p, (size_t)dl); p += (size_t)dl;
            m[path] = nd;
        }
        n = m; quota = q; dirty = false;
        return true;
    }
};
static VFS g_vfs;

// ------------------------------------------------------------ Benutzer
struct User { std::string name, hash; bool admin = false; };
static std::vector<User> g_users;
static std::string g_cur, g_lang = "Deutsch", g_country = "Deutschland", g_region;

static std::string hashPw(const std::string& salt, const std::string& pw) {
    uint64_t h = 1469598103934665603ULL;
    std::string s = salt + "|" + pw + "|INsoftware";
    for (int i = 0; i < 4096; i++)
        for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    h ^= h >> 29;
    char b[40];
    snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}
static bool nameOk(const std::string& n) {
    if (n.empty() || n.size() > 24) return false;
    for (unsigned char c : n) if (c == '|' || c == '/' || c == '\\' || c < 32) return false;
    return true;
}
static std::string home() { return "/users/" + g_cur; }
static void saveUsers() {
    std::string t;
    for (auto& u : g_users) t += u.name + "|" + u.hash + "|" + (u.admin ? "1" : "0") + "\n";
    g_vfs.write("/system/users", t);
    g_vfs.write("/system/config", g_lang + "|" + g_country + "|" + g_region + "\n");
}
static void loadUsers() {
    g_users.clear();
    std::string t;
    if (g_vfs.read("/system/users", t)) {
        std::istringstream is(t); std::string l;
        while (std::getline(is, l)) {
            l = trimS(l);
            size_t a = l.find('|'), b = l.rfind('|');
            if (a == std::string::npos || a == b) continue;
            User u; u.name = l.substr(0, a); u.hash = l.substr(a + 1, b - a - 1); u.admin = l.substr(b + 1) == "1";
            g_users.push_back(u);
        }
    }
    if (g_vfs.read("/system/config", t)) {
        std::istringstream is(t); std::string l;
        if (std::getline(is, l)) {
            l = trimS(l);
            size_t a = l.find('|'), b = l.rfind('|');
            if (a != std::string::npos && b != a) { g_lang = l.substr(0, a); g_country = l.substr(a + 1, b - a - 1); g_region = l.substr(b + 1); }
        }
    }
}
static void makeUserDirs(const std::string& n) {
    g_vfs.mkdirs("/users/" + n + "/Dokumente");
    g_vfs.mkdirs("/users/" + n + "/code");
    g_vfs.mkdirs("/users/" + n + "/Bilder");
    g_vfs.mkdirs("/mail/" + n);
}
static bool addUser(const std::string& name, const std::string& pw, bool admin, std::string& err) {
    if (!nameOk(name)) { err = "Ungültiger Benutzername (max. 24 Zeichen, kein | / \\)"; return false; }
    for (auto& u : g_users) if (lowerS(u.name) == lowerS(name)) { err = "Benutzer existiert bereits"; return false; }
    if (pw.empty()) { err = "Passwort fehlt"; return false; }
    User u; u.name = name; u.hash = hashPw(name, pw); u.admin = admin;
    g_users.push_back(u);
    makeUserDirs(name);
    saveUsers();
    return true;
}

// ------------------------------------------------------------ IN-Script Interpreter
struct Val { bool s = false; double n = 0; std::string t; };
struct Interp {
    std::map<std::string, Val> var;
    std::string out;
    const std::string* src = nullptr;
    size_t p = 0;

    static std::string fmt(double d) {
        char b[64];
        if (d == std::floor(d) && std::fabs(d) < 1e15) snprintf(b, sizeof b, "%.0f", d); else snprintf(b, sizeof b, "%g", d);
        return b;
    }
    static std::string str(const Val& v) { return v.s ? v.t : fmt(v.n); }
    void skip() { while (p < src->size() && isspace((unsigned char)(*src)[p])) p++; }
    char cur() { return p < src->size() ? (*src)[p] : 0; }
    static Val num(double d) { Val v; v.n = d; return v; }
    Val call(const std::string& id, const Val& a) {
        if (id == "len") return num(a.s ? (double)a.t.size() : (double)str(a).size());
        if (id == "sqrt") return num(std::sqrt(a.n));
        if (id == "abs") return num(std::fabs(a.n));
        if (id == "floor") return num(std::floor(a.n));
        if (id == "rnd") return num((double)(rand() % std::max(1, (int)a.n)));
        if (id == "str") { Val v; v.s = true; v.t = str(a); return v; }
        if (id == "num") return num(atof(str(a).c_str()));
        throw std::runtime_error("Unbekannte Funktion: " + id);
    }
    Val primary() {
        skip();
        char c = cur();
        if (c == '(') {
            p++; Val v = cmp(); skip();
            if (cur() != ')') throw std::runtime_error("')' fehlt");
            p++; return v;
        }
        if (c == '"') {
            p++; Val v; v.s = true;
            while (p < src->size() && (*src)[p] != '"') { v.t.push_back((*src)[p]); p++; }
            if (cur() != '"') throw std::runtime_error("Text nicht geschlossen");
            p++; return v;
        }
        if (isdigit((unsigned char)c) || c == '.') {
            char* e; double d = strtod(src->c_str() + p, &e);
            p = (size_t)(e - src->c_str());
            return num(d);
        }
        if (isalpha((unsigned char)c) || c == '_') {
            std::string id;
            while (isalnum((unsigned char)cur()) || cur() == '_') { id.push_back(cur()); p++; }
            skip();
            if (cur() == '(') {
                p++; Val a = cmp(); skip();
                if (cur() != ')') throw std::runtime_error("')' fehlt");
                p++; return call(id, a);
            }
            auto it = var.find(id);
            if (it == var.end()) throw std::runtime_error("Unbekannte Variable: " + id);
            return it->second;
        }
        throw std::runtime_error("Ausdruck erwartet");
    }
    Val unary() {
        skip();
        if (cur() == '-') { p++; Val v = unary(); if (v.s) throw std::runtime_error("Zahl erwartet"); v.n = -v.n; return v; }
        return primary();
    }
    Val mul() {
        Val a = unary();
        for (;;) {
            skip(); char c = cur();
            if (c != '*' && c != '/' && c != '%') return a;
            p++; Val b = unary();
            if (a.s || b.s) throw std::runtime_error("Zahlen erwartet");
            if (c == '*') a.n *= b.n;
            else {
                if (b.n == 0) throw std::runtime_error("Division durch 0");
                if (c == '/') a.n /= b.n; else a.n = std::fmod(a.n, b.n);
            }
        }
    }
    Val add() {
        Val a = mul();
        for (;;) {
            skip(); char c = cur();
            if (c != '+' && c != '-') return a;
            p++; Val b = mul();
            if (c == '+') {
                if (a.s || b.s) { Val r; r.s = true; r.t = str(a) + str(b); a = r; } else a.n += b.n;
            } else {
                if (a.s || b.s) throw std::runtime_error("Zahlen erwartet");
                a.n -= b.n;
            }
        }
    }
    Val cmp() {
        Val a = add();
        skip();
        char c = cur(), d = p + 1 < src->size() ? (*src)[p + 1] : 0;
        std::string op;
        if ((c == '=' || c == '!' || c == '<' || c == '>') && d == '=') { op = std::string(1, c) + "="; p += 2; }
        else if (c == '<' || c == '>') { op = std::string(1, c); p++; }
        else return a;
        Val b = add();
        bool r;
        if (a.s || b.s) {
            std::string x = str(a), y = str(b);
            r = op == "==" ? x == y : op == "!=" ? x != y : op == "<" ? x < y : op == ">" ? x > y : op == "<=" ? x <= y : x >= y;
        } else {
            double x = a.n, y = b.n;
            r = op == "==" ? x == y : op == "!=" ? x != y : op == "<" ? x < y : op == ">" ? x > y : op == "<=" ? x <= y : x >= y;
        }
        return num(r ? 1 : 0);
    }
    Val eval(const std::string& e) {
        src = &e; p = 0;
        Val v = cmp(); skip();
        if (p < e.size()) throw std::runtime_error("Unerwartetes Zeichen im Ausdruck");
        return v;
    }
    void run(const std::string& code) {
        std::vector<std::string> ln;
        { std::istringstream is(code); std::string l; while (std::getline(is, l)) ln.push_back(trimS(l)); }
        std::vector<int> match(ln.size(), -1), stk;
        auto word = [](const std::string& l) { size_t i = 0; while (i < l.size() && !isspace((unsigned char)l[i])) i++; return l.substr(0, i); };
        for (size_t i = 0; i < ln.size(); i++) {
            std::string w = word(ln[i]);
            if (w == "if" || w == "while") stk.push_back((int)i);
            else if (w == "end") {
                if (stk.empty()) { out += "Fehler in Zeile " + std::to_string(i + 1) + ": 'end' ohne Block\n"; return; }
                match[i] = stk.back(); match[stk.back()] = (int)i; stk.pop_back();
            }
        }
        if (!stk.empty()) { out += "Fehler: Block in Zeile " + std::to_string(stk.back() + 1) + " nicht mit 'end' geschlossen\n"; return; }
        size_t pc = 0; long steps = 0;
        try {
            while (pc < ln.size()) {
                if (++steps > 400000) throw std::runtime_error("Abbruch: zu viele Schritte (Endlosschleife?)");
                if (out.size() > 300000) throw std::runtime_error("Abbruch: zu viel Ausgabe");
                const std::string& l = ln[pc];
                if (l.empty() || l[0] == '#') { pc++; continue; }
                std::string w = word(l);
                std::string rest = trimS(l.substr(w.size()));
                if (w == "print") out += str(eval(rest)) + "\n";
                else if (w == "let") {
                    size_t e = rest.find('=');
                    if (e == std::string::npos) throw std::runtime_error("let: '=' fehlt");
                    std::string nm = trimS(rest.substr(0, e));
                    if (nm.empty()) throw std::runtime_error("let: Name fehlt");
                    std::string rhs = rest.substr(e + 1);
                    var[nm] = eval(rhs);
                } else if (w == "if" || w == "while") {
                    Val v = eval(rest);
                    bool t = v.s ? !v.t.empty() : v.n != 0;
                    if (!t) pc = (size_t)match[pc];
                } else if (w == "end") {
                    if (ln[(size_t)match[pc]].compare(0, 5, "while") == 0) { pc = (size_t)match[pc]; continue; }
                } else throw std::runtime_error("Unbekannter Befehl: " + w);
                pc++;
            }
        } catch (std::exception& e) {
            out += "Fehler in Zeile " + std::to_string(pc + 1) + ": " + e.what() + "\n";
        }
    }
};

// ------------------------------------------------------------ .imp Apps
struct Imp { std::string name, code; bool ok = false; };
static Imp parseImp(const std::string& s) {
    Imp r;
    std::istringstream is(s); std::string line;
    if (!std::getline(is, line)) return r;
    if (trimS(line) != "IMP1") return r;
    while (std::getline(is, line)) {
        line = trimS(line);
        if (line == "---") break;
        if (line.compare(0, 5, "name=") == 0) r.name = trimS(line.substr(5));
    }
    std::string l2;
    while (std::getline(is, l2)) r.code += l2 + "\n";
    r.ok = !r.name.empty();
    return r;
}

// ------------------------------------------------------------ App-Basis
struct Field { std::wstring t; bool pw = false; };
struct App {
    std::wstring title = L"App";
    int dw = 720, dh = 500;
    struct B { RECT r; std::function<void()> fn; };
    std::vector<B> btns;
    std::vector<Field*> flds;
    Field* focus = nullptr;
    bool closeMe = false;
    std::wstring status;

    virtual ~App() {}
    virtual void draw(HDC dc, int w, int h) = 0;
    virtual void mouse(int x, int y, int k) { if (k == 0) hit(x, y); }
    virtual void key(wchar_t c) { fieldKey(c); }
    virtual void vkey(UINT vk) { if (vk == VK_TAB && focus) tab(); }
    virtual void wheel(int) {}
    virtual void tick() {}
    virtual void enter() {}

    bool hit(int x, int y) {
        POINT pt = {x, y};
        for (int i = (int)btns.size() - 1; i >= 0; i--) {
            if (PtInRect(&btns[i].r, pt)) {
                std::function<void()> f = btns[i].fn;
                if (f) f();
                return true;
            }
        }
        return false;
    }
    void tab() {
        if (flds.empty()) return;
        size_t i = 0;
        for (; i < flds.size(); i++) if (flds[i] == focus) break;
        focus = flds[(i + 1) % flds.size()];
    }
    bool fieldKey(wchar_t c) {
        if (!focus) return false;
        if (c == 8) { if (!focus->t.empty()) focus->t.pop_back(); }
        else if (c == 13) enter();
        else if (c == 22) {
            std::wstring s = clipGet();
            for (wchar_t ch : s) if (ch >= 32) focus->t.push_back(ch); else break;
        } else if (c >= 32 && c != 127) focus->t.push_back(c);
        return true;
    }
    void btn(HDC dc, RECT r, const std::wstring& l, std::function<void()> fn, bool on = false, COLORREF col = C_BTN) {
        fillR(dc, r, on ? C_ACC : col);
        lblC(dc, r, l, C_TXT);
        btns.push_back({r, fn});
    }
    void field(HDC dc, RECT r, Field& f) {
        fillR(dc, r, C_FIELD);
        frameR(dc, r, focus == &f ? C_ACC : RGB(70, 76, 96));
        std::wstring s = f.pw ? std::wstring(f.t.size(), L'*') : f.t;
        SelectObject(dc, fUI);
        SIZE sz; int maxw = r.right - r.left - 16;
        while (!s.empty()) {
            GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &sz);
            if (sz.cx <= maxw) break;
            s.erase(0, 1);
        }
        if (focus == &f && (GetTickCount() / 500) % 2 == 0) s += L"|";
        RECT t = r; t.left += 6;
        lblC(dc, t, s, C_TXT, fUI, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        flds.push_back(&f);
        Field* pf = &f;
        btns.push_back({r, [this, pf] { focus = pf; }});
    }
    void begin() { btns.clear(); flds.clear(); }
};

static void openApp(const std::string& id, const std::string& arg = "");
static void requestStage(int s);

// ------------------------------------------------------------ Mehrzeiliges Textfeld
struct TextBox {
    std::vector<std::wstring> ln{std::wstring()};
    int cx = 0, cy = 0, sc = 0;
    void set(const std::wstring& s) {
        ln.clear(); std::wstring cur;
        for (wchar_t c : s) {
            if (c == L'\n') { ln.push_back(cur); cur.clear(); }
            else if (c != L'\r') cur.push_back(c);
        }
        ln.push_back(cur); cx = cy = sc = 0;
    }
    std::wstring get() const {
        std::wstring s;
        for (size_t i = 0; i < ln.size(); i++) { if (i) s += L'\n'; s += ln[i]; }
        return s;
    }
    void ins(wchar_t c) { ln[cy].insert(cx, 1, c); cx++; }
    void key(wchar_t c) {
        if (c == 8) {
            if (cx > 0) { ln[cy].erase(cx - 1, 1); cx--; }
            else if (cy > 0) { cx = (int)ln[cy - 1].size(); ln[cy - 1] += ln[cy]; ln.erase(ln.begin() + cy); cy--; }
        } else if (c == 13) {
            std::wstring rest = ln[cy].substr(cx); ln[cy].erase(cx);
            ln.insert(ln.begin() + cy + 1, rest); cy++; cx = 0;
        } else if (c == 9) { ins(L' '); ins(L' '); }
        else if (c == 22) {
            std::wstring s = clipGet();
            for (wchar_t ch : s) { if (ch == L'\n') key(13); else if (ch >= 32) ins(ch); }
        } else if (c >= 32 && c != 127) ins(c);
    }
    void vkey(UINT vk) {
        switch (vk) {
        case VK_LEFT: if (cx > 0) cx--; else if (cy > 0) { cy--; cx = (int)ln[cy].size(); } break;
        case VK_RIGHT: if (cx < (int)ln[cy].size()) cx++; else if (cy + 1 < (int)ln.size()) { cy++; cx = 0; } break;
        case VK_UP: if (cy > 0) { cy--; cx = std::min(cx, (int)ln[cy].size()); } break;
        case VK_DOWN: if (cy + 1 < (int)ln.size()) { cy++; cx = std::min(cx, (int)ln[cy].size()); } break;
        case VK_HOME: cx = 0; break;
        case VK_END: cx = (int)ln[cy].size(); break;
        case VK_PRIOR: cy = std::max(0, cy - 15); cx = std::min(cx, (int)ln[cy].size()); break;
        case VK_NEXT: cy = std::min((int)ln.size() - 1, cy + 15); cx = std::min(cx, (int)ln[cy].size()); break;
        case VK_DELETE:
            if (cx < (int)ln[cy].size()) ln[cy].erase(cx, 1);
            else if (cy + 1 < (int)ln.size()) { ln[cy] += ln[cy + 1]; ln.erase(ln.begin() + cy + 1); }
            break;
        }
    }
    void click(int x, int y, RECT r) {
        int row = sc + (y - r.top - 4) / g_lh;
        cy = std::max(0, std::min((int)ln.size() - 1, row));
        int col = (x - r.left - 6 + g_cw / 2) / g_cw;
        cx = std::max(0, std::min((int)ln[cy].size(), col));
    }
    void wheel(int d) { sc = std::max(0, std::min((int)ln.size() - 1, sc - d * 3)); }
    void draw(HDC dc, RECT r, bool foc) {
        fillR(dc, r, C_FIELD);
        frameR(dc, r, foc ? C_ACC : RGB(70, 76, 96));
        int rows = std::max(1, (int)(r.bottom - r.top - 8) / g_lh);
        if (cy < sc) sc = cy;
        if (cy >= sc + rows) sc = cy - rows + 1;
        int save = SaveDC(dc);
        IntersectClipRect(dc, r.left + 1, r.top + 1, r.right - 1, r.bottom - 1);
        SelectObject(dc, fMono);
        for (int i = 0; i < rows && sc + i < (int)ln.size(); i++)
            lbl(dc, r.left + 6, r.top + 4 + i * g_lh, ln[sc + i], C_TXT, fMono);
        if (foc && (GetTickCount() / 500) % 2 == 0) {
            int x = r.left + 6 + cx * g_cw, y = r.top + 4 + (cy - sc) * g_lh;
            fillR(dc, RC(x, y, 2, g_lh), C_TXT);
        }
        RestoreDC(dc, save);
    }
};

// ------------------------------------------------------------ Boot / Setup / Login
struct BootStage : App {
    DWORD t0 = GetTickCount(); int next;
    explicit BootStage(int n) : next(n) {}
    void draw(HDC dc, int w, int h) override {
        fillR(dc, RC(0, 0, w, h), RGB(0, 0, 0));
        int cx = w / 2, cy = h / 2 - 40;
        RECT logo = RC(cx - 60, cy - 60, 120, 120);
        fillR(dc, logo, C_ACC);
        lblC(dc, logo, L"IN", RGB(255, 255, 255), fHuge);
        lblC(dc, RC(cx - 200, cy + 70, 400, 50), L"INsoftware", C_TXT, fBig);
        DWORD el = GetTickCount() - t0;
        double pr = std::min(1.0, el / 3400.0);
        RECT bar = RC(cx - 150, cy + 140, 300, 8);
        fillR(dc, bar, RGB(40, 40, 50));
        fillR(dc, RC(bar.left, bar.top, (int)(300 * pr), 8), C_ACC);
        const wchar_t* msgs[] = {L"Kernel wird initialisiert...", L"Virtuelle SSD wird eingebunden...", L"Dienste werden gestartet...", L"Desktop wird vorbereitet..."};
        lblC(dc, RC(cx - 250, cy + 160, 500, 30), msgs[std::min(3, (int)(pr * 4))], C_DIM, fSmall);
        lblC(dc, RC(0, h - 40, w, 30), L"F11 = Vollbild an/aus", RGB(90, 90, 100), fSmall);
    }
    void tick() override { if (GetTickCount() - t0 > 3600) requestStage(next); }
};

struct SetupStage : App {
    int page = 0, li = 0, ci = 0, gi = 2;
    Field region, name, p1, p2;
    std::wstring err;
    std::vector<std::wstring> langs{L"Deutsch", L"English", L"Français", L"Español", L"Italiano", L"Türkçe"};
    std::vector<std::wstring> countries{L"Deutschland", L"Österreich", L"Schweiz", L"USA", L"Vereinigtes Königreich", L"Frankreich", L"Spanien", L"Italien", L"Türkei"};
    int gbs[6] = {1, 2, 4, 8, 16, 32};
    SetupStage() { p1.pw = p2.pw = true; focus = &region; }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_BG);
        int pw = 700, ph = 520, x0 = (w - pw) / 2, y0 = std::max(10, (h - ph) / 2);
        fillR(dc, RC(x0, y0, pw, ph), C_PANEL);
        lbl(dc, x0 + 24, y0 + 16, L"INsoftware Setup", C_TXT, fBig);
        wchar_t st[32]; wsprintfW(st, L"Schritt %d von 3", page + 1);
        lbl(dc, x0 + pw - 120, y0 + 24, st, C_DIM, fSmall);
        int y = y0 + 80;
        if (page == 0) {
            lbl(dc, x0 + 24, y, L"Sprache", C_DIM); y += 28;
            for (int i = 0; i < (int)langs.size(); i++)
                btn(dc, RC(x0 + 24 + (i % 3) * 215, y + (i / 3) * 38, 205, 32), langs[i], [this, i] { li = i; }, li == i);
            y += 90;
            lbl(dc, x0 + 24, y, L"Land", C_DIM); y += 28;
            for (int i = 0; i < (int)countries.size(); i++)
                btn(dc, RC(x0 + 24 + (i % 3) * 215, y + (i / 3) * 38, 205, 32), countries[i], [this, i] { ci = i; }, ci == i);
            y += 125;
            lbl(dc, x0 + 24, y, L"Region / Bundesland", C_DIM);
            field(dc, RC(x0 + 24, y + 26, 400, 32), region);
        } else if (page == 1) {
            lbl(dc, x0 + 24, y, L"Maximaler Speicher der virtuellen SSD", C_DIM); y += 30;
            for (int i = 0; i < 6; i++) {
                wchar_t b[16]; wsprintfW(b, L"%d GB", gbs[i]);
                btn(dc, RC(x0 + 24 + (i % 3) * 215, y + (i / 3) * 42, 205, 36), b, [this, i] { gi = i; }, gi == i);
            }
            y += 110;
            lbl(dc, x0 + 24, y, L"Der Speicher wird nur belegt, wenn du ihn nutzt (Obergrenze).", C_TXT, fSmall);
            ULARGE_INTEGER fr; fr.QuadPart = 0;
            if (GetDiskFreeSpaceExW(nullptr, &fr, nullptr, nullptr)) {
                lbl(dc, x0 + 24, y + 24, L"Freier Platz auf deinem echten Laufwerk: " + fmtSize(fr.QuadPart), C_DIM, fSmall);
            }
        } else {
            lbl(dc, x0 + 24, y, L"Benutzername", C_DIM);
            field(dc, RC(x0 + 24, y + 26, 400, 32), name); y += 76;
            lbl(dc, x0 + 24, y, L"Passwort", C_DIM);
            field(dc, RC(x0 + 24, y + 26, 400, 32), p1); y += 76;
            lbl(dc, x0 + 24, y, L"Passwort wiederholen", C_DIM);
            field(dc, RC(x0 + 24, y + 26, 400, 32), p2);
        }
        if (!err.empty()) lbl(dc, x0 + 24, y0 + ph - 90, err, RGB(255, 110, 110));
        if (page > 0) btn(dc, RC(x0 + 24, y0 + ph - 56, 120, 36), L"Zurück", [this] { page--; err.clear(); focus = nullptr; });
        btn(dc, RC(x0 + pw - 164, y0 + ph - 56, 140, 36), page == 2 ? L"Fertigstellen" : L"Weiter", [this] { next(); }, true);
    }
    void enter() override { next(); }
    void next() {
        err.clear();
        if (page == 0) { page = 1; focus = nullptr; return; }
        if (page == 1) {
            ULARGE_INTEGER fr; fr.QuadPart = 0;
            GetDiskFreeSpaceExW(nullptr, &fr, nullptr, nullptr);
            if (fr.QuadPart && (uint64_t)gbs[gi] * 1024ull * 1024 * 1024 > fr.QuadPart) { err = L"Nicht genug freier Platz auf dem Laufwerk."; return; }
            page = 2; focus = &name; return;
        }
        std::string nm = U(name.t), pw = U(p1.t);
        if (!nameOk(nm)) { err = L"Ungültiger Name (max. 24 Zeichen, kein | / \\)"; return; }
        if (pw.empty()) { err = L"Bitte ein Passwort eingeben."; return; }
        if (p1.t != p2.t) { err = L"Die Passwörter stimmen nicht überein."; return; }
        g_vfs.n.clear();
        g_vfs.quota = (uint64_t)gbs[gi] * 1024ull * 1024 * 1024;
        g_vfs.mkdirs("/system"); g_vfs.mkdirs("/users"); g_vfs.mkdirs("/apps"); g_vfs.mkdirs("/mail");
        g_users.clear();
        g_lang = U(langs[li]); g_country = U(countries[ci]); g_region = U(region.t);
        std::string e;
        addUser(nm, pw, true, e);
        std::string hd = "/users/" + nm;
        g_vfs.write(hd + "/Willkommen.txt", "Willkommen bei INsoftware!\n\nAlles hier liegt in deiner virtuellen SSD.\nProbiere die IDE (IN-Script), Paint, Mail und den 3D-Editor aus.\nPrograme von Windows startest du mit 'Programm starten'.\n");
        g_vfs.write(hd + "/code/hallo.is", "# Beispiel in IN-Script\nlet i = 1\nwhile i <= 5\n  print \"Zahl \" + i\n  let i = i + 1\nend\n");
        g_vfs.write(hd + "/Zaehler.imp", "IMP1\nname=Zaehler\nicon=Z\n---\nlet n = 1\nwhile n <= 10\n  print \"Zaehler: \" + n\n  let n = n + 1\nend\n");
        g_vfs.write("/mail/" + nm + "/m1", "INsoftware\nWillkommen\n" + U(clockStr(true)) + "\n\nHallo " + nm + ", dein System ist eingerichtet. Mails gehen an andere Benutzer dieses Systems.\n");
        g_vfs.save();
        requestStage(2);
    }
};

struct LoginStage : App {
    int sel = 0; Field pw; std::wstring err;
    LoginStage() { pw.pw = true; focus = &pw; }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), RGB(14, 22, 48));
        int cx = w / 2;
        lblC(dc, RC(cx - 200, 40, 400, 60), L"INsoftware", C_TXT, fBig);
        lblC(dc, RC(cx - 200, 90, 400, 24), clockStr(false) + L"   " + clockStr(true), C_DIM, fUI);
        int y = 150;
        for (int i = 0; i < (int)g_users.size() && i < 8; i++)
            btn(dc, RC(cx - 150, y + i * 42, 300, 36), W(g_users[i].name), [this, i] { sel = i; err.clear(); focus = &pw; }, sel == i);
        y += std::min((int)g_users.size(), 8) * 42 + 16;
        field(dc, RC(cx - 150, y, 300, 36), pw);
        btn(dc, RC(cx - 150, y + 46, 300, 36), L"Anmelden", [this] { enter(); }, true);
        if (!err.empty()) lblC(dc, RC(cx - 200, y + 92, 400, 24), err, RGB(255, 120, 120));
        btn(dc, RC(w - 150, h - 50, 130, 34), L"Herunterfahren", [] { requestStage(4); });
    }
    void enter() override {
        if (sel < 0 || sel >= (int)g_users.size()) return;
        if (hashPw(g_users[sel].name, U(pw.t)) == g_users[sel].hash) { g_cur = g_users[sel].name; pw.t.clear(); requestStage(3); }
        else { err = L"Falsches Passwort."; pw.t.clear(); }
    }
};

// ------------------------------------------------------------ Apps
static std::string fixName(std::string n) {
    n = trimS(n);
    for (auto& c : n) if (c == '/' || c == '\\' || c == '|') c = '_';
    return n;
}

struct ConsoleApp : App {
    std::vector<std::wstring> lines; int scroll = 0;
    ConsoleApp(const std::wstring& t, const std::string& code) {
        title = t; dw = 640; dh = 420;
        Interp in; in.run(code);
        if (in.out.empty()) in.out = "(keine Ausgabe)\n";
        std::istringstream is(in.out); std::string l;
        while (std::getline(is, l)) lines.push_back(W(l));
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), RGB(10, 12, 16));
        int rows = h / g_lh;
        for (int i = 0; i < rows && scroll + i < (int)lines.size(); i++) lbl(dc, 8, 4 + i * g_lh, lines[scroll + i], RGB(120, 240, 140), fMono);
    }
    void wheel(int d) override { scroll = std::max(0, std::min((int)lines.size() - 1, scroll - d * 3)); }
};

struct InstallApp : App {
    std::string path; Imp imp;
    explicit InstallApp(const std::string& p) : path(p) {
        title = L".imp Installation"; dw = 460; dh = 220;
        std::string c; if (g_vfs.read(p, c)) imp = parseImp(c);
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        if (!imp.ok) { lbl(dc, 20, 20, L"Keine gültige .imp-Datei.", RGB(255, 120, 120)); return; }
        lbl(dc, 20, 20, L"App: " + W(imp.name), C_TXT, fBig);
        btn(dc, RC(20, 90, 200, 36), L"Installieren", [this] {
            std::string dest = "/apps/" + fixName(imp.name) + ".imp", c;
            g_vfs.read(path, c);
            if (g_vfs.write(dest, c)) { status = L"Installiert! Sie erscheint im Startmenü und auf dem Desktop."; openApp("refresh"); }
            else status = L"Fehler: Speicher voll oder Name ungültig.";
        }, true);
        btn(dc, RC(230, 90, 200, 36), L"Einmal ausführen", [this] { openApp("console", imp.name + "\n" + imp.code); });
        lbl(dc, 20, 145, status, C_DIM, fSmall);
    }
};

struct FilesApp : App {
    std::string cwd, sel; Field nameF; int scroll = 0;
    explicit FilesApp(const std::string& s) : cwd(s) {
        title = L"Dateien"; dw = 780; dh = 540;
        if (!g_vfs.isDir(cwd)) cwd = "/";
    }
    void openSel() {
        if (sel.empty()) return;
        std::string p = VFS::join(cwd, sel), e = lowerS(sel);
        if (g_vfs.isDir(p)) { cwd = p; sel.clear(); scroll = 0; return; }
        if (e.size() > 4 && e.substr(e.size() - 4) == ".imp") openApp("install", p);
        else if (e.size() > 4 && e.substr(e.size() - 4) == ".bmp") openApp("paint", p);
        else openApp("editor", p);
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        btn(dc, RC(8, 8, 56, 30), L"Hoch", [this] { cwd = VFS::par(cwd); sel.clear(); scroll = 0; });
        btn(dc, RC(70, 8, 90, 30), L"Öffnen", [this] { openSel(); });
        btn(dc, RC(166, 8, 100, 30), L"Löschen", [this] {
            if (!sel.empty()) { g_vfs.remove(VFS::join(cwd, sel)); sel.clear(); status = L"Gelöscht."; }
        }, false, C_RED);
        btn(dc, RC(272, 8, 90, 30), L"Export", [this] {
            std::string d;
            if (!sel.empty() && g_vfs.read(VFS::join(cwd, sel), d)) {
                std::wstring tgt = exportDir() + L"\\" + W(sel);
                status = hostWrite(tgt, d) ? L"Exportiert nach: " + tgt : L"Export fehlgeschlagen.";
            } else status = L"Bitte eine Datei auswählen.";
        });
        btn(dc, RC(368, 8, 90, 30), L"Import", [this] {
            std::wstring f = pickFile(L"Alle Dateien\0*.*\0");
            if (f.empty()) return;
            std::string d;
            if (!hostRead(f, d)) { status = L"Datei nicht lesbar."; return; }
            size_t sl = f.find_last_of(L"\\/");
            std::string nm = fixName(U(f.substr(sl == std::wstring::npos ? 0 : sl + 1)));
            status = g_vfs.write(VFS::join(cwd, nm), d) ? L"Importiert: " + W(nm) : L"Import fehlgeschlagen (Speicher voll?).";
        });
        lbl(dc, 10, 48, L"Pfad: " + W(cwd), C_DIM, fSmall);
        field(dc, RC(8, 70, 260, 28), nameF);
        btn(dc, RC(274, 70, 110, 28), L"Neuer Ordner", [this] {
            std::string n = fixName(U(nameF.t));
            if (!n.empty() && g_vfs.mkdir(VFS::join(cwd, n))) { nameF.t.clear(); status = L"Ordner erstellt."; } else status = L"Ordner nicht möglich.";
        });
        btn(dc, RC(390, 70, 110, 28), L"Neue Datei", [this] {
            std::string n = fixName(U(nameF.t));
            if (!n.empty() && !g_vfs.exists(VFS::join(cwd, n)) && g_vfs.write(VFS::join(cwd, n), "")) { nameF.t.clear(); status = L"Datei erstellt."; } else status = L"Datei nicht möglich.";
        });
        std::vector<std::string> ents = g_vfs.list(cwd);
        std::sort(ents.begin(), ents.end(), [&](const std::string& a, const std::string& b) {
            bool da = g_vfs.isDir(VFS::join(cwd, a)), db = g_vfs.isDir(VFS::join(cwd, b));
            if (da != db) return da;
            return lowerS(a) < lowerS(b);
        });
        int rows = std::max(1, (h - 150) / 26);
        scroll = std::max(0, std::min(scroll, std::max(0, (int)ents.size() - rows)));
        for (int i = 0; i < rows && scroll + i < (int)ents.size(); i++) {
            std::string e = ents[scroll + i], p = VFS::join(cwd, e);
            bool d = g_vfs.isDir(p);
            RECT r = RC(8, 108 + i * 26, w - 16, 24);
            fillR(dc, r, sel == e ? C_ACC : (i % 2 ? RGB(34, 38, 52) : RGB(38, 42, 58)));
            lbl(dc, 14, r.top + 2, d ? L"[Ordner]" : L"[Datei]", C_DIM, fSmall);
            lbl(dc, 90, r.top + 2, W(e), C_TXT);
            if (!d) lbl(dc, w - 110, r.top + 2, fmtSize(g_vfs.n[p].data.size()), C_DIM, fSmall);
            btns.push_back({r, [this, e, d] {
                if (d) { cwd = VFS::join(cwd, e); sel.clear(); scroll = 0; }
                else if (sel == e) openSel(); else sel = e;
            }});
        }
        double pr = g_vfs.quota ? (double)g_vfs.used() / (double)g_vfs.quota : 0;
        fillR(dc, RC(8, h - 38, 200, 8), RGB(50, 54, 70));
        fillR(dc, RC(8, h - 38, (int)(200 * std::min(1.0, pr)), 8), C_ACC);
        lbl(dc, 216, h - 46, fmtSize(g_vfs.used()) + L" von " + fmtSize(g_vfs.quota) + L"   " + status, C_DIM, fSmall);
    }
    void wheel(int d) override { scroll = std::max(0, scroll - d * 3); }
};

struct EditorApp : App {
    Field path; TextBox tb; RECT tbR{};
    explicit EditorApp(const std::string& p) {
        title = L"Editor"; dw = 760; dh = 520;
        path.t = W(p.empty() ? home() + "/Dokumente/neu.txt" : p);
        std::string c;
        if (!p.empty() && g_vfs.read(p, c)) tb.set(W(c));
    }
    void doSave() { status = g_vfs.write(U(path.t), U(tb.get())) ? L"Gespeichert." : L"Speichern fehlgeschlagen (Pfad/Speicher)."; }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        field(dc, RC(8, 8, w - 290, 30), path);
        btn(dc, RC(w - 276, 8, 80, 30), L"Neu", [this] { tb.set(L""); status = L"Neu."; });
        btn(dc, RC(w - 190, 8, 90, 30), L"Laden", [this] {
            std::string c; if (g_vfs.read(U(path.t), c)) { tb.set(W(c)); status = L"Geladen."; } else status = L"Datei nicht gefunden.";
        });
        btn(dc, RC(w - 94, 8, 86, 30), L"Speichern", [this] { doSave(); }, true);
        tbR = RC(8, 46, w - 16, h - 78);
        tb.draw(dc, tbR, focus == nullptr);
        lbl(dc, 10, h - 26, status + L"   (Strg+S speichert)", C_DIM, fSmall);
    }
    void mouse(int x, int y, int k) override {
        if (k != 0) return;
        if (hit(x, y)) return;
        POINT pt = {x, y};
        if (PtInRect(&tbR, pt)) { focus = nullptr; tb.click(x, y, tbR); }
    }
    void key(wchar_t c) override { if (c == 19) { doSave(); return; } if (!fieldKey(c)) tb.key(c); }
    void vkey(UINT vk) override { if (focus) App::vkey(vk); else tb.vkey(vk); }
    void wheel(int d) override { tb.wheel(d); }
};

struct IdeApp : App {
    Field fname; TextBox tb; RECT tbR{}; std::vector<std::wstring> outL; int osc = 0;
    IdeApp(const std::string& p) {
        title = L"IN-IDE (IN-Script)"; dw = 860; dh = 600;
        fname.t = L"projekt.is";
        std::string c;
        if (!p.empty() && g_vfs.read(p, c)) {
            tb.set(W(c)); size_t s = p.rfind('/'); fname.t = W(p.substr(s + 1));
        } else tb.set(L"# IN-Script: print, let, if, while, end\nlet x = 1\nwhile x <= 5\n  print \"Quadrat von \" + x + \" ist \" + (x * x)\n  let x = x + 1\nend\n");
    }
    std::string fpath() { return home() + "/code/" + fixName(U(fname.t)); }
    void run() {
        Interp in; in.run(U(tb.get()));
        outL.clear(); osc = 0;
        std::istringstream is(in.out.empty() ? "(keine Ausgabe)\n" : in.out); std::string l;
        while (std::getline(is, l)) outL.push_back(W(l));
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        field(dc, RC(8, 8, 200, 30), fname);
        btn(dc, RC(214, 8, 90, 30), L"Laden", [this] {
            std::string c; if (g_vfs.read(fpath(), c)) { tb.set(W(c)); status = L"Geladen."; } else status = L"Nicht gefunden.";
        });
        btn(dc, RC(310, 8, 100, 30), L"Speichern", [this] { status = g_vfs.write(fpath(), U(tb.get())) ? L"Gespeichert." : L"Fehler beim Speichern."; });
        btn(dc, RC(416, 8, 110, 30), L"Ausführen", [this] { run(); status = L"Ausgeführt."; }, true);
        btn(dc, RC(532, 8, 180, 30), L"Als App installieren", [this] {
            std::string nm = fixName(U(fname.t)); size_t d = nm.rfind('.'); if (d != std::string::npos && d > 0) nm = nm.substr(0, d);
            std::string c = "IMP1\nname=" + nm + "\nicon=" + std::string(1, (char)toupper((unsigned char)nm.empty() ? 'A' : nm[0])) + "\n---\n" + U(tb.get());
            if (g_vfs.write("/apps/" + nm + ".imp", c)) { status = L"Installiert als App: " + W(nm); openApp("refresh"); } else status = L"Installation fehlgeschlagen.";
        });
        int th = (h - 90) * 6 / 10;
        tbR = RC(8, 46, w - 16, th);
        tb.draw(dc, tbR, focus == nullptr);
        RECT o = RC(8, 46 + th + 8, w - 16, h - 46 - th - 40);
        fillR(dc, o, RGB(10, 12, 16));
        int rows = std::max(1, (int)(o.bottom - o.top - 6) / g_lh);
        for (int i = 0; i < rows && osc + i < (int)outL.size(); i++) lbl(dc, o.left + 6, o.top + 3 + i * g_lh, outL[osc + i], RGB(120, 240, 140), fMono);
        lbl(dc, 10, h - 26, status, C_DIM, fSmall);
    }
    void mouse(int x, int y, int k) override {
        if (k != 0) return;
        if (hit(x, y)) return;
        POINT pt = {x, y};
        if (PtInRect(&tbR, pt)) { focus = nullptr; tb.click(x, y, tbR); }
    }
    void key(wchar_t c) override { if (!fieldKey(c)) tb.key(c); }
    void vkey(UINT vk) override { if (vk == VK_F5) run(); else if (focus) App::vkey(vk); else tb.vkey(vk); }
    void wheel(int d) override { tb.wheel(d); }
};

struct CalcApp : App {
    std::wstring expr, res;
    CalcApp() { title = L"Rechner"; dw = 320; dh = 440; }
    void press(const std::wstring& s) {
        if (s == L"C") { expr.clear(); res.clear(); }
        else if (s == L"<") { if (!expr.empty()) expr.pop_back(); }
        else if (s == L"=") {
            try {
                Interp in; Val v = in.eval(U(expr));
                if (v.s || !std::isfinite(v.n)) throw std::runtime_error("Fehler");
                res = W(Interp::fmt(v.n)); expr = res;
            } catch (std::exception&) { res = L"Fehler"; }
        } else expr += s;
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        fillR(dc, RC(8, 8, w - 16, 70), C_FIELD);
        lblC(dc, RC(14, 10, w - 28, 30), expr, C_DIM, fUI, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        lblC(dc, RC(14, 40, w - 28, 34), res, C_TXT, fBig, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        const wchar_t* k[] = {L"C", L"(", L")", L"<", L"7", L"8", L"9", L"/", L"4", L"5", L"6", L"*", L"1", L"2", L"3", L"-", L"0", L".", L"=", L"+"};
        int bw = (w - 16 - 3 * 6) / 4, bh = (h - 96 - 5 * 6 - 8) / 5;
        for (int i = 0; i < 20; i++) {
            std::wstring s = k[i];
            btn(dc, RC(8 + (i % 4) * (bw + 6), 88 + (i / 4) * (bh + 6), bw, bh), s, [this, s] { press(s); }, s == L"=");
        }
    }
    void key(wchar_t c) override {
        if (c == 13) press(L"=");
        else if (c == 8) press(L"<");
        else if ((c >= L'0' && c <= L'9') || c == L'+' || c == L'-' || c == L'*' || c == L'/' || c == L'.' || c == L'(' || c == L')') expr.push_back(c);
    }
};

struct PaintApp : App {
    static constexpr int CW = 860, CH = 470;
    HDC cdc = nullptr; HBITMAP cbm = nullptr;
    COLORREF col = RGB(0, 0, 0); int size = 5, tool = 0; bool down = false; int lx = 0, ly = 0, sx = 0, sy = 0;
    Field fname; RECT cr{};
    explicit PaintApp(const std::string& p) {
        title = L"Paint"; dw = 890; dh = 640;
        HDC s = GetDC(nullptr);
        cdc = CreateCompatibleDC(s); cbm = CreateCompatibleBitmap(s, CW, CH);
        ReleaseDC(nullptr, s);
        SelectObject(cdc, cbm);
        fillR(cdc, RC(0, 0, CW, CH), RGB(255, 255, 255));
        fname.t = L"bild.bmp";
        if (!p.empty()) { size_t i = p.rfind('/'); fname.t = W(p.substr(i + 1)); load(p); }
    }
    ~PaintApp() { DeleteDC(cdc); DeleteObject(cbm); }
    std::string fpath() { return home() + "/Bilder/" + fixName(U(fname.t)); }
    void stamp(int x, int y, COLORREF c) {
        HBRUSH b = CreateSolidBrush(c); HGDIOBJ ob = SelectObject(cdc, b), op = SelectObject(cdc, GetStockObject(NULL_PEN));
        Ellipse(cdc, x - size / 2, y - size / 2, x + size / 2 + 2, y + size / 2 + 2);
        SelectObject(cdc, ob); SelectObject(cdc, op); DeleteObject(b);
    }
    void seg(int x0, int y0, int x1, int y1, COLORREF c) {
        int dx = x1 - x0, dy = y1 - y0, n = std::max(std::abs(dx), std::abs(dy));
        int step = std::max(1, size / 3);
        for (int i = 0; i <= n; i += step) stamp(x0 + (n ? dx * i / n : 0), y0 + (n ? dy * i / n : 0), c);
        stamp(x1, y1, c);
    }
    void save() {
        BITMAPINFOHEADER bi; ZeroMemory(&bi, sizeof bi);
        bi.biSize = sizeof bi; bi.biWidth = CW; bi.biHeight = CH; bi.biPlanes = 1; bi.biBitCount = 24;
        int stride = (CW * 3 + 3) & ~3;
        std::string px((size_t)stride * CH, 0);
        GetDIBits(cdc, cbm, 0, CH, &px[0], (BITMAPINFO*)&bi, DIB_RGB_COLORS);
        BITMAPFILEHEADER fh; ZeroMemory(&fh, sizeof fh);
        fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof bi; fh.bfSize = (DWORD)(fh.bfOffBits + px.size());
        std::string d((const char*)&fh, sizeof fh); d.append((const char*)&bi, sizeof bi); d += px;
        status = g_vfs.write(fpath(), d) ? L"Gespeichert: " + W(fpath()) : L"Speichern fehlgeschlagen (Speicher voll?).";
    }
    void load(const std::string& p) {
        std::string d;
        if (!g_vfs.read(p, d) || d.size() < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)) { status = L"Bild nicht gefunden."; return; }
        BITMAPFILEHEADER fh; memcpy(&fh, d.data(), sizeof fh);
        BITMAPINFOHEADER bi; memcpy(&bi, d.data() + sizeof fh, sizeof bi);
        if (fh.bfType != 0x4D42 || bi.biSize != 40 || bi.biCompression != 0 || (bi.biBitCount != 24 && bi.biBitCount != 32) || bi.biWidth <= 0 || bi.biHeight <= 0 || fh.bfOffBits >= d.size()) { status = L"Nur unkomprimierte BMP (24/32 Bit)."; return; }
        size_t need = (size_t)(((bi.biWidth * bi.biBitCount + 31) / 32) * 4) * bi.biHeight;
        if (fh.bfOffBits + need > d.size()) { status = L"BMP beschädigt."; return; }
        fillR(cdc, RC(0, 0, CW, CH), RGB(255, 255, 255));
        StretchDIBits(cdc, 0, 0, bi.biWidth, bi.biHeight, 0, 0, bi.biWidth, bi.biHeight, d.data() + fh.bfOffBits, (BITMAPINFO*)&bi, DIB_RGB_COLORS, SRCCOPY);
        status = L"Geladen.";
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        const wchar_t* tn[] = {L"Stift", L"Radierer", L"Füllen", L"Linie", L"Rechteck", L"Kreis"};
        for (int i = 0; i < 6; i++) btn(dc, RC(8 + i * 78, 8, 74, 28), tn[i], [this, i] { tool = i; }, tool == i);
        int sz[] = {2, 5, 10, 20};
        for (int i = 0; i < 4; i++) { wchar_t b[8]; wsprintfW(b, L"%d px", sz[i]); int s2 = sz[i]; btn(dc, RC(484 + i * 52, 8, 48, 28), b, [this, s2] { size = s2; }, size == s2); }
        COLORREF pal[] = {RGB(0,0,0), RGB(255,255,255), RGB(220,40,40), RGB(255,140,0), RGB(250,220,0), RGB(40,180,60), RGB(0,170,200), RGB(30,70,220), RGB(140,50,200), RGB(240,100,180), RGB(120,80,40), RGB(130,130,130)};
        for (int i = 0; i < 12; i++) {
            RECT r = RC(8 + i * 30, 42, 26, 26); COLORREF c = pal[i];
            fillR(dc, r, c); frameR(dc, r, col == c ? RGB(255, 255, 0) : RGB(90, 90, 90));
            btns.push_back({r, [this, c] { col = c; }});
        }
        field(dc, RC(380, 42, 150, 26), fname);
        btn(dc, RC(536, 42, 90, 26), L"Speichern", [this] { save(); }, true);
        btn(dc, RC(632, 42, 70, 26), L"Laden", [this] { load(fpath()); });
        btn(dc, RC(708, 42, 70, 26), L"Leeren", [this] { fillR(cdc, RC(0, 0, CW, CH), RGB(255, 255, 255)); });
        cr = RC(8, 76, std::min(CW, w - 16), std::min(CH, h - 100));
        BitBlt(dc, cr.left, cr.top, cr.right - cr.left, cr.bottom - cr.top, cdc, 0, 0, SRCCOPY);
        frameR(dc, RC(cr.left - 1, cr.top - 1, cr.right - cr.left + 2, cr.bottom - cr.top + 2), RGB(90, 90, 90));
        lbl(dc, 10, h - 22, status, C_DIM, fSmall);
    }
    void mouse(int x, int y, int k) override {
        int px = x - cr.left, py = y - cr.top;
        if (k == 0) {
            if (hit(x, y)) return;
            POINT pt = {x, y};
            if (!PtInRect(&cr, pt)) return;
            focus = nullptr; down = true; lx = sx = px; ly = sy = py;
            if (tool == 2) {
                HBRUSH b = CreateSolidBrush(col); HGDIOBJ ob = SelectObject(cdc, b);
                ExtFloodFill(cdc, px, py, GetPixel(cdc, px, py), FLOODFILLSURFACE);
                SelectObject(cdc, ob); DeleteObject(b); down = false;
            } else if (tool < 2) stamp(px, py, tool == 1 ? RGB(255, 255, 255) : col);
        } else if (k == 1) {
            if (down && tool < 2) { seg(lx, ly, px, py, tool == 1 ? RGB(255, 255, 255) : col); lx = px; ly = py; }
        } else if (k == 2) {
            if (down && tool >= 3) {
                HPEN pen = CreatePen(PS_SOLID, size, col); HGDIOBJ op = SelectObject(cdc, pen), ob = SelectObject(cdc, GetStockObject(NULL_BRUSH));
                if (tool == 3) { MoveToEx(cdc, sx, sy, nullptr); LineTo(cdc, px, py); }
                else if (tool == 4) Rectangle(cdc, sx, sy, px, py);
                else Ellipse(cdc, sx, sy, px, py);
                SelectObject(cdc, op); SelectObject(cdc, ob); DeleteObject(pen);
            }
            down = false;
        }
    }
};

struct MailMsg { std::string id, from, subj, date, body; };
struct MailApp : App {
    int mode = 0, selIdx = -1; Field to, subj; TextBox body; RECT bR{};
    std::vector<MailMsg> box;
    MailApp() { title = L"Mail"; dw = 800; dh = 520; reload(); }
    void reload() {
        box.clear();
        for (auto& id : g_vfs.list("/mail/" + g_cur)) {
            std::string c; if (!g_vfs.read("/mail/" + g_cur + "/" + id, c)) continue;
            MailMsg m; m.id = id; size_t a = c.find('\n'), b = a == std::string::npos ? a : c.find('\n', a + 1), d = b == std::string::npos ? b : c.find('\n', b + 1);
            if (d == std::string::npos) continue;
            m.from = c.substr(0, a); m.subj = c.substr(a + 1, b - a - 1); m.date = c.substr(b + 1, d - b - 1); m.body = c.size() > d + 2 ? c.substr(d + 2) : "";
            box.push_back(m);
        }
        std::sort(box.begin(), box.end(), [](const MailMsg& x, const MailMsg& y) { return x.id.size() != y.id.size() ? x.id.size() > y.id.size() : x.id > y.id; });
        selIdx = box.empty() ? -1 : 0;
    }
    void send() {
        std::string rcpt = trimS(U(to.t)); bool found = false;
        for (auto& u : g_users) if (lowerS(u.name) == lowerS(rcpt)) { rcpt = u.name; found = true; }
        if (!found) { status = L"Empfänger existiert nicht (nur Benutzer dieses Systems)."; return; }
        std::string id;
        for (int i = 0;; i++) { id = "m" + std::to_string((unsigned long long)GetTickCount64()) + (i ? "_" + std::to_string(i) : ""); if (!g_vfs.exists("/mail/" + rcpt + "/" + id)) break; }
        std::string sj = U(subj.t); for (auto& c : sj) if (c == '\n') c = ' ';
        if (g_vfs.write("/mail/" + rcpt + "/" + id, g_cur + "\n" + sj + "\n" + U(clockStr(true)) + " " + U(clockStr(false)) + "\n\n" + U(body.get()))) {
            status = L"Gesendet an " + W(rcpt); mode = 0; reload();
        } else status = L"Senden fehlgeschlagen (Speicher voll?).";
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        btn(dc, RC(8, 8, 100, 30), L"Posteingang", [this] { mode = 0; reload(); }, mode == 0);
        btn(dc, RC(114, 8, 100, 30), L"Neue Mail", [this] { mode = 1; to.t.clear(); subj.t.clear(); body.set(L""); focus = &to; }, mode == 1);
        if (mode == 0) {
            int lw = 260;
            for (int i = 0; i < (int)box.size() && i < (h - 90) / 44; i++) {
                RECT r = RC(8, 48 + i * 44, lw, 40);
                fillR(dc, r, selIdx == i ? C_ACC : C_BTN);
                lbl(dc, r.left + 6, r.top + 2, W(box[i].from), C_TXT, fSmall);
                lbl(dc, r.left + 6, r.top + 20, W(box[i].subj), C_TXT, fSmall);
                btns.push_back({r, [this, i] { selIdx = i; }});
            }
            if (selIdx >= 0 && selIdx < (int)box.size()) {
                MailMsg& m = box[selIdx];
                lbl(dc, lw + 24, 48, W(m.subj), C_TXT, fBig);
                lbl(dc, lw + 24, 86, L"Von: " + W(m.from) + L"   " + W(m.date), C_DIM, fSmall);
                std::istringstream is(m.body); std::string l; int y = 116;
                while (std::getline(is, l) && y < h - 70) { lbl(dc, lw + 24, y, W(l)); y += 22; }
                btn(dc, RC(lw + 24, h - 52, 100, 32), L"Antworten", [this] {
                    MailMsg m2 = box[selIdx]; mode = 1; to.t = W(m2.from); subj.t = L"Re: " + W(m2.subj); body.set(L""); focus = &subj;
                });
                btn(dc, RC(lw + 132, h - 52, 100, 32), L"Löschen", [this] { g_vfs.remove("/mail/" + g_cur + "/" + box[selIdx].id); reload(); }, false, C_RED);
            } else lbl(dc, lw + 24, 60, L"Keine Nachrichten.", C_DIM);
        } else {
            lbl(dc, 10, 50, L"An (Benutzername):", C_DIM, fSmall); field(dc, RC(140, 46, w - 150, 28), to);
            lbl(dc, 10, 86, L"Betreff:", C_DIM, fSmall); field(dc, RC(140, 82, w - 150, 28), subj);
            bR = RC(8, 120, w - 16, h - 176);
            body.draw(dc, bR, focus == nullptr);
            btn(dc, RC(8, h - 46, 110, 34), L"Senden", [this] { send(); }, true);
        }
        lbl(dc, 130, h - 36, status, C_DIM, fSmall);
    }
    void mouse(int x, int y, int k) override {
        if (k != 0) return;
        if (hit(x, y)) return;
        POINT pt = {x, y};
        if (mode == 1 && PtInRect(&bR, pt)) { focus = nullptr; body.click(x, y, bR); }
    }
    void key(wchar_t c) override { if (!fieldKey(c) && mode == 1) body.key(c); }
    void vkey(UINT vk) override { if (focus) App::vkey(vk); else if (mode == 1) body.vkey(vk); }
};

struct BrowserApp : App {
    Field addr, q; std::vector<std::string> hist; std::string page = "start";
    struct P { std::wstring title; std::vector<std::wstring> lines; };
    std::map<std::string, P> pages;
    BrowserApp() {
        title = L"en-search"; dw = 860; dh = 580;
        pages["start"] = {L"Startseite", {L"Willkommen bei en-search - dem Browser von INsoftware.", L"", L"INsoftware läuft komplett offline. Diese Suche durchsucht die eingebauten Seiten", L"und alle Textdateien deiner virtuellen SSD.", L"", L"Tipp: Gib http://... in die Adresszeile ein, um die Seite im echten Browser zu öffnen."}};
        pages["hilfe"] = {L"Hilfe", {L"F11: Vollbild an/aus", L"IN-IDE: F5 oder 'Ausführen' startet dein IN-Script.", L"Apps: Als .imp speichern und installieren (IDE -> 'Als App installieren').", L"Dateien: Import/Export verbindet die virtuelle SSD mit deinem echten Windows.", L"Programm starten: führt echte .exe-Dateien aus (z.B. Minecraft Launcher)."}};
        pages["script"] = {L"IN-Script Referenz", {L"print <Ausdruck>        - Ausgabe", L"let x = <Ausdruck>      - Variable setzen", L"if <Bedingung> ... end  - Verzweigung", L"while <Bed.> ... end    - Schleife", L"Operatoren: + - * / % == != < > <= >=", L"Funktionen: len() sqrt() abs() floor() rnd() str() num()", L"Kommentar: # am Zeilenanfang"}};
        pages["about"] = {L"Über INsoftware", {L"INsoftware ist ein virtuelles Betriebssystem, das als normales Programm läuft.", L"Es ist in C++ mit Win32/GDI geschrieben, ohne externe Bibliotheken."}};
        addr.t = L"en-search://start"; focus = &q;
    }
    void go(const std::string& p) { hist.push_back(page); page = p; addr.t = W("en-search://" + p); }
    void enter() override {
        if (focus == &addr) {
            std::string a = trimS(U(addr.t));
            if (a.compare(0, 4, "http") == 0) { ShellExecuteW(g_hwnd, L"open", W(a).c_str(), nullptr, nullptr, SW_SHOWNORMAL); status = L"Im echten Browser geöffnet."; return; }
            if (a.compare(0, 12, "en-search://") == 0) a = a.substr(12);
            go(pages.count(a) ? a : "start");
        } else { go("search:" + U(q.t)); }
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        btn(dc, RC(8, 8, 36, 30), L"<", [this] { if (!hist.empty()) { page = hist.back(); hist.pop_back(); addr.t = W("en-search://" + page); } });
        field(dc, RC(50, 8, w - 58, 30), addr);
        field(dc, RC(8, 46, w - 120, 30), q);
        btn(dc, RC(w - 106, 46, 98, 30), L"Suchen", [this] { go("search:" + U(q.t)); }, true);
        int y = 92;
        if (page.compare(0, 7, "search:") == 0) {
            std::string term = lowerS(page.substr(7)); std::wstring tw = lowerW(W(page.substr(7)));
            lbl(dc, 12, y, L"Ergebnisse für: " + W(page.substr(7)), C_TXT, fBig); y += 40;
            int found = 0;
            for (auto& kv : pages) {
                bool m = lowerW(kv.second.title).find(tw) != std::wstring::npos;
                for (auto& l : kv.second.lines) if (lowerW(l).find(tw) != std::wstring::npos) m = true;
                if (m && !term.empty() && y < h - 30) {
                    RECT r = RC(12, y, w - 24, 28); std::string k = kv.first;
                    btn(dc, r, L"Seite: " + kv.second.title, [this, k] { go(k); }); y += 34; found++;
                }
            }
            if (!term.empty()) for (auto& kv : g_vfs.n) {
                if (kv.second.dir || kv.first.compare(0, 8, "/system/") == 0 || kv.first.compare(0, 6, "/mail/") == 0 || y >= h - 30) continue;
                if (kv.second.data.size() > 200000) continue;
                if (lowerS(kv.first).find(term) != std::string::npos || lowerS(kv.second.data).find(term) != std::string::npos) {
                    std::string p = kv.first; RECT r = RC(12, y, w - 24, 28);
                    btn(dc, r, L"Datei: " + W(p), [p] { openApp("editor", p); }); y += 34; found++;
                }
            }
            if (!found) lbl(dc, 12, y, L"Keine Treffer.", C_DIM);
        } else {
            auto it = pages.find(page);
            if (it == pages.end()) it = pages.find("start");
            lbl(dc, 12, y, it->second.title, C_TXT, fBig); y += 44;
            for (auto& l : it->second.lines) { lbl(dc, 12, y, l); y += 24; }
            y += 16;
            lbl(dc, 12, y, L"Seiten:", C_DIM, fSmall); y += 22;
            int x = 12;
            for (auto& kv : pages) { std::string k = kv.first; btn(dc, RC(x, y, 140, 28), kv.second.title, [this, k] { go(k); }); x += 146; }
        }
        lbl(dc, 10, h - 22, status, C_DIM, fSmall);
    }
};

struct ChatApp : App {
    Field in; std::vector<std::pair<bool, std::wstring>> log; int sc = 0;
    ChatApp() {
        title = L"IN-KI (offline, regelbasiert)"; dw = 640; dh = 520; focus = &in;
        log.push_back({false, L"Hallo! Ich bin IN-KI, ein kleiner Offline-Assistent. Schreibe z.B.: 'öffne paint', 'erstelle datei notiz.txt', 'liste dateien', 'rechne 12*(3+4)', 'wie spät ist es' oder 'hilfe'."});
    }
    static std::vector<std::wstring> wrap(const std::wstring& s, size_t n) {
        std::vector<std::wstring> r; std::wstring cur, word;
        auto flush = [&] { if (cur.size() + word.size() + 1 > n && !cur.empty()) { r.push_back(cur); cur.clear(); } if (!cur.empty()) cur += L' '; cur += word; word.clear(); };
        for (wchar_t c : s) { if (c == L' ') flush(); else word.push_back(c); }
        flush(); if (!cur.empty()) r.push_back(cur);
        return r;
    }
    std::wstring reply(const std::wstring& txt) {
        std::wstring l = lowerW(txt);
        auto has = [&](const wchar_t* s) { return l.find(s) != std::wstring::npos; };
        if (has(L"öffne") || has(L"starte") || has(L"oeffne")) {
            struct M { const wchar_t* k; const char* id; const wchar_t* n; } ms[] = {{L"paint", "paint", L"Paint"}, {L"rechner", "calc", L"Rechner"}, {L"editor", "editor", L"Editor"}, {L"ide", "ide", L"IDE"}, {L"mail", "mail", L"Mail"}, {L"browser", "browser", L"en-search"}, {L"en-search", "browser", L"en-search"}, {L"3d", "3d", L"3D-Editor"}, {L"einstellung", "settings", L"Einstellungen"}, {L"datei", "files", L"Dateien"}};
            for (auto& m : ms) if (has(m.k)) { openApp(m.id); return std::wstring(m.n) + L" wurde geöffnet."; }
            return L"Welche App? (paint, rechner, editor, ide, mail, browser, 3d, einstellungen, dateien)";
        }
        if (has(L"erstelle datei")) {
            size_t p = l.find(L"erstelle datei") + 14; std::wstring nm = trimS(U(txt.substr(p))).empty() ? L"" : W(trimS(U(txt.substr(p))));
            std::wstring content; size_t ci = lowerW(nm).find(L" mit inhalt ");
            if (ci != std::wstring::npos) { content = nm.substr(ci + 12); nm = nm.substr(0, ci); }
            std::string n = fixName(U(nm)); if (n.empty()) return L"Wie soll die Datei heißen?";
            if (n.find('.') == std::string::npos) n += ".txt";
            return g_vfs.write(home() + "/Dokumente/" + n, U(content)) ? L"Datei erstellt: Dokumente/" + W(n) : L"Das hat nicht geklappt (Speicher voll?).";
        }
        if (has(L"liste dateien") || has(L"zeige dateien")) {
            std::wstring r = L"Deine Dokumente: ";
            for (auto& e : g_vfs.list(home() + "/Dokumente")) r += W(e) + L"  ";
            return r;
        }
        if (has(L"rechne ")) {
            try { Interp i; Val v = i.eval(U(txt.substr(l.find(L"rechne ") + 7))); return L"Ergebnis: " + W(Interp::str(v)); } catch (std::exception& e) { return L"Das kann ich nicht berechnen: " + W(e.what()); }
        }
        if (has(L"spät") || has(L"uhr")) return L"Es ist " + clockStr(false) + L" Uhr.";
        if (has(L"datum") || has(L"welcher tag")) return L"Heute ist der " + clockStr(true) + L".";
        if (has(L"speicher")) return L"Belegt: " + fmtSize(g_vfs.used()) + L" von " + fmtSize(g_vfs.quota) + L".";
        if (has(L"wer bin ich")) return L"Du bist " + W(g_cur) + L".";
        if (has(L"hallo") || has(L"hi")) return L"Hallo " + W(g_cur) + L"!";
        if (has(L"witz")) return L"Warum mögen Programmierer die Natur nicht? Zu viele Bugs.";
        if (has(L"hilfe")) return L"Ich kann Apps öffnen, Dateien erstellen/auflisten, rechnen, Uhrzeit/Datum/Speicher sagen. Ich bin regelbasiert und kein echtes Sprachmodell.";
        return L"Das verstehe ich noch nicht. Schreibe 'hilfe' für meine Befehle.";
    }
    void enter() override {
        if (in.t.empty()) return;
        log.push_back({true, in.t}); std::wstring a = reply(in.t); log.push_back({false, a}); in.t.clear(); sc = 0;
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        std::vector<std::pair<bool, std::wstring>> rows;
        for (auto& m : log) for (auto& l : wrap(m.second, (size_t)std::max(20, (w - 60) / 8))) rows.push_back({m.first, l});
        int vis = (h - 60) / 22, start = std::max(0, (int)rows.size() - vis - sc);
        for (int i = 0; i < vis && start + i < (int)rows.size(); i++)
            lbl(dc, rows[start + i].first ? 40 : 12, 10 + i * 22, rows[start + i].second, rows[start + i].first ? RGB(140, 200, 255) : C_TXT);
        field(dc, RC(8, h - 42, w - 110, 32), in);
        btn(dc, RC(w - 96, h - 42, 88, 32), L"Senden", [this] { enter(); }, true);
    }
    void wheel(int d) override { sc = std::max(0, sc + d); }
};

struct P3 { float x, y, z; };
struct Mesh { std::vector<float> v; std::vector<std::pair<int, int>> e; };
static Mesh g_mesh[3]; static bool g_meshInit = false;
static void initMesh() {
    if (g_meshInit) return; g_meshInit = true;
    Mesh& c = g_mesh[0];
    for (int i = 0; i < 8; i++) { c.v.push_back(i & 1 ? 1.f : -1.f); c.v.push_back(i & 2 ? 1.f : -1.f); c.v.push_back(i & 4 ? 1.f : -1.f); }
    for (int a = 0; a < 8; a++) for (int b = a + 1; b < 8; b++) { int d = a ^ b; if (d == 1 || d == 2 || d == 4) c.e.push_back({a, b}); }
    Mesh& p = g_mesh[1];
    float bx[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 4; i++) { p.v.push_back(bx[i][0]); p.v.push_back(-1.f); p.v.push_back(bx[i][1]); }
    p.v.push_back(0.f); p.v.push_back(1.3f); p.v.push_back(0.f);
    for (int i = 0; i < 4; i++) { p.e.push_back({i, (i + 1) % 4}); p.e.push_back({i, 4}); }
    Mesh& o = g_mesh[2];
    float ov[6][3] = {{1.4f, 0, 0}, {-1.4f, 0, 0}, {0, 1.4f, 0}, {0, -1.4f, 0}, {0, 0, 1.4f}, {0, 0, -1.4f}};
    for (int i = 0; i < 6; i++) for (int k = 0; k < 3; k++) o.v.push_back(ov[i][k]);
    for (int a = 0; a < 6; a++) for (int b = a + 1; b < 6; b++) if (a / 2 != b / 2) o.e.push_back({a, b});
}
struct Obj { int type; float x, y, z, rx, ry, s; COLORREF c; };
struct Editor3D : App {
    std::vector<Obj> objs; int sel = -1; bool spin = true, drag = false; int lx = 0, ly = 0; RECT vr{};
    Editor3D() { title = L"3D-Editor"; dw = 780; dh = 560; initMesh(); add(0); }
    void add(int t) {
        COLORREF cs[] = {RGB(0, 200, 255), RGB(255, 180, 0), RGB(120, 255, 120), RGB(255, 100, 160)};
        Obj o = {t, (float)((int)objs.size() % 3 - 1) * 1.8f, 0, 0, 0.4f, 0.6f, 1.f, cs[objs.size() % 4]};
        objs.push_back(o); sel = (int)objs.size() - 1;
    }
    void tick() override { if (spin && sel >= 0 && sel < (int)objs.size()) objs[sel].ry += 0.03f; }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        btn(dc, RC(8, 8, 84, 28), L"+ Würfel", [this] { add(0); });
        btn(dc, RC(98, 8, 90, 28), L"+ Pyramide", [this] { add(1); });
        btn(dc, RC(194, 8, 90, 28), L"+ Oktaeder", [this] { add(2); });
        btn(dc, RC(290, 8, 80, 28), L"Löschen", [this] { if (sel >= 0) { objs.erase(objs.begin() + sel); sel = objs.empty() ? -1 : 0; } }, false, C_RED);
        btn(dc, RC(376, 8, 90, 28), L"Drehen: " + std::wstring(spin ? L"an" : L"aus"), [this] { spin = !spin; }, spin);
        btn(dc, RC(472, 8, 40, 28), L"-", [this] { if (sel >= 0) objs[sel].s = std::max(0.2f, objs[sel].s - 0.15f); });
        btn(dc, RC(516, 8, 40, 28), L"+", [this] { if (sel >= 0) objs[sel].s = std::min(3.f, objs[sel].s + 0.15f); });
        for (int i = 0; i < (int)objs.size() && i < 8; i++) btn(dc, RC(8 + i * 70, 42, 66, 24), L"Objekt " + std::to_wstring(i + 1), [this, i] { sel = i; }, sel == i);
        vr = RC(8, 72, w - 16, h - 100);
        fillR(dc, vr, RGB(12, 14, 20));
        int cx = (vr.left + vr.right) / 2, cy = (vr.top + vr.bottom) / 2; float f = (float)(vr.bottom - vr.top) * 0.9f;
        int save = SaveDC(dc); IntersectClipRect(dc, vr.left, vr.top, vr.right, vr.bottom);
        for (int oi = 0; oi < (int)objs.size(); oi++) {
            Obj& o = objs[oi]; Mesh& m = g_mesh[o.type];
            std::vector<POINT> pts; std::vector<bool> okv;
            float cyy = cosf(o.ry), syy = sinf(o.ry), cxx = cosf(o.rx), sxx = sinf(o.rx);
            for (size_t i = 0; i + 2 < m.v.size(); i += 3) {
                float x = m.v[i] * o.s, y = m.v[i + 1] * o.s, z = m.v[i + 2] * o.s;
                float x1 = x * cyy + z * syy, z1 = -x * syy + z * cyy;
                float y1 = y * cxx - z1 * sxx, z2 = y * sxx + z1 * cxx;
                float X = x1 + o.x, Y = y1 + o.y, Z = z2 + o.z + 6.f;
                POINT p = {0, 0}; bool ok = Z > 0.5f;
                if (ok) { p.x = cx + (LONG)(X / Z * f); p.y = cy - (LONG)(Y / Z * f); }
                pts.push_back(p); okv.push_back(ok);
            }
            HPEN pen = CreatePen(PS_SOLID, oi == sel ? 3 : 1, o.c); HGDIOBJ op = SelectObject(dc, pen);
            for (auto& e : m.e) if (okv[e.first] && okv[e.second]) { MoveToEx(dc, pts[e.first].x, pts[e.first].y, nullptr); LineTo(dc, pts[e.second].x, pts[e.second].y); }
            SelectObject(dc, op); DeleteObject(pen);
        }
        RestoreDC(dc, save);
        lbl(dc, 10, h - 24, L"Ziehen mit der Maus = drehen; Pfeiltasten = verschieben", C_DIM, fSmall);
    }
    void mouse(int x, int y, int k) override {
        if (k == 0) {
            if (hit(x, y)) return;
            POINT pt = {x, y}; if (PtInRect(&vr, pt)) { drag = true; lx = x; ly = y; }
        } else if (k == 1 && drag && sel >= 0 && sel < (int)objs.size()) {
            objs[sel].ry += (x - lx) * 0.01f; objs[sel].rx += (y - ly) * 0.01f; lx = x; ly = y;
        } else if (k == 2) drag = false;
    }
    void vkey(UINT vk) override {
        if (sel < 0 || sel >= (int)objs.size()) return;
        if (vk == VK_LEFT) objs[sel].x -= 0.2f; else if (vk == VK_RIGHT) objs[sel].x += 0.2f;
        else if (vk == VK_UP) objs[sel].y += 0.2f; else if (vk == VK_DOWN) objs[sel].y -= 0.2f;
    }
};

struct RunApp : App {
    Field p;
    RunApp() { title = L"Programm starten (Windows)"; dw = 640; dh = 260; }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        lbl(dc, 14, 14, L"Echte Windows-Programme (.exe) ausführen, z.B. den Minecraft Launcher:", C_TXT, fSmall);
        field(dc, RC(14, 44, w - 28, 32), p);
        btn(dc, RC(14, 90, 150, 36), L"Datei wählen...", [this] { std::wstring f = pickFile(L"Programme (*.exe)\0*.exe\0Alle Dateien\0*.*\0"); if (!f.empty()) p.t = f; });
        btn(dc, RC(172, 90, 150, 36), L"Starten", [this] {
            INT_PTR r = (INT_PTR)ShellExecuteW(g_hwnd, L"open", p.t.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            status = r > 32 ? L"Gestartet. (Das Programm öffnet ein eigenes Fenster - mit F11 verlässt du den Vollbild.)" : L"Start fehlgeschlagen.";
        }, true);
        lbl(dc, 14, 146, L"Achtung: Programme laufen mit deinen echten Windows-Rechten.", C_DIM, fSmall);
        lbl(dc, 14, 172, status, C_DIM, fSmall);
    }
};

static void uninstallAll() {
    std::wstring vf = g_vfs.file;
    g_noSave = true;
    DeleteFileW(vf.c_str()); DeleteFileW((vf + L".tmp").c_str());
    size_t sl = vf.find_last_of(L"\\/");
    if (sl != std::wstring::npos) RemoveDirectoryW(vf.substr(0, sl).c_str());
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring cmd = L"cmd.exe /c ping 127.0.0.1 -n 3 >nul & del /f /q \"" + std::wstring(exe) + L"\"";
    STARTUPINFOW si; ZeroMemory(&si, sizeof si); si.cb = sizeof si;
    PROCESS_INFORMATION pi; ZeroMemory(&pi, sizeof pi);
    if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
    requestStage(4);
}

struct SettingsApp : App {
    Field nu, np; bool confirm = false; bool admin = false;
    SettingsApp() {
        title = L"Einstellungen"; dw = 620; dh = 520; np.pw = true;
        for (auto& u : g_users) if (u.name == g_cur) admin = u.admin;
    }
    void draw(HDC dc, int w, int h) override {
        begin();
        fillR(dc, RC(0, 0, w, h), C_PANEL);
        int y = 14;
        lbl(dc, 14, y, L"System", C_TXT, fBig); y += 44;
        lbl(dc, 14, y, L"Angemeldet als: " + W(g_cur) + (admin ? L" (Administrator)" : L""), C_TXT); y += 26;
        lbl(dc, 14, y, L"Sprache: " + W(g_lang) + L"   Land: " + W(g_country) + L"   Region: " + W(g_region), C_DIM); y += 26;
        double pr = g_vfs.quota ? (double)g_vfs.used() / (double)g_vfs.quota : 0;
        lbl(dc, 14, y, L"Virtuelle SSD: " + fmtSize(g_vfs.used()) + L" von " + fmtSize(g_vfs.quota), C_DIM); y += 24;
        fillR(dc, RC(14, y, 300, 10), RGB(50, 54, 70)); fillR(dc, RC(14, y, (int)(300 * std::min(1.0, pr)), 10), C_ACC); y += 30;
        std::wstring us = L"Benutzer: ";
        for (auto& u : g_users) us += W(u.name) + L"  ";
        lbl(dc, 14, y, us, C_DIM); y += 34;
        if (admin) {
            lbl(dc, 14, y, L"Neuen Benutzer anlegen", C_TXT); y += 26;
            field(dc, RC(14, y, 200, 30), nu); field(dc, RC(222, y, 200, 30), np);
            btn(dc, RC(430, y, 120, 30), L"Anlegen", [this] {
                std::string e;
                if (addUser(U(nu.t), U(np.t), false, e)) { status = L"Benutzer angelegt."; nu.t.clear(); np.t.clear(); } else status = W(e);
            }, true);
            y += 44;
        }
        lbl(dc, 14, y, status, C_DIM, fSmall); y += 30;
        btn(dc, RC(14, y, 140, 34), L"Abmelden", [] { requestStage(2); }); y += 60;
        if (admin) {
            if (!confirm) btn(dc, RC(14, y, 180, 34), L"Deinstallieren", [this] { confirm = true; }, false, C_RED);
            else {
                lbl(dc, 14, y, L"ALLE Dateien, die virtuelle SSD und die .exe werden gelöscht!", RGB(255, 120, 120)); y += 28;
                btn(dc, RC(14, y, 200, 34), L"Ja, alles löschen", [] { uninstallAll(); }, false, C_RED);
                btn(dc, RC(222, y, 120, 34), L"Abbrechen", [this] { confirm = false; });
            }
        } else lbl(dc, 14, y, L"Nur Administratoren können deinstallieren.", C_DIM, fSmall);
    }
};

// ------------------------------------------------------------ Desktop
struct Entry { std::wstring name; std::string id; std::wstring glyph; COLORREF col; };
static std::vector<Entry> builtinApps() {
    return {{L"Dateien", "files", L"Fi", RGB(230, 170, 40)}, {L"Editor", "editor", L"Tx", RGB(90, 150, 230)},
            {L"Paint", "paint", L"Pa", RGB(220, 80, 120)}, {L"Rechner", "calc", L"=", RGB(60, 170, 120)},
            {L"IN-IDE", "ide", L"</>", RGB(130, 90, 220)}, {L"Mail", "mail", L"@", RGB(60, 140, 220)},
            {L"en-search", "browser", L"en", RGB(40, 170, 190)}, {L"IN-KI", "ai", L"KI", RGB(200, 110, 220)},
            {L"3D-Editor", "3d", L"3D", RGB(230, 120, 60)}, {L"Programm starten", "run", L"Ex", RGB(110, 120, 140)},
            {L"Einstellungen", "settings", L"St", RGB(100, 110, 130)}};
}

struct Win { std::unique_ptr<App> app; int x, y, w, h; bool min = false, max = false; int rx = 0, ry = 0, rw = 0, rh = 0; };
static const int TB = 44, TITLE = 30;

struct Desktop : App {
    std::vector<std::unique_ptr<Win>> wins; bool startOpen = false; std::vector<Entry> imps;
    Win* drag = nullptr; Win* cap = nullptr; int dx = 0, dy = 0, W_ = 0, H_ = 0, casc = 0, saveTick = 0;
    HBITMAP wp = nullptr; int wpw = 0, wph = 0;
    Desktop() { refresh(); }
    ~Desktop() { if (wp) DeleteObject(wp); }
    std::vector<Entry> all() { auto a = builtinApps(); a.insert(a.end(), imps.begin(), imps.end()); return a; }
    void refresh() {
        imps.clear();
        for (auto& f : g_vfs.list("/apps")) {
            if (f.size() < 5 || lowerS(f.substr(f.size() - 4)) != ".imp") continue;
            std::string c; if (!g_vfs.read("/apps/" + f, c)) continue;
            Imp im = parseImp(c); if (!im.ok) continue;
            std::wstring g = W(im.name).substr(0, 1);
            imps.push_back({W(im.name), "imp:/apps/" + f, g, RGB(80 + (unsigned char)im.name[0] % 120, 90 + im.name.size() * 20 % 120, 160)});
        }
    }
    void open(const std::string& id, const std::string& arg) {
        std::unique_ptr<App> a;
        if (id == "files") a = std::make_unique<FilesApp>(arg.empty() ? home() : arg);
        else if (id == "editor") a = std::make_unique<EditorApp>(arg);
        else if (id == "paint") a = std::make_unique<PaintApp>(arg);
        else if (id == "calc") a = std::make_unique<CalcApp>();
        else if (id == "ide") a = std::make_unique<IdeApp>(arg);
        else if (id == "mail") a = std::make_unique<MailApp>();
        else if (id == "browser") a = std::make_unique<BrowserApp>();
        else if (id == "ai") a = std::make_unique<ChatApp>();
        else if (id == "3d") a = std::make_unique<Editor3D>();
        else if (id == "run") a = std::make_unique<RunApp>();
        else if (id == "settings") a = std::make_unique<SettingsApp>();
        else if (id == "install") a = std::make_unique<InstallApp>(arg);
        else if (id == "console") { size_t nl = arg.find('\n'); a = std::make_unique<ConsoleApp>(W(arg.substr(0, nl)), nl == std::string::npos ? "" : arg.substr(nl + 1)); }
        else if (id == "refresh") { refresh(); return; }
        else if (id.compare(0, 4, "imp:") == 0) {
            std::string c; Imp im; if (g_vfs.read(id.substr(4), c)) im = parseImp(c);
            if (!im.ok) return;
            a = std::make_unique<ConsoleApp>(W(im.name), im.code);
        }
        if (!a) return;
        auto w = std::make_unique<Win>();
        w->w = std::min(a->dw, std::max(300, W_ - 20)); w->h = std::min(a->dh + TITLE, std::max(200, H_ - TB - 10));
        w->x = std::min(40 + casc * 28, std::max(0, W_ - w->w)); w->y = std::min(30 + casc * 28, std::max(0, H_ - TB - w->h));
        casc = (casc + 1) % 8; w->app = std::move(a);
        wins.push_back(std::move(w)); startOpen = false;
    }
    void focusWin(Win* w) {
        for (size_t i = 0; i < wins.size(); i++) if (wins[i].get() == w) { auto t = std::move(wins[i]); wins.erase(wins.begin() + i); wins.push_back(std::move(t)); break; }
    }
    void killWin(Win* w) {
        if (drag == w) drag = nullptr; if (cap == w) cap = nullptr;
        for (size_t i = 0; i < wins.size(); i++) if (wins[i].get() == w) { wins.erase(wins.begin() + i); break; }
    }
    void ensureWp(HDC dc, int w, int h) {
        if (wp && wpw == w && wph == h) return;
        if (wp) DeleteObject(wp);
        HDC m = CreateCompatibleDC(dc); wp = CreateCompatibleBitmap(dc, w, h); HGDIOBJ old = SelectObject(m, wp);
        for (int y = 0; y < h; y++) {
            float t = (float)y / (float)std::max(1, h - 1);
            fillR(m, RC(0, y, w, 1), RGB((int)(10 + 70 * t), (int)(40 - 20 * t), (int)(100 + 20 * t)));
        }
        lblC(m, RC(0, h / 2 - 60, w, 120), L"INsoftware", RGB(60, 90, 160), fHuge);
        SelectObject(m, old); DeleteDC(m); wpw = w; wph = h;
    }
    void draw(HDC dc, int w, int h) override {
        W_ = w; H_ = h; begin();
        ensureWp(dc, w, h);
        HDC m = CreateCompatibleDC(dc); HGDIOBJ old = SelectObject(m, wp);
        BitBlt(dc, 0, 0, w, h, m, 0, 0, SRCCOPY); SelectObject(m, old); DeleteDC(m);
        auto ents = all();
        int ix = 20, iy = 20;
        for (auto& e : ents) {
            RECT ic = RC(ix + 10, iy, 52, 52);
            fillR(dc, ic, e.col); lblC(dc, ic, e.glyph, RGB(255, 255, 255), fBig);
            lblC(dc, RC(ix - 10, iy + 56, 92, 34), e.name, RGB(255, 255, 255), fSmall, DT_CENTER | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
            std::string id = e.id; btns.push_back({RC(ix - 10, iy, 92, 90), [this, id] { open(id, ""); }});
            iy += 96; if (iy > h - TB - 100) { iy = 20; ix += 100; }
        }
        for (auto& wp2 : wins) {
            Win* w2 = wp2.get(); if (w2->min) continue;
            bool top = wins.back().get() == w2;
            fillR(dc, RC(w2->x - 1, w2->y - 1, w2->w + 2, w2->h + 2), RGB(10, 10, 14));
            fillR(dc, RC(w2->x, w2->y, w2->w, TITLE), top ? C_ACC : RGB(60, 64, 80));
            lbl(dc, w2->x + 10, w2->y + 5, w2->app->title, RGB(255, 255, 255));
            lblC(dc, RC(w2->x + w2->w - 90, w2->y, 30, TITLE), L"_", RGB(255, 255, 255));
            lblC(dc, RC(w2->x + w2->w - 60, w2->y, 30, TITLE), L"[]", RGB(255, 255, 255));
            fillR(dc, RC(w2->x + w2->w - 30, w2->y, 30, TITLE), C_RED); lblC(dc, RC(w2->x + w2->w - 30, w2->y, 30, TITLE), L"X", RGB(255, 255, 255));
            int sv = SaveDC(dc);
            SetViewportOrgEx(dc, w2->x, w2->y + TITLE, nullptr);
            IntersectClipRect(dc, 0, 0, w2->w, w2->h - TITLE);
            w2->app->draw(dc, w2->w, w2->h - TITLE);
            RestoreDC(dc, sv);
        }
        fillR(dc, RC(0, h - TB, w, TB), RGB(16, 18, 26));
        RECT sb = RC(6, h - TB + 4, 90, TB - 8);
        fillR(dc, sb, startOpen ? C_ACC : RGB(0, 90, 170)); lblC(dc, sb, L"INsoftware", RGB(255, 255, 255), fSmall);
        int x = 104;
        for (auto& wp2 : wins) {
            Win* w2 = wp2.get(); bool top = wins.back().get() == w2 && !w2->min;
            RECT r = RC(x, h - TB + 4, 150, TB - 8);
            fillR(dc, r, top ? RGB(70, 76, 100) : RGB(40, 44, 60)); lblC(dc, r, w2->app->title, C_TXT, fSmall);
            x += 154; if (x > w - 220) break;
        }
        lblC(dc, RC(w - 230, h - TB, 100, TB), W(g_cur), C_DIM, fSmall);
        lblC(dc, RC(w - 120, h - TB, 110, TB), clockStr(false) + L"\n" + clockStr(true), C_TXT, fSmall, DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        if (startOpen) {
            int mh = (int)ents.size() * 28 + 2 * 30 + 16, mx = 6, my = h - TB - mh;
            fillR(dc, RC(mx, my, 260, mh), RGB(26, 30, 42));
            int y = my + 8;
            for (auto& e : ents) { lbl(dc, mx + 16, y + 4, e.name, C_TXT); y += 28; }
            lbl(dc, mx + 16, y + 6, L"Abmelden", C_TXT); y += 30;
            lbl(dc, mx + 16, y + 6, L"Herunterfahren", RGB(255, 140, 140));
        }
    }
    void mouse(int x, int y, int k) override {
        if (k == 1) {
            if (drag) { drag->x = x - dx; drag->y = std::max(0, y - dy); }
            else if (cap) cap->app->mouse(x - cap->x, y - cap->y - TITLE, 1);
            return;
        }
        if (k == 2) {
            drag = nullptr;
            if (cap) { Win* c = cap; cap = nullptr; c->app->mouse(x - c->x, y - c->y - TITLE, 2); }
            return;
        }
        POINT pt = {x, y};
        if (y >= H_ - TB) {
            if (x >= 6 && x < 96) { startOpen = !startOpen; return; }
            startOpen = false;
            int bx = 104;
            for (size_t i = 0; i < wins.size(); i++) {
                if (x >= bx && x < bx + 150) {
                    Win* w = wins[i].get();
                    if (wins.back().get() == w && !w->min) w->min = true; else { w->min = false; focusWin(w); }
                    return;
                }
                bx += 154;
            }
            return;
        }
        if (startOpen) {
            auto ents = all();
            int mh = (int)ents.size() * 28 + 2 * 30 + 16, my = H_ - TB - mh;
            if (x >= 6 && x < 266 && y >= my) {
                int idx = (y - my - 8) / 28;
                if (y - my >= 8 && idx < (int)ents.size()) { std::string id = ents[idx].id; startOpen = false; open(id, ""); return; }
                int rest = y - my - 8 - (int)ents.size() * 28;
                if (rest >= 0 && rest < 30) { startOpen = false; requestStage(2); return; }
                if (rest >= 30) { startOpen = false; requestStage(4); return; }
                return;
            }
            startOpen = false;
        }
        for (int i = (int)wins.size() - 1; i >= 0; i--) {
            Win* w = wins[i].get(); if (w->min) continue;
            RECT r = RC(w->x, w->y, w->w, w->h);
            if (!PtInRect(&r, pt)) continue;
            focusWin(w);
            if (y < w->y + TITLE) {
                if (x >= w->x + w->w - 30) { killWin(w); return; }
                if (x >= w->x + w->w - 60) {
                    if (!w->max) { w->rx = w->x; w->ry = w->y; w->rw = w->w; w->rh = w->h; w->x = 0; w->y = 0; w->w = W_; w->h = H_ - TB; w->max = true; }
                    else { w->x = w->rx; w->y = w->ry; w->w = w->rw; w->h = w->rh; w->max = false; }
                    return;
                }
                if (x >= w->x + w->w - 90) { w->min = true; return; }
                drag = w; dx = x - w->x; dy = y - w->y; return;
            }
            cap = w; w->app->mouse(x - w->x, y - w->y - TITLE, 0);
            return;
        }
        hit(x, y);
    }
    Win* top() { for (int i = (int)wins.size() - 1; i >= 0; i--) if (!wins[i]->min) return wins[i].get(); return nullptr; }
    void key(wchar_t c) override { if (Win* w = top()) w->app->key(c); }
    void vkey(UINT vk) override { if (Win* w = top()) w->app->vkey(vk); }
    void wheel(int d) override { if (Win* w = top()) w->app->wheel(d); }
    void tick() override {
        for (auto& w : wins) w->app->tick();
        for (size_t i = 0; i < wins.size();) {
            if (wins[i]->app->closeMe) { Win* w = wins[i].get(); killWin(w); } else i++;
        }
    }
};

// ------------------------------------------------------------ Stage-Verwaltung
static std::unique_ptr<App> g_stage;
static Desktop* g_desk = nullptr;
static int g_req = -1;
static bool g_hasDisk = false;
static void requestStage(int s) { g_req = s; }
static void openApp(const std::string& id, const std::string& arg) { if (g_desk) g_desk->open(id, arg); }

static void switchStage(int s) {
    g_desk = nullptr;
    if (s == 0) g_stage = std::make_unique<BootStage>(g_hasDisk ? 2 : 1);
    else if (s == 1) g_stage = std::make_unique<SetupStage>();
    else if (s == 2) { g_cur.clear(); g_hasDisk = true; if (g_vfs.dirty) g_vfs.save(); g_stage = std::make_unique<LoginStage>(); }
    else if (s == 3) { auto d = std::make_unique<Desktop>(); g_desk = d.get(); g_stage = std::move(d); }
    else if (s == 4) { if (!g_noSave && g_vfs.dirty) g_vfs.save(); PostQuitMessage(0); }
}

static HDC g_mem = nullptr; static HBITMAP g_bmp = nullptr; static int g_bw = 0, g_bh = 0;

static void toggleFull(HWND h) {
    g_full = !g_full;
    if (g_full) {
        SetWindowLongPtrW(h, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(h, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetWindowLongPtrW(h, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        int w = 1200, hh = 760, sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(h, HWND_TOP, std::max(0, (sx - w) / 2), std::max(0, (sy - hh) / 2), w, hh, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: g_sw = std::max(1, (int)LOWORD(lp)); g_sh = std::max(1, (int)HIWORD(lp)); return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(h, &ps);
        if (!g_mem) g_mem = CreateCompatibleDC(hdc);
        if (g_bw != g_sw || g_bh != g_sh) {
            HBITMAP nb = CreateCompatibleBitmap(hdc, g_sw, g_sh);
            SelectObject(g_mem, nb); if (g_bmp) DeleteObject(g_bmp);
            g_bmp = nb; g_bw = g_sw; g_bh = g_sh;
        }
        SelectObject(g_mem, fUI);
        if (g_stage) g_stage->draw(g_mem, g_sw, g_sh);
        BitBlt(hdc, 0, 0, g_sw, g_sh, g_mem, 0, 0, SRCCOPY);
        EndPaint(h, &ps); return 0;
    }
    case WM_TIMER: {
        static int ticks = 0;
        if (g_req >= 0) { int s = g_req; g_req = -1; switchStage(s); }
        if (g_stage) g_stage->tick();
        if (++ticks % 150 == 0 && g_vfs.dirty && !g_noSave) g_vfs.save();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN: SetCapture(h); if (g_stage) g_stage->mouse(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0); return 0;
    case WM_MOUSEMOVE: if (g_stage) g_stage->mouse(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 1); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); if (g_stage) g_stage->mouse(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 2); return 0;
    case WM_MOUSEWHEEL: if (g_stage) g_stage->wheel(GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA); return 0;
    case WM_CHAR: if (g_stage) g_stage->key((wchar_t)wp); return 0;
    case WM_KEYDOWN:
        if (wp == VK_F11) { toggleFull(h); return 0; }
        if (g_stage) g_stage->vkey((UINT)wp);
        return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY:
        if (!g_noSave && g_vfs.dirty) g_vfs.save();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    SetProcessDPIAware();
    srand((unsigned)time(nullptr));
    fUI = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    fSmall = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    fBig = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    fHuge = CreateFontW(-56, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    fMono = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    { HDC s = GetDC(nullptr); SelectObject(s, fMono); SIZE sz; GetTextExtentPoint32W(s, L"M", 1, &sz); g_cw = std::max(6, (int)sz.cx); g_lh = std::max(12, (int)sz.cy + 2); ReleaseDC(nullptr, s); }

    wchar_t base[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
    std::wstring dir;
    if (n && n < MAX_PATH) dir = std::wstring(base) + L"\\INsoftware";
    else { GetModuleFileNameW(nullptr, base, MAX_PATH); dir = std::wstring(base); size_t sl = dir.find_last_of(L"\\/"); dir = dir.substr(0, sl) + L"\\INsoftware-Daten"; }
    CreateDirectoryW(dir.c_str(), nullptr);
    g_vfs.file = dir + L"\\disk.ins";
    g_hasDisk = g_vfs.load();
    if (g_hasDisk) { loadUsers(); if (g_users.empty()) g_hasDisk = false; }

    WNDCLASSW wc; ZeroMemory(&wc, sizeof wc);
    wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"INsoftwareWnd";
    RegisterClassW(&wc);
    g_sw = GetSystemMetrics(SM_CXSCREEN); g_sh = GetSystemMetrics(SM_CYSCREEN);
    g_hwnd = CreateWindowExW(0, L"INsoftwareWnd", L"INsoftware", WS_POPUP | WS_VISIBLE, 0, 0, g_sw, g_sh, nullptr, nullptr, hi, nullptr);
    if (!g_hwnd) return 1;
    switchStage(0);
    SetTimer(g_hwnd, 1, 33, nullptr);
    ShowWindow(g_hwnd, SW_SHOW); SetForegroundWindow(g_hwnd);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
