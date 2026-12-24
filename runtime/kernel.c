/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* Kernels (spec 2026-12-24-elya-kernels): the elements of an array, each made
 * on its own, by every core of this computer, or by a graphics card.
 *
 * `chunk(from, to, env, out)` makes elements [from, to). It allocates nothing
 * and calls nothing of the runtime but `elya_kernel_stop`, where an element
 * stops the program; the answer is then 0, and the program makes the array
 * again one element after another, which stops where it should, with its own
 * message. */

#include <setjmp.h>

#if defined(_WIN32) && defined(__x86_64__)
/* No unwinding: the frames between are a kernel's, with nothing to undo. */
typedef void *KnJump[5];
#define KN_SET(b) __builtin_setjmp(b)
#define KN_JUMP(b) __builtin_longjmp(b, 1)
#elif defined(_WIN32)
typedef jmp_buf KnJump;
#define KN_SET(b) setjmp(b)
#define KN_JUMP(b) longjmp(b, 1)
#else
typedef jmp_buf KnJump;
#define KN_SET(b) _setjmp(b)
#define KN_JUMP(b) _longjmp(b, 1)
#endif

typedef void (*KnChunk)(int64_t, int64_t, int64_t *, void *);
static __thread KnJump kn_back;

void elya_kernel_stop(void) { KN_JUMP(kn_back); }

static __attribute__((noinline)) int kn_try(KnChunk f, int64_t from, int64_t to, int64_t *env, void *out) {
    if (KN_SET(kn_back)) {
        return 0;
    }
    f(from, to, env, out);
    return 1;
}

/* ---- the cores ---- */

/* Elements given out a step at a time. It outlives the call when an element
 * stops: the others may never end, as the program's own loop would not have
 * come to them. */
typedef struct {
    KnChunk f;
    int64_t *env;
    char *out;       /* element 0's place; of a sum, NULL */
    int64_t first, n, step;
    int64_t next;    /* the next element not taken */
    int64_t stopped; /* an element stopped the program */
    int64_t busy;    /* threads not finished */
    void *signal;
    int64_t (*sums)[3]; /* a sum's, by step */
    int64_t words[64];
} KnWork;

static int kn_step(KnWork *w, int64_t from, int64_t to) {
    return kn_try(w->f, from, to, w->env, w->sums ? (void *)w->sums[(from - w->first) / w->step] : w->out);
}
static void kn_worker(void *arg) {
    KnWork *w = (KnWork *)arg;
    for (;;) {
        int64_t from = __atomic_fetch_add(&w->next, w->step, __ATOMIC_RELAXED);
        if (from >= w->n || __atomic_load_n(&w->stopped, __ATOMIC_RELAXED)) {
            break;
        }
        if (!kn_step(w, from, w->n - from < w->step ? w->n : from + w->step)) {
            __atomic_store_n(&w->stopped, 1, __ATOMIC_RELEASE);
            elya_platform_wake(w->signal);
            break;
        }
    }
    elya_platform_less(w->signal, &w->busy); /* the last use of `w` */
}
static int kn_ready(void *arg) {
    KnWork *w = (KnWork *)arg;
    return __atomic_load_n(&w->stopped, __ATOMIC_ACQUIRE) || w->busy == 0;
}
/* A sum goes on from `total`: 0 where the program's own would have gone out
 * of range on the way. */
static int kn_add(int64_t *total, const int64_t s[3]) {
    int64_t t;
    if (__builtin_add_overflow(*total, s[1], &t) || __builtin_add_overflow(*total, s[2], &t)) {
        return 0;
    }
    *total += s[0];
    return 1;
}

static int64_t kn_cores(void) {
    static int64_t cores = 0;
    if (!cores) {
        const char *s = getenv("ELYA_THREADS");
        int64_t n = s ? atoll(s) : 0;
        cores = n > 0 ? n : elya_platform_cores();
        cores = cores < 1 ? 1 : cores > 256 ? 256 : cores;
    }
    return cores;
}

