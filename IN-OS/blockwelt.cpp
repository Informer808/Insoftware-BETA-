// BlockWelt - natives Voxel-Spiel fuer IN-OS (808 FORGE)
// C++17 / Win32 / OpenGL 1.1 (wgl). Keine externen Bibliotheken,
// keine mitgelieferten Fremd-Assets: alle Texturen werden im Code
// prozedural erzeugt. Optional kann der Nutzer per Taste T eigene
// Minecraft-Texturen aus einem von ihm gewaehlten Ordner importieren
// (nur lokales Lesen, kein Download).
//
// Link-Bibliotheken (MinGW): -lopengl32 -lgdi32 -luser32 -lshell32 -lole32 -lgdiplus
// Link-Bibliotheken (MSVC):  opengl32.lib gdi32.lib user32.lib shell32.lib ole32.lib gdiplus.lib

#define NOMINMAX
#include "blockwelt.h"

#include <GL/gl.h>
#include <shlobj.h>
#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------- Konstanten
const int BW_W = 64;          // Weltbreite  (X)
const int BW_H = 32;          // Welthoehe   (Y)
const int BW_D = 64;          // Welttiefe   (Z)
const int BW_WATER_Y = 11;    // Wasseroberflaeche (oberster Wasserblock)
const float BW_REACH = 6.0f;  // Reichweite Abbauen/Setzen
const char* BW_CLASS = "INOSBlockWelt";
const UINT_PTR BW_TIMER_ID = 1;

enum Block : uint8_t {
    B_AIR = 0, B_GRASS, B_DIRT, B_STONE, B_LOG, B_LEAVES, B_SAND,
    B_GLASS, B_BRICK, B_PLANKS, B_SNOW, B_WATER, B_COUNT
};

// Hotbar-Reihenfolge (Tasten 1-9 und 0, Mausrad zyklisch)
const Block BW_HOTBAR[] = { B_GRASS, B_DIRT, B_STONE, B_LOG, B_LEAVES,
                            B_SAND, B_GLASS, B_BRICK, B_PLANKS, B_SNOW };
const int BW_HOTBAR_N = 10;
const char* BW_BLOCK_NAME[B_COUNT] = {
    "Luft", "Gras", "Erde", "Stein", "Holzstamm", "Blaetter", "Sand",
    "Glas", "Ziegel", "Bretter", "Schnee", "Wasser"
};

// Textur-Slots (prozedural erzeugt, per Import ersetzbar)
enum Tex : int {
    T_GRASS_TOP = 0, T_GRASS_SIDE, T_DIRT, T_STONE, T_LOG_SIDE, T_LOG_TOP,
    T_LEAVES, T_SAND, T_GLASS, T_BRICK, T_PLANKS, T_SNOW, T_WATER, T_COUNT
};

struct Vert {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
};

struct State {
    HWND hwnd = NULL;
    HDC hdc = NULL;
    HGLRC hglrc = NULL;
    std::string datenDir;
    std::vector<uint8_t> blocks;                 // BW_W*BW_H*BW_D
    std::vector<Vert> meshOpaque[T_COUNT];       // nur sichtbare Faces
    std::vector<Vert> meshTrans[T_COUNT];        // Wasser + Glas
    bool meshDirty = true;
    GLuint tex[T_COUNT] = {};
    GLuint fontBase = 0;

    // Spieler (Position = Fuesse)
    float px = BW_W * 0.5f, py = 20.0f, pz = BW_D * 0.5f;
    float vx = 0, vy = 0, vz = 0;
    float yaw = 135.0f, pitch = -6.0f;           // Grad
    bool fly = false;
    bool onGround = false;
    bool inWater = false;
    int selected = 0;                            // Index in BW_HOTBAR

    bool captured = false;                       // Maus gefangen
    bool btnLeft = false, btnRight = false;
    float actionCooldown = 0.0f;
    int wheelAccum = 0;

    uint32_t seed = 808;
    float timeOfDay = 0.32f;                     // 0=Mitternacht, 0.5=Mittag
    double cloudTime = 0.0;
    bool dirty = false;                          // Welt geaendert -> speichern
    float autosaveAccum = 0.0f;
    LARGE_INTEGER lastTick = {};
    float fpsSmooth = 60.0f;
    int clientW = 1024, clientH = 640;
    std::string titleCache;
};

HINSTANCE g_inst = NULL;
HWND g_hwnd = NULL;                              // Singleton-Fenster
State* g_pendingState = NULL;                    // Ownership beim Erstellen

// ------------------------------------------------------------------ Helfer
inline int Idx(int x, int y, int z) { return (y * BW_D + z) * BW_W + x; }
inline bool InWorld(int x, int y, int z) {
    return x >= 0 && x < BW_W && y >= 0 && y < BW_H && z >= 0 && z < BW_D;
}
inline uint8_t GetBlock(const State& s, int x, int y, int z) {
    if (!InWorld(x, y, z)) return B_AIR;
    return s.blocks[Idx(x, y, z)];
}
inline bool IsOpaque(uint8_t b) {
    return b != B_AIR && b != B_LEAVES && b != B_GLASS && b != B_WATER;
}
inline bool IsSolid(uint8_t b) { return b != B_AIR && b != B_WATER; }
inline float ClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
inline float Deg2Rad(float d) { return d * 3.14159265358979f / 180.0f; }

// Deterministischer Hash -> [0,1)
float Hash01(int x, int z, uint32_t seed) {
    uint32_t h = seed ^ (uint32_t)x * 374761393u ^ (uint32_t)z * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777216.0f;
}
float SmoothNoise(float x, float z, uint32_t seed) {
    int ix = (int)std::floor(x), iz = (int)std::floor(z);
    float fx = x - ix, fz = z - iz;
    float sx = fx * fx * (3.0f - 2.0f * fx);
    float sz = fz * fz * (3.0f - 2.0f * fz);
    float a = Hash01(ix, iz, seed),     b = Hash01(ix + 1, iz, seed);
    float c = Hash01(ix, iz + 1, seed), d = Hash01(ix + 1, iz + 1, seed);
    return a + (b - a) * sx + (c - a) * sz + (a - b - c + d) * sx * sz;
}
float Fbm(float x, float z, uint32_t seed) {
    return SmoothNoise(x, z, seed) * 0.65f +
           SmoothNoise(x * 2.3f + 17.0f, z * 2.3f + 9.0f, seed ^ 0x9E3779B9u) * 0.35f;
}

std::string JoinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) return name;
    char last = dir[dir.size() - 1];
    if (last == '\\' || last == '/') return dir + name;
    return dir + "\\" + name;
}

// ------------------------------------------------------------ Welt erzeugen
int TerrainHeight(const State& s, int x, int z) {
    float n = Fbm(x * 0.045f, z * 0.045f, s.seed);
    float h = 8.0f + n * 11.5f;                       // ca. 8..19
    // See-Mulde im Suedosten, Huegel im Nordwesten
    float dx = x - 46.0f, dz = z - 44.0f;
    float lake = std::exp(-(dx * dx + dz * dz) / 170.0f);
    h -= lake * 7.0f;
    dx = x - 15.0f; dz = z - 15.0f;
    h += std::exp(-(dx * dx + dz * dz) / 220.0f) * 4.0f;
    int hi = (int)std::floor(h);
    return hi < 2 ? 2 : (hi > BW_H - 9 ? BW_H - 9 : hi);
}

