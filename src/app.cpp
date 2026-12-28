// 大肥鱼桌宠 - a tiny native Win32 desktop pet.
// Single file, static runtime, embedded PNG resources, no network, no installer.
//
// Build: see build.ps1 (MinGW-w64 g++ -Os -s -mwindows).
// Art: cut out from the user's supplied chibi sticker; GDI+ is used only to
// decode the embedded PNGs at startup / on demand.

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <objbase.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <imm.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include <vector>
#include <algorithm>

#include "resource.h"

// ---------------------------------------------------------------------------
// Tunables
// ---------------------------------------------------------------------------
static const int   LOGICAL_W = 400;
static const int   LOGICAL_H = 366;
static const float PET_X_LOG = 36.0f;
static const float PET_Y_LOG = 100.0f;
static const float PET_W_LOG = 328.0f;
static const float PI_F = 3.14159265358979323846f;
static const UINT  WM_TRAY = WM_APP + 1;
static const UINT_PTR TIMER_ID = 1;

enum {
    CMD_PAT = 1001,
    CMD_HEART,
    CMD_STROLL,
    CMD_HOME,
    CMD_TOPMOST,
    CMD_ABOUT,
    CMD_EXIT
};

enum ParticleType { P_STAR_GOLD = 0, P_HEART = 1, P_STAR_BLUE = 2, P_BUBBLE = 3 };

// Pre-rendered balloon texts (1:1 with src/res/bubble_NN.png, built by make_assets.py).
static const wchar_t* kPhrases[] = {
    L"大肥鱼来陪你啦～",
    L"摸摸头，今天也辛苦啦！",
    L"要记得喝口水，休息一下哦～",
    L"嘿嘿，被你抓到啦～",
    L"大肥鱼会一直陪着你！",
    L"今天也要开开心心的呀～",
    L"给你一点蓝色的好运！",
    L"哇，是闪闪发光的你！",
    L"累了就靠过来歇一会儿吧～",
    L"最喜欢和你待在一起啦～",
    L"出去散散步，马上回来～",
    L"飞起来啦～接住我！",
    L"送你一颗大大的爱心！",
};
static const int kPhraseCount = (int)(sizeof(kPhrases) / sizeof(kPhrases[0]));

static const wchar_t* kClassName = L"DaFeiYuPetWindowClass";
static const wchar_t* kMutexName = L"Local\\DaFeiYuPet.SingleInstance";

// Optional startup trace (--trace <file>), enabled only for local debugging.
static wchar_t g_tracePath[MAX_PATH] = {};
static void trace(const char* fmt, ...) {
    if (!g_tracePath[0]) return;
    FILE* f = _wfopen(g_tracePath, L"a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(f, fmt, ap);
    va_end(ap);
    std::fputc('\n', f);
    std::fclose(f);
}

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------
static HINSTANCE g_hinst = nullptr;
static HWND      g_hwnd = nullptr;
static HICON     g_icon = nullptr;
static HANDLE    g_mutex = nullptr;
static bool      g_trayOk = false;
static NOTIFYICONDATAW g_nid;
static bool      g_topmost = true;
static bool      g_quitting = false;

static float     g_scale = 1.0f;
static int       g_winW = LOGICAL_W;
static int       g_winH = LOGICAL_H;
static int       g_winX = 0;
static int       g_winY = 0;

static ULONG_PTR g_gdipToken = 0;

static LARGE_INTEGER g_qfreq;
static LARGE_INTEGER g_qbase;
static double    g_lastTick = 0.0;

// Art (premultiplied BGRA, 0xAARRGGBB little-endian in memory).
static std::vector<uint32_t> g_pet, g_fx, g_bubbleImg;
static int g_petW = 0, g_petH = 0;
static int g_bubW = 0, g_bubH = 0;
static int g_bubLoaded = -1;

struct Canvas {
    HDC       dc = nullptr;
    HBITMAP   bmp = nullptr;
    HGDIOBJ   old = nullptr;
    uint32_t* bits = nullptr;
};
static Canvas g_canvas;

// Scene state.
static double g_time = 0.0;
static uint32_t g_rng = 0x1234567u;
static float g_hopT = -1.0f;
static float g_hopDur = 0.62f;
static float g_hopAmp = 26.0f;
static bool  g_dragging = false;
static bool  g_mouseDown = false;
static float g_dragTilt = 0.0f;
static float g_velX = 0.0f;
static int   g_dragOffX = 0, g_dragOffY = 0;
static int   g_mouseStartX = 0, g_mouseStartY = 0;
static int   g_lastMouseX = 0;
static double g_lastMouseT = 0.0;

static bool  g_strolling = false;
static float g_strollT = 0.0f;
static float g_strollDur = 1.0f;
static int   g_strollFromX = 0, g_strollToX = 0, g_strollBaseY = 0;

struct BubbleState {
    bool  active = false;
    int   idx = -1;
    float t = 0.0f;
    float hold = 2.8f;
};
static BubbleState g_bubble;
static int g_lastClickPhrase = -1;

struct Particle {
    float x = 0, y = 0, vx = 0, vy = 0;
    float age = 0, life = 1;
    float size = 18;
    float rot = 0, vrot = 0;
    float phase = 0, gravity = 0;
    int   type = P_STAR_GOLD;
};
static const int MAX_PARTICLES = 48;
static Particle g_parts[MAX_PARTICLES];
static int g_partCount = 0;

// ---------------------------------------------------------------------------
// Small utilities
// ---------------------------------------------------------------------------
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

static inline uint32_t rngNext() {
    uint32_t x = g_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng = x ? x : 0x9E3779B9u;
    return g_rng;
}
static inline float rnd(float a, float b) {
    return a + (b - a) * (float)(rngNext() & 0xFFFFFFu) / 16777215.0f;
}

static double qpcNow() {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)(c.QuadPart - g_qbase.QuadPart) / (double)g_qfreq.QuadPart;
}

static void initDpi() {
    SetProcessDPIAware();
    HDC dc = GetDC(nullptr);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(nullptr, dc);
    g_scale = clampf((float)dpi / 96.0f, 1.0f, 2.0f);
}