static int64_t kn_on_cores(KnChunk f, int64_t done, int64_t n, int64_t *env, char *out, int64_t *total,
                           int64_t *used) {
    /* This thread begins alone, and learns how long an element takes: a
     * thread is worth starting for more than it costs, about 50 us. */
    int64_t from = done, k = 1, began = elya_platform_now_us(), took = 0, sum[3];
    *used = 1;
    while (done < n) {
        int64_t to = n - done < k ? n : done + k;
        if (!kn_try(f, done, to, env, total ? (void *)sum : out) || (total && !kn_add(total, sum))) {
            return 0;
        }
        done = to;
        took = elya_platform_now_us() - began;
        if (took >= 60 && kn_cores() > 1 && (double)(n - done) * (double)took / (double)(done - from) > 250.0) {
            break;
        }
        k *= 2;
    }
    if (done == n) {
        return 1;
    }
    double left = (double)(n - done) * (double)took / (double)(done - from);
    int64_t threads = left / 100.0 < (double)kn_cores() ? (int64_t)(left / 100.0) : kn_cores();
    threads = threads < 2 ? 2 : threads;
    int64_t step = (n - done) / (threads * 16);
    step = step < 1 ? 1 : step;
    KnWork *w = (KnWork *)calloc(1, sizeof *w);
    int64_t steps = (n - done + step - 1) / step;
    void *signal = elya_platform_signal();
    int64_t(*sums)[3] = total ? (int64_t(*)[3])calloc((size_t)steps, sizeof *sums) : NULL;
    if (!w || !signal || (total && !sums)) {
        return 0; /* the program's own loop, then */
    }
    memcpy(w->words, env, sizeof w->words);
    w->f = f;
    w->env = w->words;
    w->out = out;
    w->first = w->next = done;
    w->n = n;
    w->step = step;
    w->signal = signal;
    w->sums = sums;
    w->busy = threads;
    int64_t started = 0;
    while (started < threads && elya_platform_start(kn_worker, w)) {
        started++;
    }
    for (int64_t i = started; i < threads; i++) {
        if (i == 0) {
            kn_worker(w); /* none could be started */
        } else {
            elya_platform_less(signal, &w->busy);
        }
    }
    elya_platform_wait(signal, kn_ready, w);
    *used = started;
    if (__atomic_load_n(&w->stopped, __ATOMIC_ACQUIRE)) {
        return 0;
    }
    int64_t made = 1;
    for (int64_t i = 0; total && i < steps && made; i++) {
        made = kn_add(total, sums[i]);
    }
    elya_platform_signal_end(signal);
    free(sums);
    free(w);
    return made;
}

/* ---- the card, through OpenCL, found when it is first wanted ---- */

typedef struct KnClOpaque *KnCl; /* any of its handles */
#ifdef _WIN32
#define KN_API __stdcall
#else
#define KN_API
#endif
#define KN_FUNCTIONS(X)                                                                                   \
    X(int32_t, clGetPlatformIDs, (uint32_t, KnCl *, uint32_t *))                                          \
    X(int32_t, clGetDeviceIDs, (KnCl, uint64_t, uint32_t, KnCl *, uint32_t *))                            \
    X(int32_t, clGetDeviceInfo, (KnCl, uint32_t, size_t, void *, size_t *))                               \
    X(KnCl, clCreateContext, (const intptr_t *, uint32_t, const KnCl *, void *, void *, int32_t *))       \
    X(KnCl, clCreateCommandQueue, (KnCl, KnCl, uint64_t, int32_t *))                                      \
    X(KnCl, clCreateProgramWithSource, (KnCl, uint32_t, const char **, const size_t *, int32_t *))        \
    X(int32_t, clBuildProgram, (KnCl, uint32_t, const KnCl *, const char *, void *, void *))              \
    X(int32_t, clGetProgramBuildInfo, (KnCl, KnCl, uint32_t, size_t, void *, size_t *))                   \
    X(KnCl, clCreateKernel, (KnCl, const char *, int32_t *))                                              \
    X(int32_t, clSetKernelArg, (KnCl, uint32_t, size_t, const void *))                                    \
    X(KnCl, clCreateBuffer, (KnCl, uint64_t, size_t, void *, int32_t *))                                  \
    X(int32_t, clEnqueueNDRangeKernel,                                                                    \
      (KnCl, KnCl, uint32_t, const size_t *, const size_t *, const size_t *, uint32_t, const KnCl *, KnCl *)) \
    X(int32_t, clEnqueueReadBuffer,                                                                       \
      (KnCl, KnCl, uint32_t, size_t, size_t, void *, uint32_t, const KnCl *, KnCl *))                     \
    X(int32_t, clFinish, (KnCl))                                                                          \
    X(int32_t, clReleaseMemObject, (KnCl))
