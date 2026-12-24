// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
/* `elya run --jit` (spec 2026-12-24-elya-jit): a program that holds the
 * runtime, reads another program's IR (the text the back end writes) and runs
 * it, compiling each function when it is first called, quickly, and again,
 * well, on a second thread, once it has been called often.
 *
 * Every call of a function goes through its stub (J2), which jumps to where
 * its slot says; so a better version is in use from the next call, and as
 * Elya's loops are tail calls, from a loop's next turn.
 *
 * It is one translation unit with the runtime. LLVM is its C interface, taken
 * from the library clang itself is made of, found when this starts. */
#define ELYA_JIT
#include "runtime.c"

#ifndef _WIN32
#include <dlfcn.h>
#endif

typedef struct JxOpaque *JxRef; /* any of LLVM's references */
typedef struct {
    JxRef name;
    uint64_t address;
    uint8_t generic, target;
} JxSymbol;

#define JX_FUNCTIONS(X)                                                                          \
    X(JxRef, ContextCreate, (void))                                                              \
    X(void, ContextDispose, (JxRef))                                                             \
    X(JxRef, CreateMemoryBufferWithMemoryRangeCopy, (const char *, size_t, const char *))        \
    X(int, ParseIRInContext, (JxRef, JxRef, JxRef *, char **))                                   \
    X(void, DisposeModule, (JxRef))                                                              \
    X(void, SetTarget, (JxRef, const char *))                                                    \
    X(char *, GetDefaultTargetTriple, (void))                                                    \
    X(int, GetTargetFromTriple, (const char *, JxRef *, char **))                                \
    X(JxRef, CreateTargetMachine, (JxRef, const char *, const char *, const char *, int, int, int)) \
    X(char *, GetHostCPUName, (void))                                                            \
    X(char *, GetHostCPUFeatures, (void))                                                        \
    X(JxRef, CreatePassBuilderOptions, (void))                                                   \
    X(void, DisposePassBuilderOptions, (JxRef))                                                  \
    X(JxRef, RunPasses, (JxRef, const char *, JxRef, JxRef))                                     \
    X(char *, GetErrorMessage, (JxRef))                                                          \
    X(int, TargetMachineEmitToMemoryBuffer, (JxRef, JxRef, int, char **, JxRef *))               \
    X(JxRef, OrcCreateLLJITBuilder, (void))                                                      \
    X(JxRef, OrcCreateLLJIT, (JxRef *, JxRef))                                                   \
    X(JxRef, OrcLLJITGetMainJITDylib, (JxRef))                                                   \
    X(char, OrcLLJITGetGlobalPrefix, (JxRef))                                                    \
    X(JxRef, OrcLLJITMangleAndIntern, (JxRef, const char *))                                     \
    X(JxRef, OrcLLJITAddObjectFile, (JxRef, JxRef, JxRef))                                       \
    X(JxRef, OrcLLJITLookup, (JxRef, uint64_t *, const char *))                                  \
    X(JxRef, OrcAbsoluteSymbols, (JxSymbol *, size_t))                                           \
    X(JxRef, OrcJITDylibDefine, (JxRef, JxRef))                                                  \
    X(void, OrcJITDylibAddGenerator, (JxRef, JxRef))                                             \
    X(JxRef, OrcCreateDynamicLibrarySearchGeneratorForProcess, (JxRef *, char, void *, void *))
#define X(r, n, a) static r(*jx_##n) a;
JX_FUNCTIONS(X)
#undef X

/* The runtime's functions the back end declares, `X(name)` a line, are in
 * ELYA_JIT_NAMES, written by the compiler (`jit_names`). */

static _Noreturn void jx_fail(const char *what, const char *why) {
    fprintf(stderr, "elya: run --jit: %s%s%s\n", what, why ? ": " : "", why ? why : "");
    fflush(stderr);
    _exit(1);
}
static void jx_check(JxRef e, const char *what) {
    if (e) {
        jx_fail(what, jx_GetErrorMessage(e));
    }
}

/* ---- finding LLVM ---- */

