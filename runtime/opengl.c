/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* The graphics card's part of a window (spec 2026-12-24-elya-shader): OpenGL,
 * found while running, as the window's own system is. Without it, or a card
 * that knows GLSL 3.3, every call here says 0 and the program draws the frame
 * itself. ELYA_GPU=0 asks for that. Part of window.c. */
#ifdef _WIN32
#define GX_CALL __stdcall
#else
#define GX_CALL
#endif
#define GX_FIRST(X) \
    X(void, Clear, (unsigned)) X(void, ClearColor, (float, float, float, float)) X(void, Viewport, (int, int, int, int)) \
    X(void, Enable, (unsigned)) X(void, Disable, (unsigned)) X(void, DepthFunc, (unsigned)) X(void, DepthMask, (unsigned char)) \
    X(void, Rectf, (float, float, float, float)) X(void, DrawArrays, (unsigned, int, int)) \
    X(void, VertexPointer, (int, unsigned, int, const void *)) X(void, ColorPointer, (int, unsigned, int, const void *)) \
    X(void, EnableClientState, (unsigned)) X(void, PixelZoom, (float, float)) X(void, RasterPos2f, (float, float)) \
    X(void, DrawPixels, (int, int, unsigned, unsigned, const void *)) X(void, PointSize, (float)) X(void, LineWidth, (float)) \
    X(unsigned, GetError, (void)) X(void, ReadPixels, (int, int, int, int, unsigned, unsigned, void *)) X(void, PixelStorei, (unsigned, int)) \
    X(void, LoadMatrixf, (const float *)) X(void, GenTextures, (int, unsigned *)) X(void, BindTexture, (unsigned, unsigned)) \
    X(void, TexParameteri, (unsigned, unsigned, int)) X(void, TexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *))
#define GX_LATER(X) \
    X(unsigned, CreateShader, (unsigned)) X(void, ShaderSource, (unsigned, int, const char *const *, const int *)) X(void, CompileShader, (unsigned)) \
    X(void, GetShaderiv, (unsigned, unsigned, int *)) X(void, GetShaderInfoLog, (unsigned, int, int *, char *)) X(unsigned, CreateProgram, (void)) \
    X(void, AttachShader, (unsigned, unsigned)) X(void, LinkProgram, (unsigned)) X(void, GetProgramiv, (unsigned, unsigned, int *)) \
    X(void, DeleteShader, (unsigned)) X(void, UseProgram, (unsigned)) X(int, GetUniformLocation, (unsigned, const char *)) \
    X(void, Uniform1i, (int, int)) X(void, ActiveTexture, (unsigned)) X(void, Uniform1iv, (int, int, const int *)) X(void, Uniform2f, (int, float, float))
#define GX_DECLARE(r, n, a) static r (GX_CALL *gx_##n) a;
GX_FIRST(GX_DECLARE)
GX_LATER(GX_DECLARE)

#define GX_WORDS 256
#define GX_ARRAYS 8
static struct {
    int tried, on, n;
    struct { char *text; unsigned program; int words, size; } made[64];
    int64_t words[GX_WORDS];
    struct { const void *xs; int64_t n; } arrays[GX_ARRAYS];
    struct { unsigned texture; int64_t n; uint64_t mark; } kept[GX_ARRAYS]; /* what the card has of each */
    int64_t w, h; /* what its window's inside was last made for */
} gx;
static void *gx_lib;