#define X(r, n, a) static r(KN_API *kn_##n) a;
KN_FUNCTIONS(X)
#undef X

static int kn_card = -1; /* 1 there is one, 0 there is none */
static int kn_card_doubles = 0, kn_card_exact = 0;
static KnCl kn_device, kn_context, kn_queue;
static char kn_card_name[128];

static int kn_find_card(void) {
    const char *want = getenv("ELYA_GPU"); /* 0: none; any: a device of any kind */
    if (want && strcmp(want, "0") == 0) {
        return 0;
    }
    void *lib = elya_platform_library(
#ifdef _WIN32
        "OpenCL.dll", NULL
#elif defined(__APPLE__)
        "/System/Library/Frameworks/OpenCL.framework/OpenCL", NULL
#else
        "libOpenCL.so.1", "libOpenCL.so"
#endif
    );
    if (!lib) {
        return 0;
    }
#define X(r, n, a)                                           \
    *(void **)&kn_##n = elya_platform_symbol(lib, #n);       \
    if (!kn_##n) {                                           \
        return 0;                                            \
    }
    KN_FUNCTIONS(X)
#undef X
    KnCl platforms[16];
    uint32_t np = 0;
    if (kn_clGetPlatformIDs(16, platforms, &np) != 0) {
        return 0;
    }
    uint64_t kinds = want && strcmp(want, "any") == 0 ? 0xFFFFFFFFu : (1u << 2) | (1u << 3);
    int best = -1;
    for (uint32_t p = 0; p < np && p < 16; p++) {
        KnCl ds[16];
        uint32_t nd = 0;
        if (kn_clGetDeviceIDs(platforms[p], kinds, 16, ds, &nd) != 0) {
            continue;
        }
        for (uint32_t d = 0; d < nd && d < 16; d++) {
            uint64_t fp64 = 0, single = 0;
            uint32_t units = 0, unified = 0;
            kn_clGetDeviceInfo(ds[d], 0x1032, sizeof fp64, &fp64, NULL);     /* DOUBLE_FP_CONFIG */
            kn_clGetDeviceInfo(ds[d], 0x101B, sizeof single, &single, NULL); /* SINGLE_FP_CONFIG */
            kn_clGetDeviceInfo(ds[d], 0x1002, sizeof units, &units, NULL);   /* MAX_COMPUTE_UNITS */
            kn_clGetDeviceInfo(ds[d], 0x1035, sizeof unified, &unified, NULL); /* HOST_UNIFIED_MEMORY */
            int score = (fp64 ? 2 : 0) + (unified ? 0 : 1); /* doubles, then a card of its own */
            if (score > best) {
                best = score;
                kn_device = ds[d];
                kn_card_doubles = fp64 != 0;
                kn_card_exact = (single & (1u << 7)) != 0;
            }
        }
    }
    if (best < 0) {
        return 0;
    }
    int32_t bad = 0;
    kn_context = kn_clCreateContext(NULL, 1, &kn_device, NULL, NULL, &bad);
    if (!kn_context || bad) {
        return 0;
    }
    kn_queue = kn_clCreateCommandQueue(kn_context, kn_device, 0, &bad);
    if (!kn_queue || bad) {
        return 0;
    }
    kn_clGetDeviceInfo(kn_device, 0x102B, sizeof kn_card_name - 1, kn_card_name, NULL);
    return 1;
}

/* The kernels built for the card, by their text. */
typedef struct {
    const char *text;
    KnCl kernel; /* NULL: it cannot be built */
} KnBuilt;
static KnBuilt *kn_built = NULL;
static int kn_n_built = 0;