static void *jx_library = NULL;
static void *jx_symbol(const char *name) {
#ifdef _WIN32
    return (void *)(uintptr_t)GetProcAddress((HMODULE)jx_library, name);
#else
    return dlsym(jx_library, name);
#endif
}
static int jx_open(const char *name) {
#ifdef _WIN32
    jx_library = (void *)LoadLibraryA(name);
#else
    jx_library = dlopen(name, RTLD_NOW | RTLD_GLOBAL);
#endif
    return jx_library != NULL;
}
static int jx_find_library(void) {
    const char *named = getenv("ELYA_LLVM");
    if (named && *named) {
        return jx_open(named);
    }
#ifdef _WIN32
    return jx_open("LLVM-C.dll") || jx_open("C:\\Program Files\\LLVM\\bin\\LLVM-C.dll");
#else
    char at[96];
    for (int v = 24; v >= 16; v--) {
        const char *forms[] = {"libLLVM.so.%d.1", "libLLVM-%d.so.1", "libLLVM-%d.so", "libLLVM.so.%d.0",
                               "/usr/lib/llvm-%d/lib/libLLVM.so", "/usr/lib/llvm-%d/lib/libLLVM.so.1"};
        for (size_t i = 0; i < sizeof forms / sizeof *forms; i++) {
            snprintf(at, sizeof at, forms[i], v);
            if (jx_open(at)) {
                return 1;
            }
        }
    }
    return jx_open("libLLVM.so");
#endif
}
static void jx_load(void) {
    if (!jx_find_library()) {
        jx_fail("LLVM's library was not found; ELYA_LLVM may name it, or run without --jit", NULL);
    }
#define X(r, n, a)                                                   \
    *(void **)&jx_##n = jx_symbol("LLVM" #n);                        \
    if (!jx_##n) {                                                   \
        jx_fail("LLVM's library has no `LLVM" #n "`", NULL);         \
    }
    JX_FUNCTIONS(X)
#undef X
#if defined(__x86_64__) || defined(_M_X64)
#define JX_ARCH "X86"
#elif defined(__aarch64__) || defined(_M_ARM64)
#define JX_ARCH "AArch64"
#else
#error "no JIT for this machine"
#endif
    const char *init[] = {"LLVMInitialize" JX_ARCH "TargetInfo", "LLVMInitialize" JX_ARCH "Target",
                          "LLVMInitialize" JX_ARCH "TargetMC", "LLVMInitialize" JX_ARCH "AsmPrinter"};
    for (int i = 0; i < 4; i++) {
        void (*f)(void);
        *(void **)&f = jx_symbol(init[i]);
        if (!f) {
            jx_fail("LLVM's library does not make code for this machine", NULL);
        }
        f();
    }
}

/* ---- the program's text ---- */

typedef struct {
    const char *at; /* the first character */
    size_t n;
} JxText;
enum { JX_FN = 1, JX_HELPER = 2, JX_DECL = 3, JX_CONST = 4, JX_GLOBAL = 5 };
/* A name the text defines or declares: a function of the program's, one of the
 * back end's small ones (copied into each unit that uses it), a function of
 * the runtime's, a private constant (copied too), another global. */
typedef struct {
    JxText name, text; /* without `@`; the whole of it */
    int kind;
    int slot; /* a function's */
    int *refs;
    int n_refs, refs_known;
    int lines;
} JxName;
static JxName *jx_names = NULL;
static int jx_n_names = 0, jx_names_cap = 0;
static int *jx_table = NULL; /* by hash: a name's index, or -1 */
static uint32_t jx_table_cap = 0;

/* By slot: where it is now (0 not compiled), its calls, what it is. */
static void **jx_at = NULL;
static uint32_t *jx_calls = NULL;
static int *jx_of_slot = NULL;
static uint8_t *jx_state = NULL; /* 1: has a stub; 2: compiled; 4: asked for again */
static int jx_n_slots = 0;
/* Calls before a function is compiled well; ELYA_JIT_OFTEN, for tests. */
static int jx_often = 1000;
#ifndef JX_LINES
#define JX_LINES 4000
#endif

static void *jx_grow(void *p, size_t bytes) {
    void *q = realloc(p, bytes);
    if (!q) {
        jx_fail("out of memory", NULL);
    }
    return q;
}
static int jx_name_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' ||
           c == '$' || c == '-';
}
static uint32_t jx_hash(JxText t) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < t.n; i++) {
        h = (h ^ (uint8_t)t.at[i]) * 16777619u;
    }
    return h;
}
static int jx_find(JxText t) {
    if (!jx_table_cap) {
        return -1;
    }
    for (uint32_t h = jx_hash(t);; h++) {
        int i = jx_table[h & (jx_table_cap - 1)];
        if (i < 0) {
            return -1;
        }
        if (jx_names[i].name.n == t.n && memcmp(jx_names[i].name.at, t.at, t.n) == 0) {
            return i;
        }
    }
}
static JxText jx_name_at(const char *p) { /* past an `@`; a C function's is in quotes */
    JxText t = {*p == '"' ? p + 1 : p, 0};
    p = t.at;
    while (jx_name_char(p[t.n])) {
        t.n++;
    }
    return t;
}
static void jx_add(JxText name, JxText text, int kind, int lines) {
    if (jx_n_names == jx_names_cap) {
        jx_names_cap = jx_names_cap ? 2 * jx_names_cap : 4096;
        jx_names = (JxName *)jx_grow(jx_names, (size_t)jx_names_cap * sizeof(JxName));
    }
    JxName *x = &jx_names[jx_n_names++];
    memset(x, 0, sizeof *x);
    x->name = name;
    x->text = text;
    x->kind = kind;
    x->lines = lines;
    x->slot = -1;
}
static int jx_starts(const char *p, const char *w) { return strncmp(p, w, strlen(w)) == 0; }

