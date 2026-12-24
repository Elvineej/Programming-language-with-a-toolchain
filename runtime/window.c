/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* A window (spec 2026-12-24-elya-window), for std/window.elya: Windows' own,
 * or X11's on Linux. Both are found while running, so building needs nothing
 * and a program without a window asks for neither. One window at a time.
 *
 * ELYA_HEADLESS=n runs n frames with no window, for tests. */

#define WN_KEYS 47
/* Letters 0 to 25, digits 26 to 35, then: */
enum { WN_LEFT = 36, WN_RIGHT, WN_UP, WN_DOWN, WN_SPACE, WN_ENTER, WN_ESCAPE, WN_SHIFT, WN_CONTROL, WN_TAB, WN_BACK };

static struct {
    int open, closed, headless;
    int64_t left; /* frames still to run without a window */
    int64_t x, y, buttons, keys, struck;
    int64_t w, h;       /* the image's size */
    int64_t shown_w, shown_h; /* the window's inside */
    int64_t next_us;
    uint32_t *px;
} wn;

static void wn_key(int k, int down) {
    if (k < 0) {
        return;
    }
    if (down) {
        wn.keys |= (int64_t)1 << k;
        wn.struck |= (int64_t)1 << k; /* seen even if let go within the frame */
    } else {
        wn.keys &= ~((int64_t)1 << k);
    }
}
static void wn_at(int64_t x, int64_t y) {
    wn.x = wn.shown_w > 0 ? x * wn.w / wn.shown_w : 0;
    wn.y = wn.shown_h > 0 ? y * wn.h / wn.shown_h : 0;
}
static _Noreturn void wn_none(const char *why) {
    elya_platform_flush();
    fprintf(stderr, "elya: window: %s\n", why);
    elya_platform_exit(1);
}

#ifdef _WIN32
#define WN_USER(X) X(RegisterClassW) X(CreateWindowExW) X(DefWindowProcW) X(PeekMessageW) X(TranslateMessage) \
    X(DispatchMessageW) X(GetDC) X(ReleaseDC) X(GetClientRect) X(AdjustWindowRect) X(LoadCursorW) X(ShowWindow) \
    X(DestroyWindow) X(SetCapture) X(ReleaseCapture) X(SetProcessDPIAware)
#define WN_DECLARE(n) static __typeof__(&n) wn_##n;
WN_USER(WN_DECLARE)
static __typeof__(&StretchDIBits) wn_StretchDIBits;
static __typeof__(&SetStretchBltMode) wn_SetStretchBltMode;
static HWND wn_window;
typedef UINT(WINAPI *wn_period_fn)(UINT);