void GenerateWorld(State& s) {
    s.blocks.assign(BW_W * BW_H * BW_D, B_AIR);
    int heights[BW_W][BW_D];
    for (int x = 0; x < BW_W; ++x)
        for (int z = 0; z < BW_D; ++z) heights[x][z] = TerrainHeight(s, x, z);

    for (int x = 0; x < BW_W; ++x) {
        for (int z = 0; z < BW_D; ++z) {
            int h = heights[x][z];
            int slope = 0;
            if (x > 0) slope = std::max(slope, std::abs(h - heights[x - 1][z]));
            if (x + 1 < BW_W) slope = std::max(slope, std::abs(h - heights[x + 1][z]));
            if (z > 0) slope = std::max(slope, std::abs(h - heights[x][z - 1]));
            if (z + 1 < BW_D) slope = std::max(slope, std::abs(h - heights[x][z + 1]));
            bool beach = h <= BW_WATER_Y + 1;
            for (int y = 0; y <= h; ++y) {
                uint8_t b;
                if (y == 0) b = B_STONE;
                else if (y == h) {
                    if (beach) b = B_SAND;
                    else if (h >= 17) b = B_SNOW;
                    else if (slope >= 3) b = B_STONE;
                    else b = B_GRASS;
                } else if (y >= h - 2) b = beach ? B_SAND : B_DIRT;
                else b = B_STONE;
                s.blocks[Idx(x, y, z)] = b;
            }
            for (int y = h + 1; y <= BW_WATER_Y; ++y)
                s.blocks[Idx(x, y, z)] = B_WATER;
        }
    }

    // Baeume auf Gras, nicht am Spawn
    for (int x = 2; x < BW_W - 2; ++x) {
        for (int z = 2; z < BW_D - 2; ++z) {
            int h = heights[x][z];
            if (s.blocks[Idx(x, h, z)] != B_GRASS) continue;
            if (std::abs(x - BW_W / 2) < 4 && std::abs(z - BW_D / 2) < 4) continue;
            if (Hash01(x * 7 + 1, z * 13 + 3, s.seed ^ 0xBEEFu) > 0.016f) continue;
            int trunk = 4 + (Hash01(x, z, s.seed ^ 0xF00Du) > 0.5f ? 1 : 0);
            if (h + trunk + 2 >= BW_H) continue;
            for (int dy = trunk - 2; dy <= trunk + 1; ++dy) {
                int r = (dy <= trunk - 1) ? 2 : 1;
                for (int ox = -r; ox <= r; ++ox)
                    for (int oz = -r; oz <= r; ++oz) {
                        if (std::abs(ox) == r && std::abs(oz) == r &&
                            Hash01(x + ox, z + oz + dy * 31, s.seed) < 0.6f) continue;
                        int bx = x + ox, by = h + dy, bz = z + oz;
                        if (InWorld(bx, by, bz) && s.blocks[Idx(bx, by, bz)] == B_AIR)
                            s.blocks[Idx(bx, by, bz)] = B_LEAVES;
                    }
            }
            for (int dy = 1; dy <= trunk; ++dy)
                s.blocks[Idx(x, h + dy, z)] = B_LOG;
            s.blocks[Idx(x, h + trunk + 1, z)] = B_LEAVES;
        }
    }
    s.meshDirty = true;
}

void ResetPlayerToSpawn(State& s) {
    int sx = BW_W / 2, sz = BW_D / 2;
    int top = BW_H - 1;
    while (top > 0 && !IsSolid(GetBlock(s, sx, top, sz))) --top;
    s.px = sx + 0.5f; s.py = top + 1.01f; s.pz = sz + 0.5f;
    s.vx = s.vy = s.vz = 0.0f;
    s.yaw = 135.0f; s.pitch = -6.0f;
    s.fly = false;
}

// --------------------------------------------------------- Speichern/Laden
// Format: "BWLT", Version, Dimensionen, Seed, Spielerzustand, Blockdaten.
// Kaputte/unpassende Datei -> neue Welt (fehlertolerant).
bool SaveWorld(State& s) {
    if (s.datenDir.empty()) return false;
    CreateDirectoryA(s.datenDir.c_str(), NULL);       // existiert i. d. R. schon
    std::string tmpPath = JoinPath(s.datenDir, "blockwelt.dat.tmp");
    std::string dstPath = JoinPath(s.datenDir, "blockwelt.dat");
    FILE* f = std::fopen(tmpPath.c_str(), "wb");
    if (!f) return false;
    uint32_t version = 1, dims[3] = { BW_W, BW_H, BW_D };
    float player[6] = { s.px, s.py, s.pz, s.yaw, s.pitch, s.timeOfDay };
    uint8_t misc[4] = { (uint8_t)s.selected, (uint8_t)(s.fly ? 1 : 0), 0, 0 };
    bool ok = std::fwrite("BWLT", 1, 4, f) == 4 &&
              std::fwrite(&version, 4, 1, f) == 1 &&
              std::fwrite(dims, 4, 3, f) == 3 &&
              std::fwrite(&s.seed, 4, 1, f) == 1 &&
              std::fwrite(player, 4, 6, f) == 6 &&
              std::fwrite(misc, 1, 4, f) == 4 &&
              std::fwrite(s.blocks.data(), 1, s.blocks.size(), f) == s.blocks.size();
    std::fclose(f);
    if (!ok) { DeleteFileA(tmpPath.c_str()); return false; }
    if (!MoveFileExA(tmpPath.c_str(), dstPath.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(tmpPath.c_str());
        return false;
    }
    s.dirty = false;
    return true;
}

bool LoadWorld(State& s) {
    std::string path = JoinPath(s.datenDir, "blockwelt.dat");
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    char magic[4] = {};
    uint32_t version = 0, dims[3] = {}, seed = 0;
    float player[6] = {};
    uint8_t misc[4] = {};
    bool ok = std::fread(magic, 1, 4, f) == 4 &&
              std::memcmp(magic, "BWLT", 4) == 0 &&
              std::fread(&version, 4, 1, f) == 1 && version == 1 &&
              std::fread(dims, 4, 3, f) == 3 &&
              dims[0] == BW_W && dims[1] == BW_H && dims[2] == BW_D &&
              std::fread(&seed, 4, 1, f) == 1 &&
              std::fread(player, 4, 6, f) == 6 &&
              std::fread(misc, 1, 4, f) == 4;
    std::vector<uint8_t> data;
    if (ok) {
        data.resize(BW_W * BW_H * BW_D);
        ok = std::fread(data.data(), 1, data.size(), f) == data.size();
        if (ok) {
            for (uint8_t b : data) if (b >= B_COUNT) { ok = false; break; }
        }
    }
    std::fclose(f);
    if (!ok) return false;
    s.blocks = data;
    s.seed = seed;
    bool sane = std::isfinite(player[0]) && std::isfinite(player[1]) &&
                std::isfinite(player[2]) && std::isfinite(player[3]) &&
                std::isfinite(player[4]) && std::isfinite(player[5]) &&
                player[0] > -10 && player[0] < BW_W + 10 &&
                player[1] > -10 && player[1] < BW_H + 20 &&
                player[2] > -10 && player[2] < BW_D + 10;
    if (sane) {
        s.px = player[0]; s.py = player[1]; s.pz = player[2];
        s.yaw = player[3];
        s.pitch = ClampF(player[4], -89.0f, 89.0f);
        s.timeOfDay = player[5] - std::floor(player[5]);
        s.selected = misc[0] < BW_HOTBAR_N ? misc[0] : 0;
        s.fly = misc[1] != 0;
    } else {
        ResetPlayerToSpawn(s);
    }
    s.meshDirty = true;
    s.dirty = false;
    return true;
}

// ----------------------------------------------------------------- Texturen
// RGBA-Puffer, Zeile 0 = Bildoberkante. Upload dreht vertikal (GL-UVs).
struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
};

void SetPx(Image& img, int x, int y, int r, int g, int b, int a = 255) {
    if (x < 0 || y < 0 || x >= img.w || y >= img.h) return;
    uint8_t* p = &img.rgba[((size_t)y * img.w + x) * 4];
    p[0] = (uint8_t)ClampF((float)r, 0, 255);
    p[1] = (uint8_t)ClampF((float)g, 0, 255);
    p[2] = (uint8_t)ClampF((float)b, 0, 255);
    p[3] = (uint8_t)ClampF((float)a, 0, 255);
}
int NoisePx(int x, int y, int seed, int amp) {
    return (int)((Hash01(x + seed * 131, y - seed * 57, 0xABCDEFu + seed) - 0.5f) * 2.0f * amp);
}