static void jx_read(const char *s) {
    const char *p = s;
    while (*p) {
        const char *e = strchr(p, '\n');
        e = e ? e : p + strlen(p);
        if (jx_starts(p, "define ")) {
            const char *line = p;
            int lines = 1;
            while (!(p[0] == '}' && (p[1] == '\n' || p[1] == 0))) {
                p = strchr(p, '\n');
                if (!p) {
                    jx_fail("the program's text ends in a function", NULL);
                }
                p++;
                lines++;
            }
            e = p + 1;
            JxText t = {line, (size_t)(e - line)};
            JxText n = jx_name_at((const char *)memchr(line, '@', t.n) + 1);
            int helper = jx_starts(line, "define internal") && !jx_starts(line, "define internal tailcc");
            jx_add(n, t, helper ? JX_HELPER : JX_FN, lines);
        } else if (jx_starts(p, "declare ") && memchr(p, '@', (size_t)(e - p))) {
            JxText t = {p, (size_t)(e - p)};
            jx_add(jx_name_at((const char *)memchr(p, '@', t.n) + 1), t, JX_DECL, 1);
        } else if (*p == '@') {
            JxText t = {p, (size_t)(e - p)};
            JxText n = jx_name_at(p + 1);
            int copied = strncmp(p + 1 + n.n, " = private ", 11) == 0;
            jx_add(n, t, copied ? JX_CONST : JX_GLOBAL, 1);
        }
        p = *e ? e + 1 : e;
    }
    jx_table_cap = 1024;
    while (jx_table_cap < 3u * (uint32_t)jx_n_names) {
        jx_table_cap *= 2;
    }
    jx_table = (int *)jx_grow(NULL, jx_table_cap * sizeof(int));
    memset(jx_table, -1, jx_table_cap * sizeof(int));
    for (int i = 0; i < jx_n_names; i++) {
        uint32_t h = jx_hash(jx_names[i].name);
        if (jx_find(jx_names[i].name) >= 0) {
            continue; /* a constant written twice */
        }
        while (jx_table[h & (jx_table_cap - 1)] >= 0) {
            h++;
        }
        jx_table[h & (jx_table_cap - 1)] = i;
        if (jx_names[i].kind == JX_FN) {
            jx_names[i].slot = jx_n_slots++;
        }
    }
    size_t n = (size_t)(jx_n_slots ? jx_n_slots : 1);
    jx_at = (void **)calloc(n, sizeof(void *));
    jx_calls = (uint32_t *)calloc(n, sizeof(uint32_t));
    jx_of_slot = (int *)calloc(n, sizeof(int));
    jx_state = (uint8_t *)calloc(n, 1);
    if (!jx_at || !jx_calls || !jx_of_slot || !jx_state) {
        jx_fail("out of memory", NULL);
    }
    for (int i = 0; i < jx_n_names; i++) {
        if (jx_names[i].slot >= 0) {
            jx_of_slot[jx_names[i].slot] = i;
        }
    }
}

/* What a function's or a helper's text names, each once. Read by the thread
 * that wants it, under the lock. */
#ifdef _WIN32
static CRITICAL_SECTION jx_mutex;
static CONDITION_VARIABLE jx_wake;
#define JX_LOCK() EnterCriticalSection(&jx_mutex)
#define JX_UNLOCK() LeaveCriticalSection(&jx_mutex)
#define JX_WAIT() SleepConditionVariableCS(&jx_wake, &jx_mutex, INFINITE)
#define JX_SIGNAL() WakeConditionVariable(&jx_wake)
#else
static pthread_mutex_t jx_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t jx_wake = PTHREAD_COND_INITIALIZER;
#define JX_LOCK() pthread_mutex_lock(&jx_mutex)
#define JX_UNLOCK() pthread_mutex_unlock(&jx_mutex)
#define JX_WAIT() pthread_cond_wait(&jx_wake, &jx_mutex)
#define JX_SIGNAL() pthread_cond_signal(&jx_wake)
#endif