static int wn_code(WPARAM k) {
    if (k >= 'A' && k <= 'Z') return (int)k - 'A';
    if (k >= '0' && k <= '9') return 26 + (int)k - '0';
    switch (k) {
    case VK_LEFT: return WN_LEFT;
    case VK_RIGHT: return WN_RIGHT;
    case VK_UP: return WN_UP;
    case VK_DOWN: return WN_DOWN;
    case VK_SPACE: return WN_SPACE;
    case VK_RETURN: return WN_ENTER;
    case VK_ESCAPE: return WN_ESCAPE;
    case VK_SHIFT: return WN_SHIFT;
    case VK_CONTROL: return WN_CONTROL;
    case VK_TAB: return WN_TAB;
    case VK_BACK: return WN_BACK;
    }
    return -1;
}
static LRESULT CALLBACK wn_message(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_CLOSE: wn.closed = 1; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        wn.shown_w = (int64_t)(b & 0xffff);
        wn.shown_h = (int64_t)(b >> 16 & 0xffff);
        return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP:
        if (m == WM_KEYUP || m == WM_SYSKEYUP || !(b & 1 << 30)) {
            wn_key(wn_code(a), m == WM_KEYDOWN || m == WM_SYSKEYDOWN);
        }
        /* Alt+F4 and the like are the system's. */
        return m == WM_SYSKEYDOWN || m == WM_SYSKEYUP ? wn_DefWindowProcW(w, m, a, b) : 0;
    case WM_KILLFOCUS: wn.keys = 0; wn.buttons = 0; return 0;
    case WM_MOUSEMOVE: wn_at((short)(b & 0xffff), (short)(b >> 16 & 0xffff)); return 0;
    case WM_LBUTTONDOWN: wn.buttons |= 1; wn_SetCapture(w); return 0;
    case WM_LBUTTONUP: wn.buttons &= ~(int64_t)1; wn_ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: wn.buttons |= 2; return 0;
    case WM_RBUTTONUP: wn.buttons &= ~(int64_t)2; return 0;
    }
    return wn_DefWindowProcW(w, m, a, b);
}
static void wn_make(const char *title) {
    void *user = elya_platform_library("user32.dll", NULL), *gdi = elya_platform_library("gdi32.dll", NULL);
    if (!user || !gdi) {
        wn_none("Windows' own libraries are not there");
    }
#define WN_FIND(n) wn_##n = (__typeof__(wn_##n))elya_platform_symbol(user, #n); if (!wn_##n) wn_none("no " #n);
    WN_USER(WN_FIND)
    wn_StretchDIBits = (__typeof__(wn_StretchDIBits))elya_platform_symbol(gdi, "StretchDIBits");
    wn_SetStretchBltMode = (__typeof__(wn_SetStretchBltMode))elya_platform_symbol(gdi, "SetStretchBltMode");
    if (!wn_StretchDIBits || !wn_SetStretchBltMode) {
        wn_none("no StretchDIBits");
    }
    wn_SetProcessDPIAware();
    /* Waits of a millisecond, not of 15. */
    void *clock = elya_platform_library("winmm.dll", NULL);
    wn_period_fn period = clock ? (wn_period_fn)elya_platform_symbol(clock, "timeBeginPeriod") : NULL;
    if (period) {
        period(1);
    }
    WCHAR name[256];
    int n = MultiByteToWideChar(CP_UTF8, 0, title, -1, name, 256);
    if (n <= 0) {
        name[0] = 0;
    }
    WNDCLASSW c = {0};
    c.style = 0x20; /* a drawing place of its own, as OpenGL wants */
    c.lpfnWndProc = wn_message;
    c.hInstance = GetModuleHandleW(NULL);
    c.lpszClassName = L"Elya";
    c.hCursor = wn_LoadCursorW(NULL, (LPCWSTR)(uintptr_t)32512); /* the arrow */
    wn_RegisterClassW(&c);
    RECT r = {0, 0, (LONG)wn.w, (LONG)wn.h};
    wn_AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    wn_window = wn_CreateWindowExW(0, L"Elya", name, WS_OVERLAPPEDWINDOW, (int)0x80000000, (int)0x80000000,
                                   r.right - r.left, r.bottom - r.top, NULL, NULL, c.hInstance, NULL);
    if (!wn_window) {
        wn_none("Windows gives none");
    }
    wn_ShowWindow(wn_window, 5);
}
static void wn_events(void) {
    MSG m;
    while (wn_PeekMessageW(&m, NULL, 0, 0, 1)) {
        wn_TranslateMessage(&m);
        wn_DispatchMessageW(&m);
    }
}
static void wn_put(void) {
    BITMAPINFO i = {0};
    i.bmiHeader.biSize = sizeof i.bmiHeader;
    i.bmiHeader.biWidth = (LONG)wn.w;
    i.bmiHeader.biHeight = -(LONG)wn.h; /* the top row first */
    i.bmiHeader.biPlanes = 1;
    i.bmiHeader.biBitCount = 32;
    HDC d = wn_GetDC(wn_window);
    RECT r;
    wn_GetClientRect(wn_window, &r);
    wn_SetStretchBltMode(d, 3);
    wn_StretchDIBits(d, 0, 0, r.right, r.bottom, 0, 0, (int)wn.w, (int)wn.h, wn.px, &i, 0, 0x00CC0020);
    wn_ReleaseDC(wn_window, d);
}
static void wn_unmake(void) { wn_DestroyWindow(wn_window); }
#else
/* As much of X11 as this needs, so that its headers need not be there. */
typedef struct { int type; unsigned long serial; int send; void *display; unsigned long window, root, sub, time;
    int x, y, x_root, y_root; unsigned state, detail; int same; } WnEvent;