#ifdef _WIN32
static HDC gx_dc;
static HGLRC gx_context;
static PROC(WINAPI *gx_wglGetProcAddress)(LPCSTR);
static __typeof__(&SwapBuffers) gx_SwapBuffers;
static __typeof__(&wglMakeCurrent) gx_wglMakeCurrent;
static __typeof__(&wglDeleteContext) gx_wglDeleteContext;
static void *gx_symbol(const char *name) {
    void *p = (void *)gx_wglGetProcAddress(name);
    return p && (uintptr_t)p > 3 && (intptr_t)p != -1 ? p : elya_platform_symbol(gx_lib, name);
}
static int gx_open(void) {
    void *gdi = elya_platform_library("gdi32.dll", NULL);
    gx_lib = elya_platform_library("opengl32.dll", NULL);
    if (!gx_lib || !gdi) return 0;
    __typeof__(&ChoosePixelFormat) choose = (__typeof__(choose))elya_platform_symbol(gdi, "ChoosePixelFormat");
    __typeof__(&SetPixelFormat) set = (__typeof__(set))elya_platform_symbol(gdi, "SetPixelFormat");
    __typeof__(&wglCreateContext) create = (__typeof__(create))elya_platform_symbol(gx_lib, "wglCreateContext");
    gx_SwapBuffers = (__typeof__(gx_SwapBuffers))elya_platform_symbol(gdi, "SwapBuffers");
    gx_wglMakeCurrent = (__typeof__(gx_wglMakeCurrent))elya_platform_symbol(gx_lib, "wglMakeCurrent");
    gx_wglDeleteContext = (__typeof__(gx_wglDeleteContext))elya_platform_symbol(gx_lib, "wglDeleteContext");
    gx_wglGetProcAddress = (__typeof__(gx_wglGetProcAddress))elya_platform_symbol(gx_lib, "wglGetProcAddress");
    if (!choose || !set || !create || !gx_SwapBuffers || !gx_wglMakeCurrent || !gx_wglDeleteContext || !gx_wglGetProcAddress) return 0;
    PIXELFORMATDESCRIPTOR f = {0};
    f.nSize = sizeof f;
    f.nVersion = 1;
    f.dwFlags = 4 | 32 | 1; /* on a window, by OpenGL, with two buffers */
    f.cColorBits = 24;
    f.cDepthBits = 24;
    gx_dc = wn_GetDC(wn_window);
    int k = choose(gx_dc, &f);
    if (!k || !set(gx_dc, k, &f)) return 0;
    gx_context = create(gx_dc);
    return gx_context && gx_wglMakeCurrent(gx_dc, gx_context);
}
static void gx_fit(void) {}
static void gx_swap(void) { gx_SwapBuffers(gx_dc); }
static void gx_close(void) {
    gx_wglMakeCurrent(NULL, NULL);
    gx_wglDeleteContext(gx_context);
}
#else
/* GLX wants a window of its own kind, so there is one within ours; the mouse and
 * the keys go through it. */