// Prozedurales 16x16-Muster pro Textur-Slot (erkennbare Strukturen).
Image MakeProceduralTexture(int slot) {
    Image img; img.w = 16; img.h = 16; img.rgba.assign(16 * 16 * 4, 255);
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            int n = NoisePx(x, y, slot + 1, 14);
            switch (slot) {
            case T_GRASS_TOP: {
                int blade = (Hash01(x, y, 77) > 0.82f) ? 26 : 0;
                SetPx(img, x, y, 86 + n, 158 + n + blade, 52 + n / 2);
                break;
            }
            case T_GRASS_SIDE: {
                int edge = 3 + (int)(Hash01(x, 0, 55) * 3.0f);   // ausgefranste Kante
                if (y < edge) SetPx(img, x, y, 84 + n, 150 + n, 50 + n / 2);
                else SetPx(img, x, y, 134 + n, 96 + n, 67 + n / 2);
                break;
            }
            case T_DIRT: {
                int pebble = (Hash01(x, y, 31) > 0.9f) ? -34 : 0;
                SetPx(img, x, y, 134 + n + pebble, 96 + n + pebble, 67 + n / 2 + pebble);
                break;
            }
            case T_STONE: {
                int crack = ((x + y * 3) % 11 == 0 || (x * 5 - y) % 13 == 0) ? -26 : 0;
                int v = 128 + n + crack;
                SetPx(img, x, y, v, v, v + 4);
                break;
            }
            case T_LOG_SIDE: {                                     // Rinden-Streifen
                int stripe = (x % 4 == 0) ? -38 : ((x % 4 == 2) ? 14 : 0);
                SetPx(img, x, y, 106 + n + stripe, 82 + n + stripe, 50 + n / 2 + stripe);
                break;
            }
            case T_LOG_TOP: {                                      // Jahresringe
                int d = std::max(std::abs(x - 7), std::abs(y - 7));
                int ring = (d % 2 == 0) ? 22 : -16;
                if (d >= 7) SetPx(img, x, y, 92 + n, 70 + n, 42 + n / 2);
                else SetPx(img, x, y, 178 + n + ring, 146 + n + ring, 92 + n / 2 + ring);
                break;
            }
            case T_LEAVES: {
                if (Hash01(x, y, 99) < 0.14f) { SetPx(img, x, y, 30, 70, 26, 0); break; }
                int light = (Hash01(x, y, 98) > 0.85f) ? 30 : 0;
                SetPx(img, x, y, 46 + n + light, 104 + n + light, 38 + n / 2);
                break;
            }
            case T_SAND: {
                int dot = (Hash01(x, y, 41) > 0.88f) ? -24 : 0;
                SetPx(img, x, y, 220 + n / 2 + dot, 206 + n / 2 + dot, 160 + n / 2 + dot);
                break;
            }
            case T_GLASS: {                                        // Rahmen + Glanz
                bool border = (x == 0 || y == 0 || x == 15 || y == 15);
                bool streak = (x - y == 4 || x - y == 5) && x > 3 && x < 12;
                if (border) SetPx(img, x, y, 225, 242, 248, 235);
                else if (streak) SetPx(img, x, y, 235, 250, 255, 110);
                else SetPx(img, x, y, 190, 225, 240, 26);
                break;
            }
            case T_BRICK: {                                        // Reihen + Fugen
                int row = y / 4;
                bool mortar = (y % 4 == 3) || ((x + (row % 2) * 4) % 8 == 7);
                if (mortar) SetPx(img, x, y, 188 + n / 2, 182 + n / 2, 172 + n / 2);
                else SetPx(img, x, y, 152 + n, 66 + n / 2, 54 + n / 2);
                break;
            }
            case T_PLANKS: {                                       // Bretter + Maserung
                bool seam = (y % 4 == 3) || ((x + (y / 4) * 5) % 16 == 0 && y % 4 != 3);
                int grain = ((x * 3 + y) % 7 == 0) ? -16 : 0;
                if (seam) SetPx(img, x, y, 120 + n / 2, 92 + n / 2, 52 + n / 2);
                else SetPx(img, x, y, 172 + n + grain, 138 + n + grain, 84 + n / 2 + grain);
                break;
            }
            case T_SNOW: {
                int sparkle = (Hash01(x, y, 61) > 0.93f) ? 12 : 0;
                SetPx(img, x, y, 240 + n / 3 + sparkle, 246 + n / 3, 252);
                break;
            }
            case T_WATER: {
                int wave = ((x + (int)(std::sin(y * 1.4f) * 2.0f)) % 6 == 0) ? 30 : 0;
                SetPx(img, x, y, 42 + n / 2, 96 + n / 2 + wave, 196 + n / 2, 168);
                break;
            }
            default:
                SetPx(img, x, y, 255, 0, 255);
                break;
            }
        }
    }
    return img;
}