typedef struct { int type; unsigned long serial; int send; void *display; unsigned long event, window; int x, y, width, height; } WnPlaced;
typedef struct { int type; unsigned long serial; int send; void *display; unsigned long window, message; int format; long data[5]; } WnClient;
typedef union { int type; WnEvent at; WnPlaced placed; WnClient client; long room[24]; } WnAny;
#define WN_X11(X) \
    X(void *, XOpenDisplay, (const char *)) X(int, XDefaultScreen, (void *)) X(unsigned long, XDefaultRootWindow, (void *)) \
    X(unsigned long, XCreateSimpleWindow, (void *, unsigned long, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long)) \
    X(int, XStoreName, (void *, unsigned long, const char *)) X(int, XSelectInput, (void *, unsigned long, long)) \
    X(int, XMapWindow, (void *, unsigned long)) X(unsigned long, XInternAtom, (void *, const char *, int)) \
    X(int, XSetWMProtocols, (void *, unsigned long, unsigned long *, int)) X(int, XPending, (void *)) X(int, XNextEvent, (void *, void *)) \
    X(void *, XDefaultVisual, (void *, int)) X(int, XDefaultDepth, (void *, int)) X(void *, XDefaultGC, (void *, int)) \
    X(void *, XCreateImage, (void *, void *, unsigned, int, int, char *, unsigned, unsigned, int, int)) \
    X(int, XPutImage, (void *, unsigned long, void *, void *, int, int, int, int, unsigned, unsigned)) X(int, XFree, (void *)) \
    X(int, XFlush, (void *)) X(int, XDestroyWindow, (void *, unsigned long)) X(int, XCloseDisplay, (void *)) \
    X(unsigned long, XkbKeycodeToKeysym, (void *, unsigned, int, int)) X(int, XkbSetDetectableAutoRepeat, (void *, int, int *))
#define WN_DECLARE(r, n, a) static r (*wn_##n) a;
WN_X11(WN_DECLARE)
static void *wn_display;
static unsigned long wn_window, wn_delete;
static uint32_t *wn_big; /* the image at the window's size */
static int64_t wn_big_n;

static int wn_code(unsigned long k) {
    if (k >= 'a' && k <= 'z') return (int)(k - 'a');
    if (k >= 'A' && k <= 'Z') return (int)(k - 'A');
    if (k >= '0' && k <= '9') return 26 + (int)(k - '0');
    switch (k) {
    case 0xff51: return WN_LEFT;
    case 0xff53: return WN_RIGHT;
    case 0xff52: return WN_UP;
    case 0xff54: return WN_DOWN;
    case 0x20: return WN_SPACE;
    case 0xff0d: return WN_ENTER;
    case 0xff1b: return WN_ESCAPE;
    case 0xffe1: case 0xffe2: return WN_SHIFT;
    case 0xffe3: case 0xffe4: return WN_CONTROL;
    case 0xff09: return WN_TAB;
    case 0xff08: return WN_BACK;
    }
    return -1;
}
static void wn_make(const char *title) {
    void *lib = elya_platform_library("libX11.so.6", "libX11.so");
    if (!lib) {
        wn_none("libX11 is not there (on Debian and Ubuntu: apt install libx11-6)");
    }
#define WN_FIND(r, n, a) *(void **)&wn_##n = elya_platform_symbol(lib, #n); if (!wn_##n) wn_none("libX11 has no " #n);
    WN_X11(WN_FIND)
    wn_display = wn_XOpenDisplay(NULL);
    if (!wn_display) {
        wn_none("no screen to open one on (is DISPLAY set?)");
    }
    int s = wn_XDefaultScreen(wn_display);
    if (wn_XDefaultDepth(wn_display, s) < 24) {
        wn_none("the screen has too few colours");
    }
    wn_window = wn_XCreateSimpleWindow(wn_display, wn_XDefaultRootWindow(wn_display), 0, 0, (unsigned)wn.w, (unsigned)wn.h, 0, 0, 0);
    wn_XStoreName(wn_display, wn_window, title);
    /* Keys, buttons, moves, size and focus. */
    wn_XSelectInput(wn_display, wn_window, 1L | 2L | 4L | 8L | 64L | 0x20000L | 0x200000L);
    wn_delete = wn_XInternAtom(wn_display, "WM_DELETE_WINDOW", 0);
    wn_XSetWMProtocols(wn_display, wn_window, &wn_delete, 1);
    int ok;
    wn_XkbSetDetectableAutoRepeat(wn_display, 1, &ok);
    wn_XMapWindow(wn_display, wn_window);
}
static void wn_events(void) {
    while (wn_XPending(wn_display) > 0) {
        WnAny e;
        memset(&e, 0, sizeof e);
        wn_XNextEvent(wn_display, &e);
        switch (e.type) {
        case 2: case 3: wn_key(wn_code(wn_XkbKeycodeToKeysym(wn_display, e.at.detail, 0, 0)), e.type == 2); break;
        case 4: case 5: {
            int64_t b = e.at.detail == 1 ? 1 : e.at.detail == 3 ? 2 : 0;
            wn.buttons = e.type == 4 ? wn.buttons | b : wn.buttons & ~b;
            wn_at(e.at.x, e.at.y);
            break;
        }
        case 6: wn_at(e.at.x, e.at.y); break;
        case 10: wn.keys = 0; wn.buttons = 0; break;
        case 22: wn.shown_w = e.placed.width; wn.shown_h = e.placed.height; break;
        case 33: if ((unsigned long)e.client.data[0] == wn_delete) wn.closed = 1; break;
        }
    }
}
static void wn_put(void) {
    int64_t w = wn.shown_w, h = wn.shown_h;
    uint32_t *from = wn.px;
    if (w < 1 || h < 1) {
        return;
    }
    if (w != wn.w || h != wn.h) {
        if (w * h > wn_big_n) {
            free(wn_big);
            wn_big = malloc((size_t)(w * h) * 4);
            wn_big_n = wn_big ? w * h : 0;
            if (!wn_big) {
                return;
            }
        }
        for (int64_t y = 0; y < h; y++) {
            const uint32_t *row = wn.px + y * wn.h / h * wn.w;
            for (int64_t x = 0; x < w; x++) {
                wn_big[y * w + x] = row[x * wn.w / w];
            }
        }
        from = wn_big;
    }
    int s = wn_XDefaultScreen(wn_display);
    void *i = wn_XCreateImage(wn_display, wn_XDefaultVisual(wn_display, s), (unsigned)wn_XDefaultDepth(wn_display, s), 2, 0,
                              (char *)from, (unsigned)w, (unsigned)h, 32, 0);
    if (i) {
        wn_XPutImage(wn_display, wn_window, wn_XDefaultGC(wn_display, s), i, 0, 0, 0, 0, (unsigned)w, (unsigned)h);
        wn_XFree(i); /* the picture stays ours */
        wn_XFlush(wn_display);
    }
}
static void wn_unmake(void) {
    wn_XDestroyWindow(wn_display, wn_window);
    wn_XCloseDisplay(wn_display);
}
#endif

