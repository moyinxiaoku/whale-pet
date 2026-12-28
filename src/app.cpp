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
#include <shlobj.h>
#include <shobjidl.h>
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
#include <string>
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
static const UINT  WM_DROP_MENU = WM_APP + 2;
static const UINT  WM_FILE_DONE = WM_APP + 3;
static const UINT_PTR TIMER_ID = 1;
static const int   MAX_DROP_FILES = 20;
static const int   ZOOM_MIN_PCT = 50;
static const int   ZOOM_MAX_PCT = 200;
static const int   ZOOM_STEP_PCT = 5;

// "Eat a big bowl of rice" celebration (seconds). Five bites, then a happy
// hop while the empty bowl fades out. All art is drawn procedurally in GDI
// pixels, so the animation costs no extra image assets.
static const int   EAT_BITES = 5;
static const float EAT_FIRST_BITE = 1.02f;
static const float EAT_BITE_STEP = 0.60f;
static const float EAT_FINISH = 3.72f;
static const float EAT_FADE_START = 4.55f;
static const float EAT_FADE_LEN = 0.55f;
static const float EAT_TOTAL = 5.12f;

enum {
    CMD_PAT = 1001,
    CMD_HEART,
    CMD_STROLL,
    CMD_HOME,
    CMD_TOPMOST,
    CMD_ABOUT,
    CMD_FILE_OPEN,
    CMD_FILE_DELETE,
    CMD_FILE_CANCEL,
    CMD_ACT_STRETCH,
    CMD_ACT_SPIN,
    CMD_ACT_DANCE,
    CMD_ACT_DOZE,
    CMD_ACT_PEEK,
    CMD_ACT_HOP,
    CMD_ACT_SWAY,
    CMD_ACT_LOOK,
    CMD_AUTO_TOGGLE,
    CMD_ZOOM_OUT,
    CMD_ZOOM_IN,
    CMD_ZOOM_50,
    CMD_ZOOM_75,
    CMD_ZOOM_100,
    CMD_ZOOM_125,
    CMD_ZOOM_150,
    CMD_ZOOM_200,
    CMD_EXIT
};

enum ParticleType { P_STAR_GOLD = 0, P_HEART = 1, P_STAR_BLUE = 2, P_BUBBLE = 3, P_RICE = 4, P_NOTE = 5, P_ZZZ = 6 };
enum ActionKind { ACT_NONE = 0, ACT_STRETCH, ACT_SPIN, ACT_DANCE, ACT_DOZE, ACT_PEEK, ACT_HOP, ACT_SWAY, ACT_LOOK };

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
    L"咦，有文件给我吗～",
    L"这就帮你打开～",
    L"啊呜～一大碗米饭！",
    L"吃光啦！好满足～",
    L"文件夹太大啦，吃不下～",
    L"一次最多吃 20 个哦～",
    L"伸个懒腰～舒服！",
    L"转圈圈～看我转！",
    L"音乐响起来啦～跳舞！",
    L"呼…呼…打个盹～",
    L"躲猫猫开始啦～",
    L"找到你啦！",
    L"睡饱啦～精神满满！",
    L"蹦蹦跳跳，心情超好！",
    L"像海草一样摇呀摇～",
    L"左看看，右看看…",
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

static float     g_dpi = 1.0f;      // display scaling only (1.0 at 96 DPI)
static int       g_zoomPct = 100;   // user size preference, 50..200 (%)
static float     g_scale = 1.0f;    // g_dpi * g_zoomPct / 100
static int       g_wheelAccum = 0;
static int       g_winW = LOGICAL_W;
static int       g_winH = LOGICAL_H;
static int       g_winX = 0;
static int       g_winY = 0;

static ULONG_PTR g_gdipToken = 0;

static LARGE_INTEGER g_qfreq;
static LARGE_INTEGER g_qbase;
static double    g_lastTick = 0.0;

// Art (premultiplied BGRA, 0xAARRGGBB little-endian in memory).
static std::vector<uint32_t> g_pet, g_fx, g_bubbleImg, g_sleep;
static int g_petW = 0, g_petH = 0, g_sleepW = 0, g_sleepH = 0;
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

// Little performances ("表演时间"): stretch, spin, dance, nap, peek-a-boo.
// An action temporarily adds to the usual breathing pose in getPetXform().
struct ActionState {
    bool  active = false;
    int   kind = ACT_NONE;
    float t = 0.0f;
    float dur = 0.0f;
    unsigned stepMask = 0;
    bool  announce = true;   // auto actions only speak up sometimes
};
static ActionState g_act;
static bool  g_autoAct = true;
static float g_autoTimer = 11.0f;
static bool  g_autoTest = false;
static int   g_lastAutoKind = ACT_NONE;

// Natural idle layer, always layered on top of breathing (and on most
// actions): quick blinks and occasional slow looks to one side or the other.
// Together with the non-harmonic breathing/sway in getPetXform() this keeps
// her from freezing in one open-armed pose between shows.
static float g_blinkNext = 2.6f;
static float g_blinkT = -1.0f;
static float g_blinkDur = 0.16f;
static float g_glanceNext = 5.2f;
static float g_glanceT = -1.0f;
static float g_glanceDur = 1.8f;
static int   g_glanceDir = 1;

// File actions run on a short worker thread: ShellExecuteW / IFileOperation
// can block for seconds (SmartScreen, slow shell extensions, AppX startup) and
// must never freeze the pet's animation or message loop. The worker stores the
// result and posts WM_FILE_DONE; the UI thread shows the bubble / msgbox.
struct FileJobResult {
    bool remove = false;
    bool aborted = false;
    int  rc = 0;
    int  opened = 0;
    int  failed = 0;
};
static bool          g_fileJobActive = false;
static bool          g_fileJobRemove = false;
static FileJobResult g_fileResult;
static std::vector<std::wstring> g_fileJobFiles;
static volatile LONG g_fileDoneFlag = 0;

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

struct EatState {
    bool active = false;
    float t = 0.0f;
    bool celebrated = false;
    unsigned biteMask = 0;
};
static EatState g_eat;

// Files dropped onto the pet wait here until the user chooses open/delete.
static std::vector<std::wstring> g_pendingFiles;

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
    g_dpi = clampf((float)dpi / 96.0f, 1.0f, 2.0f);
}

static float petHeightLog() {
    if (g_petW <= 0) return PET_W_LOG * 0.785f;
    return PET_W_LOG * (float)g_petH / (float)g_petW;
}

// The user's preferred size is stored per Windows account (one DWORD).
// Display DPI stays multiplicative and is never written to the registry.
static int clampZoomPct(int pct) {
    if (pct < ZOOM_MIN_PCT) pct = ZOOM_MIN_PCT;
    if (pct > ZOOM_MAX_PCT) pct = ZOOM_MAX_PCT;
    pct = ((pct + ZOOM_STEP_PCT / 2) / ZOOM_STEP_PCT) * ZOOM_STEP_PCT;
    if (pct < ZOOM_MIN_PCT) pct = ZOOM_MIN_PCT;
    if (pct > ZOOM_MAX_PCT) pct = ZOOM_MAX_PCT;
    return pct;
}

static int loadZoomPct() {
    HKEY key = nullptr;
    int pct = 100;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\DaFeiYuPet", 0, KEY_READ, &key)
        == ERROR_SUCCESS) {
        DWORD value = 0, size = sizeof(value), type = 0;
        if (RegQueryValueExW(key, L"Zoom", nullptr, &type, (BYTE*)&value, &size)
                == ERROR_SUCCESS && type == REG_DWORD) {
            pct = (int)value;
        }
        RegCloseKey(key);
    }
    return clampZoomPct(pct);
}