static float petHeightLog() {
    if (g_petW <= 0) return PET_W_LOG * 0.785f;
    return PET_W_LOG * (float)g_petH / (float)g_petW;
}

// ---------------------------------------------------------------------------
// GDI+ PNG decoding into premultiplied BGRA buffers
// ---------------------------------------------------------------------------
static bool loadPngResource(int resId, std::vector<uint32_t>& out, int& w, int& h) {
    out.clear();
    w = h = 0;
    HRSRC hr = FindResourceW(g_hinst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hr) return false;
    DWORD sz = SizeofResource(g_hinst, hr);
    HGLOBAL hg = LoadResource(g_hinst, hr);
    if (!hg || sz == 0) return false;
    const void* data = LockResource(hg);
    if (!data) return false;

    IStream* st = nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &st)) || !st) return false;
    ULONG written = 0;
    HRESULT hrw = st->Write(data, sz, &written);
    LARGE_INTEGER zero;
    zero.QuadPart = 0;
    st->Seek(zero, STREAM_SEEK_SET, nullptr);
    if (FAILED(hrw) || written != sz) { st->Release(); return false; }

    Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromStream(st, FALSE);
    if (!bmp) { st->Release(); return false; }
    UINT iw = bmp->GetWidth();
    UINT ih = bmp->GetHeight();
    if (iw == 0 || ih == 0 || iw > 4096 || ih > 4096) { delete bmp; st->Release(); return false; }

    Gdiplus::Rect rc(0, 0, (INT)iw, (INT)ih);
    Gdiplus::BitmapData bd;
    std::memset(&bd, 0, sizeof(bd));
    if (bmp->LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) {
        delete bmp;
        st->Release();
        return false;
    }

    out.assign((size_t)iw * (size_t)ih, 0u);
    for (UINT y = 0; y < ih; ++y) {
        const uint8_t* row = (const uint8_t*)bd.Scan0 + (ptrdiff_t)y * bd.Stride;
        uint32_t* dst = out.data() + (size_t)y * iw;
        for (UINT x = 0; x < iw; ++x) {
            const uint8_t* p = row + (size_t)x * 4; // B, G, R, A (straight alpha)
            uint32_t a = p[3];
            uint32_t b = (uint32_t)p[0] * a / 255u;
            uint32_t g = (uint32_t)p[1] * a / 255u;
            uint32_t r = (uint32_t)p[2] * a / 255u;
            dst[x] = b | (g << 8) | (r << 16) | (a << 24);
        }
    }
    bmp->UnlockBits(&bd);
    delete bmp;
    st->Release();
    w = (int)iw;
    h = (int)ih;
    return true;
}

static void freeBubbleImage() {
    std::vector<uint32_t>().swap(g_bubbleImg);
    g_bubW = g_bubH = 0;
    g_bubLoaded = -1;
}

static bool ensureBubbleImage(int idx) {
    if (g_bubLoaded == idx && !g_bubbleImg.empty()) return true;
    freeBubbleImage();
    if (!loadPngResource(IDR_BUBBLE0 + idx, g_bubbleImg, g_bubW, g_bubH)) return false;
    g_bubLoaded = idx;
    return true;
}

// ---------------------------------------------------------------------------
// Canvas + layered window presentation
// ---------------------------------------------------------------------------
static bool createCanvas() {
    g_winW = (int)lroundf((float)LOGICAL_W * g_scale);
    g_winH = (int)lroundf((float)LOGICAL_H * g_scale);
    if (g_winW < LOGICAL_W) g_winW = LOGICAL_W;
    if (g_winH < LOGICAL_H) g_winH = LOGICAL_H;
    HDC screen = GetDC(nullptr);
    g_canvas.dc = CreateCompatibleDC(screen);
    if (screen) ReleaseDC(nullptr, screen);
    if (!g_canvas.dc) return false;

    BITMAPINFO bmi;
    std::memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = g_winW;
    bmi.bmiHeader.biHeight = -g_winH; // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    g_canvas.bmp = CreateDIBSection(g_canvas.dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!g_canvas.bmp || !bits) return false;
    g_canvas.old = SelectObject(g_canvas.dc, g_canvas.bmp);
    g_canvas.bits = (uint32_t*)bits;
    return true;
}

static void presentLayered() {
    if (!g_hwnd || !g_canvas.dc) return;
    POINT ptDst = { g_winX, g_winY };
    SIZE sz = { g_winW, g_winH };
    POINT ptSrc = { 0, 0 };
    BLENDFUNCTION bf;
    bf.BlendOp = AC_SRC_OVER;
    bf.BlendFlags = 0;
    bf.SourceConstantAlpha = 255;
    bf.AlphaFormat = AC_SRC_ALPHA;
    UpdateLayeredWindow(g_hwnd, nullptr, &ptDst, &sz, g_canvas.dc, &ptSrc, 0, &bf, ULW_ALPHA);
}

// ---------------------------------------------------------------------------
// Pixel blitting (premultiplied alpha, bilinear sampled, rotated sprites)
// ---------------------------------------------------------------------------
static inline uint32_t mul255(uint32_t a, uint32_t b) {
    uint32_t t = a * b + 128u;
    return (t + (t >> 8)) >> 8;
}

static inline uint32_t blendOver(uint32_t dst, uint32_t src) {
    uint32_t sa = src >> 24;
    if (sa == 0) return dst;
    if (sa == 255) return src;
    uint32_t inv = 255u - sa;
    uint32_t b = (src & 0xFFu) + mul255(dst & 0xFFu, inv);
    uint32_t g = ((src >> 8) & 0xFFu) + mul255((dst >> 8) & 0xFFu, inv);
    uint32_t r = ((src >> 16) & 0xFFu) + mul255((dst >> 16) & 0xFFu, inv);
    uint32_t a = sa + mul255(dst >> 24, inv);
    return b | (g << 8) | (r << 16) | (a << 24);
}