static void jx_know_refs(int i) {
    JxName *x = &jx_names[i];
    JX_LOCK();
    if (!x->refs_known) {
        int cap = 0;
        const char *p = x->text.at, *e = p + x->text.n;
        while ((p = (const char *)memchr(p, '@', (size_t)(e - p))) != NULL) {
            JxText t = jx_name_at(p + 1);
            p = t.at + t.n;
            int k = jx_find(t), seen = k < 0;
            for (int j = 0; j < x->n_refs && !seen; j++) {
                seen = x->refs[j] == k;
            }
            if (!seen) {
                if (x->n_refs == cap) {
                    cap = cap ? 2 * cap : 8;
                    x->refs = (int *)jx_grow(x->refs, (size_t)cap * sizeof(int));
                }
                x->refs[x->n_refs++] = k;
            }
        }
        x->refs_known = 1;
    }
    JX_UNLOCK();
}

/* ---- a unit: some functions, compiled together ---- */

typedef struct {
    char *s;
    size_t n, cap;
} JxOut;
static void jx_put(JxOut *o, const char *s, size_t n) {
    if (o->n + n + 1 > o->cap) {
        o->cap = 2 * (o->n + n + 1);
        o->s = (char *)jx_grow(o->s, o->cap);
    }
    memcpy(o->s + o->n, s, n);
    o->n += n;
    o->s[o->n] = 0;
}
static void jx_puts(JxOut *o, const char *s) { jx_put(o, s, strlen(s)); }

/* `define tailcc ptr @f(ptr %a) {`: its parts. */
typedef struct {
    JxText head, params; /* `tailcc ptr `; between the parentheses */
} JxSig;
static JxSig jx_sig(const JxName *x) {
    const char *p = x->text.at + 7, *at = x->name.at - 1;
    if (jx_starts(p, "internal ")) {
        p += 9;
    }
    JxSig s;
    s.head.at = p;
    s.head.n = (size_t)(at - p);
    s.params.at = x->name.at + x->name.n + 1;
    int depth = 1;
    const char *q = s.params.at;
    while (depth) {
        depth += *q == '(' ? 1 : *q == ')' ? -1 : 0;
        q++;
    }
    s.params.n = (size_t)(q - 1 - s.params.at);
    return s;
}
/* J2: the stub of `x`. The first tier's counts; the second's are its own, and
 * inlined. */
static void jx_stub(JxOut *o, const JxName *x, int counts) {
    char t[400];
    JxSig s = jx_sig(x);
    int is_void = jx_starts(s.head.at, "tailcc void");
    jx_puts(o, counts ? "define " : "define internal ");
    jx_put(o, s.head.at, s.head.n);
    jx_puts(o, "@");
    jx_put(o, x->name.at, x->name.n);
    jx_puts(o, "(");
    jx_put(o, s.params.at, s.params.n);
    jx_puts(o, counts ? ") {\nentry:\n" : ") alwaysinline {\nentry:\n");
    if (counts) {
        snprintf(t, sizeof t,
                 "  %%jx.c = inttoptr i64 %lld to ptr\n  %%jx.n = load i32, ptr %%jx.c\n"
                 "  %%jx.m = add i32 %%jx.n, 1\n  store i32 %%jx.m, ptr %%jx.c\n"
                 "  %%jx.o = icmp eq i32 %%jx.m, %d\n  br i1 %%jx.o, label %%jx.often, label %%jx.go\n"
                 "jx.often:\n  call void @elya_jit_often(i32 %d)\n  br label %%jx.go\njx.go:\n",
                 (long long)(intptr_t)&jx_calls[x->slot], jx_often, x->slot);
        jx_puts(o, t);
    } else {
        jx_puts(o, "  br label %jx.go\njx.go:\n");
    }
    snprintf(t, sizeof t,
             "  %%jx.s = inttoptr i64 %lld to ptr\n  %%jx.p = load atomic ptr, ptr %%jx.s acquire, align 8\n"
             "  %%jx.z = icmp eq ptr %%jx.p, null\n  br i1 %%jx.z, label %%jx.need, label %%jx.to\n"
             "jx.need:\n  %%jx.q = call ptr @elya_jit_need(i32 %d)\n  br label %%jx.to\njx.to:\n"
             "  %%jx.f = phi ptr [ %%jx.p, %%jx.go ], [ %%jx.q, %%jx.need ]\n",
             (long long)(intptr_t)&jx_at[x->slot], x->slot);
    jx_puts(o, t);
    jx_puts(o, is_void ? "  musttail call " : "  %jx.r = musttail call ");
    jx_put(o, s.head.at, s.head.n);
    jx_puts(o, "%jx.f(");
    jx_put(o, s.params.at, s.params.n);
    jx_puts(o, ")\n  ret ");
    if (is_void) {
        jx_puts(o, "void\n}\n");
    } else {
        jx_put(o, s.head.at + 7, s.head.n - 7);
        jx_puts(o, "%jx.r\n}\n");
    }
}

/* The functions of a unit from `i` on: it, then those it names, those they
 * name, while there is room. */