typedef struct { void *visual; unsigned long id; int screen, depth, kind; unsigned long red, green, blue; int size, bits; } GxVisual;
typedef struct { unsigned long a, b, c, border; int d, e, f; unsigned long g, h; int i; long j, k; int l; unsigned long colours, cursor; } GxAttributes;
static void *gx_context;
static unsigned long gx_window;
static void *(*gx_glXGetProcAddressARB)(const char *);
static void (*gx_glXSwapBuffers)(void *, unsigned long);
static int (*gx_glXMakeCurrent)(void *, unsigned long, void *);
static void (*gx_glXDestroyContext)(void *, void *);
static int (*gx_XResizeWindow)(void *, unsigned long, unsigned, unsigned);
static void *gx_symbol(const char *name) {
    void *p = elya_platform_symbol(gx_lib, name);
    return p ? p : gx_glXGetProcAddressARB(name);
}
static int gx_open(void) {
    void *x11 = elya_platform_library("libX11.so.6", "libX11.so");
    gx_lib = elya_platform_library("libGL.so.1", "libGL.so");
    if (!gx_lib || !x11) return 0;
    GxVisual *(*choose)(void *, int, int *);
    void *(*create)(void *, GxVisual *, void *, int);
    unsigned long (*colours)(void *, unsigned long, void *, int);
    unsigned long (*window)(void *, unsigned long, int, int, unsigned, unsigned, unsigned, int, unsigned, void *, unsigned long, GxAttributes *);
#define GX_GET(p, lib, name) *(void **)&p = elya_platform_symbol(lib, name); if (!p) return 0;
    GX_GET(choose, gx_lib, "glXChooseVisual")
    GX_GET(create, gx_lib, "glXCreateContext")
    GX_GET(gx_glXGetProcAddressARB, gx_lib, "glXGetProcAddressARB")
    GX_GET(gx_glXSwapBuffers, gx_lib, "glXSwapBuffers")
    GX_GET(gx_glXMakeCurrent, gx_lib, "glXMakeCurrent")
    GX_GET(gx_glXDestroyContext, gx_lib, "glXDestroyContext")
    GX_GET(gx_XResizeWindow, x11, "XResizeWindow")
    GX_GET(colours, x11, "XCreateColormap")
    GX_GET(window, x11, "XCreateWindow")
    /* Colours of 8 bits, two buffers, 24 of depth; with 8 bits more for a point if
     * there is one, which is what screens have. */
    int want[] = {4, 5, 8, 8, 9, 8, 10, 8, 12, 24, 11, 8, 0};
    GxVisual *v = choose(wn_display, wn_XDefaultScreen(wn_display), want);
    if (!v) {
        want[10] = 0;
        v = choose(wn_display, wn_XDefaultScreen(wn_display), want);
    }
    if (!v) return 0;
    gx_context = create(wn_display, v, NULL, 1);
    if (!gx_context) return 0;
    GxAttributes a;
    memset(&a, 0, sizeof a);
    a.colours = colours(wn_display, wn_XDefaultRootWindow(wn_display), v->visual, 0);
    gx.w = wn.shown_w;
    gx.h = wn.shown_h;
    gx_window = window(wn_display, wn_window, 0, 0, (unsigned)gx.w, (unsigned)gx.h, 0, v->depth, 1, v->visual, 8 | 8192, &a);
    wn_XMapWindow(wn_display, gx_window);
    return gx_glXMakeCurrent(wn_display, gx_window, gx_context);
}
static void gx_fit(void) {
    if (gx.w != wn.shown_w || gx.h != wn.shown_h) {
        gx.w = wn.shown_w;
        gx.h = wn.shown_h;
        if (gx.w > 0 && gx.h > 0) gx_XResizeWindow(wn_display, gx_window, (unsigned)gx.w, (unsigned)gx.h);
    }
}
static void gx_swap(void) { gx_glXSwapBuffers(wn_display, gx_window); }
static void gx_close(void) {
    gx_glXMakeCurrent(wn_display, 0, NULL);
    gx_glXDestroyContext(wn_display, gx_context);
}
#endif

static int gx_find(void) {
#define GX_FIND(r, n, a) *(void **)&gx_##n = gx_symbol("gl" #n); if (!gx_##n) return 0;
    GX_FIRST(GX_FIND)
    GX_LATER(GX_FIND)
    return 1;
}
/* A shader's program, or 0. */
static unsigned gx_program(const char *text) {
    const char *parts[2] = {"#version 330 compatibility\n", text};
    unsigned s = gx_CreateShader(0x8B30), p = 0;
    int ok = 0;
    gx_ShaderSource(s, 2, parts, NULL);
    gx_CompileShader(s);
    gx_GetShaderiv(s, 0x8B81, &ok);
    if (ok) {
        p = gx_CreateProgram();
        gx_AttachShader(p, s);
        gx_LinkProgram(p);
        gx_GetProgramiv(p, 0x8B82, &ok);
    } else if (getenv("ELYA_KERNEL_STATS")) {
        char why[2000];
        why[0] = 0;
        gx_GetShaderInfoLog(s, sizeof why, NULL, why);
        fprintf(stderr, "shader: %s\n", why);
    }
    gx_DeleteShader(s);
    return ok ? p : 0;
}
static int gx_ready(void) {
    if (!gx.tried) {
        const char *want = getenv("ELYA_GPU");
        gx.tried = 1;
        gx.on = !wn.headless && !(want && want[0] == '0' && !want[1]) && gx_open() && gx_find();
        if (gx.on) {
            /* One that knows no GLSL 3.3, such as Windows' own without a driver, is no use. */
            unsigned p = gx_program("out vec4 c;\nvoid main() { c = vec4(1.0); }\n");
            gx.on = p != 0;
            /* Near is 0 and far is w in Elya, -w and w here. */
            static const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, -1, 1};
            gx_LoadMatrixf(m);
        }
        if (getenv("ELYA_KERNEL_STATS")) {
            fprintf(stderr, "window: %s\n", gx.on ? "on the graphics card" : "drawn by the program");
        }
    }
    return gx.on;
}
/* The words a shader reads from around it, before `elya_window_shade`. */
void elya_window_word(int64_t i, int64_t x) {
    if (i >= 0 && i < GX_WORDS) gx.words[i] = x;
}
/* The arrays it reads, the same way: `n` elements at `xs`, there until the frame is drawn. */
void elya_window_array(int64_t i, int64_t n, const void *xs) {
    if (i >= 0 && i < GX_ARRAYS) {
        gx.arrays[i].xs = xs;
        gx.arrays[i].n = n;
    }
}
/* Array `i` as a picture of whole numbers on the card, 2,048 in a row: `D` doubles made floats,
 * `S` floats, `I` whole numbers that must fit in 32 bits. 0 when it cannot be. The card
 * keeps it while its bytes are the same. */