static inline uint32_t lerpPx(uint32_t a, uint32_t b, uint32_t w) {
    uint32_t iw = 256u - w;
    uint32_t bl = ((a & 0xFFu) * iw + (b & 0xFFu) * w) >> 8;
    uint32_t g = (((a >> 8) & 0xFFu) * iw + ((b >> 8) & 0xFFu) * w) >> 8;
    uint32_t r = (((a >> 16) & 0xFFu) * iw + ((b >> 16) & 0xFFu) * w) >> 8;
    uint32_t al = ((a >> 24) * iw + (b >> 24) * w) >> 8;
    return bl | (g << 8) | (r << 16) | (al << 24);
}

static inline uint32_t scaleOpacity(uint32_t p, uint32_t o) {
    uint32_t b = ((p & 0xFFu) * o) >> 8;
    uint32_t g = (((p >> 8) & 0xFFu) * o) >> 8;
    uint32_t r = (((p >> 16) & 0xFFu) * o) >> 8;
    uint32_t a = ((p >> 24) * o) >> 8;
    return b | (g << 8) | (r << 16) | (a << 24);
}

// Draws a rectangular cell of an image, scaled / rotated / faded, centered at
// (cx, cy) in physical pixels. sx, sy are destination size per source pixel.
static void drawSprite(const std::vector<uint32_t>& img, int imgW,
                       int cellX, int cellY, int cellW, int cellH,
                       float cx, float cy, float sx, float sy,
                       float rot, float opacity) {
    if (img.empty() || opacity <= 0.004f || sx <= 0.0f || sy <= 0.0f) return;
    if (cellW <= 0 || cellH <= 0) return;
    float hw = 0.5f * (float)cellW * sx;
    float hh = 0.5f * (float)cellH * sy;
    float cs = cosf(rot), sn = sinf(rot);
    float ex = sqrtf(hw * hw * cs * cs + hh * hh * sn * sn);
    float ey = sqrtf(hw * hw * sn * sn + hh * hh * cs * cs);
    int x0 = (int)floorf(cx - ex) - 1;
    int x1 = (int)ceilf(cx + ex) + 1;
    int y0 = (int)floorf(cy - ey) - 1;
    int y1 = (int)ceilf(cy + ey) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g_winW - 1) x1 = g_winW - 1;
    if (y1 > g_winH - 1) y1 = g_winH - 1;
    if (x0 > x1 || y0 > y1) return;

    const uint32_t* base = img.data();
    const int stride = imgW;
    const float invCW = 1.0f / ((float)cellW * sx);
    const float invCH = 1.0f / ((float)cellH * sy);
    int op8 = (int)(opacity * 256.0f + 0.5f);
    if (op8 <= 0) return;
    if (op8 > 256) op8 = 256;

    for (int y = y0; y <= y1; ++y) {
        float dy = (float)y + 0.5f - cy;
        uint32_t* drow = g_canvas.bits + (size_t)y * (size_t)g_winW;
        for (int x = x0; x <= x1; ++x) {
            float dx = (float)x + 0.5f - cx;
            float lx = dx * cs + dy * sn;
            float ly = -dx * sn + dy * cs;
            float u = lx * invCW + 0.5f;
            float v = ly * invCH + 0.5f;
            if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f) continue;

            float fx = u * (float)cellW - 0.5f;
            float fy = v * (float)cellH - 0.5f;
            int ix = (int)floorf(fx);
            int iy = (int)floorf(fy);
            float tx = fx - (float)ix;
            float ty = fy - (float)iy;
            int ix0 = ix < 0 ? 0 : (ix >= cellW ? cellW - 1 : ix);
            int ix1 = (ix + 1) < 0 ? 0 : ((ix + 1) >= cellW ? cellW - 1 : (ix + 1));
            int iy0 = iy < 0 ? 0 : (iy >= cellH ? cellH - 1 : iy);
            int iy1 = (iy + 1) < 0 ? 0 : ((iy + 1) >= cellH ? cellH - 1 : (iy + 1));
            int wx = (int)(tx * 256.0f);
            int wy = (int)(ty * 256.0f);
            if (wx < 0) wx = 0; else if (wx > 256) wx = 256;
            if (wy < 0) wy = 0; else if (wy > 256) wy = 256;

            const uint32_t* r0 = base + (size_t)(cellY + iy0) * (size_t)stride + (size_t)cellX;
            const uint32_t* r1 = base + (size_t)(cellY + iy1) * (size_t)stride + (size_t)cellX;
            uint32_t top = lerpPx(r0[ix0], r0[ix1], (uint32_t)wx);
            uint32_t bot = lerpPx(r1[ix0], r1[ix1], (uint32_t)wx);
            uint32_t p = lerpPx(top, bot, (uint32_t)wy);
            if (op8 < 256) p = scaleOpacity(p, (uint32_t)op8);
            if ((p >> 24) == 0) continue;
            drow[x] = blendOver(drow[x], p);
        }
    }
}

static void drawGlow(float cx, float cy, float radius, uint32_t rgb, float alpha) {
    if (alpha <= 0.002f || radius <= 1.0f) return;
    int x0 = (int)floorf(cx - radius), x1 = (int)ceilf(cx + radius);
    int y0 = (int)floorf(cy - radius), y1 = (int)ceilf(cy + radius);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g_winW - 1) x1 = g_winW - 1;
    if (y1 > g_winH - 1) y1 = g_winH - 1;
    if (x0 > x1 || y0 > y1) return;
    float invR = 1.0f / radius;
    uint32_t cr = (rgb >> 16) & 0xFFu, cg = (rgb >> 8) & 0xFFu, cb = rgb & 0xFFu;
    for (int y = y0; y <= y1; ++y) {
        float dy = (float)y + 0.5f - cy;
        uint32_t* drow = g_canvas.bits + (size_t)y * (size_t)g_winW;
        for (int x = x0; x <= x1; ++x) {
            float dx = (float)x + 0.5f - cx;
            float r = sqrtf(dx * dx + dy * dy) * invR;
            if (r >= 1.0f) continue;
            float f = 1.0f - r;
            uint32_t a = (uint32_t)(alpha * f * f * 256.0f + 0.5f);
            if (a == 0) continue;
            if (a > 255) a = 255;
            uint32_t src = ((cb * a) >> 8) | (((cg * a) >> 8) << 8) | (((cr * a) >> 8) << 16) | (a << 24);
            drow[x] = blendOver(drow[x], src);
        }
    }
}