static void saveZoomPct(int pct) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\DaFeiYuPet", 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS) return;
    DWORD value = (DWORD)pct;
    RegSetValueExW(key, L"Zoom", 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
    RegCloseKey(key);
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
static void destroyCanvas() {
    if (g_canvas.dc && g_canvas.old) {
        SelectObject(g_canvas.dc, g_canvas.old);
        g_canvas.old = nullptr;
    }
    if (g_canvas.bmp) {
        DeleteObject(g_canvas.bmp);
        g_canvas.bmp = nullptr;
    }
    if (g_canvas.dc) {
        DeleteDC(g_canvas.dc);
        g_canvas.dc = nullptr;
    }
    g_canvas.bits = nullptr;
}

static bool createCanvas() {
    g_winW = (int)lroundf((float)LOGICAL_W * g_scale);
    g_winH = (int)lroundf((float)LOGICAL_H * g_scale);
    if (g_winW < 1) g_winW = 1;
    if (g_winH < 1) g_winH = 1;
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
    if (!g_canvas.bmp || !bits) {
        destroyCanvas();
        return false;
    }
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

// Change the user-visible size at runtime. aroundCursor keeps the logical
// point under the pointer in place (Ctrl+wheel); otherwise the pet's feet stay
// anchored while the canvas grows or shrinks around them (menu presets).
static bool setZoomPct(int pct, bool aroundCursor, POINT cursorPt) {
    pct = clampZoomPct(pct);
    if (pct == g_zoomPct) return false;
    if (g_dragging || g_mouseDown) return false;
    g_wheelAccum = 0;
    int oldZoom = g_zoomPct;
    float oldScale = g_scale;
    float logicalX, logicalY;
    float screenX, screenY;
    if (aroundCursor) {
        logicalX = ((float)cursorPt.x - (float)g_winX) / oldScale;
        logicalY = ((float)cursorPt.y - (float)g_winY) / oldScale;
        screenX = (float)cursorPt.x;
        screenY = (float)cursorPt.y;
    } else {
        logicalX = 200.0f;
        logicalY = PET_Y_LOG + petHeightLog();
        screenX = (float)g_winX + logicalX * oldScale;
        screenY = (float)g_winY + logicalY * oldScale;
    }

    g_zoomPct = pct;
    g_scale = g_dpi * (float)g_zoomPct / 100.0f;
    int newW = (int)lroundf((float)LOGICAL_W * g_scale);
    int newH = (int)lroundf((float)LOGICAL_H * g_scale);
    if (newW < 1) newW = 1;
    if (newH < 1) newH = 1;
    int newX = (int)lroundf(screenX - logicalX * g_scale);
    int newY = (int)lroundf(screenY - logicalY * g_scale);
    POINT anchor = { (LONG)lroundf(screenX), (LONG)lroundf(screenY) };
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    HMONITOR hm = MonitorFromPoint(anchor, MONITOR_DEFAULTTONEAREST);
    if (hm && GetMonitorInfoW(hm, &mi)) {
        RECT wa = mi.rcWork;
        if (newX + newW > wa.right) newX = wa.right - newW;
        if (newY + newH > wa.bottom) newY = wa.bottom - newH;
        if (newX < wa.left) newX = wa.left;
        if (newY < wa.top) newY = wa.top;
    }

    destroyCanvas();
    if (!createCanvas()) {
        g_zoomPct = oldZoom;
        g_scale = oldScale;
        createCanvas(); // best effort: restore the previous canvas
        trace("zoom canvas alloc failed pct=%d", pct);
        return false;
    }
    if (g_hwnd) {
        SetWindowPos(g_hwnd, nullptr, newX, newY, g_winW, g_winH,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
    g_winX = newX;
    g_winY = newY;
    // Motion that used the old window geometry ends cleanly here.
    g_strolling = false;
    g_hopT = -1.0f;
    g_dragTilt = 0.0f;
    saveZoomPct(g_zoomPct);
    trace("zoom pct=%d scale=%.3f win=%dx%d at %d,%d",
          g_zoomPct, g_scale, g_winW, g_winH, g_winX, g_winY);
    return true;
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
                       float rot, float opacity, bool flipX = false) {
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
            if (flipX) u = 1.0f - u;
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
// Vector-style helpers for the "eat a big bowl of rice" celebration.
// All coordinates are logical pixels (the main canvas is physical pixels);
// edges are analytically antialiased so no extra image assets are needed.
// ---------------------------------------------------------------------------
static inline float hash01(uint32_t n) {
    n = (n ^ 61u) ^ (n >> 16);
    n *= 9u;
    n ^= n >> 4;
    n *= 0x27d4eb2du;
    n ^= n >> 15;
    return (float)(n & 0xFFFFFFu) / 16777215.0f;
}

static inline float eatEase(float q) {
    q = clampf(q, 0.0f, 1.0f);
    return q * q * (3.0f - 2.0f * q);
}

static inline void blendPixelCov(int x, int y, uint32_t rgb, float a) {
    if (a <= 0.0f || x < 0 || y < 0 || x >= g_winW || y >= g_winH) return;
    if (a > 1.0f) a = 1.0f;
    uint32_t ai = (uint32_t)(a * 255.0f + 0.5f);
    if (ai == 0) return;
    uint32_t r = (rgb >> 16) & 0xFFu, g = (rgb >> 8) & 0xFFu, b = rgb & 0xFFu;
    uint32_t src = ((b * ai) / 255u) | (((g * ai) / 255u) << 8)
                 | (((r * ai) / 255u) << 16) | (ai << 24);
    uint32_t* dst = &g_canvas.bits[(size_t)y * (size_t)g_winW + x];
    *dst = blendOver(*dst, src);
}

static void fillEllipseAA(float cx, float cy, float rx, float ry, uint32_t rgb, float alpha) {
    if (alpha <= 0.002f || rx <= 0.05f || ry <= 0.05f) return;
    const float pcx = cx * g_scale, pcy = cy * g_scale;
    const float prx = rx * g_scale, pry = ry * g_scale;
    const float rmin = fminf(prx, pry);
    int x0 = (int)floorf(pcx - prx - 1.0f), x1 = (int)ceilf(pcx + prx + 1.0f);
    int y0 = (int)floorf(pcy - pry - 1.0f), y1 = (int)ceilf(pcy + pry + 1.0f);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= g_winW) x1 = g_winW - 1;
    if (y1 >= g_winH) y1 = g_winH - 1;
    for (int y = y0; y <= y1; ++y) {
        float dy = ((float)y + 0.5f - pcy) / pry;
        float dy2 = dy * dy;
        for (int x = x0; x <= x1; ++x) {
            float dx = ((float)x + 0.5f - pcx) / prx;
            float d = sqrtf(dx * dx + dy2);
            float cov = clampf((1.0f - d) * rmin + 0.5f, 0.0f, 1.0f);
            if (cov > 0.0f) blendPixelCov(x, y, rgb, alpha * cov);
        }
    }
}

static inline void fillCircleAA(float cx, float cy, float r, uint32_t rgb, float alpha) {
    fillEllipseAA(cx, cy, r, r, rgb, alpha);
}

static void drawLineAA(float ax, float ay, float bx, float by, float width,
                       uint32_t rgb, float alpha) {
    if (alpha <= 0.002f || width <= 0.0f) return;
    const float x1 = ax * g_scale, y1 = ay * g_scale;
    const float x2 = bx * g_scale, y2 = by * g_scale;
    const float half = width * g_scale * 0.5f;
    int x0 = (int)floorf(fminf(x1, x2) - half - 1.0f);
    int x1i = (int)ceilf(fmaxf(x1, x2) + half + 1.0f);
    int y0 = (int)floorf(fminf(y1, y2) - half - 1.0f);
    int y1i = (int)ceilf(fmaxf(y1, y2) + half + 1.0f);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1i >= g_winW) x1i = g_winW - 1;
    if (y1i >= g_winH) y1i = g_winH - 1;
    if (x0 > x1i || y0 > y1i) return;
    const float vx = x2 - x1, vy = y2 - y1;
    const float len2 = vx * vx + vy * vy;
    for (int y = y0; y <= y1i; ++y) {
        float py = (float)y + 0.5f - y1;
        for (int x = x0; x <= x1i; ++x) {
            float px = (float)x + 0.5f - x1;
            float t = len2 > 1e-6f ? clampf((px * vx + py * vy) / len2, 0.0f, 1.0f) : 0.0f;
            float qx = px - vx * t, qy = py - vy * t;
            float dist = sqrtf(qx * qx + qy * qy);
            float cov = clampf(half + 0.5f - dist, 0.0f, 1.0f);
            if (cov > 0.0f) blendPixelCov(x, y, rgb, alpha * cov);
        }
    }
}

static void strokeArc(float cx, float cy, float rx, float ry, float a0, float a1,
                      float width, uint32_t rgb, float alpha) {
    if (alpha <= 0.002f || width <= 0.0f) return;
    int steps = (int)ceilf(fabsf(a1 - a0) * 24.0f);
    if (steps < 4) steps = 4;
    float px = cx + rx * cosf(a0), py = cy + ry * sinf(a0);
    for (int i = 1; i <= steps; ++i) {
        float a = a0 + (a1 - a0) * (float)i / (float)steps;
        float nx = cx + rx * cosf(a), ny = cy + ry * sinf(a);
        drawLineAA(px, py, nx, ny, width, rgb, alpha);
        px = nx; py = ny;
    }
}

static void drawBowlBody(float cx, float rimY, float rx, float ry, float alpha) {
    const float pcx = cx * g_scale, pcy = rimY * g_scale;
    const float prx = rx * g_scale, pry = ry * g_scale;
    const float rmin = fminf(prx, pry);
    int x0 = (int)floorf(pcx - prx - 2.0f), x1 = (int)ceilf(pcx + prx + 2.0f);
    int y0 = (int)floorf(pcy - 1.0f), y1 = (int)ceilf(pcy + pry + 2.0f);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= g_winW) x1 = g_winW - 1;
    if (y1 >= g_winH) y1 = g_winH - 1;
    for (int y = y0; y <= y1; ++y) {
        float yPix = (float)y + 0.5f;
        if (yPix < pcy - 0.6f) continue;
        float dy = (yPix - pcy) / pry;
        if (dy < -0.02f) continue;
        float dy2 = dy * dy;
        for (int x = x0; x <= x1; ++x) {
            float dx = ((float)x + 0.5f - pcx) / prx;
            float d = sqrtf(dx * dx + dy2);
            float cov = clampf((1.0f - d) * rmin + 0.5f, 0.0f, 1.0f);
            if (cov <= 0.0f) continue;
            float v = clampf(dy, 0.0f, 1.0f);
            // White porcelain with a soft blue-grey shade toward the bottom,
            // a warm highlight on the left and two cobalt bands.
            float shade = 1.0f - 0.10f * dx * dx - 0.15f * v * v;
            float hx = (dx + 0.42f) / 0.28f;
            float hy = (v - 0.32f) / 0.32f;
            float sh = shade + expf(-hx * hx - hy * hy) * 0.065f;
            float r = clampf(251.0f * sh, 0.0f, 255.0f);
            float g = clampf(253.0f * sh, 0.0f, 255.0f);
            float b = clampf(255.0f * sh, 0.0f, 255.0f);
            float bandA = (v > 0.70f && v < 0.785f) ? 0.88f : 0.0f;
            float bandB = (v > 0.85f && v < 0.89f) ? 0.80f : 0.0f;
            if (bandA > 0.0f) {
                r = lerpf(r, 90.0f, bandA); g = lerpf(g, 138.0f, bandA); b = lerpf(b, 203.0f, bandA);
            }
            if (bandB > 0.0f) {
                r = lerpf(r, 132.0f, bandB); g = lerpf(g, 171.0f, bandB); b = lerpf(b, 222.0f, bandB);
            }
            float edge = (d - 1.0f) * rmin;
            float outline = clampf(1.0f + edge / (2.4f * g_scale), 0.0f, 1.0f);
            if (outline > 0.0f) {
                r = lerpf(r, 60.0f, outline); g = lerpf(g, 94.0f, outline); b = lerpf(b, 148.0f, outline);
            }
            uint32_t rgb = ((uint32_t)(r + 0.5f) << 16) | ((uint32_t)(g + 0.5f) << 8)
                         | (uint32_t)(b + 0.5f);
            blendPixelCov(x, y, rgb, alpha * cov);
        }
    }
}

static void drawBowlWhale(float cx, float cy, float alpha) {
    if (alpha <= 0.002f) return;
    float a = alpha * 0.95f;
    // A tiny whale mascot painted on the porcelain: tail, body, belly, eye.
    drawLineAA(cx + 11.0f, cy, cx + 26.0f, cy - 9.0f, 4.6f, 0x3F6EAE, a);
    drawLineAA(cx + 11.0f, cy, cx + 26.0f, cy + 8.0f, 4.6f, 0x3F6EAE, a);
    fillEllipseAA(cx - 2.0f, cy, 17.0f, 8.8f, 0x3F6EAE, a);
    fillEllipseAA(cx - 4.5f, cy + 3.0f, 10.5f, 4.3f, 0xBCD8F4, a);
    fillCircleAA(cx - 9.2f, cy - 2.2f, 1.9f, 0xF8FBFF, a);
    fillCircleAA(cx - 8.9f, cy - 2.0f, 0.9f, 0x23497B, a);
    drawLineAA(cx - 14.0f, cy + 1.0f, cx - 11.0f, cy + 2.2f, 1.0f, 0x2D5A93, a * 0.9f);
}

static float eatRiceLevel(float t) {
    float level = 1.0f;
    for (int i = 0; i < EAT_BITES; ++i) {
        float tb = EAT_FIRST_BITE + (float)i * EAT_BITE_STEP;
        float a = tb - 0.14f, b = tb + 0.04f;
        float q = clampf((t - a) / (b - a), 0.0f, 1.0f);
        level -= 0.2f * (q * q * (3.0f - 2.0f * q));
    }
    return clampf(level, 0.0f, 1.0f);
}

static void drawRiceMound(float cx, float rimY, float level, float alpha) {
    if (level <= 0.02f) {
        // A few lonely grains left in the empty bowl.
        fillEllipseAA(cx - 12.0f, rimY - 1.5f, 4.2f, 2.2f, 0xD2DCE8, alpha);
        fillEllipseAA(cx - 13.0f, rimY - 2.2f, 3.2f, 1.6f, 0xFCF9EE, alpha);
        fillEllipseAA(cx + 8.0f, rimY - 0.5f, 3.6f, 1.8f, 0xD2DCE8, alpha);
        fillEllipseAA(cx + 7.0f, rimY - 1.2f, 2.7f, 1.3f, 0xFCF9EE, alpha);
        fillEllipseAA(cx - 2.0f, rimY + 2.0f, 3.0f, 1.5f, 0xE0E7EF, alpha);
        return;
    }
    float bs = clampf(level * 1.3f, 0.0f, 1.0f);
    float moundH = 38.0f * bs;
    float domeRX = 62.0f * (0.45f + 0.55f * bs);
    float domeRY = moundH * 0.64f + 3.0f;
    float domeCY = rimY - 2.0f - moundH * 0.42f;
    // A soft domed bed of rice, then many small fluffy grains on top. The
    // higher grains disappear first, so the mound visibly shrinks bite by bite.
    fillEllipseAA(cx, domeCY, domeRX + 1.8f, domeRY + 1.8f, 0xA9BED8, alpha * 0.94f);
    fillEllipseAA(cx, domeCY, domeRX, domeRY, 0xFCFAF3, alpha);
    fillEllipseAA(cx, domeCY + domeRY * 0.42f, domeRX * 0.78f, domeRY * 0.34f, 0xEDE8DB, alpha * 0.55f);
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 44; ++i) {
            uint32_t seed = (uint32_t)i * 11u + 3u;
            float u = hash01(seed + 1u) * 2.0f - 1.0f;
            float v = hash01(seed + 2u);
            float jitter = hash01(seed + 3u);
            float dx = u * domeRX * (0.90f - 0.24f * v);
            float dy = -4.0f - v * (moundH * 0.86f) - jitter * 2.4f;
            float r = 4.2f + hash01(seed + 4u) * 2.6f - v * 0.9f;
            float th = 0.07f + 0.86f * (v * 0.76f + hash01(seed + 5u) * 0.24f);
            if (level <= th) continue;
            float x = cx + dx, y = rimY + dy;
            if (pass == 0) {
                fillCircleAA(x, y, r + 1.15f, 0xAFC2DA, alpha * 0.90f);
            } else {
                fillCircleAA(x, y, r, 0xFDFBF4, alpha);
                fillCircleAA(x - r * 0.22f, y - r * 0.26f, r * 0.58f, 0xFFFFFF, alpha * 0.82f);
                if ((i & 3) == 0) {
                    fillEllipseAA(x + r * 0.15f, y + r * 0.30f, 1.5f, 0.9f, 0xE3DCCB, alpha * 0.8f);
                }
            }
        }
    }
}