// Auf 64x64 (Nearest, Pixel-Look) bringen, vertikal drehen, Mipmaps von Hand
// (kein GLU). Funktioniert auch fuer importierte PNGs beliebiger Groesse.
void UploadTexture(State& s, int slot, const Image& src) {
    if (src.w <= 0 || src.h <= 0) return;
    const int S = 64;
    std::vector<uint8_t> level((size_t)S * S * 4);
    for (int y = 0; y < S; ++y) {
        int sy = src.h - 1 - (y * src.h) / S;      // drehen: GL-v=0 ist unten
        for (int x = 0; x < S; ++x) {
            int sx = (x * src.w) / S;
            std::memcpy(&level[((size_t)y * S + x) * 4],
                        &src.rgba[((size_t)sy * src.w + sx) * 4], 4);
        }
    }
    if (s.tex[slot] == 0) glGenTextures(1, &s.tex[slot]);
    glBindTexture(GL_TEXTURE_2D, s.tex[slot]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    int size = S, mip = 0;
    while (true) {
        glTexImage2D(GL_TEXTURE_2D, mip, GL_RGBA, size, size, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, level.data());
        if (size == 1) break;
        int half = size / 2;
        std::vector<uint8_t> next((size_t)half * half * 4);
        for (int y = 0; y < half; ++y)
            for (int x = 0; x < half; ++x)
                for (int c = 0; c < 4; ++c) {
                    int sum = level[((size_t)(2 * y) * size + 2 * x) * 4 + c] +
                              level[((size_t)(2 * y) * size + 2 * x + 1) * 4 + c] +
                              level[((size_t)(2 * y + 1) * size + 2 * x) * 4 + c] +
                              level[((size_t)(2 * y + 1) * size + 2 * x + 1) * 4 + c];
                    next[((size_t)y * half + x) * 4 + c] = (uint8_t)(sum / 4);
                }
        level.swap(next);
        size = half;
        ++mip;
    }
}

void InitProceduralTextures(State& s) {
    for (int t = 0; t < T_COUNT; ++t) UploadTexture(s, t, MakeProceduralTexture(t));
}

// ------------------------------------------------- Textur-Import (Taste T)
// Nur Dateien aus dem vom Nutzer gewaehlten Ordner seiner eigenen
// Minecraft-Installation / eigenen Ressourcen. Kein Download, keine
// mitgelieferten Assets. Fehlende Dateien bleiben prozedural.
struct ImportTarget { const char* file; int slot; bool keepAlpha; };
const ImportTarget BW_IMPORT[] = {
    { "grass_block_top.png",  T_GRASS_TOP,  false },
    { "grass_block_side.png", T_GRASS_SIDE, false },
    { "dirt.png",             T_DIRT,       false },
    { "stone.png",            T_STONE,      false },
    { "oak_log.png",          T_LOG_SIDE,   false },
    { "oak_leaves.png",       T_LEAVES,     true  },
    { "sand.png",             T_SAND,       false },
    { "glass.png",            T_GLASS,      true  },
    { "bricks.png",           T_BRICK,      false },
    { "oak_planks.png",       T_PLANKS,     false },
    { "snow.png",             T_SNOW,       false },
};
const int BW_IMPORT_N = (int)(sizeof(BW_IMPORT) / sizeof(BW_IMPORT[0]));

bool FileExistsA(const std::string& path) {
    DWORD a = GetFileAttributesA(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool EqualNoCase(const std::string& a, const char* b) {
    return _stricmp(a.c_str(), b) == 0;
}

void SearchImportRecursive(const std::string& dir, int depth,
                           std::string found[], int& dirsLeft) {
    if (depth > 7 || dirsLeft <= 0) return;
    bool all = true;
    for (int i = 0; i < BW_IMPORT_N; ++i) if (found[i].empty()) all = false;
    if (all) return;
    --dirsLeft;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(JoinPath(dir, "*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::string name = fd.cFileName;
        if (name == "." || name == "..") continue;
        std::string full = JoinPath(dir, name);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (EqualNoCase(name, "Windows") ||
                EqualNoCase(name, "$Recycle.Bin") ||
                EqualNoCase(name, "System Volume Information")) continue;
            SearchImportRecursive(full, depth + 1, found, dirsLeft);
        } else {
            for (int i = 0; i < BW_IMPORT_N; ++i)
                if (found[i].empty() && EqualNoCase(name, BW_IMPORT[i].file))
                    found[i] = full;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

bool LoadPngViaGdiPlus(const std::string& path, bool keepAlpha, Image& out) {
    int wlen = MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, NULL, 0);
    if (wlen <= 0) return false;
    std::vector<wchar_t> wpath(wlen);
    MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, wpath.data(), wlen);
    Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromFile(wpath.data());
    if (!bmp) return false;
    bool ok = false;
    if (bmp->GetLastStatus() == Gdiplus::Ok && bmp->GetWidth() > 0 &&
        bmp->GetHeight() > 0) {
        // Animierte Texturen sind hoeher als breit: oberstes Quadrat nehmen.
        int side = (int)std::min(bmp->GetWidth(), bmp->GetHeight());
        Gdiplus::Rect rect(0, 0, side, side);
        Gdiplus::BitmapData data;
        if (bmp->LockBits(&rect, Gdiplus::ImageLockModeRead,
                          PixelFormat32bppARGB, &data) == Gdiplus::Ok) {
            out.w = side; out.h = side;
            out.rgba.assign((size_t)side * side * 4, 255);
            for (int y = 0; y < side; ++y) {
                const uint8_t* row = (const uint8_t*)data.Scan0 + (size_t)y * data.Stride;
                for (int x = 0; x < side; ++x) {
                    const uint8_t* px = row + (size_t)x * 4;   // BGRA
                    uint8_t* dst = &out.rgba[((size_t)y * side + x) * 4];
                    dst[0] = px[2]; dst[1] = px[1]; dst[2] = px[0];
                    dst[3] = keepAlpha ? px[3] : 255;
                }
            }
            bmp->UnlockBits(&data);
            ok = true;
        }
    }
    delete bmp;
    return ok;
}

void ReleaseMouse(State& s);   // weiter unten definiert

void ImportTextures(State& s) {
    ReleaseMouse(s);
    char folder[MAX_PATH] = {};
    BROWSEINFOA bi = {};
    bi.hwndOwner = s.hwnd;
    bi.pszDisplayName = folder;
    bi.lpszTitle = "Ordner mit deinen eigenen Minecraft-Texturen waehlen "
                   "(z. B. entpackte Ressourcen oder textures\\block)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    HRESULT co = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    bool havePath = pidl && SHGetPathFromIDListA(pidl, folder);
    if (pidl) CoTaskMemFree(pidl);
    if (SUCCEEDED(co)) CoUninitialize();
    if (!havePath) return;                              // abgebrochen

    std::string root = folder;
    std::string found[16];
    // Zuerst die ueblichen direkten Orte, dann rekursiv (begrenzt).
    const char* subdirs[] = { "", "assets\\minecraft\\textures\\block",
                              "minecraft\\textures\\block", "textures\\block",
                              "block" };
    for (const char* sub : subdirs) {
        std::string dir = sub[0] ? JoinPath(root, sub) : root;
        for (int i = 0; i < BW_IMPORT_N; ++i) {
            if (!found[i].empty()) continue;
            std::string cand = JoinPath(dir, BW_IMPORT[i].file);
            if (FileExistsA(cand)) found[i] = cand;
        }
    }
    int dirsLeft = 4000;
    SearchImportRecursive(root, 0, found, dirsLeft);

    int foundCount = 0;
    for (int i = 0; i < BW_IMPORT_N; ++i) if (!found[i].empty()) ++foundCount;

    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, NULL) != Gdiplus::Ok) {
        MessageBoxA(s.hwnd, "GDI+ konnte nicht gestartet werden, "
                            "Texturen bleiben prozedural.",
                    "BlockWelt", MB_OK | MB_ICONWARNING);
        return;
    }
    wglMakeCurrent(s.hdc, s.hglrc);
    int loaded = 0;
    for (int i = 0; i < BW_IMPORT_N; ++i) {
        if (found[i].empty()) continue;
        Image img;
        if (LoadPngViaGdiPlus(found[i], BW_IMPORT[i].keepAlpha, img)) {
            UploadTexture(s, BW_IMPORT[i].slot, img);
            ++loaded;
        }
    }
    Gdiplus::GdiplusShutdown(gdiToken);

    char msg[640];
    std::snprintf(msg, sizeof(msg),
        "Texturen importiert: %d von %d gefunden und geladen.\n"
        "Nicht gefundene Bloecke behalten ihre prozeduralen Texturen "
        "(Stamm-Oberseite und Wasser bleiben immer prozedural).\n\n"
        "Es wurden nur Dateien aus deinem gewaehlten Ordner gelesen, "
        "nichts heruntergeladen.",
        loaded, BW_IMPORT_N);
    MessageBoxA(s.hwnd, msg, "BlockWelt - Texturen", MB_OK | MB_ICONINFORMATION);
}

// --------------------------------------------------------------------- Mesh
int FaceTexture(uint8_t block, int dir) {   // dir: 0=+Y 1=-Y 2..5=Seiten
    switch (block) {
    case B_GRASS:  return dir == 0 ? T_GRASS_TOP : (dir == 1 ? T_DIRT : T_GRASS_SIDE);
    case B_DIRT:   return T_DIRT;
    case B_STONE:  return T_STONE;
    case B_LOG:    return (dir == 0 || dir == 1) ? T_LOG_TOP : T_LOG_SIDE;
    case B_LEAVES: return T_LEAVES;
    case B_SAND:   return T_SAND;
    case B_GLASS:  return T_GLASS;
    case B_BRICK:  return T_BRICK;
    case B_PLANKS: return T_PLANKS;
    case B_SNOW:   return T_SNOW;
    case B_WATER:  return T_WATER;
    default:       return T_STONE;
    }
}

struct FaceDef { int dx, dy, dz; float corner[4][3]; };
const FaceDef BW_FACES[6] = {
    { 0, 1, 0,  { {0,1,1}, {1,1,1}, {1,1,0}, {0,1,0} } },   // oben
    { 0,-1, 0,  { {0,0,0}, {1,0,0}, {1,0,1}, {0,0,1} } },   // unten
    { 0, 0,-1,  { {1,0,0}, {0,0,0}, {0,1,0}, {1,1,0} } },   // Nord
    { 0, 0, 1,  { {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1} } },   // Sued
    {-1, 0, 0,  { {0,0,0}, {0,0,1}, {0,1,1}, {0,1,0} } },   // West
    { 1, 0, 0,  { {1,0,1}, {1,0,0}, {1,1,0}, {1,1,1} } },   // Ost
};
const float BW_FACE_UV[4][2] = { {0,0}, {1,0}, {1,1}, {0,1} };

// Nur sichtbare Faces (Nachbar-Check), gruppiert nach Textur.
// Wird nur bei Welt-Aenderung neu gebaut.
void RebuildMesh(State& s) {
    for (int t = 0; t < T_COUNT; ++t) {
        s.meshOpaque[t].clear();
        s.meshTrans[t].clear();
    }
    for (int y = 0; y < BW_H; ++y)
        for (int z = 0; z < BW_D; ++z)
            for (int x = 0; x < BW_W; ++x) {
                uint8_t b = s.blocks[Idx(x, y, z)];
                if (b == B_AIR) continue;
                float topY = (b == B_WATER) ? 0.875f : 1.0f;
                for (int f = 0; f < 6; ++f) {
                    const FaceDef& fd = BW_FACES[f];
                    uint8_t nb = GetBlock(s, x + fd.dx, y + fd.dy, z + fd.dz);
                    if (IsOpaque(nb)) continue;
                    if (nb == b && (b == B_GLASS || b == B_WATER)) continue;
                    int tex = FaceTexture(b, f);
                    std::vector<Vert>& dst =
                        (b == B_WATER || b == B_GLASS) ? s.meshTrans[tex]
                                                       : s.meshOpaque[tex];
                    for (int c = 0; c < 4; ++c) {
                        Vert v;
                        v.x = x + fd.corner[c][0];
                        v.y = y + (fd.corner[c][1] > 0.5f ? topY : 0.0f);
                        v.z = z + fd.corner[c][2];
                        v.nx = (float)fd.dx; v.ny = (float)fd.dy; v.nz = (float)fd.dz;
                        v.u = BW_FACE_UV[c][0];
                        v.v = (fd.corner[c][1] > 0.5f && b == B_WATER)
                                  ? topY : BW_FACE_UV[c][1];
                        dst.push_back(v);
                    }
                }
            }
    s.meshDirty = false;
}

// ------------------------------------------------------------------ Raycast
struct Hit { bool ok = false; int x, y, z, nx, ny, nz; };

void LookDir(const State& s, float& dx, float& dy, float& dz) {
    float yaw = Deg2Rad(s.yaw), pitch = Deg2Rad(s.pitch);
    dx = std::sin(yaw) * std::cos(pitch);
    dy = std::sin(pitch);
    dz = -std::cos(yaw) * std::cos(pitch);
}

// Voxel-DDA (Amanatides & Woo), Wasser wird ignoriert.
Hit Raycast(const State& s) {
    Hit hit = {};
    float dx, dy, dz;
    LookDir(s, dx, dy, dz);
    float ox = s.px, oy = s.py + 1.62f, oz = s.pz;
    int x = (int)std::floor(ox), y = (int)std::floor(oy), z = (int)std::floor(oz);
    int stepX = dx > 0 ? 1 : -1, stepY = dy > 0 ? 1 : -1, stepZ = dz > 0 ? 1 : -1;
    const float INF = 1e30f;
    float tdx = dx != 0 ? std::fabs(1.0f / dx) : INF;
    float tdy = dy != 0 ? std::fabs(1.0f / dy) : INF;
    float tdz = dz != 0 ? std::fabs(1.0f / dz) : INF;
    float tmx = dx != 0 ? ((dx > 0 ? (x + 1 - ox) : (ox - x)) * tdx) : INF;
    float tmy = dy != 0 ? ((dy > 0 ? (y + 1 - oy) : (oy - y)) * tdy) : INF;
    float tmz = dz != 0 ? ((dz > 0 ? (z + 1 - oz) : (oz - z)) * tdz) : INF;
    int nx = 0, ny = 0, nz = 0;
    float t = 0.0f;
    for (int i = 0; i < 128; ++i) {
        uint8_t b = GetBlock(s, x, y, z);
        if (b != B_AIR && b != B_WATER && t > 0.0f) {
            hit.ok = true; hit.x = x; hit.y = y; hit.z = z;
            hit.nx = nx; hit.ny = ny; hit.nz = nz;
            return hit;
        }
        if (tmx < tmy && tmx < tmz) {
            x += stepX; t = tmx; tmx += tdx; nx = -stepX; ny = 0; nz = 0;
        } else if (tmy < tmz) {
            y += stepY; t = tmy; tmy += tdy; nx = 0; ny = -stepY; nz = 0;
        } else {
            z += stepZ; t = tmz; tmz += tdz; nx = 0; ny = 0; nz = -stepZ;
        }
        if (t > BW_REACH) break;
    }
    return hit;
}

// ------------------------------------------------------------------- Physik
const float BW_HALF = 0.3f;      // halbe Spielerbreite
const float BW_HEIGHT = 1.8f;

bool BlockSolidAt(const State& s, int x, int y, int z) {
    if (y < 0) return true;
    if (x < 0 || x >= BW_W || z < 0 || z >= BW_D) return true;  // Weltkante
    if (y >= BW_H) return false;
    return IsSolid(s.blocks[Idx(x, y, z)]);
}

// AABB-Kollision, achsenweise Bewegung.
void MoveAxis(State& s, int axis, float delta) {
    if (delta == 0.0f) return;
    if (axis == 0) s.px += delta;
    else if (axis == 1) s.py += delta;
    else s.pz += delta;

    float minX = s.px - BW_HALF, maxX = s.px + BW_HALF;
    float minY = s.py,           maxY = s.py + BW_HEIGHT;
    float minZ = s.pz - BW_HALF, maxZ = s.pz + BW_HALF;
    const float EPS = 0.001f;
    int x0 = (int)std::floor(minX), x1 = (int)std::floor(maxX - EPS);
    int y0 = (int)std::floor(minY), y1 = (int)std::floor(maxY - EPS);
    int z0 = (int)std::floor(minZ), z1 = (int)std::floor(maxZ - EPS);
    for (int by = y0; by <= y1; ++by)
        for (int bz = z0; bz <= z1; ++bz)
            for (int bx = x0; bx <= x1; ++bx) {
                if (!BlockSolidAt(s, bx, by, bz)) continue;
                if (axis == 0) {
                    s.px = delta > 0 ? bx - BW_HALF - EPS
                                     : bx + 1 + BW_HALF + EPS;
                    s.vx = 0;
                } else if (axis == 1) {
                    if (delta < 0) { s.py = by + 1.0f; s.onGround = true; }
                    else s.py = by - BW_HEIGHT - EPS;
                    s.vy = 0;
                } else {
                    s.pz = delta > 0 ? bz - BW_HALF - EPS
                                     : bz + 1 + BW_HALF + EPS;
                    s.vz = 0;
                }
                // AABB nach Korrektur neu bestimmen
                minX = s.px - BW_HALF; maxX = s.px + BW_HALF;
                minY = s.py;           maxY = s.py + BW_HEIGHT;
                minZ = s.pz - BW_HALF; maxZ = s.pz + BW_HALF;
                x0 = (int)std::floor(minX); x1 = (int)std::floor(maxX - EPS);
                y0 = (int)std::floor(minY); y1 = (int)std::floor(maxY - EPS);
                z0 = (int)std::floor(minZ); z1 = (int)std::floor(maxZ - EPS);
            }
}

bool KeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

void UpdatePlayer(State& s, float dt) {
    bool active = GetForegroundWindow() == s.hwnd;
    float yaw = Deg2Rad(s.yaw);
    float fwdX = std::sin(yaw), fwdZ = -std::cos(yaw);
    float rightX = std::cos(yaw), rightZ = std::sin(yaw);
    float wishX = 0, wishZ = 0;
    if (active) {
        if (KeyDown('W')) { wishX += fwdX;   wishZ += fwdZ; }
        if (KeyDown('S')) { wishX -= fwdX;   wishZ -= fwdZ; }
        if (KeyDown('D')) { wishX += rightX; wishZ += rightZ; }
        if (KeyDown('A')) { wishX -= rightX; wishZ -= rightZ; }
    }
    float wishLen = std::sqrt(wishX * wishX + wishZ * wishZ);
    if (wishLen > 0.001f) { wishX /= wishLen; wishZ /= wishLen; }

    int feetBlock = GetBlock(s, (int)std::floor(s.px),
                             (int)std::floor(s.py + 0.4f),
                             (int)std::floor(s.pz));
    int eyeBlock = GetBlock(s, (int)std::floor(s.px),
                            (int)std::floor(s.py + 1.62f),
                            (int)std::floor(s.pz));
    s.inWater = (feetBlock == B_WATER || eyeBlock == B_WATER) && !s.fly;
    bool space = active && KeyDown(VK_SPACE);
    bool shift = active && (KeyDown(VK_SHIFT) || KeyDown(VK_LSHIFT));

    if (s.fly) {
        float speed = 12.0f;
        s.vx = wishX * speed;
        s.vz = wishZ * speed;
        s.vy = (space ? 9.0f : 0.0f) + (shift ? -9.0f : 0.0f);
    } else if (s.inWater) {
        float speed = 3.4f;
        s.vx = wishX * speed;
        s.vz = wishZ * speed;
        s.vy -= 7.0f * dt;                          // langsames Sinken
        s.vy *= std::max(0.0f, 1.0f - 2.2f * dt);   // Wasserwiderstand
        if (space) {
            // Schwimmen nach oben; am Ufer kleiner Sprung zum Rausklettern
            s.vy = (eyeBlock != B_WATER) ? 6.2f : 3.6f;
        }
        if (s.vy < -3.0f) s.vy = -3.0f;
    } else {
        float speed = shift ? 8.2f : 5.2f;          // Shift = schnell laufen
        s.vx = wishX * speed;
        s.vz = wishZ * speed;
        s.vy -= 26.0f * dt;                         // Schwerkraft
        if (s.vy < -45.0f) s.vy = -45.0f;
        if (space && s.onGround) s.vy = 8.8f;       // Springen
    }

    // In kleinen Schritten bewegen (kein Durchtunneln)
    int steps = std::max(1, (int)std::ceil(dt / (1.0f / 120.0f)));
    float sub = dt / steps;
    s.onGround = false;                     // einmal pro Frame, nicht pro
                                            // Substep (sonst geht der
                                            // Bodenkontakt wieder verloren)
    for (int i = 0; i < steps; ++i) {
        MoveAxis(s, 1, s.vy * sub);
        MoveAxis(s, 0, s.vx * sub);
        MoveAxis(s, 2, s.vz * sub);
        if (s.fly && s.py > BW_H + 14.0f) s.py = BW_H + 14.0f;
    }
    if (s.py < -12.0f) ResetPlayerToSpawn(s);       // Notfall-Respawn
}

// -------------------------------------------------------------- Block-Aktion
void DoMine(State& s) {
    Hit h = Raycast(s);
    if (!h.ok) return;
    s.blocks[Idx(h.x, h.y, h.z)] = B_AIR;
    s.meshDirty = true;
    s.dirty = true;
}
void DoPlace(State& s) {
    Hit h = Raycast(s);
    if (!h.ok) return;
    int x = h.x + h.nx, y = h.y + h.ny, z = h.z + h.nz;
    if (!InWorld(x, y, z)) return;
    uint8_t cur = s.blocks[Idx(x, y, z)];
    if (cur != B_AIR && cur != B_WATER) return;
    // Nicht in den eigenen Koerper setzen
    bool overlapPlayer =
        x + 1 > s.px - BW_HALF && x < s.px + BW_HALF &&
        y + 1 > s.py && y < s.py + BW_HEIGHT &&
        z + 1 > s.pz - BW_HALF && z < s.pz + BW_HALF;
    if (overlapPlayer) return;
    s.blocks[Idx(x, y, z)] = BW_HOTBAR[s.selected];
    s.meshDirty = true;
    s.dirty = true;
}

void UpdateTitle(State& s) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "BlockWelt - %s (%d/%d)%s",
                  BW_BLOCK_NAME[BW_HOTBAR[s.selected]], s.selected + 1,
                  BW_HOTBAR_N, s.fly ? " - Fliegen AN" : "");
    if (s.titleCache != buf) {
        s.titleCache = buf;
        SetWindowTextA(s.hwnd, buf);
    }
}