// ---------------------------------------------------------------------------
// Scene state helpers
// ---------------------------------------------------------------------------
struct PetXform {
    float cx, cy;   // physical pixel center
    float sx, sy;   // source-pixel -> destination-pixel scale
    float rot;
};

static PetXform getPetXform() {
    float t = (float)g_time;
    float w = 2.0f * PI_F / 3.4f;
    float breath = sinf(t * w);
    float sy = 1.0f + 0.012f * breath;
    float sx = 1.0f - 0.007f * breath;
    float rot = 0.016f * sinf(t * w * 0.85f + 0.6f) + 0.006f * sinf(t * 0.9f + 1.3f);
    float dy = -3.2f * breath;

    if (g_dragging) {
        sx *= 0.985f;
        sy *= 1.015f;
        dy -= 4.0f;
        rot = rot * 0.35f + g_dragTilt;
    }
    if (g_strolling) {
        float p = clampf(g_strollT / g_strollDur, 0.0f, 1.0f);
        float ph = p * PI_F * 7.0f;
        dy -= fabsf(sinf(ph)) * 4.5f;
        rot += 0.045f * sinf(ph * 2.0f);
    }
    if (g_hopT >= 0.0f) {
        float p = clampf(g_hopT / g_hopDur, 0.0f, 1.0f);
        dy += -g_hopAmp * sinf(PI_F * p);
        float st = 0.045f * sinf(2.0f * PI_F * p);
        sy *= 1.0f + st;
        sx *= 1.0f - 0.55f * st;
        rot += 0.028f * sinf(2.0f * PI_F * p);
    }

    float ph = petHeightLog();
    float petW = PET_W_LOG * g_scale;
    float baseScale = petW / (float)g_petW;
    PetXform x;
    x.cx = (PET_X_LOG + PET_W_LOG * 0.5f) * g_scale;
    x.cy = (PET_Y_LOG + ph * 0.5f) * g_scale + dy * g_scale;
    x.sx = baseScale * sx;
    x.sy = baseScale * sy;
    x.rot = rot;
    return x;
}

static void startHop(float amp, float dur = 0.62f) {
    g_hopT = 0.0f;
    g_hopAmp = amp;
    g_hopDur = dur;
}

static void addParticle(int type, float x, float y, float vx, float vy,
                        float life, float size, float rot, float vrot, float gravity) {
    if (g_partCount >= MAX_PARTICLES) return;
    Particle& p = g_parts[g_partCount++];
    p.type = type;
    p.x = x; p.y = y; p.vx = vx; p.vy = vy;
    p.age = 0.0f; p.life = life; p.size = size;
    p.rot = rot; p.vrot = vrot;
    p.phase = rnd(0.0f, 2.0f * PI_F);
    p.gravity = gravity;
}

// modes: 0 greeting, 1 click, 2 hearts, 3 stars, 4 love
static void spawnBurst(int mode) {
    static const int seq0[] = { 0, 2, 3, 1, 0, 2, 1 };
    static const int seq1[] = { 1, 0, 2, 3, 0, 1, 2 };
    static const int seq2[] = { 1, 1, 1, 0, 1, 2, 1, 1, 1 };
    static const int seq3[] = { 0, 2, 2, 3, 0 };
    static const int seq4[] = { 1, 1, 1, 1, 1, 0, 1, 1, 1, 2 };
    const int* seq = seq0;
    int n = 7;
    switch (mode) {
        case 1: seq = seq1; n = 7; break;
        case 2: seq = seq2; n = 9; break;
        case 3: seq = seq3; n = 5; break;
        case 4: seq = seq4; n = 10; break;
        default: seq = seq0; n = 7; break;
    }
    float ph = petHeightLog();
    float baseX = PET_X_LOG + PET_W_LOG * 0.5f;
    float baseY = PET_Y_LOG + ph * 0.34f;
    for (int i = 0; i < n; ++i) {
        int type = seq[i];
        float x = baseX + rnd(-66.0f, 66.0f);
        float y = baseY + rnd(-20.0f, 32.0f);
        float vx = (x - baseX) * rnd(0.5f, 1.1f) + rnd(-28.0f, 28.0f);
        float vy = (type == P_BUBBLE) ? rnd(-95.0f, -55.0f) : rnd(-125.0f, -60.0f);
        float life = rnd(1.15f, 1.85f);
        float size = (type == P_HEART) ? rnd(16.0f, 24.0f)
                   : (type == P_BUBBLE) ? rnd(11.0f, 17.0f)
                   : rnd(15.0f, 25.0f);
        float gravity = (type == P_BUBBLE) ? rnd(-5.0f, 8.0f) : rnd(14.0f, 38.0f);
        float rot = rnd(-0.4f, 0.4f);
        float vrot = rnd(-1.2f, 1.2f);
        addParticle(type, x, y, vx, vy, life, size, rot, vrot, gravity);
    }
}

static int pickClickPhrase() {
    for (int tries = 0; tries < 12; ++tries) {
        int idx = 1 + (int)(rngNext() % 9u);
        bool busyNow = g_bubble.active && g_bubble.idx == idx;
        if (!busyNow && idx != g_lastClickPhrase) {
            g_lastClickPhrase = idx;
            return idx;
        }
    }
    g_lastClickPhrase = 1 + (int)(rngNext() % 9u);
    return g_lastClickPhrase;
}

static void showBubble(int idx) {
    if (idx < 0 || idx >= kPhraseCount) return;
    if (!ensureBubbleImage(idx)) return;
    g_bubble.active = true;
    g_bubble.idx = idx;
    g_bubble.t = 0.0f;
    g_bubble.hold = 2.4f + 0.07f * (float)wcslen(kPhrases[idx]);
}