static int gx_array(int i, char kind) {
    const void *xs = gx.arrays[i].xs;
    int64_t n = gx.arrays[i].n, rows = (n + 2047) / 2048;
    if (rows > 2048) return 0;
    const uint32_t *raw = (const uint32_t *)xs;
    uint64_t mark = (uint64_t)kind;
    for (int64_t k = 0; k < (kind == 'S' ? n : 2 * n); k++) mark = (mark ^ raw[k]) * 0x100000001B3ULL ^ mark >> 29;
    gx_ActiveTexture(0x84C0 + (unsigned)i);
    if (!gx.kept[i].texture) gx_GenTextures(1, &gx.kept[i].texture);
    else if (gx.kept[i].n == n && gx.kept[i].mark == mark) {
        gx_BindTexture(0x0DE1, gx.kept[i].texture);
        return 1;
    }
    if (rows < 1) rows = 1;
    int32_t *px = calloc((size_t)rows * 2048, 4);
    if (!px) return 0;
    for (int64_t k = 0; k < n; k++) {
        if (kind == 'D') {
            float f = (float)((const double *)xs)[k];
            memcpy(&px[k], &f, 4);
        } else if (kind == 'S') {
            px[k] = ((const int32_t *)xs)[k];
        } else {
            int64_t v = ((const int64_t *)xs)[k];
            if (v > 2147483647 || v < -2147483648LL) {
                free(px);
                return 0;
            }
            px[k] = (int32_t)v;
        }
    }
    gx_BindTexture(0x0DE1, gx.kept[i].texture);
    gx_TexParameteri(0x0DE1, 0x2801, 0x2600);
    gx_TexParameteri(0x0DE1, 0x2800, 0x2600);
    gx_TexImage2D(0x0DE1, 0, 0x8235, 2048, (int)rows, 0, 0x8D94, 0x1404, px);
    free(px);
    gx.kept[i].n = n;
    gx.kept[i].mark = mark;
    return 1;
}
/* A frame of a shader, at the window's own size: 1 when it is shown, 0 when the
 * program is to make it. The text's first line says of each word whether it is a
 * Float's bits, `f`, or a whole number, `i`; then of each array what is in it. */