// ------------------------------------------------------------------ Rendern
void DrawText2D(State& s, float x, float y, const char* text) {
    if (!s.fontBase) return;
    glRasterPos2f(x, y);
    glListBase(s.fontBase - 32);
    glCallLists((GLsizei)std::strlen(text), GL_UNSIGNED_BYTE, text);
}
void Quad2D(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void Render(State& s) {
    if (!s.hglrc) return;
    wglMakeCurrent(s.hdc, s.hglrc);
    if (s.meshDirty) RebuildMesh(s);

    int w = std::max(1, s.clientW), h = std::max(1, s.clientH);
    glViewport(0, 0, w, h);

    // Tag/Nacht: timeOfDay 0=Mitternacht, 0.5=Mittag, Zyklus 8 Minuten
    float sunElev = std::sin((s.timeOfDay - 0.25f) * 6.2831853f);
    float daylight = ClampF(sunElev * 1.5f + 0.32f, 0.10f, 1.0f);
    float sunset = ClampF(1.0f - std::fabs(sunElev) * 3.2f, 0.0f, 1.0f) *
                   (sunElev > -0.25f ? 1.0f : 0.0f);
    float skyR = 0.015f + daylight * 0.42f + sunset * 0.34f;
    float skyG = 0.025f + daylight * 0.63f + sunset * 0.10f;
    float skyB = 0.07f + daylight * 0.85f - sunset * 0.18f;
    bool eyeInWater = GetBlock(s, (int)std::floor(s.px),
                               (int)std::floor(s.py + 1.62f),
                               (int)std::floor(s.pz)) == B_WATER;
    if (eyeInWater) { skyR = 0.05f; skyG = 0.20f; skyB = 0.48f; }
    glClearColor(skyR, skyG, skyB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Perspektive von Hand (kein GLU)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)w / (float)h;
    float fovTan = std::tan(Deg2Rad(75.0f) * 0.5f);
    float nearP = 0.08f, farP = 260.0f;
    glFrustum(-fovTan * aspect * nearP, fovTan * aspect * nearP,
              -fovTan * nearP, fovTan * nearP, nearP, farP);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(-s.pitch, 1, 0, 0);
    glRotatef(s.yaw, 0, 1, 0);
    float eyeX = s.px, eyeY = s.py + 1.62f, eyeZ = s.pz;
    glTranslatef(-eyeX, -eyeY, -eyeZ);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.35f);

    // Nebel in Himmelsfarbe
    glEnable(GL_FOG);
    GLfloat fogColor[4] = { skyR, skyG, skyB, 1.0f };
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, eyeInWater ? 1.0f : 34.0f);
    glFogf(GL_FOG_END, eyeInWater ? 14.0f : 105.0f);

    // Sonne als Richtungslicht -> Face-Shading ueber Normalen
    float sunAz = (s.timeOfDay - 0.25f) * 6.2831853f;
    GLfloat lightPos[4] = { std::cos(sunAz) * 0.7f, std::max(sunElev, -0.2f),
                            0.45f, 0.0f };
    float amb = 0.30f + daylight * 0.42f;
    float dif = daylight * 0.85f;
    GLfloat ambCol[4] = { amb, amb, amb * 1.04f, 1.0f };
    GLfloat difCol[4] = { dif, dif * 0.98f, dif * 0.92f, 1.0f };
    GLfloat noSpec[4] = { 0, 0, 0, 1.0f };
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambCol);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, difCol);
    glLightfv(GL_LIGHT0, GL_SPECULAR, noSpec);
    glMaterialfv(GL_FRONT, GL_SPECULAR, noSpec);
    glColor4f(1, 1, 1, 1);

    // Welt: opake Faces, dann transparente (Wasser/Glas)
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glDisable(GL_ALPHA_TEST);
        }
        for (int t = 0; t < T_COUNT; ++t) {
            const std::vector<Vert>& mesh =
                pass == 0 ? s.meshOpaque[t] : s.meshTrans[t];
            if (mesh.empty()) continue;
            glBindTexture(GL_TEXTURE_2D, s.tex[t]);
            glVertexPointer(3, GL_FLOAT, sizeof(Vert), &mesh[0].x);
            glNormalPointer(GL_FLOAT, sizeof(Vert), &mesh[0].nx);
            glTexCoordPointer(2, GL_FLOAT, sizeof(Vert), &mesh[0].u);
            glDrawArrays(GL_QUADS, 0, (GLsizei)mesh.size());
        }
    }
    glDepthMask(GL_TRUE);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    // Wolken: flache Quader, langsam driftend
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    float cloudAlpha = 0.16f + daylight * 0.42f;
    glColor4f(1.0f, 1.0f, 1.0f, cloudAlpha);
    {
        const float cell = 4.0f, cloudY = BW_H + 9.0f;
        double drift = s.cloudTime * 0.55;
        int cellShift = (int)std::floor(drift / cell);
        float off = (float)(drift - cellShift * cell);
        glBegin(GL_QUADS);
        for (int cz = -10; cz < 26; ++cz)
            for (int cx = -10; cx < 26; ++cx) {
                int wx = cx + (int)std::floor(eyeX / cell) - 8;
                int wz = cz + (int)std::floor(eyeZ / cell) - 8;
                if (Fbm((wx - cellShift) * 0.16f, wz * 0.16f, 0xC10Du) < 0.58f)
                    continue;
                float x0 = wx * cell + off, z0 = wz * cell;
                glVertex3f(x0, cloudY, z0);
                glVertex3f(x0, cloudY, z0 + cell);
                glVertex3f(x0 + cell, cloudY, z0 + cell);
                glVertex3f(x0 + cell, cloudY, z0);
            }
        glEnd();
    }

    // Sonne, Mond und Sterne (ohne Nebel)
    glDisable(GL_FOG);
    {
        float yaw = Deg2Rad(s.yaw), pitch = Deg2Rad(s.pitch);
        float rX = std::cos(yaw), rY = 0.0f, rZ = std::sin(yaw);
        float uX = -std::sin(yaw) * std::sin(pitch), uY = std::cos(pitch),
              uZ = std::cos(yaw) * std::sin(pitch);
        // Sonne
        float sdx = std::cos(sunAz) * 0.72f, sdy = sunElev, sdz = 0.46f;
        float sl = std::sqrt(sdx * sdx + sdy * sdy + sdz * sdz);
        sdx /= sl; sdy /= sl; sdz /= sl;
        if (sdy > -0.18f) {
            float cx = eyeX + sdx * 190.0f, cy = eyeY + sdy * 190.0f,
                  cz = eyeZ + sdz * 190.0f, r = 13.0f;
            glColor4f(1.0f, 0.93f - sunset * 0.35f, 0.62f - sunset * 0.3f, 0.95f);
            glBegin(GL_QUADS);
            glVertex3f(cx - rX * r - uX * r, cy - rY * r - uY * r, cz - rZ * r - uZ * r);
            glVertex3f(cx + rX * r - uX * r, cy + rY * r - uY * r, cz + rZ * r - uZ * r);
            glVertex3f(cx + rX * r + uX * r, cy + rY * r + uY * r, cz + rZ * r + uZ * r);
            glVertex3f(cx - rX * r + uX * r, cy - rY * r + uY * r, cz - rZ * r + uZ * r);
            glEnd();
        }
        // Mond gegenueber
        if (sdy < 0.18f) {
            float cx = eyeX - sdx * 190.0f, cy = eyeY - sdy * 190.0f,
                  cz = eyeZ - sdz * 190.0f, r = 8.0f;
            glColor4f(0.88f, 0.91f, 0.97f, 0.95f);
            glBegin(GL_QUADS);
            glVertex3f(cx - rX * r - uX * r, cy - rY * r - uY * r, cz - rZ * r - uZ * r);
            glVertex3f(cx + rX * r - uX * r, cy + rY * r - uY * r, cz + rZ * r - uZ * r);
            glVertex3f(cx + rX * r + uX * r, cy + rY * r + uY * r, cz + rZ * r + uZ * r);
            glVertex3f(cx - rX * r + uX * r, cy - rY * r + uY * r, cz - rZ * r + uZ * r);
            glEnd();
        }
        // Sterne nachts
        float starA = ClampF(-sunElev * 1.6f, 0.0f, 0.9f);
        if (starA > 0.03f) {
            glPointSize(2.0f);
            glColor4f(1, 1, 1, starA);
            glBegin(GL_POINTS);
            for (int i = 0; i < 260; ++i) {
                float a = Hash01(i, 3, 0x57A2u) * 6.2831853f;
                float e = Hash01(i, 7, 0x57A2u) * 1.35f + 0.08f;
                glVertex3f(eyeX + std::cos(a) * std::cos(e) * 195.0f,
                           eyeY + std::sin(e) * 195.0f,
                           eyeZ + std::sin(a) * std::cos(e) * 195.0f);
            }
            glEnd();
        }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Zielblock: Drahtrahmen
    Hit hit = Raycast(s);
    if (hit.ok) {
        float e = 0.003f;
        float x0 = hit.x - e, y0 = hit.y - e, z0 = hit.z - e;
        float x1 = hit.x + 1 + e, y1 = hit.y + 1 + e, z1 = hit.z + 1 + e;
        glColor4f(0.05f, 0.05f, 0.05f, 1.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0);
        glVertex3f(x1,y0,z0); glVertex3f(x1,y0,z1);
        glVertex3f(x1,y0,z1); glVertex3f(x0,y0,z1);
        glVertex3f(x0,y0,z1); glVertex3f(x0,y0,z0);
        glVertex3f(x0,y1,z0); glVertex3f(x1,y1,z0);
        glVertex3f(x1,y1,z0); glVertex3f(x1,y1,z1);
        glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
        glVertex3f(x0,y1,z1); glVertex3f(x0,y1,z0);
        glVertex3f(x0,y0,z0); glVertex3f(x0,y1,z0);
        glVertex3f(x1,y0,z0); glVertex3f(x1,y1,z0);
        glVertex3f(x1,y0,z1); glVertex3f(x1,y1,z1);
        glVertex3f(x0,y0,z1); glVertex3f(x0,y1,z1);
        glEnd();
        glLineWidth(1.0f);
    }

    // ------------------------------------------------------------- HUD (2D)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Fadenkreuz
    glDisable(GL_TEXTURE_2D);
    glColor4f(1, 1, 1, 0.85f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(w * 0.5f - 9, h * 0.5f); glVertex2f(w * 0.5f + 9, h * 0.5f);
    glVertex2f(w * 0.5f, h * 0.5f - 9); glVertex2f(w * 0.5f, h * 0.5f + 9);
    glEnd();
    glLineWidth(1.0f);

    // Hotbar unten Mitte, Block-Texturen als Vorschau
    const float slot = 46.0f, gap = 4.0f;
    float barW = BW_HOTBAR_N * slot + (BW_HOTBAR_N - 1) * gap;
    float barX = (w - barW) * 0.5f, barY = 14.0f;
    glColor4f(0.04f, 0.05f, 0.08f, 0.62f);
    Quad2D(barX - 6, barY - 6, barW + 12, slot + 12);
    for (int i = 0; i < BW_HOTBAR_N; ++i) {
        float sx = barX + i * (slot + gap);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, s.tex[FaceTexture(BW_HOTBAR[i], 0)]);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(sx + 4, barY + 4);
        glTexCoord2f(1, 0); glVertex2f(sx + slot - 4, barY + 4);
        glTexCoord2f(1, 1); glVertex2f(sx + slot - 4, barY + slot - 4);
        glTexCoord2f(0, 1); glVertex2f(sx + 4, barY + slot - 4);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        if (i == s.selected) {
            glColor4f(1.0f, 0.82f, 0.20f, 1.0f);
            glLineWidth(3.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(sx + 1, barY + 1);
            glVertex2f(sx + slot - 1, barY + 1);
            glVertex2f(sx + slot - 1, barY + slot - 1);
            glVertex2f(sx + 1, barY + slot - 1);
            glEnd();
            glLineWidth(1.0f);
        }
        char num[4];
        std::snprintf(num, sizeof(num), "%d", (i + 1) % 10);
        glColor4f(1, 1, 1, 0.9f);
        DrawText2D(s, sx + 5, barY + slot - 16, num);
    }
    // Ausgewaehlter Blockname ueber der Hotbar
    const char* selName = BW_BLOCK_NAME[BW_HOTBAR[s.selected]];
    glColor4f(1, 1, 1, 0.95f);
    DrawText2D(s, (w - (float)std::strlen(selName) * 9.0f) * 0.5f,
               barY + slot + 14, selName);

    // Status/Hilfe oben links
    char line[192];
    std::snprintf(line, sizeof(line), "BlockWelt  |  %s%s  |  %.0f FPS",
                  selName, s.fly ? "  |  Fliegen AN (F)" : "", s.fpsSmooth);
    glColor4f(0.02f, 0.03f, 0.05f, 0.45f);
    Quad2D(8, h - 30, 430, 24);
    glColor4f(1, 1, 1, 0.95f);
    DrawText2D(s, 14, h - 23, line);
    if (!s.captured) {
        const char* help[] = {
            "Klicken: Maus fangen   ESC: Maus frei",
            "WASD bewegen, Maus umschauen, Leertaste springen/schwimmen",
            "Linksklick: abbauen   Rechtsklick: setzen",
            "Mausrad oder 1-0: Block waehlen   F: Fliegen an/aus",
            "Shift: schnell laufen / im Flug runter",
            "R: neue Welt   T: eigene Texturen importieren   H: Hilfe",
        };
        glColor4f(0.02f, 0.03f, 0.05f, 0.55f);
        Quad2D(8, h - 30 - 6 * 21 - 12, 520, 6 * 21 + 10);
        glColor4f(1, 1, 1, 0.95f);
        for (int i = 0; i < 6; ++i)
            DrawText2D(s, 14, h - 52 - i * 21, help[i]);
    }
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    SwapBuffers(s.hdc);
}

// ------------------------------------------------------------- Maus fangen
void CenterCursor(State& s) {
    RECT rc;
    GetClientRect(s.hwnd, &rc);
    POINT pt = { (rc.right - rc.left) / 2, (rc.bottom - rc.top) / 2 };
    ClientToScreen(s.hwnd, &pt);
    SetCursorPos(pt.x, pt.y);
}
void CaptureMouse(State& s) {
    if (s.captured) return;
    s.captured = true;
    SetCapture(s.hwnd);
    ShowCursor(FALSE);
    CenterCursor(s);
    SetFocus(s.hwnd);
}
void ReleaseMouse(State& s) {
    if (!s.captured) return;
    s.captured = false;
    s.btnLeft = s.btnRight = false;
    ShowCursor(TRUE);
    if (GetCapture() == s.hwnd) ReleaseCapture();
}

void ShowHelp(State& s) {
    ReleaseMouse(s);
    MessageBoxA(s.hwnd,
        "BlockWelt - Steuerung\n\n"
        "Klicken: Maus fangen, ESC: Maus wieder frei\n"
        "WASD: bewegen, Maus: umschauen\n"
        "Leertaste: springen / schwimmen / im Flug hoch\n"
        "Shift: schnell laufen / im Flug runter\n"
        "F: Fliegen an/aus\n"
        "Linksklick: Block abbauen, Rechtsklick: Block setzen\n"
        "Mausrad oder Tasten 1-0: Block in der Hotbar waehlen\n"
        "R: neue Welt (mit Nachfrage)\n"
        "T: eigene Minecraft-Texturen aus einem Ordner importieren\n\n"
        "Die Welt wird automatisch gespeichert (blockwelt.dat).",
        "BlockWelt - Hilfe", MB_OK | MB_ICONINFORMATION);
}

void NewWorld(State& s) {
    ReleaseMouse(s);
    int r = MessageBoxA(s.hwnd,
        "Wirklich eine neue Welt erzeugen?\n"
        "Die bisherige Welt wird dabei ueberschrieben.",
        "BlockWelt - Neue Welt", MB_YESNO | MB_ICONQUESTION);
    if (r != IDYES) return;
    s.seed = (uint32_t)GetTickCount() ^ 0x808u;
    GenerateWorld(s);
    ResetPlayerToSpawn(s);
    s.timeOfDay = 0.32f;
    s.dirty = true;
    SaveWorld(s);
    UpdateTitle(s);
}

// ---------------------------------------------------------------- GL-Setup
bool InitGL(State& s) {
    s.hdc = GetDC(s.hwnd);
    if (!s.hdc) return false;
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;
    int pf = ChoosePixelFormat(s.hdc, &pfd);
    if (!pf || !SetPixelFormat(s.hdc, pf, &pfd)) return false;
    s.hglrc = wglCreateContext(s.hdc);
    if (!s.hglrc) return false;
    wglMakeCurrent(s.hdc, s.hglrc);
    glShadeModel(GL_SMOOTH);
    glClearDepth(1.0);
    glDepthFunc(GL_LEQUAL);
    InitProceduralTextures(s);
    // HUD-Schrift als GL-Display-Listen (kein 2D-Overlay nach dem Swap)
    HFONT font = CreateFontA(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, "Arial");
    if (font) {
        HGDIOBJ old = SelectObject(s.hdc, font);
        s.fontBase = glGenLists(96);
        if (s.fontBase && !wglUseFontBitmapsA(s.hdc, 32, 96, s.fontBase)) {
            glDeleteLists(s.fontBase, 96);
            s.fontBase = 0;
        }
        SelectObject(s.hdc, old);
        DeleteObject(font);
    }
    return true;
}

void ShutdownGL(State& s) {
    if (s.hglrc) {
        wglMakeCurrent(s.hdc, s.hglrc);
        for (int t = 0; t < T_COUNT; ++t)
            if (s.tex[t]) glDeleteTextures(1, &s.tex[t]);
        if (s.fontBase) glDeleteLists(s.fontBase, 96);
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(s.hglrc);
        s.hglrc = NULL;
    }
    if (s.hdc) {
        ReleaseDC(s.hwnd, s.hdc);
        s.hdc = NULL;
    }
}

// ------------------------------------------------------------------- Update
void OnTimer(State& s) {
    LARGE_INTEGER now, freq;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&freq);
    double dtD = (double)(now.QuadPart - s.lastTick.QuadPart) /
                 (double)freq.QuadPart;
    s.lastTick = now;
    float dt = ClampF((float)dtD, 0.0f, 0.05f);
    if (dt > 0.0001f)
        s.fpsSmooth = s.fpsSmooth * 0.92f + (1.0f / dt) * 0.08f;

    s.timeOfDay += dt / 480.0f;                 // voller Tag = 8 Minuten
    if (s.timeOfDay >= 1.0f) s.timeOfDay -= 1.0f;
    s.cloudTime += dt;

    UpdatePlayer(s, dt);

    // Gedrueckt halten: wiederholt abbauen/setzen
    s.actionCooldown -= dt;
    if (s.captured && (s.btnLeft || s.btnRight) && s.actionCooldown <= 0.0f) {
        if (s.btnLeft) DoMine(s); else DoPlace(s);
        s.actionCooldown = 0.22f;
    }

    s.autosaveAccum += dt;
    if (s.dirty && s.autosaveAccum > 20.0f) {
        s.autosaveAccum = 0.0f;
        SaveWorld(s);
    }
    UpdateTitle(s);
    Render(s);
}

