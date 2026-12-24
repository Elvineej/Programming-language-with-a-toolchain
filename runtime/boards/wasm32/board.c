// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
/* WebAssembly's platform (spec 2026-12-13-elya-webassembly W2): the host, a
 * JavaScript loader (run.mjs here, or a page), gives writing, stopping and
 * the clock as imports from the module `elya`; the heap is the module's own
 * memory past its static data, grown at the start. No C library. */
#include <stddef.h>
#include <stdint.h>

__attribute__((import_module("elya"), import_name("write"))) void elya_host_write(int stream, const char *p, size_t n);
__attribute__((import_module("elya"), import_name("exit"))) void elya_host_exit(int code);
__attribute__((import_module("elya"), import_name("now_ms"))) double elya_host_now_ms(void);

/* A window is a canvas of the page's (spec 2026-12-24-elya-window N4). A module
 * asks for these only when its program has one. */
__attribute__((import_module("elya"), import_name("open"))) void elya_host_open(const char *title, int w, int h);
__attribute__((import_module("elya"), import_name("show"))) void elya_host_show(const int64_t *px, int w, int h);
__attribute__((import_module("elya"), import_name("input"))) double elya_host_input(int k);
/* The page's graphics card (spec 2026-12-24-elya-shader). */
__attribute__((import_module("elya"), import_name("card"))) int elya_host_card(void);
__attribute__((import_module("elya"), import_name("shade"))) int elya_host_shade(const char *text, const int32_t *words, int n);
__attribute__((import_module("elya"), import_name("array"))) int elya_host_array(int i, const void *xs, int n, int kind);
__attribute__((import_module("elya"), import_name("list"))) void elya_host_list(const float *xs, int n, const int64_t *runs, int m);

void elya_heap_init(void *base, size_t bytes);
/* The generated `main` takes the arguments; WebAssembly gives none. */
int main(int argc, char **argv);

void elya_platform_exit(int code) {
    elya_host_exit(code);
    __builtin_trap(); /* the host's exit does not come back */
}

void elya_platform_write(int stream, const char *p, size_t n) { elya_host_write(stream, p, n); }

int64_t elya_platform_now_ms(void) { return (int64_t)elya_host_now_ms(); }

/* No way to block: a busy wait on the host's clock. */
void elya_platform_sleep_ms(int64_t ms) {
    int64_t end = elya_platform_now_ms() + ms;
    while (elya_platform_now_ms() < end) {
    }
}

/* No interrupts. */
int elya_platform_irq(int op, int64_t n) {
    (void)op;
    (void)n;
    return -2;
}

/* What `time.later` left to be run once the program has given way to the page. */
void *elya_page_next;
static void (*page_call)(void *);
void elya_time_later(void *f, void (*call)(void *)) {
    elya_page_next = f;
    page_call = call;
}
void elya_gc_push(void *root);
void elya_gc_pop(void);
/* One frame: what was left to be run, which may leave more. Whether it did. */
__attribute__((export_name("elya_frame"))) int elya_wasm_frame(void) {
    void *f = elya_page_next;
    if (f) {
        elya_gc_push(f);
        elya_page_next = 0;
        page_call(f);
        elya_gc_pop();
    }
    return elya_page_next != 0;
}
static int64_t page_w, page_h;
int64_t elya_window_open(const char *title, int64_t w, int64_t h) {
    page_w = w;
    page_h = h;
    elya_host_open(title, (int)w, (int)h);
    return 0;
}
int64_t elya_window_next(void) { return 1; }
int64_t elya_window_input(int64_t k) { return (int64_t)elya_host_input((int)k); }
void elya_window_show(const int64_t *xs) { elya_host_show(xs, (int)page_w, (int)page_h); }
void elya_window_close(void) {}
int64_t elya_window_card(void) { return elya_host_card(); }
void elya_window_list(const float *xs, const int64_t *runs, int64_t n) {
    int64_t corners = 0;
    for (int64_t i = 0; i + 1 < n; i += 2) {
        corners += runs[i + 1];
    }
    elya_host_list(xs, (int)(corners * 7), runs, (int)n);
}
/* As `elya_window_shade` of runtime/opengl.c. */
#define PAGE_WORDS 256
static int64_t page_words[PAGE_WORDS];
void elya_window_word(int64_t i, int64_t x) {
    if (i >= 0 && i < PAGE_WORDS) {
        page_words[i] = x;
    }
}
static struct { const void *xs; int64_t n; } page_arrays[8];
void elya_window_array(int64_t i, int64_t n, const void *xs) {
    if (i >= 0 && i < 8) {
        page_arrays[i].xs = xs;
        page_arrays[i].n = n;
    }
}
int64_t elya_window_shade(const char *text) {
    static int32_t words[PAGE_WORDS];
    int n = 0;
    for (; text[n] == 'f' || text[n] == 'i'; n++) {
        if (n >= PAGE_WORDS || (text[n] == 'i' && (page_words[n] > 2147483647 || page_words[n] < -2147483648LL))) {
            return 0;
        }
        words[n] = (int32_t)(uint32_t)(uint64_t)page_words[n];
    }
    int m = 0;
    for (; text[n + m] && text[n + m] != '\n'; m++) {
        if (m >= 8 || !elya_host_array(m, page_arrays[m].xs, (int)page_arrays[m].n, text[n + m])) {
            return 0;
        }
    }
    return elya_host_shade(text + n + m, words, n);
}