typedef struct {
    int *in; /* names, functions first in the order found */
    int n, cap;
    uint8_t *has; /* by name: 1 defined here, 2 written here already */
} JxUnit;
static void jx_unit_add(JxUnit *u, int i) {
    if (u->n == u->cap) {
        u->cap = u->cap ? 2 * u->cap : 64;
        u->in = (int *)jx_grow(u->in, (size_t)u->cap * sizeof(int));
    }
    u->in[u->n++] = i;
    u->has[i] = 1;
}
static JxUnit jx_unit(int i, int lines, int first) {
    JxUnit u = {NULL, 0, 0, (uint8_t *)calloc((size_t)jx_n_names, 1)};
    if (!u.has) {
        jx_fail("out of memory", NULL);
    }
    jx_unit_add(&u, i);
    lines -= jx_names[i].lines;
    for (int k = 0; k < u.n && lines > 0; k++) {
        jx_know_refs(u.in[k]);
        JxName *x = &jx_names[u.in[k]];
        for (int j = 0; j < x->n_refs && lines > 0; j++) {
            int r = x->refs[j];
            JxName *y = &jx_names[r];
            if (y->kind == JX_FN && y->slot >= 0 && !u.has[r] && y->lines < lines &&
                !(first && (jx_state[y->slot] & 2))) {
                jx_unit_add(&u, r);
                lines -= y->lines;
            }
        }
    }
    return u;
}

/* Whether the unit has a kernel (spec 2026-12-24-elya-kernels): called once,
 * for many elements, so it is compiled well at once. */
static int jx_has_kernel = 0;

/* What the unit's texts name but do not define: written once each. */
static void jx_needs(JxOut *o, JxUnit *u, int i, int first) {
    jx_know_refs(i);
    JxName *x = &jx_names[i];
    for (int j = 0; j < x->n_refs; j++) {
        int r = x->refs[j];
        JxName *y = &jx_names[r];
        if (u->has[r] & 2) {
            continue;
        }
        if (y->kind == JX_FN) {
            if (first ? 0 : (u->has[r] & 1)) {
                continue; /* its own, by its own name */
            }
            u->has[r] |= 2;
            if (!first) {
                jx_stub(o, y, 0);
            } else if (!(jx_state[y->slot] & 1)) {
                jx_state[y->slot] |= 1;
                jx_stub(o, y, 1);
            } else {
                JxSig s = jx_sig(y);
                jx_puts(o, "declare ");
                jx_put(o, s.head.at, s.head.n);
                jx_puts(o, "@");
                jx_put(o, y->name.at, y->name.n);
                /* The parameters' names are not read. */
                jx_puts(o, "(");
                for (size_t k = 0; k < s.params.n; k++) {
                    if (s.params.at[k] == '%') {
                        while (k < s.params.n && s.params.at[k] != ',') {
                            k++;
                        }
                        k--;
                        continue;
                    }
                    jx_put(o, s.params.at + k, 1);
                }
                jx_puts(o, ")\n");
            }
            continue;
        }
        u->has[r] |= 2;
        if (y->kind == JX_HELPER) {
            jx_has_kernel |= first && y->name.n > 12 && memcmp(y->name.at, "elya_kernel_", 12) == 0;
            jx_put(o, y->text.at, y->text.n);
            jx_puts(o, "\n");
            jx_needs(o, u, r, first);
            y = &jx_names[r];
        } else if (y->kind == JX_GLOBAL) {
            jx_puts(o, "@");
            jx_put(o, y->name.at, y->name.n);
            jx_puts(o, " = external global i8, align 8\n");
        } else {
            jx_put(o, y->text.at, y->text.n);
            jx_puts(o, "\n");
            if (y->kind == JX_CONST) {
                jx_needs(o, u, r, first);
            }
        }
    }
}

/* ---- compiling ---- */

typedef struct {
    JxRef machine;
    const char *passes;
} JxTier;
/* Quickly, well on the second thread, and well on the program's own. */
static JxTier jx_tiers[3];
static JxRef jx_jit, jx_lib;
static char *jx_triple;
static int64_t jx_compiled[2] = {0, 0}, jx_units[2] = {0, 0}, jx_us[2] = {0, 0};