// --------------------------------------------------------------- Fensterproc
LRESULT CALLBACK BlockWeltWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    State* s = (State*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_NCCREATE: {
        CREATESTRUCTA* cs = (CREATESTRUCTA*)lp;
        s = (State*)cs->lpCreateParams;
        s->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)s);
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    case WM_CREATE:
        if (!s) return -1;
        if (!InitGL(*s)) {
            MessageBoxA(hwnd, "OpenGL konnte nicht gestartet werden.",
                        "BlockWelt", MB_OK | MB_ICONERROR);
            return -1;
        }
        QueryPerformanceCounter(&s->lastTick);
        SetTimer(hwnd, BW_TIMER_ID, 16, NULL);
        UpdateTitle(*s);
        return 0;
    case WM_SIZE:
        if (s) {
            s->clientW = LOWORD(lp);
            s->clientH = HIWORD(lp);
        }
        return 0;
    case WM_TIMER:
        if (s && wp == BW_TIMER_ID) OnTimer(*s);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        if (s) Render(*s);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_LBUTTONDOWN:
        if (!s) return 0;
        if (!s->captured) CaptureMouse(*s);     // erster Klick faengt nur
        else {
            s->btnLeft = true;
            DoMine(*s);
            s->actionCooldown = 0.25f;
        }
        return 0;
    case WM_LBUTTONUP:
        if (s) s->btnLeft = false;
        return 0;
    case WM_RBUTTONDOWN:
        if (!s) return 0;
        if (!s->captured) CaptureMouse(*s);
        else {
            s->btnRight = true;
            DoPlace(*s);
            s->actionCooldown = 0.25f;
        }
        return 0;
    case WM_RBUTTONUP:
        if (s) s->btnRight = false;
        return 0;
    case WM_MOUSEMOVE:
        if (s && s->captured) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int cx = (rc.right - rc.left) / 2, cy = (rc.bottom - rc.top) / 2;
            int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
            int dx = mx - cx, dy = my - cy;
            if (dx != 0 || dy != 0) {
                s->yaw += dx * 0.14f;
                s->pitch = ClampF(s->pitch - dy * 0.14f, -89.0f, 89.0f);
                CenterCursor(*s);
            }
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (s) {
            s->wheelAccum += (short)HIWORD(wp);
            while (s->wheelAccum >= 120) {
                s->wheelAccum -= 120;
                s->selected = (s->selected + BW_HOTBAR_N - 1) % BW_HOTBAR_N;
            }
            while (s->wheelAccum <= -120) {
                s->wheelAccum += 120;
                s->selected = (s->selected + 1) % BW_HOTBAR_N;
            }
            UpdateTitle(*s);
        }
        return 0;
    case WM_KEYDOWN: {
        if (!s) return 0;
        bool repeat = (lp & (1 << 30)) != 0;
        if (wp == VK_ESCAPE) {
            ReleaseMouse(*s);
        } else if (wp >= '1' && wp <= '9') {
            s->selected = (int)(wp - '1');
            UpdateTitle(*s);
        } else if (wp == '0') {
            s->selected = 9;
            UpdateTitle(*s);
        } else if (!repeat && wp == 'F') {
            s->fly = !s->fly;
            s->vy = 0;
            s->dirty = true;
            UpdateTitle(*s);
        } else if (!repeat && wp == 'R') {
            NewWorld(*s);
        } else if (!repeat && wp == 'T') {
            ImportTextures(*s);
        } else if (!repeat && wp == 'H') {
            ShowHelp(*s);
        }
        return 0;
    }
    case WM_ACTIVATE:
        if (s && LOWORD(wp) == WA_INACTIVE) ReleaseMouse(*s);
        return 0;
    case WM_KILLFOCUS:
        if (s) ReleaseMouse(*s);
        return 0;
    case WM_CAPTURECHANGED:
        if (s && s->captured && (HWND)lp != hwnd) {
            s->captured = false;
            s->btnLeft = s->btnRight = false;
            ShowCursor(TRUE);
        }
        return 0;
    case WM_CLOSE:
        if (s) {
            ReleaseMouse(*s);
            SaveWorld(*s);
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, BW_TIMER_ID);
        if (s) {
            ReleaseMouse(*s);
            SaveWorld(*s);
            ShutdownGL(*s);
        }
        if (g_hwnd == hwnd) g_hwnd = NULL;
        return 0;                               // kein PostQuitMessage:
                                                // IN-OS laeuft weiter
    case WM_NCDESTROY:
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, 0);
        if (g_pendingState == s) g_pendingState = NULL;
        delete s;
        return DefWindowProcA(hwnd, msg, wp, lp);
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

}  // namespace