static void drawSteam(float cx, float rimY, float t, float alpha) {
    for (int k = 0; k < 3; ++k) {
        float bx = cx + ((float)k - 1.0f) * 30.0f + 5.0f * sinf(t * 1.7f + (float)k * 1.9f);
        float ph = t * 2.6f + (float)k * 1.4f;
        float top = rimY - 77.0f - 6.0f * (float)k;
        float bot = rimY - 40.0f;
        for (int j = 0; j < 9; ++j) {
            float u = (float)j / 8.0f;
            float x = bx + sinf(u * 5.0f + ph) * 4.5f * (0.4f + u);
            float y = bot - (bot - top) * u;
            float a = alpha * 0.42f * sinf(PI_F * u);
            if (a <= 0.004f) continue;
            fillCircleAA(x, y, 5.5f - 2.5f * u, 0xFFFFFF, a);
            fillCircleAA(x + 1.2f, y - 1.0f, 2.0f, 0xFFFFFF, a * 0.8f);
        }
    }
}

static void drawChopsticks(float t, float rimY, float alpha) {
    float tipX = 250.0f, tipY = rimY - 10.0f;
    float dirX = 0.95f, dirY = -0.30f;
    float ball = 0.0f;
    bool inCycle = false;
    const float restX = 250.0f, restY = rimY - 10.0f;
    const float scoopX = 216.0f, scoopY = rimY - 9.0f;
    const float mouthX = 203.0f, mouthY = 212.0f;
    const float restDirX = 0.95f, restDirY = -0.30f;
    const float carryDirX = 0.965f, carryDirY = -0.26f;
    for (int i = 0; i < EAT_BITES; ++i) {
        float tb = EAT_FIRST_BITE + (float)i * EAT_BITE_STEP;
        float local = t - tb;
        if (local < -0.32f || local > 0.28f) continue;
        inCycle = true;
        if (local < -0.14f) {
            float q = eatEase((local + 0.32f) / 0.18f);
            tipX = lerpf(restX, scoopX, q);
            tipY = lerpf(restY, scoopY, q);
            dirX = restDirX; dirY = restDirY;
        } else if (local < -0.05f) {
            tipX = scoopX; tipY = scoopY;
            float q = eatEase((local + 0.14f) / 0.09f);
            dirX = lerpf(restDirX, carryDirX, q);
            dirY = lerpf(restDirY, carryDirY, q);
            ball = eatEase((local + 0.14f) / 0.06f);
        } else if (local < 0.05f) {
            float q = eatEase((local + 0.05f) / 0.10f);
            float om = 1.0f - q;
            tipX = om * om * scoopX + 2.0f * om * q * 252.0f + q * q * mouthX;
            tipY = om * om * scoopY + 2.0f * om * q * 240.0f + q * q * mouthY;
            dirX = carryDirX; dirY = carryDirY;
            ball = 1.0f;
        } else if (local < 0.12f) {
            tipX = mouthX; tipY = mouthY;
            dirX = carryDirX; dirY = carryDirY;
            ball = 1.0f - eatEase((local - 0.05f) / 0.07f);
        } else {
            float q = eatEase((local - 0.12f) / 0.16f);
            tipX = lerpf(mouthX, restX, q);
            tipY = lerpf(mouthY, restY, q) - 8.0f * sinf(PI_F * q);
            dirX = lerpf(carryDirX, restDirX, q);
            dirY = lerpf(carryDirY, restDirY, q);
        }
        break;
    }
    if (!inCycle) {
        tipX = restX; tipY = restY;
        dirX = restDirX; dirY = restDirY;
    }
    float drawAlpha = alpha * clampf((t - 0.45f) / 0.18f, 0.0f, 1.0f);
    if (drawAlpha <= 0.004f) return;
    float dl = sqrtf(dirX * dirX + dirY * dirY);
    if (dl < 1e-4f) return;
    dirX /= dl; dirY /= dl;
    float nx = -dirY, ny = dirX; // perpendicular: sticks converge at the tip
    float handleX = tipX + dirX * 122.0f;
    float handleY = tipY + dirY * 122.0f;
    for (int s = -1; s <= 1; s += 2) {
        float tx = tipX + nx * (float)s * 2.2f;
        float ty = tipY + ny * (float)s * 2.2f;
        float hx = handleX + nx * (float)s * 7.5f;
        float hy = handleY + ny * (float)s * 7.5f;
        drawLineAA(tx, ty, hx, hy, 5.8f, 0x4A2E1A, drawAlpha * 0.95f);
        drawLineAA(tx, ty, hx, hy, 3.8f, 0xB47C45, drawAlpha);
        float ax = lerpf(tx, hx, 0.28f) - nx * 0.8f, ay = lerpf(ty, hy, 0.28f) - ny * 0.8f;
        float bx2 = lerpf(tx, hx, 0.94f) - nx * 0.8f, by2 = lerpf(ty, hy, 0.94f) - ny * 0.8f;
        drawLineAA(ax, ay, bx2, by2, 1.15f, 0xE7BC83, drawAlpha * 0.8f);
    }
    if (ball > 0.01f) {
        float rr = 6.8f * (0.6f + 0.4f * ball);
        fillCircleAA(tipX, tipY, rr + 1.3f, 0xAFC2DA, drawAlpha * 0.9f);
        fillCircleAA(tipX, tipY - 0.4f, rr, 0xFCFAF3, drawAlpha);
        fillCircleAA(tipX - 2.4f, tipY - 1.6f, rr * 0.62f, 0xFFFFFF, drawAlpha * 0.85f);
    }
}