/* The text to code in the program's memory. */
static void jx_compile(const char *text, size_t n, int tier) {
    char *why = NULL;
    JxRef c = jx_ContextCreate(), m = NULL, obj = NULL;
    JxRef in = jx_CreateMemoryBufferWithMemoryRangeCopy(text, n, "unit");
    if (jx_ParseIRInContext(c, in, &m, &why)) {
        if (getenv("ELYA_JIT_DUMP")) {
            fwrite(text, 1, n, stderr);
        }
        jx_fail("LLVM does not read the program's code", why);
    }
    jx_SetTarget(m, jx_triple);
    if (jx_tiers[tier].passes) {
        JxRef o = jx_CreatePassBuilderOptions();
        jx_check(jx_RunPasses(m, jx_tiers[tier].passes, jx_tiers[tier].machine, o), "optimising");
        jx_DisposePassBuilderOptions(o);
    }
    if (jx_TargetMachineEmitToMemoryBuffer(jx_tiers[tier].machine, m, 1, &why, &obj)) {
        jx_fail("making code", why);
    }
    jx_DisposeModule(m);
    jx_ContextDispose(c);
    jx_check(jx_OrcLLJITAddObjectFile(jx_jit, jx_lib, obj), "adding code");
}
static void *jx_lookup(const char *name) {
    uint64_t a = 0;
    jx_check(jx_OrcLLJITLookup(jx_jit, &a, name), "finding code");
    return (void *)(uintptr_t)a;
}
static void jx_versioned(char *to, size_t cap, const JxName *x, int tier) {
    snprintf(to, cap, "%.*s$%d", (int)x->name.n, x->name.at, tier + 1);
}

static const char *JX_HEAD = "declare ptr @elya_jit_need(i32)\ndeclare void @elya_jit_often(i32)\n";

/* A function called for the first time: it and what it names not compiled yet,
 * up to so many lines, quickly. On the program's own thread. */