static void resetScene() {
    g_time = 0.0;
    g_hopT = -1.0f;
    g_hopDur = 0.62f;
    g_hopAmp = 26.0f;
    g_dragging = false;
    g_mouseDown = false;
    g_dragTilt = 0.0f;
    g_velX = 0.0f;
    g_strolling = false;
    g_strollT = 0.0f;
    g_partCount = 0;
    g_bubble.active = false;
    g_bubble.idx = -1;
    g_bubble.t = 0.0f;
    g_lastClickPhrase = -1;
    freeBubbleImage();
}

static void updateScene(float dt) {
    g_time += dt;
    if (g_hopT >= 0.0f) {
        g_hopT += dt;
        if (g_hopT >= g_hopDur) g_hopT = -1.0f;
    }

    float targetTilt = g_dragging ? clampf(-g_velX / 2400.0f, -0.18f, 0.18f) : 0.0f;
    float k = 1.0f - expf(-dt * 10.0f);
    g_dragTilt += (targetTilt - g_dragTilt) * k;
    g_velX *= expf(-dt * 6.0f);

    if (g_strolling) {
        g_strollT += dt;
        float p = clampf(g_strollT / g_strollDur, 0.0f, 1.0f);
        float sm = p * p * (3.0f - 2.0f * p);
        g_winX = (int)lroundf(lerpf((float)g_strollFromX, (float)g_strollToX, sm));
        g_winY = g_strollBaseY;
        if (p >= 1.0f) {
            g_strolling = false;
            g_winX = g_strollToX;
            startHop(9.0f, 0.36f);
        }
    }

    if (g_bubble.active) {
        g_bubble.t += dt;
        if (g_bubble.t >= g_bubble.hold + 0.31f) {
            g_bubble.active = false;
            g_bubble.idx = -1;
            freeBubbleImage();
        }
    }

    int w = 0;
    for (int i = 0; i < g_partCount; ++i) {
        Particle& p = g_parts[i];
        p.age += dt;
        if (p.age >= p.life) continue;
        p.vy += p.gravity * dt;
        p.vx *= (1.0f - 1.1f * dt);
        p.x += p.vx * dt + sinf(p.age * 3.2f + p.phase) * 18.0f * dt;
        p.y += p.vy * dt;
        p.rot += p.vrot * dt;
        if (w != i) g_parts[w] = p;
        ++w;
    }
    g_partCount = w;
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------
struct AmbientStar {
    float u, v, size, period, phase, amp;
    int type;
};
static const AmbientStar kAmbient[] = {
    { 0.075f, 0.22f, 17.0f, 2.9f, 0.2f, 0.95f, P_STAR_GOLD },
    { 0.925f, 0.18f, 15.0f, 3.4f, 1.1f, 0.90f, P_STAR_GOLD },
    { 0.035f, 0.47f, 20.0f, 3.9f, 2.2f, 0.88f, P_STAR_BLUE },
    { 0.965f, 0.44f, 14.0f, 2.6f, 0.7f, 0.90f, P_STAR_GOLD },
    { 0.22f,  0.045f, 12.0f, 3.1f, 1.7f, 0.85f, P_STAR_GOLD },
    { 0.79f,  0.06f, 13.0f, 3.6f, 2.6f, 0.88f, P_STAR_BLUE },
    { 0.12f,  0.70f, 12.0f, 4.4f, 0.4f, 0.80f, P_STAR_GOLD },
    { 0.90f,  0.72f, 13.0f, 4.1f, 1.9f, 0.82f, P_STAR_GOLD },
};
static const int kAmbientCount = (int)(sizeof(kAmbient) / sizeof(kAmbient[0]));

static void drawPet() {
    PetXform xf = getPetXform();
    drawSprite(g_pet, g_petW, 0, 0, g_petW, g_petH, xf.cx, xf.cy, xf.sx, xf.sy, xf.rot, 1.0f);
}

static void drawAmbientStars() {
    PetXform xf = getPetXform();
    float ph = petHeightLog();
    for (int i = 0; i < kAmbientCount; ++i) {
        const AmbientStar& a = kAmbient[i];
        float ang = (float)(2.0 * 3.14159265358979323846 * g_time / (double)a.period) + a.phase;
        float k = 0.5f + 0.5f * sinf(ang);
        float op = (0.10f + 0.82f * k * k) * a.amp;
        if (op < 0.025f) continue;
        float sz = a.size * (0.72f + 0.28f * k);
        float px = xf.cx + (a.u - 0.5f) * PET_W_LOG * g_scale;
        float py = xf.cy + (a.v - 0.5f) * ph * g_scale;
        float rot = 0.28f * sinf((float)g_time * 0.7f + a.phase);
        float s = sz * g_scale / 64.0f;
        drawSprite(g_fx, 256, a.type * 64, 0, 64, 64, px, py, s, s, rot, op);
    }
}

static void drawParticles() {
    for (int i = 0; i < g_partCount; ++i) {
        const Particle& p = g_parts[i];
        float inK = clampf(p.age / 0.22f, 0.0f, 1.0f);
        float outK = clampf((p.life - p.age) / 0.42f, 0.0f, 1.0f);
        float fadeIn = clampf(p.age / 0.10f, 0.0f, 1.0f);
        float op = fadeIn * outK;
        if (op <= 0.004f) continue;
        float x = inK - 1.0f;
        float ease = 1.0f + 2.70158f * x * x * x + 1.70158f * x * x;
        float sizef = (p.size * (0.55f + 0.45f * ease)) * g_scale / 64.0f;
        drawSprite(g_fx, 256, p.type * 64, 0, 64, 64, p.x * g_scale, p.y * g_scale,
                   sizef, sizef, p.rot, op);
    }
}

static void drawBubble() {
    if (!g_bubble.active || g_bubbleImg.empty()) return;
    float t = g_bubble.t;
    float p = clampf(t / 0.20f, 0.0f, 1.0f);
    float x = p - 1.0f;
    float back = 1.0f + 2.70158f * x * x * x + 1.70158f * x * x;
    float scl = 0.82f + 0.18f * back;
    float alpha = clampf(t / 0.10f, 0.0f, 1.0f);
    float easeC = 1.0f - powf(1.0f - p, 3.0f);
    float yoffLog = (1.0f - easeC) * 7.0f;
    if (t > g_bubble.hold) {
        float f = clampf((t - g_bubble.hold) / 0.30f, 0.0f, 1.0f);
        alpha *= 1.0f - f;
        yoffLog -= f * 4.0f;
        scl += f * 0.03f;
    }
    if (alpha <= 0.004f) return;
    float s = g_scale * 0.5f * scl; // balloon PNGs are 2x logical
    float dh = (float)g_bubH * s;
    float cx = 200.0f * g_scale;
    float anchorY = (89.0f + yoffLog) * g_scale;
    float cy = anchorY - dh * 0.5f;
    drawSprite(g_bubbleImg, g_bubW, 0, 0, g_bubW, g_bubH, cx, cy, s, s, 0.0f, alpha);
}

static void renderScene() {
    if (!g_canvas.bits) return;
    std::memset(g_canvas.bits, 0, (size_t)g_winW * (size_t)g_winH * 4u);

    PetXform xf = getPetXform();
    float ph = petHeightLog();
    float glowA = 0.085f * (0.65f + 0.35f * sinf((float)g_time * (2.0f * PI_F / 4.6f) - 0.8f));
    drawGlow(xf.cx, xf.cy - ph * g_scale * 0.18f, ph * g_scale * 0.52f, 0xFFE6A8u, glowA);

    drawPet();
    drawAmbientStars();
    drawParticles();
    drawBubble();
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------
static void computeHome(int& x, int& y) {
    RECT wa;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)) {
        wa.left = 0; wa.top = 0;
        wa.right = GetSystemMetrics(SM_CXSCREEN);
        wa.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    x = wa.right - g_winW - (int)lroundf(16.0f * g_scale);
    y = wa.bottom - g_winH - (int)lroundf(4.0f * g_scale);
    if (x < wa.left) x = wa.left;
    if (y < wa.top) y = wa.top;
}

static void triggerPat() {
    if (g_dragging) return;
    startHop(26.0f, 0.62f);
    spawnBurst(1);
    showBubble(pickClickPhrase());
}

static void triggerHeart() {
    if (g_dragging) return;
    startHop(22.0f, 0.62f);
    spawnBurst(4);
    showBubble(12);
}

static void startStroll() {
    if (g_dragging) return;
    RECT wa;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)) return;
    int margin = (int)lroundf(24.0f * g_scale);
    int minX = wa.left + margin;
    int maxX = wa.right - g_winW - margin;
    if (maxX < minX) maxX = minX;
    int cur = g_strolling ? g_strollToX : g_winX;
    int target = cur;
    int want = (int)lroundf(150.0f * g_scale);
    for (int i = 0; i < 12; ++i) {
        target = minX + (int)(rngNext() % (uint32_t)(maxX - minX + 1));
        if (std::abs(target - cur) > want) break;
    }
    if (std::abs(target - cur) < (int)lroundf(70.0f * g_scale)) {
        target = (cur - minX > maxX - cur) ? minX : maxX;
    }
    g_strollFromX = g_winX;
    g_strollToX = target;
    g_strollBaseY = g_winY;
    g_strollT = 0.0f;
    float dist = fabsf((float)(g_strollToX - g_strollFromX));
    g_strollDur = clampf(dist / (150.0f * g_scale), 1.1f, 4.8f);
    g_strolling = true;
    showBubble(10);
}