#include "opengl.c"

/* Whether frames are the program's to ask for (1) or the page's to give (0). */
int64_t elya_window_open(const char *title, int64_t w, int64_t h) {
    if (wn.open) {
        wn_none("one is open already");
    }
    const char *n = getenv("ELYA_HEADLESS");
    memset(&wn, 0, sizeof wn);
    wn.open = 1;
    wn.w = wn.shown_w = w;
    wn.h = wn.shown_h = h;
    if (n && *n) {
        wn.headless = 1;
        wn.left = strtoll(n, NULL, 10);
    } else {
        wn.px = malloc((size_t)(w * h) * 4);
        if (!wn.px) {
            wn_none("no memory for its picture");
        }
        wn_make(title);
    }
    wn.next_us = elya_platform_now_us();
    return 1;
}
/* Waits for the next frame, 60 in a second: 0 when the window was closed. */
int64_t elya_window_next(void) {
    wn.struck = 0;
    if (wn.headless) {
        return wn.left-- > 0;
    }
    elya_platform_flush();
    int64_t now = elya_platform_now_us();
    wn.next_us += 16667;
    if (wn.next_us < now) {
        wn.next_us = now; /* late: the next are not hurried to make up for it */
    } else {
        elya_platform_sleep_ms((wn.next_us - now) / 1000);
    }
    wn_events();
    return !wn.closed;
}
int64_t elya_window_input(int64_t k) { return k == 0 ? wn.x : k == 1 ? wn.y : k == 2 ? wn.buttons : wn.keys | wn.struck; }
/* `xs` is the image's colours, red * 65536 + green * 256 + blue. */
void elya_window_show(const int64_t *xs) {
    if (!wn.headless) {
        for (int64_t i = 0; i < wn.w * wn.h; i++) {
            wn.px[i] = (uint32_t)xs[i];
        }
        if (gx.on) {
            gx_put();
        } else {
            wn_put();
        }
    }
}
void elya_window_close(void) {
    gx_end();
    if (!wn.headless) {
        wn_unmake();
        free(wn.px);
    }
    wn.open = 0;
}
/* What a page runs after `main` (runtime/boards/wasm32).⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
void elya_time_later(void *f, void (*call)(void *)) {
    (void)f;
    (void)call;
    wn_none("`time.later` is for a page");
}