// ------------------------------------------------------- Oeffentliche API
void BlockWeltRegister(HINSTANCE inst) {
    if (inst) g_inst = inst;
    WNDCLASSEXA wc = {};
    if (GetClassInfoExA(g_inst ? g_inst : GetModuleHandleA(NULL),
                        BW_CLASS, &wc))
        return;                                 // schon registriert
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = BlockWeltWndProc;
    wc.hInstance = g_inst ? g_inst : GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = BW_CLASS;
    RegisterClassExA(&wc);
}

HWND BlockWeltOpen(HWND owner, const std::string& datenDir) {
    if (g_hwnd && IsWindow(g_hwnd)) {           // vorhandenes Fenster zeigen
        ShowWindow(g_hwnd, SW_RESTORE);
        SetForegroundWindow(g_hwnd);
        SetFocus(g_hwnd);
        return g_hwnd;
    }
    BlockWeltRegister(g_inst);
    State* s = new State();
    s->datenDir = datenDir;
    if (!LoadWorld(*s)) {                       // keine/kaputte Datei: neu
        s->seed = 808;
        GenerateWorld(*s);
        ResetPlayerToSpawn(*s);
        s->dirty = true;
    }
    g_pendingState = s;
    RECT rc = { 0, 0, 1024, 640 };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExA(0, BW_CLASS, "BlockWelt",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                owner, NULL,
                                g_inst ? g_inst : GetModuleHandleA(NULL), s);
    if (!hwnd) {
        // Nur loeschen, wenn WM_NCDESTROY es nicht schon getan hat
        if (g_pendingState == s) { g_pendingState = NULL; delete s; }
        return NULL;
    }
    g_pendingState = NULL;
    g_hwnd = hwnd;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetFocus(hwnd);
    return hwnd;
}