int64_t elya_window_shade(const char *text) {
    if (!gx_ready()) return 0;
    int32_t words[GX_WORDS];
    int n = 0, m = 0;
    for (; text[n] == 'f' || text[n] == 'i'; n++) {
        int64_t x = n < GX_WORDS ? gx.words[n] : 0;
        if (n >= GX_WORDS || (text[n] == 'i' && (x > 2147483647 || x < -2147483648LL))) return 0;
        words[n] = (int32_t)(uint32_t)(uint64_t)x;
    }
    while (text[n + m] && text[n + m] != '\n') m++;
    if (m > GX_ARRAYS) return 0;
    int k = 0;
    while (k < gx.n && strcmp(gx.made[k].text, text)) k++;
    if (k == gx.n) {
        if (k == 64) return 0;
        char *mine = malloc(strlen(text) + 1);
        if (!mine) return 0;
        strcpy(mine, text);
        gx.made[k].text = mine;
        gx.made[k].program = gx_program(text + n + m);
        if (gx.made[k].program) {
            gx.made[k].words = gx_GetUniformLocation(gx.made[k].program, "u");
            gx.made[k].size = gx_GetUniformLocation(gx.made[k].program, "size");
        }
        gx.n++;
    }
    if (!gx.made[k].program) return 0;
    if (wn.shown_w < 1 || wn.shown_h < 1) return 1;
    for (int i = 0; i < m; i++) {
        if (!gx_array(i, text[n + i])) return 0;
    }
    gx_fit();
    gx_Viewport(0, 0, (int)wn.shown_w, (int)wn.shown_h);
    gx_Disable(0x0B71);
    gx_UseProgram(gx.made[k].program);
    if (n) gx_Uniform1iv(gx.made[k].words, n, words);
    for (int i = 0; i < m; i++) {
        char name[8];
        snprintf(name, sizeof name, "a%d", i);
        gx_Uniform1i(gx_GetUniformLocation(gx.made[k].program, name), i);
        snprintf(name, sizeof name, "a%dn", i);
        gx_Uniform1i(gx_GetUniformLocation(gx.made[k].program, name), (int)gx.arrays[i].n);
    }
    gx_Uniform2f(gx.made[k].size, (float)wn.shown_w, (float)wn.shown_h);
    gx_Rectf(-1, -1, 1, 1);
    gx_UseProgram(0);
    if (m) {
        gx_ActiveTexture(0x84C0);
        gx_BindTexture(0x0DE1, 0);
    }
    gx_swap();
    return 1;
}
int64_t elya_window_card(void) { return gx_ready(); }
/* A frame as `draw.listed` gives it: seven Float32s a corner (x, y, z, w, red,
 * green, blue), and for each run of the same what it is, 0 a clear, 1 triangles, 2
 * lines, 3 points, and how many corners. */
void elya_window_list(const float *xs, const int64_t *runs, int64_t n) {
    if (!gx_ready() || wn.shown_w < 1 || wn.shown_h < 1) return;
    gx_fit();
    gx_Viewport(0, 0, (int)wn.shown_w, (int)wn.shown_h);
    gx_ClearColor(0, 0, 0, 1);
    gx_Clear(0x4100);
    gx_Enable(0x0B71);
    gx_EnableClientState(0x8074);
    gx_EnableClientState(0x8076);
    gx_VertexPointer(4, 0x1406, 28, xs);
    gx_ColorPointer(3, 0x1406, 28, xs + 4);
    float scale = (float)wn.shown_h / (float)wn.h;
    gx_LineWidth(scale < 1 ? 1 : scale);
    gx_PointSize(scale < 1 ? 1 : scale);
    int64_t at = 0;
    for (int64_t i = 0; i + 1 < n; i += 2) {
        int64_t kind = runs[i], many = runs[i + 1];
        if (kind == 0) {
            const float *c = xs + (at + many - 1) * 7 + 4;
            gx_ClearColor(c[0], c[1], c[2], 1);
            gx_Clear(0x4100);
        } else {
            gx_DepthFunc(kind == 1 ? 0x0201 : kind == 2 ? 0x0203 : 0x0207);
            gx_DepthMask(kind != 3);
            /* A driver may take no more than so many at once. */
            for (int64_t k = 0; k < many; k += 600000) {
                gx_DrawArrays(kind == 1 ? 4 : kind == 2 ? 1 : 0, (int)(at + k), (int)(many - k < 600000 ? many - k : 600000));
            }
            gx_DepthMask(1);
        }
        at += many;
    }
    gx_swap();
}
/* The program's own picture, once the window is the card's.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
static void gx_put(void) {
    gx_fit();
    gx_Viewport(0, 0, (int)wn.shown_w, (int)wn.shown_h);
    gx_Disable(0x0B71);
    gx_RasterPos2f(-1, 1);
    gx_PixelZoom((float)wn.shown_w / (float)wn.w, -(float)wn.shown_h / (float)wn.h);
    gx_DrawPixels((int)wn.w, (int)wn.h, 0x80E1, 0x1401, wn.px); /* blue, green, red */
    gx_swap();
}
static void gx_end(void) {
    if (gx.on) gx_close();
    for (int i = 0; i < gx.n; i++) free(gx.made[i].text);
    memset(&gx, 0, sizeof gx);
}