static KnCl kn_kernel(const char *text) {
    for (int i = 0; i < kn_n_built; i++) {
        if (kn_built[i].text == text) {
            return kn_built[i].kernel;
        }
    }
    KnBuilt *more = (KnBuilt *)realloc(kn_built, (size_t)(kn_n_built + 1) * sizeof(KnBuilt));
    if (!more) {
        return NULL;
    }
    kn_built = more;
    const char *source = strchr(text, '\n') + 1;
    int32_t bad = 0;
    KnCl kernel = NULL, program = kn_clCreateProgramWithSource(kn_context, 1, &source, NULL, &bad);
    if (program && !bad) {
        bad = kn_clBuildProgram(program, 1, &kn_device,
                                kn_card_exact ? "-cl-fp32-correctly-rounded-divide-sqrt" : "", NULL, NULL);
        if (bad && getenv("ELYA_KERNEL_STATS")) {
            static char log[4096];
            kn_clGetProgramBuildInfo(program, kn_device, 0x1183, sizeof log - 1, log, NULL);
            fprintf(stderr, "elya-kernel: the card's compiler: %s\n", log);
        }
        if (!bad) {
            kernel = kn_clCreateKernel(program, "k", &bad);
            if (bad) {
                kernel = NULL;
            }
        }
    }
    kn_built[kn_n_built].text = text;
    kn_built[kn_n_built++].kernel = kernel;
    return kernel;
}

/* 1 made, 0 an element stops the program, -1 not on a card. */
static int kn_on_card(const char *text, int64_t n, int64_t w, int64_t *env, void *out) {
    if (kn_card < 0) {
        kn_card = kn_find_card();
    }
    if (!kn_card || (text[0] == 'D' && !kn_card_doubles)) {
        return -1;
    }
    KnCl k = kn_kernel(text);
    if (!k) {
        return -1;
    }
    enum { READ = 1u << 2, WRITE = 1u << 1, COPY = 1u << 5, BOTH = 1u << 0 };
    KnCl held[66];
    int n_held = 0, answer = -1;
    int32_t bad = 0, stopped = 0;
    uint32_t arg = 0;
    KnCl result = held[n_held++] = kn_clCreateBuffer(kn_context, WRITE, (size_t)(n * w), NULL, &bad);
    if (!result || bad) {
        return -1;
    }
    KnCl flag = kn_clCreateBuffer(kn_context, BOTH | COPY, sizeof stopped, &stopped, &bad);
    if (!flag || bad) {
        goto done;
    }
    held[n_held++] = flag;
    int64_t base = 0;
    bad |= kn_clSetKernelArg(k, arg++, sizeof result, &result);
    uint32_t base_arg = arg++;
    bad |= kn_clSetKernelArg(k, arg++, sizeof flag, &flag);
    const char *sig = text + 2;
    for (int i = 0; sig[i] != '\n'; i++) {
        if (sig[i] == 'w') {
            bad |= kn_clSetKernelArg(k, arg++, sizeof(int64_t), &env[i]);
        } else {
            int64_t *a = (int64_t *)(intptr_t)env[i];
            size_t bytes = (size_t)a[1] * (size_t)(sig[i] - '0');
            int32_t no = 0;
            /* A buffer of nothing is an error: one word, never read. */
            KnCl b = kn_clCreateBuffer(kn_context, READ | COPY, bytes ? bytes : 8, bytes ? &a[3] : &a[0], &no);
            if (!b || no) {
                goto done;
            }
            held[n_held++] = b;
            bad |= kn_clSetKernelArg(k, arg++, sizeof b, &b);
            bad |= kn_clSetKernelArg(k, arg++, sizeof(int64_t), &a[1]);
        }
    }
    /* In pieces: a card that also draws the screen is not kept from it, and
     * the system does not take a long piece for a hang. */
    int64_t piece = 1 << 16;
    while (base < n && !bad) {
        size_t count = (size_t)(n - base < piece ? n - base : piece), offset = 0;
        int64_t began = elya_platform_now_us();
        /* `out` begins at `base`, by a global offset taken off `base` again. */
        offset = (size_t)base;
        int64_t zero = 0;
        bad |= kn_clSetKernelArg(k, base_arg, sizeof zero, &zero);
        bad |= kn_clEnqueueNDRangeKernel(kn_queue, k, 1, &offset, &count, NULL, 0, NULL, NULL);
        bad |= kn_clFinish(kn_queue);
        base += (int64_t)count;
        if (elya_platform_now_us() - began < 50000 && piece < ((int64_t)1 << 40)) {
            piece *= 4;
        }
    }
    if (!bad) {
        bad |= kn_clEnqueueReadBuffer(kn_queue, flag, 1, 0, sizeof stopped, &stopped, 0, NULL, NULL);
        if (!bad && !stopped) {
            bad |= kn_clEnqueueReadBuffer(kn_queue, result, 1, 0, (size_t)(n * w), out, 0, NULL, NULL);
        }
        answer = bad ? -1 : !stopped;
    }
done:
    for (int i = 0; i < n_held; i++) {
        kn_clReleaseMemObject(held[i]);
    }
    return answer;
}