static void goHome() {
    g_strolling = false;
    computeHome(g_winX, g_winY);
    if (g_hwnd) {
        SetWindowPos(g_hwnd, nullptr, g_winX, g_winY, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    startHop(10.0f, 0.36f);
    spawnBurst(3);
}

static void toggleTopmost() {
    g_topmost = !g_topmost;
    if (g_hwnd) {
        SetWindowPos(g_hwnd, g_topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

static void showAbout() {
    const wchar_t* text =
        L"大肥鱼桌宠  1.0\n\n"
        L"桌面形象：根据你提供的「大肥鱼」Q版贴图抠绘，已去掉底部「鱼爱世人」字样并柔化裙摆收边。\n\n"
        L"形象考据：这是社区二创的 DeepSeek 鲸鱼娘 Q 版同人图，不是官方立绘；网上没有这张贴纸的公开原始模型。\n\n"
        L"相关真实建模资料：同角色存在多套 Live2D 模型 —— DS鼠控版 c_0120（形象原作：上善无形；女仆二创：ZipZipPipe；Live2D：B站 @氵六青；实测 247 个参数、28 个参数组、100 个部件、22 组物理、44 个表情、8 组动作）、YJackie-Li 的 DeepSeek-chan、hzbill 的「大肥鱼」等。详见 docs 文件夹里的《模型调研.md》。本程序不内置任何 Live2D 运行时与模型。\n\n"
        L"实现：纯原生 Win32 C++（GDI+ 仅用于解码内嵌 PNG），无网络、无后台服务、无安装；只用 Windows 自带组件。\n\n"
        L"仅供个人非商业使用；插画与角色版权归原作者所有。";
    MessageBoxW(g_hwnd, text, L"关于 大肥鱼桌宠", MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
}

static void quitApp() {
    g_quitting = true;
    if (g_hwnd) DestroyWindow(g_hwnd);
}

static void handleCommand(int cmd) {
    switch (cmd) {
        case CMD_PAT: triggerPat(); break;
        case CMD_HEART: triggerHeart(); break;
        case CMD_STROLL: startStroll(); break;
        case CMD_HOME: goHome(); break;
        case CMD_TOPMOST: toggleTopmost(); break;
        case CMD_ABOUT: showAbout(); break;
        case CMD_EXIT: quitApp(); break;
        default: break;
    }
}

static void showMenu() {
    POINT pt;
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    AppendMenuW(menu, MF_STRING, CMD_PAT, L"摸摸头(&M)");
    AppendMenuW(menu, MF_STRING, CMD_HEART, L"送她一颗爱心(&H)");
    AppendMenuW(menu, MF_STRING, CMD_STROLL, L"去散散步(&W)");
    AppendMenuW(menu, MF_STRING, CMD_HOME, L"回到右下角(&R)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (g_topmost ? MF_CHECKED : MF_UNCHECKED), CMD_TOPMOST, L"总在最前(&T)");
    AppendMenuW(menu, MF_STRING, CMD_ABOUT, L"关于(&A)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CMD_EXIT, L"退出(&X)");
    SetForegroundWindow(g_hwnd);
    int cmd = (int)TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
                                  pt.x, pt.y, 0, g_hwnd, nullptr);
    DestroyMenu(menu);
    if (cmd != 0) handleCommand(cmd);
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
}

// ---------------------------------------------------------------------------
// Tray icon
// ---------------------------------------------------------------------------
static void addTrayIcon() {
    std::memset(&g_nid, 0, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = g_icon;
    wcsncpy(g_nid.szTip, L"大肥鱼桌宠 · 右键打开菜单", 127);
    g_nid.szTip[127] = 0;
    g_trayOk = (Shell_NotifyIconW(NIM_ADD, &g_nid) != FALSE);
}

static void removeTrayIcon() {
    if (g_trayOk) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_trayOk = false;
    }
}

// ---------------------------------------------------------------------------
// Window procedure + tick
// ---------------------------------------------------------------------------
static void tick() {
    double now = qpcNow();
    double dt = now - g_lastTick;
    // 空闲时 (~22 fps) 少画几帧省 CPU；气泡、粒子、跳跃、散步、拖动时保持 ~30 fps。
    bool busy = g_bubble.active || g_partCount > 0 || g_hopT >= 0.0f || g_strolling ||
                g_dragging || g_mouseDown || std::fabs(g_dragTilt) > 0.004f;
    if (dt < (busy ? 0.026 : 0.040)) return;
    if (dt > 0.08) dt = 0.08;
    g_lastTick = now;
    updateScene((float)dt);
    renderScene();
    presentLayered();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_TIMER:
            if (wParam == TIMER_ID) tick();
            return 0;

        case WM_LBUTTONDOWN: {
            SetCapture(hwnd);
            g_mouseDown = true;
            g_dragging = false;
            g_strolling = false;
            POINT pt;
            GetCursorPos(&pt);
            RECT wr;
            GetWindowRect(hwnd, &wr);
            g_dragOffX = pt.x - wr.left;
            g_dragOffY = pt.y - wr.top;
            g_winX = wr.left;
            g_winY = wr.top;
            g_mouseStartX = pt.x;
            g_mouseStartY = pt.y;
            g_lastMouseX = pt.x;
            g_lastMouseT = qpcNow();
            g_velX = 0.0f;
            return 0;
        }

        case WM_MOUSEMOVE:
            if (g_mouseDown) {
                POINT pt;
                GetCursorPos(&pt);
                if (!g_dragging) {
                    int dx = pt.x - g_mouseStartX;
                    int dy = pt.y - g_mouseStartY;
                    if (dx * dx + dy * dy > 25) g_dragging = true;
                }
                if (g_dragging) {
                    int nx = pt.x - g_dragOffX;
                    int ny = pt.y - g_dragOffY;
                    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
                    int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
                    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
                    int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
                    if (nx < vx) nx = vx;
                    if (ny < vy) ny = vy;
                    if (nx > vx + vw - g_winW) nx = vx + vw - g_winW;
                    if (ny > vy + vh - g_winH) ny = vy + vh - g_winH;
                    SetWindowPos(hwnd, nullptr, nx, ny, 0, 0,
                                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                    g_winX = nx;
                    g_winY = ny;
                    double now = qpcNow();
                    double dt = now - g_lastMouseT;
                    if (dt > 0.004) {
                        float inst = (float)((double)(pt.x - g_lastMouseX) / dt);
                        g_velX = g_velX * 0.65f + inst * 0.35f;
                    }
                    g_lastMouseX = pt.x;
                    g_lastMouseT = now;
                }
                return 0;
            }
            break;

        case WM_LBUTTONUP:
            if (g_mouseDown) {
                g_mouseDown = false;
                ReleaseCapture();
                bool wasDragging = g_dragging;
                g_dragging = false;
                if (wasDragging) {
                    startHop(12.0f, 0.40f);
                    spawnBurst(3);
                    showBubble(11);
                } else {
                    triggerPat();
                }
            }
            return 0;

        case WM_CAPTURECHANGED:
            g_mouseDown = false;
            g_dragging = false;
            return 0;

        case WM_RBUTTONUP:
            showMenu();
            return 0;

        case WM_CONTEXTMENU:
            showMenu();
            return 0;

        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursorW(nullptr, g_dragging ? IDC_SIZEALL : IDC_HAND));
                return TRUE;
            }
            break;

        case WM_TRAY:
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                showMenu();
            } else if (lParam == WM_LBUTTONUP || lParam == WM_LBUTTONDBLCLK) {
                goHome();
            }
            return 0;

        case WM_COMMAND:
            handleCommand((int)LOWORD(wParam));
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_ID);
            removeTrayIcon();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// Offscreen test snapshots (used by tools/preview_raw.py while tuning art)
// ---------------------------------------------------------------------------
static bool runSnapshot(const wchar_t* path, int shot) {
    g_rng = 0x2468ACE1u; // deterministic
    resetScene();
    auto sim = [](int frames) {
        for (int i = 0; i < frames; ++i) updateScene(1.0f / 60.0f);
    };
    switch (shot) {
        case 0:
            sim(120);
            break;
        case 1:
            g_time = 0.35;
            showBubble(0);
            spawnBurst(0);
            sim(34);
            break;
        case 2:
            g_time = 0.35;
            showBubble(3);
            startHop(26.0f, 0.62f);
            spawnBurst(1);
            sim(14);
            break;
        case 3:
            g_time = 0.35;
            showBubble(12);
            startHop(20.0f, 0.62f);
            spawnBurst(4);
            sim(16);
            break;
        case 4:
            g_time = 0.35;
            showBubble(8);
            startHop(26.0f, 0.62f);
            spawnBurst(1);
            sim(19);
            break;
        default:
            sim(60);
            break;
    }
    renderScene();
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    struct { char magic[4]; uint32_t w, h; } hdr;
    std::memcpy(hdr.magic, "DSHP", 4);
    hdr.w = (uint32_t)g_winW;
    hdr.h = (uint32_t)g_winH;
    DWORD written = 0;
    BOOL ok = WriteFile(f, &hdr, sizeof(hdr), &written, nullptr);
    if (ok) ok = WriteFile(f, g_canvas.bits, (DWORD)((size_t)g_winW * (size_t)g_winH * 4u), &written, nullptr);
    CloseHandle(f);
    return ok != FALSE;
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    g_hinst = hInstance;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    const wchar_t* snapPath = nullptr;
    int shot = 0;
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            if (wcscmp(argv[i], L"--snapshot") == 0 && i + 1 < argc) {
                snapPath = argv[++i];
            } else if (wcscmp(argv[i], L"--shot") == 0 && i + 1 < argc) {
                shot = _wtoi(argv[++i]);
            } else if (wcscmp(argv[i], L"--trace") == 0 && i + 1 < argc) {
                wcsncpy(g_tracePath, argv[++i], MAX_PATH - 1);
            }
        }
    }

    trace("enter winmain");
    initDpi();
    trace("dpi scale=%.2f", g_scale);
    // 桌宠不接收任何文字输入。禁用本进程的输入法（IME/TSF）可避免搜狗等
    // 输入法在窗口激活时把几十 MB 的 DLL 注入进来，明显降低实际内存占用。
    ImmDisableIME(-1);
    g_rng = (uint32_t)GetTickCount() | 1u;
    QueryPerformanceFrequency(&g_qfreq);
    QueryPerformanceCounter(&g_qbase);
    g_lastTick = qpcNow();

    Gdiplus::GdiplusStartupInput gdipInput;
    if (Gdiplus::GdiplusStartup(&g_gdipToken, &gdipInput, nullptr) != Gdiplus::Ok) {
        trace("gdiplus failed err=%lu", GetLastError());
        MessageBoxW(nullptr, L"GDI+ 初始化失败，无法解码内嵌图像资源。", L"大肥鱼桌宠", MB_OK | MB_ICONERROR);
        return 1;
    }

    int fxW = 0, fxH = 0;
    bool artOk = loadPngResource(IDR_PET, g_pet, g_petW, g_petH)
              && loadPngResource(IDR_FX, g_fx, fxW, fxH);
    trace("art ok=%d pet=%dx%d", (int)artOk, g_petW, g_petH);
    if (!artOk || g_petW <= 0 || g_petH <= 0) {
        MessageBoxW(nullptr, L"内嵌图像资源解码失败，请重新构建程序。", L"大肥鱼桌宠", MB_OK | MB_ICONERROR);
        Gdiplus::GdiplusShutdown(g_gdipToken);
        return 1;
    }
    if (!createCanvas()) {
        trace("canvas failed err=%lu", GetLastError());
        MessageBoxW(nullptr, L"无法创建绘图画布（内存不足）。", L"大肥鱼桌宠", MB_OK | MB_ICONERROR);
        Gdiplus::GdiplusShutdown(g_gdipToken);
        return 1;
    }
    trace("canvas ok %dx%d", g_winW, g_winH);

    if (snapPath) {
        bool ok = runSnapshot(snapPath, shot);
        Gdiplus::GdiplusShutdown(g_gdipToken);
        if (argv) LocalFree(argv);
        return ok ? 0 : 2;
    }

    // Single instance.
    SetLastError(0);
    g_mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    DWORD mutexErr = GetLastError();
    trace("mutex=%p lastErr=%lu", (void*)g_mutex, mutexErr);
    if (g_mutex && mutexErr == ERROR_ALREADY_EXISTS) {
        trace("already exists, exit");
        CloseHandle(g_mutex);
        Gdiplus::GdiplusShutdown(g_gdipToken);
        if (argv) LocalFree(argv);
        return 0;
    }

    g_icon = LoadIconW(g_hinst, MAKEINTRESOURCEW(IDI_APP));
    trace("icon=%p", (void*)g_icon);

    WNDCLASSEXW wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = g_hinst;
    wc.hIcon = g_icon;
    wc.hCursor = LoadCursorW(nullptr, IDC_HAND);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) {
        trace("register class failed err=%lu", GetLastError());
        MessageBoxW(nullptr, L"注册窗口类失败。", L"大肥鱼桌宠", MB_OK | MB_ICONERROR);
        return 1;
    }

    computeHome(g_winX, g_winY);
    trace("home at %d,%d", g_winX, g_winY);
    DWORD exStyle = WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    g_hwnd = CreateWindowExW(exStyle, kClassName, L"大肥鱼桌宠", WS_POPUP,
                             g_winX, g_winY, g_winW, g_winH, nullptr, nullptr, g_hinst, nullptr);
    if (!g_hwnd) {
        trace("createwindow failed err=%lu", GetLastError());
        MessageBoxW(nullptr, L"创建桌宠窗口失败。", L"大肥鱼桌宠", MB_OK | MB_ICONERROR);
        return 1;
    }
    trace("window=%p", (void*)g_hwnd);

    // First frame: greeting bubble + sparkles, then show without stealing focus.
    resetScene();
    showBubble(0);
    spawnBurst(0);
    renderScene();
    presentLayered();
    trace("first present");
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    addTrayIcon();
    trace("tray ok=%d", (int)g_trayOk);
    g_lastTick = qpcNow();
    SetTimer(g_hwnd, TIMER_ID, 15, nullptr);

    MSG msg;
    BOOL gm;
    while ((gm = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    trace("message loop ended gm=%d msg=%u err=%lu", (int)gm, (unsigned)msg.message, GetLastError());

    removeTrayIcon();
    if (g_mutex) {
        ReleaseMutex(g_mutex);
        CloseHandle(g_mutex);
    }
    if (argv) LocalFree(argv);
    Gdiplus::GdiplusShutdown(g_gdipToken);
    return 0;
}