static void drawEatingScene() {
    if (!g_eat.active) return;
    float t = g_eat.t;
    float intro = eatEase(t / 0.55f);
    float outro = eatEase((t - EAT_FADE_START) / EAT_FADE_LEN);
    float bowlDy = (1.0f - intro) * 64.0f + outro * 38.0f;
    float alpha = clampf(t / 0.22f, 0.0f, 1.0f) * (1.0f - outro * 0.95f);
    if (alpha <= 0.004f) return;
    const float cx = 200.0f;
    const float rimY = 294.0f + bowlDy;
    const float rimRX = 92.0f, rimRY = 17.0f, bodyRX = 90.0f, bodyRY = 61.0f;

    // Pedestal foot, then the bowl wall with its little whale mascot.
    fillEllipseAA(cx, rimY + bodyRY + 3.0f, 32.0f, 8.0f, 0x426296, alpha * 0.95f);
    fillEllipseAA(cx, rimY + bodyRY + 2.0f, 29.5f, 6.2f, 0xEAF1F9, alpha);
    fillEllipseAA(cx, rimY + bodyRY + 4.4f, 25.0f, 3.6f, 0xC9D8EA, alpha * 0.9f);
    drawBowlBody(cx, rimY, bodyRX, bodyRY, alpha);
    drawBowlWhale(cx, rimY + 28.5f, alpha);

    // Opening and shadowed interior.
    fillEllipseAA(cx, rimY, rimRX, rimRY, 0x426296, alpha * 0.96f);
    fillEllipseAA(cx, rimY, rimRX - 2.3f, rimRY - 1.9f, 0xFAFCFF, alpha);
    fillEllipseAA(cx, rimY, rimRX - 6.6f, rimRY - 4.6f, 0xDCE6F2, alpha);

    float level = eatRiceLevel(t);
    drawRiceMound(cx, rimY, level, alpha);

    // Front lip sits in front of the rice.
    strokeArc(cx, rimY, rimRX - 2.3f, rimRY - 1.9f, 0.03f, PI_F - 0.03f,
              6.2f, 0xFAFCFF, alpha);
    strokeArc(cx, rimY, rimRX, rimRY, 0.015f, PI_F - 0.015f,
              2.2f, 0x426296, alpha * 0.95f);
    strokeArc(cx, rimY, rimRX - 5.2f, rimRY - 4.0f, 0.05f, PI_F - 0.05f,
              1.6f, 0x8AA7CE, alpha * 0.62f);

    drawSteam(cx, rimY, t, alpha * clampf(0.25f + level * 0.75f, 0.25f, 1.0f));
    drawChopsticks(t, rimY, alpha);
}

// ---------------------------------------------------------------------------
// Scene state helpers
// ---------------------------------------------------------------------------
struct PetXform {
    float cx, cy;   // physical pixel center
    float sx, sy;   // source-pixel -> destination-pixel scale
    float rot;
    bool  flipX;    // horizontal mirror (used during the spin)
};