void *elya_jit_need(int32_t slot) {
    if (jx_at[slot]) {
        return jx_at[slot];
    }
    int64_t began = elya_platform_now_us();
    JxUnit u = jx_unit(jx_of_slot[slot], 1500, 1);
    JxOut o = {NULL, 0, 0};
    char name[600];
    jx_puts(&o, JX_HEAD);
    jx_has_kernel = 0;
    for (int k = 0; k < u.n; k++) {
        JxName *x = &jx_names[u.in[k]];
        /* Defined as `f$1`; every mention of `f` is its stub. */
        JxSig s = jx_sig(x);
        jx_puts(&o, "define ");
        jx_put(&o, s.head.at, s.head.n);
        jx_puts(&o, "@");
        jx_versioned(name, sizeof name, x, 0);
        jx_puts(&o, name);
        const char *rest = x->name.at + x->name.n;
        jx_put(&o, rest, (size_t)(x->text.at + x->text.n - rest));
        jx_puts(&o, "\n");
        jx_state[x->slot] |= 2;
        jx_needs(&o, &u, u.in[k], 1);
    }
    jx_compile(o.s, o.n, jx_has_kernel ? 2 : 0);
    for (int k = 0; k < u.n; k++) {
        JxName *x = &jx_names[u.in[k]];
        jx_versioned(name, sizeof name, x, 0);
        void *none = NULL, *at = jx_lookup(name);
        __atomic_compare_exchange_n(&jx_at[x->slot], &none, at, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
    }
    jx_compiled[0] += u.n;
    jx_units[0]++;
    free(o.s);
    free(u.in);
    free(u.has);
    jx_us[0] += elya_platform_now_us() - began;
    return jx_at[slot];
}

/* ---- the second thread ---- */

static int *jx_queue = NULL;
static int jx_queued = 0, jx_taken = 0, jx_queue_cap = 0;

void elya_jit_often(int32_t slot) {
    JX_LOCK();
    if (jx_queued == jx_queue_cap) {
        jx_queue_cap = jx_queue_cap ? 2 * jx_queue_cap : 256;
        jx_queue = (int *)jx_grow(jx_queue, (size_t)jx_queue_cap * sizeof(int));
    }
    jx_queue[jx_queued++] = slot;
    JX_SIGNAL();
    JX_UNLOCK();
}

/* By slot: compiled well already. This thread's own. */
static uint8_t *jx_again_done = NULL;
/* Which of a unit's functions are given out: said once, as the counts go on. */
static uint8_t *jx_share = NULL;
static int jx_shared(JxUnit *u, int k) {
    if (!jx_share) {
        jx_share = (uint8_t *)calloc((size_t)u->n, 1);
        for (int i = 0; jx_share && i < u->n; i++) {
            int slot = jx_names[u->in[i]].slot;
            jx_share[i] = i == 0 || (!jx_again_done[slot] && jx_calls[slot] >= (uint32_t)jx_often / 4);
        }
        if (!jx_share) {
            jx_fail("out of memory", NULL);
        }
    }
    return jx_share[k];
}
/* `f$2`, which the rest of the program calls: `f` of this unit. */
static void jx_give(JxOut *o, const JxName *f) {
    char name[600];
    JxSig s = jx_sig(f);
    int is_void = jx_starts(s.head.at, "tailcc void");
    jx_versioned(name, sizeof name, f, 1);
    jx_puts(o, "define ");
    jx_put(o, s.head.at, s.head.n);
    jx_puts(o, "@");
    jx_puts(o, name);
    jx_puts(o, "(");
    jx_put(o, s.params.at, s.params.n);
    jx_puts(o, is_void ? ") {\n  musttail call " : ") {\n  %jx.r = musttail call ");
    jx_put(o, s.head.at, s.head.n);
    jx_puts(o, "@");
    jx_put(o, f->name.at, f->name.n);
    jx_puts(o, "(");
    jx_put(o, s.params.at, s.params.n);
    jx_puts(o, ")\n  ret ");
    if (is_void) {
        jx_puts(o, "void\n}\n");
    } else {
        jx_put(o, s.head.at + 7, s.head.n - 7);
        jx_puts(o, "%jx.r\n}\n");
    }
}

/* J4: a function called often, with what it names inside the unit, so that
 * LLVM sees through its calls. */
static void jx_again(int slot) {
    int64_t began = elya_platform_now_us();
    JxUnit u = jx_unit(jx_of_slot[slot], JX_LINES, 0);
    JxOut o = {NULL, 0, 0};
    char name[600];
    jx_puts(&o, JX_HEAD);
    for (int k = 0; k < u.n; k++) {
        JxName *x = &jx_names[u.in[k]];
        JxSig s = jx_sig(x);
        jx_puts(&o, "define internal ");
        jx_put(&o, s.head.at, (size_t)(x->text.at + x->text.n - s.head.at));
        jx_puts(&o, "\n");
        jx_needs(&o, &u, u.in[k], 0);
    }
    /* The rest of the program is given it, and those of them called often too:
     * no other unit need be made for them. */
    for (int k = 0; k < u.n; k++) {
        if (jx_shared(&u, k)) {
            jx_give(&o, &jx_names[u.in[k]]);
        }
    }
    jx_compile(o.s, o.n, 1);
    for (int k = 0; k < u.n; k++) {
        JxName *x = &jx_names[u.in[k]];
        if (jx_shared(&u, k)) {
            jx_again_done[x->slot] = 1;
            jx_versioned(name, sizeof name, x, 1);
            __atomic_store_n(&jx_at[x->slot], jx_lookup(name), __ATOMIC_RELEASE);
            jx_compiled[1]++;
        }
    }
    free(jx_share);
    jx_share = NULL;
    jx_units[1]++;
    free(o.s);
    free(u.in);
    free(u.has);
    jx_us[1] += elya_platform_now_us() - began;
}

static void jx_second(void *arg) {
    (void)arg;
    jx_again_done = (uint8_t *)calloc((size_t)jx_n_slots + 1, 1);
    if (!jx_again_done) {
        return;
    }
    for (;;) {
        JX_LOCK();
        while (jx_taken == jx_queued) {
            JX_WAIT();
        }
        /* The one called most of those asked for. */
        int best = jx_taken;
        for (int i = jx_taken + 1; i < jx_queued; i++) {
            if (jx_calls[jx_queue[i]] > jx_calls[jx_queue[best]]) {
                best = i;
            }
        }
        int slot = jx_queue[best];
        jx_queue[best] = jx_queue[jx_taken++];
        JX_UNLOCK();
        if (!jx_again_done[slot]) {
            jx_again(slot);
        }
    }
}

void elya_jit_report(void) {
    fprintf(stderr, "elya-jit: %lld functions in %lld units, %lld ms; %lld again, %lld ms\n",
            (long long)jx_compiled[0], (long long)jx_units[0], (long long)(jx_us[0] / 1000),
            (long long)jx_compiled[1], (long long)(jx_us[1] / 1000));
}

/* ---- beginning ---- */

static JxRef jx_machine(int level) {
    char *why = NULL;
    JxRef target = NULL;
    if (jx_GetTargetFromTriple(jx_triple, &target, &why)) {
        jx_fail("no code for this machine", why);
    }
#ifdef _WIN32
    int model = 6; /* large: the program's memory may be far from this one's */
#else
    int model = 1; /* as a JIT's */
#endif
    return jx_CreateTargetMachine(target, jx_triple, jx_GetHostCPUName(), jx_GetHostCPUFeatures(), level,
                                  2 /* position independent */, model);
}

#define X(n) extern char jx_at_##n[] __asm__(JX_PREFIX #n);
#ifdef __APPLE__
#define JX_PREFIX "_"
#else
#define JX_PREFIX ""
#endif
#include ELYA_JIT_NAMES
#undef X
#ifdef _WIN32
extern char jx_chkstk[] __asm__("__chkstk");
#endif

static void jx_define_runtime(void) {
    static const struct {
        const char *name;
        void *at;
    } own[] = {
#define X(n) {#n, (void *)jx_at_##n},
#include ELYA_JIT_NAMES
#undef X
        {"elya_jit_need", (void *)(uintptr_t)elya_jit_need},
        {"elya_jit_often", (void *)(uintptr_t)elya_jit_often},
#ifdef _WIN32
        {"__chkstk", (void *)jx_chkstk},
        {"memset", (void *)(uintptr_t)memset},
        {"memcpy", (void *)(uintptr_t)memcpy},
        {"memmove", (void *)(uintptr_t)memmove},
#endif
    };
    enum { N = sizeof own / sizeof *own };
    JxSymbol *s = (JxSymbol *)jx_grow(NULL, N * sizeof(JxSymbol));
    for (int i = 0; i < N; i++) {
        s[i].name = jx_OrcLLJITMangleAndIntern(jx_jit, own[i].name);
        s[i].address = (uint64_t)(uintptr_t)own[i].at;
        s[i].generic = 1 | 4; /* exported, may be called */
        s[i].target = 0;
    }
    jx_check(jx_OrcJITDylibDefine(jx_lib, jx_OrcAbsoluteSymbols(s, N)), "naming the runtime");
    free(s);
    JxRef process = NULL;
    jx_check(jx_OrcCreateDynamicLibrarySearchGeneratorForProcess(&process, jx_OrcLLJITGetGlobalPrefix(jx_jit),
                                                                 NULL, NULL),
             "looking in the process");
    jx_OrcJITDylibAddGenerator(jx_lib, process);
}

/* The globals of the program that are not copied, and its entry.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
static void jx_first_unit(void) {
    JxOut o = {NULL, 0, 0};
    JxUnit u = {NULL, 0, 0, (uint8_t *)calloc((size_t)jx_n_names, 1)};
    jx_puts(&o, JX_HEAD);
    for (int i = 0; i < jx_n_names; i++) {
        JxName *x = &jx_names[i];
        if (x->kind == JX_GLOBAL) {
            const char *p = x->text.at, *e = p + x->text.n, *in = strstr(p, " = internal ");
            if (strstr(p, " = external ") == p + 1 + x->name.n) {
                continue; /* the runtime's */
            }
            if (in == p + 1 + x->name.n) {
                jx_put(&o, p, (size_t)(in + 3 - p));
                jx_put(&o, in + 12, (size_t)(e - in - 12));
            } else {
                jx_put(&o, p, x->text.n);
            }
            jx_puts(&o, "\n");
            u.has[i] = 3;
        }
    }
    const char *own[] = {"elya_entry", "main"};
    for (int k = 0; k < 2; k++) {
        JxText t = {own[k], strlen(own[k])};
        int i = jx_find(t);
        if (i < 0) {
            jx_fail("the program has no entry", NULL);
        }
        JxName *x = &jx_names[i];
        u.has[i] = 3;
        jx_put(&o, x->text.at, x->text.n);
        jx_puts(&o, "\n");
        jx_needs(&o, &u, i, 1);
    }
    jx_compile(o.s, o.n, 0);
    free(o.s);
    free(u.has);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        jx_fail("no program", NULL);
    }
    int count = 0;
    char **args = elya_platform_args(argc - 1, argv + 1, &count);
    FILE *f = count > 0 ? (FILE *)elya_platform_path_open(args[0]) : NULL;
    if (!f) {
        jx_fail("cannot read", argv[1]);
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *text = (char *)jx_grow(NULL, (size_t)n + 1);
    if (fread(text, 1, (size_t)n, f) != (size_t)n) {
        jx_fail("cannot read", argv[1]);
    }
    fclose(f);
    text[n] = 0;
#ifdef _WIN32
    InitializeCriticalSection(&jx_mutex);
    InitializeConditionVariable(&jx_wake);
#endif
    const char *often = getenv("ELYA_JIT_OFTEN");
    if (often && atoi(often) > 0) {
        jx_often = atoi(often);
    }
    jx_load();
    jx_triple = jx_GetDefaultTargetTriple();
    jx_read(text);
    jx_tiers[0].machine = jx_machine(0);
    jx_tiers[1].machine = jx_machine(2);
    jx_tiers[2].machine = jx_machine(2);
    jx_tiers[1].passes = jx_tiers[2].passes = "default<O2>";
    jx_check(jx_OrcCreateLLJIT(&jx_jit, jx_OrcCreateLLJITBuilder()), "beginning");
    jx_lib = jx_OrcLLJITGetMainJITDylib(jx_jit);
    jx_define_runtime();
    jx_first_unit();
    elya_platform_spawn(jx_second, NULL);
    int (*entry)(int, char **);
    *(void **)&entry = jx_lookup("main");
    int status = entry(argc - 1, argv + 1);
    elya_platform_exit(status);
    return status;
}