extern unsigned char __heap_base[];

/* The heap: a gibibyte of the module's memory past its data and stack. */
__attribute__((export_name("_start"))) void elya_wasm_start(void) {
    size_t have = __builtin_wasm_memory_size(0) * 65536u;
    size_t want = (size_t)1 << 30;
    if (have < want) {
        if (__builtin_wasm_memory_grow(0, (want - have + 65535u) / 65536u) == (size_t)-1) {
            want = have;
        }
    }
    size_t base = ((size_t)__heap_base + 15u) & ~(size_t)15u;
    elya_heap_init((void *)base, want - base);
    int code = main(0, 0);
    if (elya_page_next && code == 0) {
        return; /* the page goes on with elya_frame */
    }
    elya_platform_exit(code);
}

/* The 128-bit product the overflow checks use (compiler-rt's, which a
 * wasm32 toolchain may not ship): the low 128 bits of a * b. */
typedef unsigned __int128 elya_u128;
/* 128-bit shifts, which wasm32 code calls for `unsigned __int128` (the
 * runtime's Float128, spec 2026-12-19-elya-float128): written on 64-bit
 * halves, so they do not call themselves. */
typedef union { elya_u128 all; struct { uint64_t lo, hi; } s; } elya_twords;
__int128 __ashlti3(__int128 a, int b) {
    elya_twords x, r;
    x.all = (elya_u128)a;
    if (b == 0) return a;
    if (b >= 64) { r.s.lo = 0; r.s.hi = x.s.lo << (b - 64); }
    else { r.s.lo = x.s.lo << b; r.s.hi = (x.s.hi << b) | (x.s.lo >> (64 - b)); }
    return (__int128)r.all;
}
__int128 __lshrti3(__int128 a, int b) {
    elya_twords x, r;
    x.all = (elya_u128)a;
    if (b == 0) return a;
    if (b >= 64) { r.s.hi = 0; r.s.lo = x.s.hi >> (b - 64); }
    else { r.s.hi = x.s.hi >> b; r.s.lo = (x.s.lo >> b) | (x.s.hi << (64 - b)); }
    return (__int128)r.all;
}
__int128 __multi3(__int128 a, __int128 b) {
    elya_u128 ua = (elya_u128)a, ub = (elya_u128)b;
    uint64_t al = (uint64_t)ua, ah = (uint64_t)(ua >> 64), bl = (uint64_t)ub, bh = (uint64_t)(ub >> 64);
    uint64_t a0 = al & 0xffffffffu, a1 = al >> 32, b0 = bl & 0xffffffffu, b1 = bl >> 32;
    uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    uint64_t mid = (p00 >> 32) + (p01 & 0xffffffffu) + (p10 & 0xffffffffu);
    uint64_t lo = (p00 & 0xffffffffu) | (mid << 32);
    uint64_t hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32) + al * bh + ah * bl;
    return (__int128)(((elya_u128)hi << 64) | lo);
}