static PetXform getPetXform() {
    float t = (float)g_time;
    // Non-harmonic breathing: a ~3.8s primary wave plus slower/faster
    // secondary waves, so the rhythm never repeats exactly on a beat.
    float w = 2.0f * PI_F / 3.8f;
    float b1 = sinf(t * w);
    float b2 = sinf(t * w * 0.47f + 1.1f);
    float breath = 0.70f * b1 + 0.22f * b2 + 0.08f * sinf(t * w * 2.05f + 0.4f);
    float sy = 1.0f + 0.015f * breath;
    float sx = 1.0f - 0.009f * breath;
    // Slow weight shift: two incommensurate waves produce a gentle ~9s sway.
    float lean = 0.62f * sinf(t * 2.0f * PI_F / 8.7f + 0.4f)
               + 0.38f * sinf(t * 2.0f * PI_F / 5.3f + 1.7f);
    float rot = 0.023f * lean + 0.004f * sinf(t * 1.3f + 0.2f);
    float dy = -3.2f * breath;
    float dx = 2.6f * lean;
    bool flipX = false;

    // An occasional curious glance to the left or right: a little lean and
    // shift, with a slight horizontal squash to fake turning the head.
    if (g_glanceT >= 0.0f && !g_dragging) {
        float gp = clampf(g_glanceT / g_glanceDur, 0.0f, 1.0f);
        float gi = eatEase(clampf(gp / 0.22f, 0.0f, 1.0f));
        float go = eatEase(clampf((1.0f - gp) / 0.26f, 0.0f, 1.0f));
        float ge = fminf(gi, go);
        float gd = (float)g_glanceDir;
        dx += 7.0f * ge * gd;
        rot += 0.062f * ge * gd;
        dy -= 1.6f * ge;
        sx *= 1.0f - 0.028f * ge;
    }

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
    if (g_act.active) {
        float at = g_act.t;
        float dur = g_act.dur > 0.0f ? g_act.dur : 1.0f;
        float p = clampf(at / dur, 0.0f, 1.0f);
        switch (g_act.kind) {
            case ACT_STRETCH: {
                // A slow overall stretch: taller, slightly narrower, lifted.
                float env = sinf(PI_F * p);
                sy *= 1.0f + 0.080f * env;
                sx *= 1.0f - 0.035f * env;
                dy -= 12.0f * env;
                rot += 0.026f * sinf(4.0f * PI_F * p) * env;
                break;
            }
            case ACT_SPIN: {
                // Fake a 3D turn: squash horizontally through zero and mirror
                // the sprite on the back half of the rotation.
                float wav = cosf(2.0f * PI_F * p);
                sx *= fmaxf(fabsf(wav), 0.055f) * (1.0f + 0.03f * sinf(PI_F * p));
                flipX = (wav < 0.0f);
                dy -= 14.0f * sinf(PI_F * p);
                rot += 0.055f * sinf(2.0f * PI_F * p);
                break;
            }
            case ACT_DANCE: {
                // Two full left-right wiggles with bouncy squash and tilt.
                float ph = p * 4.0f * PI_F;
                float sw = sinf(ph);
                dx += 11.0f * sw;
                dy -= 7.0f * fabsf(sw) + 2.0f;
                rot += 0.085f * sw;
                sx *= 1.0f + 0.022f * cosf(2.0f * ph);
                sy *= 1.0f - 0.022f * cosf(2.0f * ph);
                break;
            }
            case ACT_DOZE: {
                // Sink down a little, squash, lean, and sway while asleep.
                float inK = eatEase(at / 0.9f);
                float outK = eatEase((dur - at) / 0.7f);
                float sit = fminf(inK, outK);
                sy *= 1.0f - 0.085f * sit;
                sx *= 1.0f + 0.035f * sit;
                dy += 8.0f * sit;
                rot += (-0.040f + 0.018f * sinf(at * 1.7f)) * sit;
                break;
            }
            case ACT_PEEK: {
                // Duck fully below the bottom edge, then pop back up with a
                // little overshoot and a hop.
                const float duck = 330.0f; // far enough below the canvas to vanish
                if (at < 0.72f) {
                    float q = eatEase(at / 0.72f);
                    dy += duck * q;
                    sx *= 1.0f - 0.035f * q;
                    rot += 0.028f * sinf(at * 14.0f) * q;
                } else if (at < 1.85f) {
                    dy += duck;
                } else {
                    float q = clampf((at - 1.85f) / 0.42f, 0.0f, 1.0f);
                    float qm = q - 1.0f;
                    float back = 1.0f + 2.70158f * qm * qm * qm + 1.70158f * qm * qm;
                    dy += fmaxf(duck * (1.0f - back), -15.0f);
                    float settle = clampf((at - 2.27f) / 0.73f, 0.0f, 1.0f);
                    dy -= 5.0f * sinf(PI_F * settle) * (1.0f - settle);
                }
                break;
            }
            case ACT_HOP: {
                // Two springy little hops: squash on landing, stretch in the
                // air, with a small star burst at the top of each one.
                for (int h = 0; h < 2; ++h) {
                    float s = (h == 0) ? 0.0f : 0.92f;
                    float d = (h == 0) ? 0.80f : 0.70f;
                    float amp = (h == 0) ? 22.0f : 16.0f;
                    if (at >= s && at <= s + d) {
                        float q = (at - s) / d;
                        float env = sinf(PI_F * q);
                        dy -= amp * env;
                        sy *= 1.0f + 0.060f * env;
                        sx *= 1.0f - 0.032f * env;
                        rot += (h == 0 ? 1.0f : -1.0f) * 0.035f * sinf(2.0f * PI_F * q);
                    }
                    float land = (h == 0) ? 0.80f : 1.62f;
                    if (at >= land && at < land + 0.22f) {
                        float q = (at - land) / 0.22f;
                        float sq = sinf(PI_F * q);
                        sy *= 1.0f - 0.055f * sq;
                        sx *= 1.0f + 0.030f * sq;
                    }
                }
                break;
            }
            case ACT_SWAY: {
                // Slow, wide side-to-side sway, like a little seaweed in the
                // current; softer and lower than the bouncy dance.
                float swPh = p * 4.0f * PI_F;
                float sw = sinf(swPh);
                dx += 9.5f * sw;
                rot += 0.068f * sw;
                dy -= 2.6f * fabsf(sw) + 1.0f;
                sy *= 1.0f + 0.014f * cosf(2.0f * swPh);
                sx *= 1.0f - 0.010f * cosf(2.0f * swPh);
                break;
            }
            case ACT_LOOK: {
                // Lean and peek left, hold, then lean and peek right.
                float lIn = eatEase(clampf((p - 0.08f) / 0.13f, 0.0f, 1.0f));
                float lOut = eatEase(clampf((p - 0.36f) / 0.14f, 0.0f, 1.0f));
                float rIn = eatEase(clampf((p - 0.54f) / 0.13f, 0.0f, 1.0f));
                float rOut = eatEase(clampf((p - 0.82f) / 0.14f, 0.0f, 1.0f));
                float lk = rIn * (1.0f - rOut) - lIn * (1.0f - lOut);
                dx += 9.0f * lk;
                rot += 0.070f * lk;
                sx *= 1.0f - 0.030f * fabsf(lk);
                dy -= 1.3f * fabsf(lk);
                break;
            }
            default: break;
        }
    }
    if (g_hopT >= 0.0f) {
        float p = clampf(g_hopT / g_hopDur, 0.0f, 1.0f);
        dy += -g_hopAmp * sinf(PI_F * p);
        float st = 0.045f * sinf(2.0f * PI_F * p);
        sy *= 1.0f + st;
        sx *= 1.0f - 0.55f * st;
        rot += 0.028f * sinf(2.0f * PI_F * p);
    }
    if (g_eat.active) {
        float et = g_eat.t;
        float w = 1.0f - clampf((et - EAT_FINISH) / 0.55f, 0.0f, 1.0f);
        float chew = sinf(et * 2.0f * PI_F * 2.4f);
        // Happy munching squash-and-stretch plus a little nod for every bite.
        sy *= 1.0f + 0.018f * chew * w;
        sx *= 1.0f - 0.009f * chew * w;
        dy += 1.8f * chew * w + 1.4f * w;
        rot += 0.020f * sinf(et * 2.0f * PI_F * 1.15f) * w;
        for (int i = 0; i < EAT_BITES; ++i) {
            float d = et - (EAT_FIRST_BITE + (float)i * EAT_BITE_STEP + 0.10f);
            if (d > 0.0f && d < 0.26f) dy -= 5.0f * sinf(PI_F * d / 0.26f);
        }
    }

    float ph = petHeightLog();
    float petW = PET_W_LOG * g_scale;
    float baseScale = petW / (float)g_petW;
    PetXform x;
    x.cx = (PET_X_LOG + PET_W_LOG * 0.5f) * g_scale;
    x.cx += dx * g_scale;
    x.cy = (PET_Y_LOG + ph * 0.5f) * g_scale + dy * g_scale;
    x.sx = baseScale * sx;
    x.sy = baseScale * sy;
    x.rot = rot;
    x.flipX = flipX;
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

static void spawnRiceCrumbs() {
    // A few grains pop out at the mouth for every bite.
    for (int i = 0; i < 7; ++i) {
        float x = 202.0f + rnd(-10.0f, 10.0f);
        float y = 211.0f + rnd(-4.0f, 5.0f);
        addParticle(P_RICE, x, y, rnd(-38.0f, 34.0f), rnd(-24.0f, 6.0f),
                    rnd(0.45f, 0.8f), rnd(3.0f, 4.6f), rnd(0.0f, PI_F),
                    rnd(-5.0f, 5.0f), 150.0f);
    }
}

static void spawnDanceNotes() {
    for (int i = 0; i < 2; ++i) {
        float side = (i == 0) ? -1.0f : 1.0f;
        addParticle(P_NOTE, 200.0f + side * rnd(62.0f, 88.0f), 150.0f + rnd(-12.0f, 8.0f),
                    side * rnd(6.0f, 18.0f), rnd(-40.0f, -28.0f),
                    rnd(1.35f, 1.7f), rnd(19.0f, 25.0f),
                    rnd(-0.32f, 0.32f), side * rnd(0.3f, 0.8f), -5.0f);
    }
}

static void spawnZzz() {
    addParticle(P_ZZZ, 263.0f + rnd(-8.0f, 8.0f), 158.0f + rnd(-8.0f, 6.0f),
                rnd(9.0f, 17.0f), rnd(-25.0f, -17.0f),
                rnd(1.7f, 2.15f), rnd(15.0f, 21.0f),
                rnd(-0.18f, 0.18f), rnd(0.2f, 0.5f), -4.0f);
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

static void cancelAction() {
    g_act.active = false;
    g_act.kind = ACT_NONE;
    g_act.t = 0.0f;
    g_act.stepMask = 0;
    g_act.announce = true;
    // Any deliberate interaction stops a pending side glance too.
    g_glanceT = -1.0f;
    g_glanceNext = rnd(4.5f, 9.0f);
}

static void startAction(int kind, bool announce = true) {
    if (kind <= ACT_NONE || kind > ACT_LOOK) return;
    if (g_dragging || g_eat.active) return;
    g_strolling = false;
    g_mouseDown = false;
    g_hopT = -1.0f;
    g_velX = 0.0f;
    g_partCount = 0;
    g_glanceT = -1.0f;
    g_glanceNext = rnd(4.5f, 9.0f);
    g_act.active = true;
    g_act.kind = kind;
    g_act.t = 0.0f;
    g_act.stepMask = 0;
    g_act.announce = announce;
    switch (kind) {
        case ACT_STRETCH: g_act.dur = 2.60f; if (announce) showBubble(19); break;
        case ACT_SPIN:    g_act.dur = 1.45f; if (announce) showBubble(20); break;
        case ACT_DANCE:   g_act.dur = 3.60f; if (announce) showBubble(21); break;
        case ACT_DOZE:    g_act.dur = 6.20f; if (announce) showBubble(22); break;
        case ACT_PEEK:    g_act.dur = 3.05f; if (announce) showBubble(23); break;
        case ACT_HOP:     g_act.dur = 2.05f; if (announce) showBubble(26); break;
        case ACT_SWAY:    g_act.dur = 3.70f; if (announce) showBubble(27); break;
        case ACT_LOOK:    g_act.dur = 2.85f; if (announce) showBubble(28); break;
        default: break;
    }
    g_autoTimer = g_autoTest ? 0.3f : rnd(16.0f, 30.0f);
    trace("action kind=%d announce=%d", kind, (int)announce);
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
    cancelAction();
    g_blinkNext = 2.2f;
    g_blinkT = -1.0f;
    g_blinkDur = 0.16f;
    g_glanceNext = 5.0f;
    g_glanceT = -1.0f;
    g_glanceDur = 1.8f;
    g_glanceDir = 1;
    g_lastAutoKind = ACT_NONE;
    g_autoTimer = g_autoTest ? 1.2f : 11.0f;
    g_eat.active = false;
    g_eat.t = 0.0f;
    g_eat.celebrated = false;
    g_eat.biteMask = 0;
    freeBubbleImage();
}

// Weighted pool for automatic shows: curious looks, gentle swaying and little
// hops are the bread and butter; naps are rare. Never repeat the same show
// twice in a row.
static int pickAutoAction() {
    static const struct { int kind; int weight; } table[] = {
        { ACT_LOOK, 18 }, { ACT_SWAY, 18 }, { ACT_HOP, 15 }, { ACT_DANCE, 13 },
        { ACT_STRETCH, 10 }, { ACT_PEEK, 9 }, { ACT_SPIN, 9 }, { ACT_DOZE, 6 },
    };
    const int n = (int)(sizeof(table) / sizeof(table[0]));
    int total = 0;
    for (int i = 0; i < n; ++i) {
        if (table[i].kind != g_lastAutoKind) total += table[i].weight;
    }
    if (total <= 0) return ACT_SWAY;
    int roll = (int)(rngNext() % (uint32_t)total);
    for (int i = 0; i < n; ++i) {
        if (table[i].kind == g_lastAutoKind) continue;
        roll -= table[i].weight;
        if (roll < 0) return table[i].kind;
    }
    return ACT_SWAY;
}

static void updateScene(float dt) {
    g_time += dt;
    // Natural idle timers: blinks and glances only fire while she is calm, and
    // are cancelled as soon as an action, drag, stroll or meal starts.
    bool calm = !g_dragging && !g_mouseDown && !g_strolling && !g_eat.active && !g_act.active;
    if (calm) {
        if (g_blinkT < 0.0f) {
            g_blinkNext -= dt;
            if (g_blinkNext <= 0.0f) {
                g_blinkT = 0.0f;
                g_blinkDur = 0.16f + 0.03f * (float)(rngNext() % 100u) / 100.0f;
                g_blinkNext = rnd(2.4f, 6.2f);
            }
        }
        if (g_glanceT < 0.0f) {
            g_glanceNext -= dt;
            if (g_glanceNext <= 0.0f) {
                g_glanceT = 0.0f;
                g_glanceDur = rnd(1.6f, 2.1f);
                int dir = (rngNext() & 1u) ? 1 : -1;
                if (dir == g_glanceDir) dir = -dir;
                g_glanceDir = dir;
                g_glanceNext = rnd(5.5f, 10.5f);
            }
        }
    }
    if (g_blinkT >= 0.0f) {
        g_blinkT += dt;
        if (g_blinkT >= g_blinkDur) {
            g_blinkT = -1.0f;
            // One blink in six or so is followed by a quick second blink.
            if (g_blinkNext > 0.25f && (rngNext() % 100u) < 18u) g_blinkNext = 0.24f;
        }
    }
    if (g_glanceT >= 0.0f) {
        g_glanceT += dt;
        if (g_glanceT >= g_glanceDur) g_glanceT = -1.0f;
    }
    if (g_eat.active) {
        g_eat.t += dt;
        for (int i = 0; i < EAT_BITES; ++i) {
            float biteAt = EAT_FIRST_BITE + (float)i * EAT_BITE_STEP + 0.06f;
            if (!(g_eat.biteMask & (1u << i)) && g_eat.t >= biteAt) {
                g_eat.biteMask |= (1u << i);
                spawnRiceCrumbs();
            }
        }
        if (!g_eat.celebrated && g_eat.t >= EAT_FINISH) {
            g_eat.celebrated = true;
            startHop(24.0f, 0.66f);
            spawnBurst(4);
            showBubble(16);
        }
        if (g_eat.t >= EAT_TOTAL) g_eat.active = false;
    }
    if (g_act.active) {
        g_act.t += dt;
        float at = g_act.t;
        unsigned& m = g_act.stepMask;
        switch (g_act.kind) {
            case ACT_STRETCH:
                if (!(m & 1u) && at >= 0.85f) { m |= 1u; spawnBurst(3); }
                break;
            case ACT_SPIN:
                if (!(m & 1u) && at >= 0.68f) { m |= 1u; spawnBurst(3); }
                break;
            case ACT_DANCE:
                for (int i = 0; i < 4; ++i) {
                    if (!(m & (1u << i)) && at >= 0.28f + 0.78f * (float)i) {
                        m |= 1u << i;
                        spawnDanceNotes();
                    }
                }
                break;
            case ACT_DOZE:
                for (int i = 0; i < 6; ++i) {
                    if (!(m & (1u << i)) && at >= 0.75f + 0.72f * (float)i) {
                        m |= 1u << i;
                        spawnZzz();
                    }
                }
                if (!(m & (1u << 8)) && at >= g_act.dur - 0.62f) {
                    m |= 1u << 8;
                    if (g_act.announce) showBubble(25);
                    startHop(8.0f, 0.40f);
                }
                break;
            case ACT_PEEK:
                if (!(m & 1u) && at >= 0.42f) {
                    m |= 1u;
                    g_bubble.active = false;
                    g_bubble.idx = -1;
                    freeBubbleImage();
                }
                if (!(m & 2u) && at >= 1.88f) {
                    m |= 2u;
                    spawnBurst(2);
                    startHop(10.0f, 0.40f);
                    if (g_act.announce) showBubble(24);
                }
                break;
            case ACT_HOP:
                if (!(m & 1u) && at >= 0.34f) { m |= 1u; spawnBurst(3); }
                if (!(m & 2u) && at >= 1.26f) { m |= 2u; spawnBurst(3); }
                break;
            case ACT_SWAY:
                for (int i = 0; i < 4; ++i) {
                    if (!(m & (1u << i)) && at >= 0.35f + 0.86f * (float)i) {
                        m |= 1u << i;
                        spawnDanceNotes();
                    }
                }
                break;
            case ACT_LOOK:
                if (!(m & 1u) && at >= 0.80f) { m |= 1u; spawnBurst(3); }
                if (!(m & 2u) && at >= 2.02f) { m |= 2u; spawnBurst(3); }
                break;
            default: break;
        }
        if (g_act.t >= g_act.dur) {
            g_act.active = false;
            g_act.kind = ACT_NONE;
        }
    }
    if (g_autoAct) {
        bool free = !g_act.active && !g_eat.active && !g_dragging && !g_mouseDown &&
                    !g_strolling && g_partCount == 0 && (!g_bubble.active || g_autoTest);
        if (free) {
            g_autoTimer -= dt;
            if (g_autoTimer <= 0.0f) {
                int pick = pickAutoAction();
                bool announce = g_autoTest || ((rngNext() % 100u) < 45u);
                trace("auto action kind=%d announce=%d", pick, (int)announce);
                g_lastAutoKind = pick;
                startAction(pick, announce);
                g_autoTimer = g_autoTest ? 0.3f : rnd(16.0f, 30.0f);
            }
        }
    } else {
        g_autoTimer = 11.0f;
    }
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
    drawSprite(g_pet, g_petW, 0, 0, g_petW, g_petH, xf.cx, xf.cy, xf.sx, xf.sy, xf.rot, 1.0f, xf.flipX);
    if (g_sleep.empty()) return;
    // Closed-eye overlay for naps and for natural quick blinks. The overlay is
    // the 160x80 crop whose centre (260,176) sits at (4,-25) source pixels
    // from the pet's centre.
    float close = 0.0f;
    if (g_act.active && g_act.kind == ACT_DOZE) {
        float fadeIn = clampf((g_act.t - 0.32f) / 0.42f, 0.0f, 1.0f);
        float fadeOut = clampf((g_act.dur - 0.55f - g_act.t) / 0.42f, 0.0f, 1.0f);
        close = fadeIn * fadeOut;
    } else if (g_blinkT >= 0.0f && g_blinkDur > 0.0f) {
        float bp = clampf(g_blinkT / g_blinkDur, 0.0f, 1.0f);
        if (bp < 0.36f) close = bp / 0.36f;
        else if (bp < 0.56f) close = 1.0f;
        else close = 1.0f - (bp - 0.56f) / 0.44f;
    }
    if (close > 0.01f) {
        float ox = 260.0f - 0.5f * (float)g_petW;
        float oy = 176.0f - 0.5f * (float)g_petH;
        float cs = cosf(xf.rot), sn = sinf(xf.rot);
        float rx = ox * xf.sx * cs - oy * xf.sy * sn;
        float ry = ox * xf.sx * sn + oy * xf.sy * cs;
        drawSprite(g_sleep, g_sleepW, 0, 0, g_sleepW, g_sleepH,
                   xf.cx + rx, xf.cy + ry, xf.sx, xf.sy, xf.rot, close);
    }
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
        if (p.type == P_RICE) {
            float len = p.size * 1.55f;
            float x2 = p.x + cosf(p.rot) * len;
            float y2 = p.y + sinf(p.rot) * len;
            drawLineAA(p.x, p.y, x2, y2, p.size * 0.78f, 0xAFC2D9, op * 0.9f);
            drawLineAA(p.x, p.y, x2, y2, p.size * 0.48f, 0xFCF9EE, op);
            continue;
        }
        if (p.type == P_ZZZ) {
            // Floating "Z z z" above the sleeper. Pull the glyph size up a
            // little as it drifts away.
            float sz = p.size * (0.82f + 0.24f * clampf(p.age / p.life, 0.0f, 1.0f));
            float rot = p.rot * 0.3f;
            float cs = cosf(rot), sn = sinf(rot);
            float px[4] = { -0.46f, 0.46f, -0.46f, 0.46f };
            float py[4] = { -0.50f, -0.50f, 0.50f, 0.50f };
            float wx[4], wy[4];
            for (int k = 0; k < 4; ++k) {
                float lx = px[k] * sz, ly = py[k] * sz;
                wx[k] = p.x + lx * cs - ly * sn;
                wy[k] = p.y + lx * sn + ly * cs;
            }
            for (int k = 0; k < 3; ++k) {
                drawLineAA(wx[k], wy[k], wx[k + 1], wy[k + 1], sz * 0.30f, 0xA9BCF0, op * 0.72f);
            }
            for (int k = 0; k < 3; ++k) {
                drawLineAA(wx[k], wy[k], wx[k + 1], wy[k + 1], sz * 0.17f, 0x4D63B8, op);
            }
            continue;
        }
        if (p.type == P_NOTE) {
            // A little eighth note, indigo or pink, with a creamy glow.
            float sz = p.size;
            float rot = p.rot * 0.35f;
            float cs = cosf(rot), sn = sinf(rot);
            auto tx = [&](float lx, float ly) { return p.x + lx * sz * cs - ly * sz * sn; };
            auto ty = [&](float lx, float ly) { return p.y + lx * sz * sn + ly * sz * cs; };
            bool pink = (p.phase > 3.05f);
            uint32_t dark = pink ? 0xB84672u : 0x4259B8u;
            uint32_t light = pink ? 0xF28DB2u : 0x728FE6u;
            fillCircleAA(p.x, p.y, sz * 0.55f, 0xFFF1C6, op * 0.28f);
            // Stem
            drawLineAA(tx(0.28f, 0.20f), ty(0.28f, 0.20f), tx(0.28f, -0.55f), ty(0.28f, -0.55f),
                       sz * 0.13f, dark, op);
            // Flag
            drawLineAA(tx(0.28f, -0.55f), ty(0.28f, -0.55f), tx(0.55f, -0.38f), ty(0.55f, -0.38f),
                       sz * 0.12f, dark, op);
            drawLineAA(tx(0.55f, -0.38f), ty(0.55f, -0.38f), tx(0.50f, -0.17f), ty(0.50f, -0.17f),
                       sz * 0.11f, dark, op);
            // Note head (tilted ellipse approximated by two overlapping discs)
            drawLineAA(tx(-0.12f, 0.31f), ty(-0.12f, 0.31f), tx(0.20f, 0.31f), ty(0.20f, 0.31f),
                       sz * 0.40f, dark, op);
            drawLineAA(tx(-0.10f, 0.30f), ty(-0.10f, 0.30f), tx(0.18f, 0.30f), ty(0.18f, 0.30f),
                       sz * 0.23f, light, op);
            continue;
        }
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
    drawEatingScene();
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
    if (g_dragging || g_eat.active) return;
    cancelAction();
    g_autoTimer = 11.0f;
    startHop(26.0f, 0.62f);
    spawnBurst(1);
    showBubble(pickClickPhrase());
}

static void triggerHeart() {
    if (g_dragging || g_eat.active) return;
    cancelAction();
    g_autoTimer = 11.0f;
    startHop(22.0f, 0.62f);
    spawnBurst(4);
    showBubble(12);
}

static void startStroll() {
    if (g_dragging || g_eat.active) return;
    cancelAction();
    g_autoTimer = 11.0f;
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
    cancelAction();
    g_autoTimer = 11.0f;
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
        L"大肥鱼桌宠  1.2.0\n\n"
        L"桌面形象：根据你提供的「大肥鱼」Q版贴图抠绘，已去掉底部「鱼爱世人」字样并柔化裙摆收边。\n\n"
        L"形象考据：这是社区二创的 DeepSeek 鲸鱼娘 Q 版同人图，不是官方立绘；网上没有这张贴纸的公开原始模型。\n\n"
        L"相关真实建模资料：同角色存在多套 Live2D 模型 —— DS鼠控版 c_0120（形象原作：上善无形；女仆二创：ZipZipPipe；Live2D：B站 @氵六青；实测 247 个参数、28 个参数组、100 个部件、22 组物理、44 个表情、8 组动作）、YJackie-Li 的 DeepSeek-chan、hzbill 的「大肥鱼」等。详见 docs 文件夹里的《模型调研.md》。本程序不内置任何 Live2D 运行时与模型。\n\n"
        L"新玩法：把文件拖到她身上，可以选「打开文件」或「删除文件（移到回收站）」；删除成功后大肥鱼会吃一大碗米饭作为回礼。\n\n"
        L"表演时间：她会自己伸懒腰、转圈圈、跳舞、打盹（闭眼）、躲猫猫、蹦蹦跳、摇呀摇和东张西望；平时也会轻轻呼吸、眨眼、歪头张望。右键「表演时间」可以点播或关闭自动表演。\n\n"
        L"大小：右键「大小」选 50%–200% 预设，或把鼠标停在桌宠上按住 Ctrl 滚滚轮微调；大小会自动记住。\n\n"
        L"文件操作在后台线程执行，不会卡住动画。\n\n"
        L"实现：纯原生 Win32 C++（GDI+ 仅用于解码内嵌 PNG），无网络、无后台服务、无安装；只用 Windows 自带组件。\n\n"
        L"仅供个人非商业使用；插画与角色版权归原作者所有。";
    MessageBoxW(g_hwnd, text, L"关于 大肥鱼桌宠", MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
}

static void quitApp() {
    g_quitting = true;
    if (g_hwnd) DestroyWindow(g_hwnd);
}

static std::wstring fileBaseName(const std::wstring& path) {
    size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

static std::wstring menuSafe(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size() + 4);
    for (wchar_t c : s) {
        if (c == L'&') out += L"&&";
        else out.push_back(c);
    }
    return out;
}

static void startEating() {
    cancelAction();
    g_autoTimer = 11.0f;
    g_strolling = false;
    g_mouseDown = false;
    g_dragging = false;
    g_hopT = -1.0f;
    g_velX = 0.0f;
    g_partCount = 0;
    g_eat.active = true;
    g_eat.t = 0.0f;
    g_eat.celebrated = false;
    g_eat.biteMask = 0;
    showBubble(15);
    trace("eat start");
}

static DWORD WINAPI fileWorker(LPVOID) {
    // IFileOperation needs an initialized apartment on this worker thread.
    // FOFX_RECYCLEONDELETE explicitly asks for the Recycle Bin instead of a
    // permanent delete. The pet must also run at Medium integrity: Windows
    // silently falls back to a permanent delete when a Low-integrity process
    // (for example an exe copied inside a sandboxed workspace folder) tries
    // to recycle.
    HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    trace("file worker coinit=0x%08lx", (unsigned long)coHr);
    FileJobResult r;
    r.remove = g_fileJobRemove;
    if (r.remove) {
        IFileOperation* pfo = nullptr;
        HRESULT hr = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL,
                                      IID_IFileOperation, (void**)&pfo);
        if (SUCCEEDED(hr) && pfo) {
            hr = pfo->SetOperationFlags(FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT
                                        | FOF_NOERRORUI | FOFX_RECYCLEONDELETE);
        }
        if (SUCCEEDED(hr) && pfo) {
            for (const std::wstring& f : g_fileJobFiles) {
                IShellItem* psi = nullptr;
                hr = SHCreateItemFromParsingName(f.c_str(), nullptr, IID_IShellItem,
                                                 (void**)&psi);
                if (SUCCEEDED(hr) && psi) {
                    hr = pfo->DeleteItem(psi, nullptr);
                    psi->Release();
                }
                if (FAILED(hr)) break;
            }
            if (SUCCEEDED(hr)) hr = pfo->PerformOperations();
            BOOL aborted = FALSE;
            pfo->GetAnyOperationsAborted(&aborted);
            r.rc = (int)hr;
            r.aborted = (aborted != FALSE);
            pfo->Release();
        } else {
            r.rc = (int)hr;
            r.aborted = false;
            if (pfo) pfo->Release();
        }
        if (r.rc == 0 && !r.aborted) r.opened = 1;
        else r.failed = 1;
        trace("delete hr=0x%08lx aborted=%d", (unsigned long)r.rc, (int)r.aborted);
    } else {
        for (const std::wstring& f : g_fileJobFiles) {
            INT_PTR rs = (INT_PTR)ShellExecuteW(nullptr, L"open", f.c_str(), nullptr, nullptr,
                                                SW_SHOWNORMAL);
            if (rs > 32) ++r.opened;
            else ++r.failed;
        }
        trace("open opened=%d failed=%d", r.opened, r.failed);
    }
    g_fileResult = r;
    InterlockedExchange(&g_fileDoneFlag, 1);
    if (g_hwnd) PostMessageW(g_hwnd, WM_FILE_DONE, 0, 0);
    if (SUCCEEDED(coHr)) CoUninitialize();
    return 0;
}

static void performFileAction(bool remove) {
    if (g_pendingFiles.empty()) return;
    if (g_fileJobActive) {
        trace("file action ignored: previous job still running");
        showBubble(17);
        return;
    }
    g_fileJobFiles.clear();
    g_fileJobFiles.swap(g_pendingFiles);
    g_fileJobRemove = remove;
    g_fileResult = FileJobResult();
    InterlockedExchange(&g_fileDoneFlag, 0);
    g_fileJobActive = true;
    trace("file action remove=%d n=%d", (int)remove, (int)g_fileJobFiles.size());
    HANDLE th = CreateThread(nullptr, 0, fileWorker, nullptr, 0, nullptr);
    if (!th) {
        DWORD err = GetLastError();
        g_fileJobActive = false;
        trace("file worker create failed err=%lu", err);
        MessageBoxW(g_hwnd, L"无法创建后台任务，文件操作没有执行。",
                    L"大肥鱼桌宠", MB_OK | MB_ICONWARNING | MB_TOPMOST);
    } else {
        CloseHandle(th);
    }
}

static void handleFileDone() {
    if (!g_fileJobActive) return;
    if (InterlockedCompareExchange(&g_fileDoneFlag, 0, 0) == 0) return;
    g_fileJobActive = false;
    FileJobResult r = g_fileResult;
    g_fileJobFiles.clear();
    trace("file done remove=%d opened=%d failed=%d rc=0x%08lx aborted=%d",
          (int)r.remove, r.opened, r.failed, r.rc, (int)r.aborted);
    if (r.remove) {
        if (r.rc == 0 && !r.aborted) {
            startEating();
        } else {
            wchar_t msg[300];
            swprintf(msg, 300,
                     L"没能把这些文件送进回收站（错误码 0x%08X）。\n\n"
                     L"文件可能正被占用、位于不能使用回收站的磁盘，或者没有权限。",
                     (unsigned long)r.rc);
            MessageBoxW(g_hwnd, msg, L"大肥鱼吃不动…", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        }
        return;
    }
    if (r.opened > 0) {
        showBubble(14);
        if (r.failed > 0) {
            wchar_t msg[200];
            swprintf(msg, 200, L"有 %d 个文件没能打开。\n\n"
                     L"请确认文件仍然存在，并且 Windows 上有能打开它的程序。",
                     r.failed);
            MessageBoxW(g_hwnd, msg, L"大肥鱼桌宠", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        }
    } else {
        MessageBoxW(g_hwnd,
                    L"大肥鱼打不开这个文件…\n\n请确认它仍然存在，并且 Windows 上有能打开它的程序。",
                    L"大肥鱼桌宠", MB_OK | MB_ICONWARNING | MB_TOPMOST);
    }
}

static void queueIncomingPaths(const std::vector<std::wstring>& paths) {
    g_pendingFiles.clear();
    if (paths.size() > (size_t)MAX_DROP_FILES) {
        showBubble(18);
        return;
    }
    int skipped = 0;
    for (const std::wstring& p : paths) {
        DWORD attr = GetFileAttributesW(p.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
            ++skipped;
            continue;
        }
        if (g_pendingFiles.size() >= (size_t)MAX_DROP_FILES) {
            g_pendingFiles.clear();
            showBubble(18);
            return;
        }
        g_pendingFiles.push_back(p);
    }
    trace("queue pending=%d skipped=%d", (int)g_pendingFiles.size(), skipped);
    if (g_pendingFiles.empty()) {
        if (skipped > 0) showBubble(17);
        return;
    }
    showBubble(13);
    if (g_hwnd) PostMessageW(g_hwnd, WM_DROP_MENU, 0, 0);
}

static void zoomFromMenu(int pct) {
    POINT none = {};
    setZoomPct(pct, false, none);
}

static void handleCommand(int cmd) {
    switch (cmd) {
        case CMD_PAT: triggerPat(); break;
        case CMD_HEART: triggerHeart(); break;
        case CMD_STROLL: startStroll(); break;
        case CMD_HOME: goHome(); break;
        case CMD_TOPMOST: toggleTopmost(); break;
        case CMD_ABOUT: showAbout(); break;
        case CMD_FILE_OPEN: performFileAction(false); break;
        case CMD_FILE_DELETE: performFileAction(true); break;
        case CMD_FILE_CANCEL: g_pendingFiles.clear(); break;
        case CMD_ACT_STRETCH: startAction(ACT_STRETCH); break;
        case CMD_ACT_SPIN: startAction(ACT_SPIN); break;
        case CMD_ACT_DANCE: startAction(ACT_DANCE); break;
        case CMD_ACT_DOZE: startAction(ACT_DOZE); break;
        case CMD_ACT_PEEK: startAction(ACT_PEEK); break;
        case CMD_ACT_HOP: startAction(ACT_HOP); break;
        case CMD_ACT_SWAY: startAction(ACT_SWAY); break;
        case CMD_ACT_LOOK: startAction(ACT_LOOK); break;
        case CMD_AUTO_TOGGLE:
            g_autoAct = !g_autoAct;
            g_autoTimer = g_autoAct ? 5.0f : 16.0f;
            trace("auto action=%d", (int)g_autoAct);
            break;
        case CMD_ZOOM_OUT: zoomFromMenu(g_zoomPct - ZOOM_STEP_PCT); break;
        case CMD_ZOOM_IN: zoomFromMenu(g_zoomPct + ZOOM_STEP_PCT); break;
        case CMD_ZOOM_50: zoomFromMenu(50); break;
        case CMD_ZOOM_75: zoomFromMenu(75); break;
        case CMD_ZOOM_100: zoomFromMenu(100); break;
        case CMD_ZOOM_125: zoomFromMenu(125); break;
        case CMD_ZOOM_150: zoomFromMenu(150); break;
        case CMD_ZOOM_200: zoomFromMenu(200); break;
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
    HMENU perf = CreatePopupMenu();
    if (perf) {
        UINT gray = g_eat.active ? MF_GRAYED : 0;
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_STRETCH, L"伸个懒腰(&S)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_SPIN, L"转圈圈(&P)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_DANCE, L"跳个舞(&D)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_DOZE, L"打个盹儿(&Z)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_PEEK, L"躲猫猫(&K)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_HOP, L"蹦蹦跳(&B)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_SWAY, L"摇呀摇(&Y)");
        AppendMenuW(perf, MF_STRING | gray, CMD_ACT_LOOK, L"东张西望(&L)");
        AppendMenuW(perf, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(perf, MF_STRING | (g_autoAct ? MF_CHECKED : MF_UNCHECKED),
                    CMD_AUTO_TOGGLE, L"自动表演(&U)");
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)perf, L"表演时间(&S)");
    }
    HMENU sizeMenu = CreatePopupMenu();
    if (sizeMenu) {
        UINT outGray = (g_zoomPct <= ZOOM_MIN_PCT) ? MF_GRAYED : 0;
        UINT inGray = (g_zoomPct >= ZOOM_MAX_PCT) ? MF_GRAYED : 0;
        AppendMenuW(sizeMenu, MF_STRING | outGray, CMD_ZOOM_OUT, L"缩小 5%(&J)");
        AppendMenuW(sizeMenu, MF_STRING | inGray, CMD_ZOOM_IN, L"放大 5%(&F)");
        AppendMenuW(sizeMenu, MF_SEPARATOR, 0, nullptr);
        static const struct { int pct; int cmd; } presets[] = {
            { 50, CMD_ZOOM_50 }, { 75, CMD_ZOOM_75 }, { 100, CMD_ZOOM_100 },
            { 125, CMD_ZOOM_125 }, { 150, CMD_ZOOM_150 }, { 200, CMD_ZOOM_200 },
        };
        for (const auto& p : presets) {
            wchar_t label[24];
            swprintf(label, 24, L"%d%%", p.pct);
            AppendMenuW(sizeMenu, MF_STRING | (g_zoomPct == p.pct ? MF_CHECKED : MF_UNCHECKED),
                        p.cmd, label);
        }
        AppendMenuW(sizeMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(sizeMenu, MF_STRING | MF_DISABLED, 0,
                    L"Ctrl+滚轮微调（停在桌宠上）");
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)sizeMenu, L"大小(&Z)");
    }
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

static void showFileMenu() {
    if (g_pendingFiles.empty()) return;
    POINT pt;
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    if (!menu) {
        g_pendingFiles.clear();
        return;
    }
    int n = (int)g_pendingFiles.size();
    std::wstring header;
    if (n == 1) {
        std::wstring name = fileBaseName(g_pendingFiles[0]);
        if (name.size() > 22) name = name.substr(0, 20) + L"…";
        header = L"收到：" + menuSafe(name);
    } else {
        wchar_t hb[64];
        swprintf(hb, 64, L"收到 %d 个文件", n);
        header = hb;
    }
    AppendMenuW(menu, MF_STRING | MF_DISABLED, 0, header.c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (g_fileJobActive) {
        AppendMenuW(menu, MF_STRING | MF_DISABLED, 0, L"上一个文件还在处理中…");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        SetForegroundWindow(g_hwnd);
        TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
                       pt.x, pt.y, 0, g_hwnd, nullptr);
        DestroyMenu(menu);
        PostMessageW(g_hwnd, WM_NULL, 0, 0);
        g_pendingFiles.clear();
        return;
    }
    wchar_t openLabel[80], delLabel[96];
    if (n == 1) {
        wcscpy(openLabel, L"打开文件(&O)");
        wcscpy(delLabel, L"删除文件（移到回收站）(&D)");
    } else {
        swprintf(openLabel, 80, L"打开这 %d 个文件(&O)", n);
        swprintf(delLabel, 96, L"删除这 %d 个文件（移到回收站）(&D)", n);
    }
    AppendMenuW(menu, MF_STRING, CMD_FILE_OPEN, openLabel);
    AppendMenuW(menu, MF_STRING, CMD_FILE_DELETE, delLabel);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CMD_FILE_CANCEL, L"取消(&C)");
    SetForegroundWindow(g_hwnd);
    int cmd = (int)TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
                                  pt.x, pt.y, 0, g_hwnd, nullptr);
    DestroyMenu(menu);
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
    if (cmd == CMD_FILE_OPEN || cmd == CMD_FILE_DELETE) {
        handleCommand(cmd);
    } else {
        g_pendingFiles.clear();
    }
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
                g_dragging || g_mouseDown || std::fabs(g_dragTilt) > 0.004f || g_eat.active ||
                g_act.active;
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
            if (g_eat.active) return 0;
            cancelAction();
            g_autoTimer = 11.0f;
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

        case WM_MOUSEWHEEL: {
            int delta = (short)HIWORD(wParam);
            if ((LOWORD(wParam) & MK_CONTROL) && delta != 0) {
                if (g_dragging || g_mouseDown) return 0;
                // Some wheels report less than 120 per notch; accumulate so
                // Ctrl+wheel still advances in predictable 5% steps.
                if (delta > 0) g_wheelAccum = (g_wheelAccum < 0 ? 0 : g_wheelAccum) + delta;
                else g_wheelAccum = (g_wheelAccum > 0 ? 0 : g_wheelAccum) + delta;
                int steps = g_wheelAccum / WHEEL_DELTA;
                if (steps != 0) {
                    g_wheelAccum -= steps * WHEEL_DELTA;
                    POINT pt;
                    pt.x = (int)(short)LOWORD(lParam);
                    pt.y = (int)(short)HIWORD(lParam);
                    setZoomPct(g_zoomPct + steps * ZOOM_STEP_PCT, true, pt);
                }
                return 0;
            }
            g_wheelAccum = 0;
            break;
        }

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

        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            UINT count = DragQueryFileW(hDrop, 0xFFFFFFFFu, nullptr, 0);
            trace("drop count=%u", count);
            if (count > (UINT)MAX_DROP_FILES) {
                DragFinish(hDrop);
                g_pendingFiles.clear();
                showBubble(18);
                return 0;
            }
            std::vector<std::wstring> files;
            files.reserve(count);
            for (UINT i = 0; i < count; ++i) {
                UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
                if (len == 0) continue;
                std::wstring path((size_t)len + 1, L'\0');
                UINT got = DragQueryFileW(hDrop, i, &path[0], len + 1);
                if (got > 0) {
                    path.resize((size_t)got);
                    files.push_back(std::move(path));
                }
            }
            DragFinish(hDrop);
            queueIncomingPaths(files);
            return 0;
        }

        case WM_DROP_MENU:
            showFileMenu();
            return 0;

        case WM_FILE_DONE:
            handleFileDone();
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
        case 5:
            g_time = 0.35;
            startEating();
            sim(26);
            break;
        case 6:
            g_time = 0.35;
            startEating();
            sim(74);
            break;
        case 7:
            g_time = 0.35;
            startEating();
            sim(244);
            break;
        case 8:
            g_time = 0.35;
            startAction(ACT_STRETCH);
            sim(86);
            break;
        case 9:
            g_time = 0.35;
            startAction(ACT_SPIN);
            sim(25);
            break;
        case 10:
            g_time = 0.35;
            startAction(ACT_DANCE);
            sim(66);
            break;
        case 11:
            g_time = 0.35;
            startAction(ACT_DOZE);
            sim(210);
            break;
        case 12:
            g_time = 0.35;
            startAction(ACT_PEEK);
            sim(122);
            break;
        case 13:
            g_time = 0.35;
            startAction(ACT_PEEK);
            sim(101); // fully ducked: the pet and bubble must be invisible
            break;
        case 14:
            g_time = 0.35;
            startAction(ACT_HOP);
            sim(23); // apex of the first happy hop
            break;
        case 15:
            g_time = 0.35;
            startAction(ACT_SWAY);
            sim(66); // leaning into the slow side-to-side sway
            break;
        case 16:
            g_time = 0.35;
            startAction(ACT_LOOK);
            sim(57); // peeking to the left
            break;
        case 17:
            g_time = 0.35;
            g_blinkT = 0.08f;
            g_blinkDur = 0.16f;
            break; // natural idle blink, no bubble
        case 18:
            g_time = 0.35;
            g_glanceT = 0.90f;
            g_glanceDur = 1.8f;
            g_glanceDir = 1;
            break; // natural curious glance to the right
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
    const wchar_t* testAction = nullptr;
    const wchar_t* testPath = nullptr;
    bool testDrop = false;
    int zoomOverride = -1;
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            if (wcscmp(argv[i], L"--snapshot") == 0 && i + 1 < argc) {
                snapPath = argv[++i];
            } else if (wcscmp(argv[i], L"--shot") == 0 && i + 1 < argc) {
                shot = _wtoi(argv[++i]);
            } else if (wcscmp(argv[i], L"--trace") == 0 && i + 1 < argc) {
                wcsncpy(g_tracePath, argv[++i], MAX_PATH - 1);
            } else if (wcscmp(argv[i], L"--file-action") == 0 && i + 2 < argc) {
                testAction = argv[++i];
                testPath = argv[++i];
            } else if (wcscmp(argv[i], L"--drop-test") == 0 && i + 1 < argc) {
                testPath = argv[++i];
                testDrop = true;
            } else if (wcscmp(argv[i], L"--auto-test") == 0) {
                g_autoTest = true;
            } else if (wcscmp(argv[i], L"--zoom") == 0 && i + 1 < argc) {
                zoomOverride = _wtoi(argv[++i]);
            }
        }
    }

    trace("enter winmain");
    initDpi();
    if (snapPath) {
        // Deterministic docs/preview snapshots default to 100% (DPI only).
        g_zoomPct = (zoomOverride > 0) ? clampZoomPct(zoomOverride) : 100;
    } else if (zoomOverride > 0) {
        g_zoomPct = clampZoomPct(zoomOverride);
    } else {
        g_zoomPct = loadZoomPct();
    }
    g_scale = g_dpi * (float)g_zoomPct / 100.0f;
    trace("dpi=%.2f zoom=%d scale=%.3f", g_dpi, g_zoomPct, g_scale);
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
    bool sleepOk = loadPngResource(IDR_SLEEP, g_sleep, g_sleepW, g_sleepH);
    trace("sleep ok=%d %dx%d", (int)sleepOk, g_sleepW, g_sleepH);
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
    DragAcceptFiles(g_hwnd, TRUE);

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

    // Local test hooks (same spirit as --snapshot): --drop-test <path> posts
    // a real WM_DROPFILES message (including the HDROP block) so the whole
    // drop -> menu path is exercised; --file-action open|delete <path> runs
    // the chosen action directly so the shell side can be verified.
    if (testAction && testPath) {
        g_pendingFiles.assign(1, std::wstring(testPath));
        performFileAction(wcscmp(testAction, L"delete") == 0);
    } else if (testDrop && testPath) {
        std::wstring dropped(testPath);
        size_t bytes = sizeof(DROPFILES) + (dropped.size() + 2) * sizeof(wchar_t);
        HGLOBAL hDrop = GlobalAlloc(GHND, bytes);
        if (hDrop) {
            DROPFILES* df = (DROPFILES*)GlobalLock(hDrop);
            if (df) {
                std::memset(df, 0, sizeof(DROPFILES));
                df->pFiles = sizeof(DROPFILES);
                df->fWide = TRUE;
                wchar_t* dst = (wchar_t*)((char*)df + sizeof(DROPFILES));
                memcpy(dst, dropped.c_str(), (dropped.size() + 1) * sizeof(wchar_t));
                dst[dropped.size() + 1] = L'\0';
                GlobalUnlock(hDrop);
                if (!PostMessageW(g_hwnd, WM_DROPFILES, (WPARAM)hDrop, 0)) {
                    GlobalFree(hDrop);
                }
            } else {
                GlobalFree(hDrop);
            }
        }
    }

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