/* ELYA_KERNELS=0: every loop is the program's own, for tests. */
static int kn_none(void) {
    static int none = -1;
    if (none < 0) {
        const char *s = getenv("ELYA_KERNELS");
        none = s && strcmp(s, "0") == 0;
    }
    return none;
}

static void kn_said(int64_t n, int on_card, int64_t used, int64_t began, int made) {
    if (!getenv("ELYA_KERNEL_STATS")) {
        return;
    }
    fprintf(stderr, "elya-kernel: %lld elements on ", (long long)n);
    if (on_card) {
        fprintf(stderr, "%s", kn_card_name);
    } else {
        fprintf(stderr, "%lld thread%s", (long long)used, used == 1 ? "" : "s");
    }
    fprintf(stderr, ", %lld us%s\n", (long long)(elya_platform_now_us() - began), made ? "" : ", stopped");
}

/* Whether elements [from, to) were made: after `array`'s own (`how` 0; it has
 * room), or in the place of its own (1, only for elements of one number). What the kernel reads is in `env`,
 * held by the program, which allocates nothing meanwhile. */
int64_t elya_kernel_run(int64_t how, void *array, int64_t from, int64_t to, int64_t size, int64_t each, KnChunk f,
                        int64_t *env, const char *card) {
    int64_t *a = (int64_t *)array;
    int64_t w = size * each; /* an element's bytes: `each` numbers of `size` */
    if (to <= from) {
        return how == 0 && from == 0 && !a[1]; /* `array.build` of none; else the loop's own word on it */
    }
    if (kn_none() || from < 0 || (how == 0 ? to - from > (a[2] - a[1]) / each : to > a[1])) {
        return 0;
    }
    int64_t began = elya_platform_now_us(), used = 0, n = to - from;
    /* In place: beside it first, so that what an element that stops leaves is
     * the array as it was. */
    char *beside = how == 1 ? (char *)malloc((size_t)(n * w)) : NULL;
    if (how == 1 && !beside) {
        return 0;
    }
    char *out = (how == 1 ? beside : (char *)&a[3] + a[1] * size) - from * w;
    int made = card ? kn_on_card(card, n, w, env, out) : -1;
    int on_card = made >= 0;
    if (made < 0) {
        made = (int)kn_on_cores(f, from, to, env, out, NULL, &used);
    }
    kn_said(n, on_card, used, began, made);
    if (made && how == 1) {
        memcpy((char *)&a[3] + from * w, beside, (size_t)(n * w));
    } else if (made) {
        a[1] += n * each;
    }
    if (made) {
        free(beside); /* else a thread may still be writing there */
    }
    return made;
}

/* Whether `total` with the elements [from, to) added is known, left in `answer`.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
int64_t elya_kernel_sum(int64_t total, int64_t from, int64_t to, int64_t w, KnChunk f, int64_t *env,
                        const char *card) {
    (void)w;
    (void)card;
    if (to <= from || kn_none()) {
        return 0;
    }
    int64_t began = elya_platform_now_us(), used = 0;
    int made = (int)kn_on_cores(f, from, to, env, NULL, &total, &used);
    kn_said(to - from, 0, used, began, made);
    env[0] = total;
    return made;
}
