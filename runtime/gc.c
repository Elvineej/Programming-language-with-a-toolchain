// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
/* The Elya collector (spec 2026-11-12-elya-paged-collector): one collector from
 * bare metal to large programs. Stop-the-world, non-moving, precise,
 * generational (spec 2026-12-24-elya-generations) mark-sweep
 * over PAGES of one size class each, swept lazily, marking with a fixed
 * worklist. It asks for memory from one page source and for nothing else: this
 * file includes only <stdint.h> and <stddef.h> and calls only the
 * `elya_platform_*` hooks below (and memset/memcpy, which a freestanding C
 * compiler requires anyway), so it builds `-ffreestanding -nostdlib`.
 *
 * runtime.c includes it, so a program is still one translation unit.
 *
 * Object layout (5b-5, unchanged where the program sees it): a pointer names
 * word 0 of `[tag][fields...]`. There is no header in front of it any more:
 * an object's size is its page's size class, its mark bit is in its page's
 * bitmap (D2). A pointer the heap does not hold (the static `elya_handle_end`
 * block) is never marked or freed (D3).
 *
 * One thread runs Elya code. Hosted, a second marks a large heap while the
 * first goes on (spec 2026-12-24-elya-concurrent-marking): see below, "a
 * second thread". */

#include <stddef.h>
#include <stdint.h>

void *memset(void *, int, size_t);
void *memcpy(void *, const void *, size_t);

/* The platform layer (D1, D9). Hosted, runtime.c implements them over the
 * operating system; on a board, its start-up code does. */
/* `bytes` of memory aligned to `align` (a power of two), or NULL. */
void *elya_platform_pages(size_t bytes, size_t align);
/* Give back what `elya_platform_pages` gave (may do nothing). */
void elya_platform_release(void *p, size_t bytes);
/* Stop the program: out of memory, or a collector invariant broken. */
void elya_platform_fail(const char *message);
#ifndef ELYA_FREESTANDING
/* Run `f(arg)` on a thread of its own; NULL when there is none to be had. */
void *elya_platform_spawn(void (*f)(void *), void *arg);
/* Wait until it has returned. */
void elya_platform_join(void *thread);
/* Microseconds since some fixed moment. */
int64_t elya_platform_now_us(void);
#endif

/* A pointer as the word a heap field holds, as LLVM's `ptrtoint` to i64 makes
 * it: zero-extended (spec 2026-11-14-elya-riscv-board D3). `(int64_t)(intptr_t)`
 * sign-extends on a 32-bit machine, and RISC-V's RAM starts at 0x80000000: the
 * same pointer would be two different words, one written here, one by the
 * program. */
#define ELYA_WORD(p) ((int64_t)(uintptr_t)(p))

#ifndef ELYA_PAGE_BYTES
#define ELYA_PAGE_BYTES 4096
#endif
/* A board's collector is small: a short worklist (an overflow is rescanned,
 * D5) and a few chunks (its region is one). */
#ifdef ELYA_FREESTANDING
#ifndef ELYA_MARK_STACK
#define ELYA_MARK_STACK 256
#endif
#ifndef ELYA_MAX_CHUNKS
#define ELYA_MAX_CHUNKS 4
#endif
#endif
#ifndef ELYA_MARK_STACK
#define ELYA_MARK_STACK 16384
#endif
#ifndef ELYA_MAX_CHUNKS
#define ELYA_MAX_CHUNKS 4096
#endif
/* The first chunk asked of the operating system; each next one doubles, up to
 * the cap, so a large heap is few chunks. */
#ifndef ELYA_CHUNK_BYTES
#define ELYA_CHUNK_BYTES ((size_t)1 << 20)
#endif
#define ELYA_CHUNK_MAX ((size_t)1 << 26)

/* ---- counters (read by elya_gc_report, tests read them by name, D8) ---- */

/* Words handed out since the last collection (a flow); collections and freed
 * objects only ever climb (outside the stress mode freed counts the large
 * objects alone: the sweep does not visit the small ones, spec
 * 2026-12-23-elya-faster-collector F2); live is a LEVEL: the slot words the last mark
 * reached. */
static int64_t gc_allocated = 0, gc_collections = 0, gc_freed = 0, gc_live = 0;
/* Every word before those: what a call allocated is a difference (regions). */
static int64_t gc_total = 0;
/* Collections that ran inside a multi-shot copy (spec
 * 2026-10-22-elya-multi-shot-sharing, the review's note 1). */
static int64_t gc_copy_collections = 0;
static int gc_in_cont_copy = 0;
/* ELYA_GC_STRESS=N (spec 2026-10-31-elya-scalability D13): a collection at
 * every Nth allocation; what it frees is poisoned and never handed out again,
 * and graying it stops the program. A freed block is also checked at every
 * later sweep: a write through a stale pointer changes the poison and stops
 * the program too (2026-11-14: without this a stale write was silent here,
 * and in an ordinary run corrupts whatever reuses the slot). Set by
 * runtime.c's elya_gc_init. */
static int64_t gc_stress = 0, gc_stress_count = 0;

/* Collect when the words allocated since the last collection reach the larger
 * of this floor and the last live level (D7, as before: a growing live set is
 * marked O(log n) times). Pinned by measurement in 5b-5: ordinary programs
 * never collect incidentally. */
enum { GC_THRESHOLD_WORDS = 1 << 16 };
/* Less live than this is not worth a major collection (G3). */
enum { GC_MAJOR_WORDS = 1 << 18 };

/* A fixed region's reserve (2026-11-15): on a board the budget above is more
 * than the whole region, so a collection came only when no page was left, and
 * the runtime's working blocks (`elya_gc_scratch`, which may not collect: the
 * caller's values may be on no root) then found none: `any`'s show and decode
 * stopped "out of memory" in a heap mostly garbage. A program's allocation that
 * needs a page collects first when fewer than this many are free, so working
 * blocks always have some. Hosted, the heap grows instead. */
#ifndef ELYA_RESERVE_PAGES
#define ELYA_RESERVE_PAGES 4
#endif

/* [2*i] = arity, [2*i+1] = pointer mask: bit f set iff field f holds a heap
 * pointer, so marking never guesses (precise; 5b-1 §3.4). `arity` counts the
 * traced-candidate words after the tag, not the object's size (a string's row
 * is [0, 0]). */
static int64_t *gc_descriptors = NULL;
static int64_t gc_n_ctors = 0;

/* ---- size classes (D2) ---- */

/* Small classes (to 128 words) in one page, four slots at least. Medium
 * ones are made by `gc_make_classes` for the page size in use: each fills a
 * span of at most eight pages exactly (its slots times its size is the span,
 * less the header), an eighth or more above the last. At 4 KiB pages that is
 * 23 classes to 3828 words; an object's slot is 9% over its size on average
 * and 32% at worst (the first table, fixed sizes in spans of two slots, was
 * 29% and 99%: found by ChatGPT's review, measured by it, the rule made here).
 * Above the last class an object is a run of its own, rounded to a page. */
enum { GC_SMALL_CLASSES = 16, GC_N_CLASSES = 56 };
static uint32_t gc_class_words[GC_N_CLASSES] = {1,  2,  3,  4,  5,  6,  8,  10,
                                                12, 16, 24, 32, 48, 64, 96, 128};
static int gc_n_classes = GC_SMALL_CLASSES;

/* ---- pages ---- */

/* A page's kind is kept in its chunk's side table, never in the page: a large
 * object's later pages are the object's own memory (the review's B1). */
enum {
    PAGE_FREE = 0,
    PAGE_SMALL = 1, /* slots of one class */
    PAGE_LARGE = 2, /* the head of a run holding one large object */
    PAGE_TAIL = 3,  /* a later page of a run (or one being taken) */
    PAGE_ARENA = 4, /* an arena's (spec 2026-12-19-elya-arenas A2) */
};

#define GC_MAX_SLOTS (ELYA_PAGE_BYTES / 8)
#define GC_BITMAP_WORDS ((GC_MAX_SLOTS + 63) / 64)

#ifdef ELYA_FREESTANDING
enum { GC_SETS = 1 };
#else
enum { GC_SETS = 2 };
#endif
static int gc_cur = 0;  /* the set of marks that says what is old */
static int gc_into = 0; /* the set being marked: `gc_cur`, or the second one */
static uint32_t gc_set[GC_SETS] = {1};
static uint32_t gc_majors = 0;

typedef struct Page {
    struct Page *next;   /* its class's list, the large list, or the rescan list */
    uint32_t large;      /* the head of a large run */
    uint32_t cls;        /* small: its class index */
    uint32_t slot_words; /* small: words per slot; large: the object's words */
    uint32_t nslots;     /* small: slots; large: 1 */
    uint32_t npages;     /* large: pages in the run */
    uint16_t unswept;    /* marked by the last collection, not swept since:
                          * and if `major` is not now's (gc_waits) */
    uint16_t rescan;     /* on the rescan list (D5) */
    uint32_t inverse;    /* small: 2^32 / slot_words, rounded up, 0 for
                          * one word (spec 2026-12-23-elya-faster-collector F1) */
    void *free;          /* small: its free slots, linked through word 0 */
    struct Page *rescan_next;
    uint32_t major;      /* the major collection it was last swept after */
    /* The marks: a set of them, and a second for the thread that marks beside
     * the program; each is empty unless `set_of` names the set now used, so
     * that clearing every page's is one addition. */
    uint32_t set_of[GC_SETS];
    uint64_t bits[GC_SETS][GC_BITMAP_WORDS];
    uint64_t dead[GC_BITMAP_WORDS]; /* stress mode: freed, kept, never reused */
} Page;

/* Slots start here, 8-aligned. */
#define GC_PAGE_HEADER ((sizeof(Page) + 7) & ~(size_t)7)

/* A page holds its header and four one-word slots at least; smaller, the
 * span arithmetic below would wrap (ChatGPT's review). */
typedef char gc_page_holds_its_header[ELYA_PAGE_BYTES >= GC_PAGE_HEADER + 32 ? 1 : -1];
typedef char gc_page_is_a_power_of_two[(ELYA_PAGE_BYTES & (ELYA_PAGE_BYTES - 1)) == 0 ? 1 : -1];

static inline uint64_t *gc_bits(Page *pg, int set) {
    if (pg->set_of[set] != gc_set[set]) {
        memset(pg->bits[set], 0, sizeof pg->bits[set]);
        pg->set_of[set] = gc_set[set];
    }
    return pg->bits[set];
}
static inline uint64_t *gc_marks(Page *pg) { return gc_bits(pg, gc_cur); }

static inline int64_t *page_slots(Page *p) { return (int64_t *)((char *)p + GC_PAGE_HEADER); }

/* ---- chunks: what the page source gave (D1, D3) ---- */

typedef struct {
    char *base;     /* its first page, page-aligned */
    size_t npages;  /* pages it holds */
    uint8_t *kinds; /* each page's kind: the side table, at the chunk's start */
    uint8_t *back;  /* a span's or run's later page: pages back to its head (to 255) */
    size_t nfree;   /* its free pages */
    size_t cursor;  /* where the next search for free pages starts (next fit) */
    /* A run this long or longer is known not to be free here (0: unknown),
     * until pages are given back (spec 2026-12-12-elya-faster-roots R4: a
     * build's large objects searched every page of a fragmented chunk each
     * time, a sixth of the compiler's time building itself). */
    size_t no_run;
} Chunk;

static Chunk gc_chunks[ELYA_MAX_CHUNKS]; /* sorted by base */
static size_t gc_n_chunks = 0;
static size_t gc_next_chunk = ELYA_CHUNK_BYTES;
static size_t gc_total_pages = 0;

/* The chunk holding `p`, or NULL. */
static size_t gc_last_chunk = 0; /* the last answer, tried first (F1) */
static Chunk *gc_chunk_of(const void *ptr) {
    const char *p = (const char *)ptr;
    if (gc_last_chunk < gc_n_chunks) {
        Chunk *c = &gc_chunks[gc_last_chunk];
        if (p >= c->base && p < c->base + c->npages * ELYA_PAGE_BYTES) {
            return c;
        }
    }
    if (gc_n_chunks == 0 || p < gc_chunks[0].base) {
        return NULL; /* the program's own constants are below the heap */
    }
    size_t lo = 0, hi = gc_n_chunks;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        Chunk *c = &gc_chunks[mid];
        if (p < c->base) {
            hi = mid;
        } else if (p >= c->base + c->npages * ELYA_PAGE_BYTES) {
            lo = mid + 1;
        } else {
            gc_last_chunk = mid;
            return c;
        }
    }
    return NULL;
}

static inline size_t chunk_index(Chunk *c, const void *p) {
    return (size_t)((const char *)p - c->base) / ELYA_PAGE_BYTES;
}

static inline Page *chunk_page(Chunk *c, size_t i) { return (Page *)(c->base + i * ELYA_PAGE_BYTES); }

/* Does the heap hold `p` in an object? Then its page (D3), and its kind. */
static inline Page *gc_page_kind(void *ptr, uint8_t *kind) {
    Chunk *c = gc_chunk_of(ptr);
    if (!c) {
        return NULL;
    }
    size_t i = chunk_index(c, ptr);
    if (c->kinds[i] == PAGE_TAIL) {
        i -= c->back[i];
    }
    uint8_t k = c->kinds[i];
    *kind = k;
    return k == PAGE_SMALL || k == PAGE_LARGE || k == PAGE_ARENA ? chunk_page(c, i) : NULL;
}

static Page *gc_page_of(void *ptr) {
    uint8_t kind;
    return gc_page_kind(ptr, &kind);
}

/* The kind of the page holding `p` (its run's head's), or PAGE_FREE. */
static uint8_t gc_kind_of(const void *ptr) {
    Chunk *c = gc_chunk_of(ptr);
    if (!c) {
        return PAGE_FREE;
    }
    size_t i = chunk_index(c, ptr);
    if (c->kinds[i] == PAGE_TAIL) {
        i -= c->back[i];
    }
    return c->kinds[i];
}

#ifndef ELYA_FREESTANDING
/* The chunks added since a second thread began (at most this many are looked
 * through: with more, its marking is given up). */
enum { GC_LATE = 256 };
static Chunk gc_late[GC_LATE];
static int gc_n_late = 0;
#endif

/* Take a region as a chunk: its side table first, then its whole pages. */
static int gc_add_chunk(void *mem, size_t bytes) {
    if (!mem || gc_n_chunks == ELYA_MAX_CHUNKS) {
        return 0;
    }
    uintptr_t lo = (uintptr_t)mem, hi = (uintptr_t)mem + bytes;
    /* n pages need 2n table bytes before them: n * (PAGE + 2) <= the room. */
    size_t n = bytes / (ELYA_PAGE_BYTES + 2);
    uintptr_t start = 0;
    while (n > 0) {
        start = (lo + 2 * n + ELYA_PAGE_BYTES - 1) & ~(uintptr_t)(ELYA_PAGE_BYTES - 1);
        if (start + n * ELYA_PAGE_BYTES <= hi) {
            break;
        }
        n--;
    }
    if (n == 0) {
        return 0;
    }
    size_t i = gc_n_chunks;
    while (i > 0 && gc_chunks[i - 1].base > (char *)start) {
        gc_chunks[i] = gc_chunks[i - 1];
        i--;
    }
    gc_chunks[i].base = (char *)start;
    gc_chunks[i].npages = n;
    gc_chunks[i].kinds = (uint8_t *)lo;
    gc_chunks[i].back = (uint8_t *)lo + n;
    gc_chunks[i].nfree = n;
    gc_chunks[i].cursor = 0;
    gc_chunks[i].no_run = 0;
    memset((void *)lo, 0, 2 * n);
#ifndef ELYA_FREESTANDING
    /* The second thread's table is a copy: it hears of this one here. */
    gc_late[gc_n_late % GC_LATE] = gc_chunks[i];
    __atomic_store_n(&gc_n_late, gc_n_late + 1, __ATOMIC_RELEASE);
#endif
    gc_n_chunks++;
    gc_total_pages += n;
    return 1;
}

/* A board gives its region (D1); hosted, chunks come from the platform. */
void elya_heap_init(void *base, size_t bytes) { gc_add_chunk(base, bytes); }

/* `n` free pages in a row, first fit from each chunk's cursor (next fit):
 * marked PAGE_TAIL, the caller names the head. */
static Page *gc_take_run(size_t n) {
    for (size_t k = 0; k < gc_n_chunks; k++) {
        Chunk *c = &gc_chunks[k];
        if (c->nfree < n || c->npages < n || (c->no_run && n >= c->no_run)) {
            continue;
        }
        /* Two passes: from the cursor to the end, then from the start. */
        for (int pass = 0; pass < 2; pass++) {
            size_t from = pass == 0 ? c->cursor : 0;
            size_t to = pass == 0 ? c->npages : c->cursor + n - 1;
            if (to > c->npages) {
                to = c->npages;
            }
            size_t run = 0;
            for (size_t i = from; i < to; i++) {
                run = c->kinds[i] == PAGE_FREE ? run + 1 : 0;
                if (run == n) {
                    size_t first = i + 1 - n;
                    memset(c->kinds + first, PAGE_TAIL, n);
                    for (size_t j = 0; j < n; j++) {
                        c->back[first + j] = (uint8_t)(j < 255 ? j : 255);
                    }
                    c->nfree -= n;
                    c->cursor = i + 1 < c->npages ? i + 1 : 0;
                    return chunk_page(c, first);
                }
            }
        }
        if (!c->no_run || n < c->no_run) {
            c->no_run = n;
        }
    }
    return NULL;
}


static void gc_set_kind(Page *pg, uint8_t kind) {
    Chunk *c = gc_chunk_of(pg);
    c->kinds[chunk_index(c, pg)] = kind;
}

/* Give back `n` pages from `pg` on. */
static void gc_release_pages(Page *pg, size_t n) {
    Chunk *c = gc_chunk_of(pg);
    size_t i = chunk_index(c, pg);
    memset(c->kinds + i, PAGE_FREE, n);
    c->nfree += n;
    c->no_run = 0;
    /* Freed memory first: the next search starts no later than here (the
     * review's peak memory: next fit walked on into untouched pages). */
    if (i < c->cursor) {
        c->cursor = i;
    }
    pg->unswept = 0;
}


/* Hosted: ask the platform for another chunk, larger each time (D1). */
static int gc_grow(size_t at_least) {
    /* A chunk of `bytes` holds at least bytes / (PAGE + 2) - 1 pages (two
     * table bytes a page, and the first page aligned): enough of them for
     * what is asked (found by ChatGPT's review: `at_least` plus two pages was
     * not, and an object just under a chunk's size failed "out of memory"
     * with memory to be had). */
    size_t bytes = gc_next_chunk;
    while (bytes / (ELYA_PAGE_BYTES + 2) < at_least / ELYA_PAGE_BYTES + 2) {
        if (bytes > ((size_t)-1) / 4) {
            return 0;
        }
        bytes *= 2;
    }
    void *mem = elya_platform_pages(bytes, 8);
    if (!gc_add_chunk(mem, bytes)) {
        if (mem) {
            elya_platform_release(mem, bytes);
        }
        return 0;
    }
    if (gc_next_chunk < ELYA_CHUNK_MAX) {
        gc_next_chunk *= 2;
    }
    return 1;
}

/* ---- per-class allocation state (D4, D6) ---- */

typedef struct {
    Page *cur;     /* allocating from its free list */
    Page *unswept; /* its pages marked by the last collection, to sweep */
    Page *swept;   /* swept, or exhausted */
    Page *swept_last;
    Page *used;    /* allocated from since the last collection (G4) */
} Class;

static Class gc_classes[GC_N_CLASSES];
static inline void gc_put_swept(Class *c, Page *pg) {
    if (!c->swept) {
        c->swept_last = pg;
    }
    pg->next = c->swept;
    c->swept = pg;
}
/* Whether a page waits to be swept. */
static inline int gc_waits(const Page *pg) { return pg->unswept || pg->major != gc_majors; }
static Page *gc_large = NULL; /* every large run's head */
/* Pages in each class's span. */
static uint32_t gc_class_pages[GC_N_CLASSES];

/* Words -> class index for the small classes, filled by gc_setup. */
static int8_t gc_class_for[129];

/* Its class, or -1 for a run of its own: above the last class, or a span
 * larger than an eighth of the heap (a board's small region). */
static inline int gc_class_of(int64_t words) {
    int c;
    if (words <= 128) {
        c = gc_class_for[words];
    } else {
        c = -1;
        for (int i = GC_SMALL_CLASSES; i < gc_n_classes; i++) {
            if ((int64_t)gc_class_words[i] >= words) {
                c = i;
                break;
            }
        }
    }
    if (c >= 0 && gc_class_pages[c] > 1 && gc_total_pages > 0 &&
        (size_t)gc_class_pages[c] * 8 > gc_total_pages) {
        return -1;
    }
    return c;
}

static inline int bit_get(const uint64_t *m, uint32_t i) { return (int)((m[i >> 6] >> (i & 63)) & 1); }
static inline void bit_set(uint64_t *m, uint32_t i) { m[i >> 6] |= (uint64_t)1 << (i & 63); }

static inline uint32_t gc_slot_index(Page *pg, void *p) {
    /* A division by the slot's words, as a multiplication: exact, since a
     * span's words times a slot's are far below 2^32 (F1). */
    uint32_t word = (uint32_t)((int64_t *)p - page_slots(pg));
    return pg->inverse ? (uint32_t)(((uint64_t)word * pg->inverse) >> 32) : word;
}

static inline void bit_clear(uint64_t *m, uint32_t i) { m[i >> 6] &= ~((uint64_t)1 << (i & 63)); }

static void gc_poison(int64_t *s, uint32_t words) {
    for (uint32_t w = 0; w < words; w++) {
        s[w] = (int64_t)0xDEADBEEFDEADBEEFULL;
    }
}

/* Stress mode: a block a collection freed still holds its poison. */
static void gc_check_poison(const int64_t *s, uint32_t words) {
    for (uint32_t w = 0; w < words; w++) {
        if (s[w] != (int64_t)0xDEADBEEFDEADBEEFULL) {
            elya_platform_fail("elya: gc stress: a freed block was written\n");
        }
    }
}

/* Every slot of a page on its free list, in order. */
static void *gc_all_free(Page *pg) {
    void *free = NULL;
    size_t step = pg->slot_words;
    int64_t *s = page_slots(pg) + (size_t)pg->nslots * step;
    for (uint32_t i = pg->nslots; i > 0; i--) {
        s -= step;
        *(void **)s = free;
        free = s;
    }
    return free;
}

/* Sweep one page of a class (D6): what the last mark did not reach is freed
 * (or, under stress, poisoned and kept), the free list rebuilt. The marks
 * stay: they say which objects are old (G1). Returns the slots in use. */
static uint32_t gc_sweep_page(Page *pg, int keep) {
    pg->unswept = 0;
    pg->major = gc_majors;
    const uint64_t *marks = gc_marks(pg);
    int64_t *slots = page_slots(pg);
    if (gc_stress == 0) {
        /* Every unmarked slot is free, whether it was or not (F2): nothing
         * is read of the slots, and a page nothing marked is not written
         * either, the caller giving it back. */
        uint32_t live = 0, words = (pg->nslots + 63) / 64;
        for (uint32_t w = 0; w < words; w++) {
            live += (uint32_t)__builtin_popcountll(marks[w]);
        }
        if (live == 0) {
            pg->free = keep ? gc_all_free(pg) : NULL;
            return 0;
        }
        void *free = NULL;
        size_t step = pg->slot_words;
        for (uint32_t w = words; w-- > 0;) {
            uint32_t from = w * 64, n = pg->nslots - from < 64 ? pg->nslots - from : 64;
            uint64_t unmarked = ~marks[w];
            if (n < 64) {
                unmarked &= ((uint64_t)1 << n) - 1;
            }
            while (unmarked) {
                uint32_t b = 63 - (uint32_t)__builtin_clzll(unmarked);
                unmarked &= ~((uint64_t)1 << b);
                int64_t *s = slots + (size_t)(from + b) * step;
                *(void **)s = free;
                free = s;
            }
        }
        pg->free = free;
        return live;
    }
    /* What was free when the page was marked: its free list, read here
     * rather than a bitmap kept up at every allocation. */
    uint64_t was_free[GC_BITMAP_WORDS] = {0};
    for (void *f = pg->free; f; f = *(void **)f) {
        bit_set(was_free, gc_slot_index(pg, f));
    }
    void *free = NULL;
    uint32_t live = 0;
    for (uint32_t i = pg->nslots; i-- > 0;) {
        int64_t *s = slots + (size_t)i * pg->slot_words;
        if (bit_get(marks, i)) {
            live++;
            continue;
        }
        if (!bit_get(was_free, i) && !bit_get(pg->dead, i)) {
            gc_freed++;
            if (gc_stress > 0) {
                gc_poison(s, pg->slot_words);
                bit_set(pg->dead, i);
                continue;
            }
        }
        if (!bit_get(pg->dead, i)) {
            *(void **)s = free;
            free = s;
        } else {
            gc_check_poison(s, pg->slot_words);
        }
    }
    pg->free = free;
    return live;
}

/* Whether the last collection was a minor one. */
static int gc_last_minor = 0;

static int gc_page_has_dead(Page *pg) {
    for (uint32_t w = 0; w < GC_BITMAP_WORDS; w++) {
        if (pg->dead[w]) {
            return 1;
        }
    }
    return 0;
}

/* Sweep a class's pages until one has a free slot: it becomes current. An
 * empty page (and no stress-kept slot in it) goes back to the free pages. */
static Page *gc_next_page_of(Class *c) {
    while (c->unswept) {
        Page *pg = c->unswept;
        c->unswept = pg->next;
        /* After a minor collection an empty page is this class's still: its
         * memory is warm (G4). */
        int keep = gc_last_minor && gc_stress == 0;
        uint32_t live = gc_sweep_page(pg, keep);
        if (live == 0 && !keep && !gc_page_has_dead(pg)) {
            gc_release_pages(pg, pg->npages);
            continue;
        }
        if (pg->free) {
            pg->next = c->used;
            c->used = pg;
            return pg;
        }
        gc_put_swept(c, pg);
    }
    return NULL;
}

static Page *gc_new_small_page(int cls) {
    Page *pg = gc_take_run(gc_class_pages[cls]);
    if (!pg) {
        return NULL;
    }
    uint32_t words = gc_class_words[cls];
    gc_set_kind(pg, PAGE_SMALL);
    pg->large = 0;
    pg->rescan = 0;
    pg->cls = (uint32_t)cls;
    pg->slot_words = words;
    pg->inverse = words == 1 ? 0 : (uint32_t)((((uint64_t)1 << 32) + words - 1) / words);
    pg->npages = gc_class_pages[cls];
    pg->nslots =
        (uint32_t)(((size_t)pg->npages * ELYA_PAGE_BYTES - GC_PAGE_HEADER) / ((size_t)words * 8));
    if (pg->nslots > GC_MAX_SLOTS) {
        pg->nslots = GC_MAX_SLOTS;
    }
    pg->unswept = 0;
    pg->major = gc_majors;
    memset(pg->set_of, 0, sizeof pg->set_of);
    memset(pg->dead, 0, sizeof pg->dead);
    pg->free = gc_all_free(pg);
    pg->next = gc_classes[cls].used;
    gc_classes[cls].used = pg;
    return pg;
}

/* ---- roots ---- */

/* Working memory held from the heap (`elya_gc_scratch`): a list of blocks,
 * each `[-1][prev][next][bytes...]`, roots while held. The tag is no
 * constructor's, so the bytes are never scanned. */
static int64_t *gc_scratch_held = NULL;
/* Set while a working block is allocated: its caller's values may be on no
 * root, so nothing is collected under it. */
static int gc_no_collect = 0;

/* ---- arenas (spec 2026-12-19-elya-arenas) ----
 *
 * `arena.run(f)` runs a pure `f` with every allocation bumped into pages of
 * its own (A2), then copies what `f` returns out to the region around it
 * (the heap, or the arena it is nested in) and gives all the arena's pages
 * back at once (A3). An arena object has one word before it, its size in
 * words; a collection while the arena is open marks and scans its objects
 * (their mark bits are by word in their page) but frees none of them. A
 * value stored into an array outside the arena is copied out first (A4), so
 * nothing outside ever names an arena object. Depth 0 is the heap. */
#ifndef ELYA_MAX_ARENAS
#define ELYA_MAX_ARENAS 64
#endif
typedef struct {
    Page *pages;   /* every page run taken, through `next` */
    Page *cur;     /* the page being bumped into */
    void *handler; /* elya_current_handler at the start */
} Arena;
static Arena gc_arenas[ELYA_MAX_ARENAS];
static int64_t gc_arena_depth = 0;
/* A region the compiler found (spec 2026-12-24-elya-regions): an arena at
 * depth 1 with a bound to its pages, past which the program allocates in the
 * heap (`full`). */
enum { GC_REGION_NONE = 0, GC_REGION_OPEN = 1, GC_REGION_FULL = 2 };
static int gc_region = GC_REGION_NONE;
/* Whether a full one has been through a major collection since: then what its
 * objects name is old, but for what was written into them (R4). */
static int gc_region_aged = 0;
/* Copying out: allocate in the heap even with an arena open. */
static int gc_heap_only = 0;
/* What an allocation that finds no memory names (the shadow stack's growth
 * names itself). */
static const char *gc_oom_what = "elya: out of memory\n";

void *elya_gc_scratch(void *p, size_t bytes);


/* The shadow stack (codegen pushes every live heap binding around allocations
 * and calls). Hosted it doubles in pages of its own; on a board it doubles in
 * the heap's region, a held working block (its entries are marked from here,
 * the block never scanned). */
#ifdef ELYA_FREESTANDING
/* A board's first roots are a fixed array (D5): the heap is asked only when it
 * is full (the review's R2: a page source, which a board need not give, was
 * asked, and 1024 roots were all a board had). */
#ifndef ELYA_SHADOW_ROOTS
#define ELYA_SHADOW_ROOTS 1024
#endif
static void *gc_shadow_fixed[ELYA_SHADOW_ROOTS];
static void **gc_shadow = gc_shadow_fixed;
static int64_t gc_shadow_top = 0, gc_shadow_cap = ELYA_SHADOW_ROOTS;
#else
static void **gc_shadow = NULL;
static int64_t gc_shadow_top = 0, gc_shadow_cap = 0;
#endif

/* Room for `need` roots in all. */
static void gc_shadow_grow(int64_t need) {
    while (need > gc_shadow_cap) {
        int64_t cap = gc_shadow_cap ? gc_shadow_cap * 2 : 256;
#ifdef ELYA_FREESTANDING
        gc_oom_what = "elya: out of memory growing the shadow stack\n";
        int fixed = gc_shadow == gc_shadow_fixed;
        void **grown = (void **)elya_gc_scratch(fixed ? NULL : (void *)gc_shadow,
                                                (size_t)cap * sizeof(void *));
        gc_oom_what = "elya: out of memory\n";
        if (fixed) {
            memcpy(grown, gc_shadow_fixed, (size_t)gc_shadow_top * sizeof(void *));
        }
#else
        void **grown = (void **)elya_platform_pages((size_t)cap * sizeof(void *), 8);
        if (!grown) {
            elya_platform_fail("elya: out of memory growing the shadow stack\n");
        }
        if (gc_shadow) {
            memcpy(grown, gc_shadow, (size_t)gc_shadow_top * sizeof(void *));
            elya_platform_release(gc_shadow, (size_t)gc_shadow_cap * sizeof(void *));
        }
#endif
        gc_shadow = grown;
        gc_shadow_cap = cap;
    }
}

void elya_gc_push(void *root) {
    if (gc_shadow_top == gc_shadow_cap) {
        gc_shadow_grow(gc_shadow_top + 1);
    }
    gc_shadow[gc_shadow_top++] = root;
}

void elya_gc_pop(void) {
    if (gc_shadow_top > 0) {
        gc_shadow_top--;
    }
}

/* `k` roots at once (spec 2026-12-12-elya-faster-roots): the slots they go
 * in, filled by the caller before anything can allocate, and dropped again
 * by `elya_gc_drop` (the back end in Elya's one call each way, where it made
 * one call per root each way). */
void **elya_gc_reserve(int64_t k) {
    if (gc_shadow_top + k > gc_shadow_cap) {
        gc_shadow_grow(gc_shadow_top + k);
    }
    void **at = gc_shadow + gc_shadow_top;
    gc_shadow_top += k;
    return at;
}

void elya_gc_drop(int64_t k) {
    gc_shadow_top = gc_shadow_top > k ? gc_shadow_top - k : 0;
}

/* ---- generations (spec 2026-12-24-elya-generations) ----
 *
 * The mark bits outlive a collection: an object with one is old. A minor
 * collection keeps them, so marking stops at every old object and costs what
 * the young ones reach; a major one clears them first and marks everything
 * (G1). Elya's values do not change, so an old object names a young one only
 * where the runtime wrote into it after it was made (G2: an array of heap
 * values in place, a handler's frame as it is resumed): `elya_gc_wrote` puts
 * it on this list, and a minor collection scans those too. A full list makes
 * the next one major. */
#ifdef ELYA_FREESTANDING
#define ELYA_WROTE_MAX 1 /* a board's are all major: its region is small */
#else
#define ELYA_WROTE_MAX 4096
#endif
static int64_t *gc_wrote[ELYA_WROTE_MAX];
static int64_t gc_n_wrote = 0;
static int gc_wrote_full = 0;
/* The live words at which the next collection is major (G3). */
static int64_t gc_major_at = 0;
static int64_t gc_minors = 0;
/* The words the last collection looked at: roots, what was written into, and
 * what it marked (G3). */
static int64_t gc_work = 0;
/* Of those, the roots and what was written into. */
static int64_t gc_again = 0;
/* The words after which the next collection is due. */
static int64_t gc_due = 0;
#ifndef ELYA_FREESTANDING
enum { GC_MOST_WORDS = 1 << 20 };
#endif
/* ---- a second thread (spec 2026-12-24-elya-concurrent-marking) ----
 *
 * A major collection of a large heap marks on a thread of its own, from the
 * end of a minor one (when everything alive is old) until a later collection
 * finishes it: C1. It reads old objects only, and writes only `reached` and
 * its own worklist. An old object is never freed meanwhile, nor its page
 * given away (C2), and it changes only where `elya_gc_wrote` is told, so the
 * finishing pause marks from the roots, from what was written since, and
 * through what is new (C3). */
#ifndef ELYA_FREESTANDING
/* The words alive that are worth it: marking fewer is a short pause. */
#ifndef ELYA_CONCURRENT_WORDS
#define ELYA_CONCURRENT_WORDS ((int64_t)1 << 20)
#endif
static int64_t gc_concurrent_words = ELYA_CONCURRENT_WORDS; /* below 0: never */
static int gc_active = 0;    /* a second thread marks, or has marked */
static int64_t gc_concurrents = 0, gc_since = 0;
static int64_t gc_longest_pause = 0;
/* Old objects written into since it began, past the current list. */
static int64_t **gc_written = NULL;
static int64_t gc_n_written = 0, gc_written_cap = 0;
static void gc_keep_writes(void);
static void gc_concurrent_stop(void);
#else
enum { gc_active = 0 };
static inline void gc_concurrent_stop(void) {}
#endif

/* An object written into after it was made. */
void elya_gc_wrote(void *obj) {
#ifndef ELYA_FREESTANDING
    if (gc_wrote_full || (gc_n_wrote > 0 && gc_wrote[gc_n_wrote - 1] == (int64_t *)obj)) {
        return;
    }
    uint8_t kind;
    Page *pg = gc_page_kind(obj, &kind);
    if (!pg) {
        return;
    }
    if (kind == PAGE_ARENA) {
        if (gc_region_aged && pg->cls == 1) {
            if (gc_n_wrote == ELYA_WROTE_MAX) {
                gc_wrote_full = 1;
            } else {
                gc_wrote[gc_n_wrote++] = (int64_t *)obj;
            }
        }
        return;
    }
    uint32_t i = pg->large ? 0 : gc_slot_index(pg, obj);
    if (!bit_get(gc_marks(pg), i)) {
        return; /* young: scanned if it is reached */
    }
    /* Once: under stress mode, whose `dead` bits are its own, perhaps more. */
    if (gc_stress == 0) {
        if (bit_get(pg->dead, i)) {
            return;
        }
        bit_set(pg->dead, i);
    }
    if (gc_n_wrote == ELYA_WROTE_MAX) {
        gc_wrote_full = 1;
        return;
    }
    gc_wrote[gc_n_wrote++] = (int64_t *)obj;
#else
    (void)obj;
#endif
}

/* The list is done with: each object's children are as old as it is. */
static void gc_forget_writes(void) {
#ifndef ELYA_FREESTANDING
    if (gc_active) {
        gc_keep_writes();
    }
#endif
    if (gc_stress == 0) {
        for (int64_t i = 0; i < gc_n_wrote; i++) {
            uint8_t kind;
            Page *pg = gc_page_kind(gc_wrote[i], &kind);
            if (kind == PAGE_ARENA) {
                continue;
            }
            uint32_t s = pg->large ? 0 : gc_slot_index(pg, gc_wrote[i]);
            pg->dead[s >> 6] &= ~((uint64_t)1 << (s & 63));
        }
    }
    gc_n_wrote = 0;
}

/* ---- marking (D5) ---- */

/* A fixed worklist: marking allocates nothing. Full, it leaves an object
 * marked but unscanned and sets the overflow flag; a rescan then pushes the
 * children of every marked object again until none is left out. */
static void *gc_gray[ELYA_MARK_STACK];
static int64_t gc_gray_top = 0;
static int gc_overflow = 0;
/* The pages holding an object the full worklist left gray. */
static Page *gc_rescan_pages = NULL;
/* Objects the full worklist left to a rescan, since start (for tests). */
static int64_t gc_overflows = 0;

/* Whether word `f` (after the tag) of a value tagged `tag` is a heap value.
 * A row is `[arity, mask]`; a value of more than 64 words has, in the mask's
 * place, where its mask words begin in the table (lib.rs `push_row`). */
static inline int gc_field_is_heap(int64_t tag, int64_t f) {
    const int64_t *row = gc_descriptors + 2 * tag;
    if (row[0] <= 64) {
        return (int)(((uint64_t)row[1] >> f) & 1);
    }
    return (int)(((uint64_t)gc_descriptors[row[1] + (f >> 6)] >> (f & 63)) & 1);
}

/* An object's words (a large object's own; a small one's slot), for
 * elya_cont_copy (D8). */
int64_t elya_gc_words(void *p) {
    Page *pg = gc_page_of(p);
    if (pg && gc_kind_of(p) == PAGE_ARENA) {
        return ((int64_t *)p)[-1];
    }
    return pg ? (int64_t)pg->slot_words : 0;
}


static void gc_gray_push(void *p) {
    if (!p) {
        return;
    }
    uint8_t kind;
    Page *pg = gc_page_kind(p, &kind);
    if (!pg) {
        return; /* not the heap's: a static block (D3) */
    }
    int arena = kind == PAGE_ARENA;
    if (arena && gc_region_aged && gc_last_minor && pg->cls == 1) {
        return; /* as old as any (R4) */
    }
    uint32_t i = arena ? (uint32_t)((int64_t *)p - page_slots(pg)) : pg->large ? 0 : gc_slot_index(pg, p);
    if (!arena && gc_stress > 0 && bit_get(pg->dead, i)) {
        /* Stress mode (spec 2026-10-31-elya-scalability D13): nothing
         * reachable is an object a collection freed. */
        elya_platform_fail("elya: gc stress: a reachable value names a freed block\n");
    }
    uint64_t *marks = gc_bits(pg, gc_into);
    if (bit_get(marks, i)) {
        return; /* shared structure and cycles terminate */
    }
    bit_set(marks, i);
    gc_live += arena ? ((int64_t *)p)[-1] : (int64_t)pg->slot_words;
    if (gc_gray_top == ELYA_MARK_STACK) {
        /* Left gray: its page is scanned again (D5), only its page. */
        gc_overflow = 1;
        gc_overflows++;
        if (!pg->rescan) {
            pg->rescan = 1;
            pg->rescan_next = gc_rescan_pages;
            gc_rescan_pages = pg;
        }
        return;
    }
    gc_gray[gc_gray_top++] = p;
}

static void gc_scan(int64_t *obj) {
    int64_t tag = obj[0];
    if (tag < 0 || tag >= gc_n_ctors) {
        return; /* not a constructor we have a descriptor for */
    }
    int64_t arity = gc_descriptors[2 * tag];
    if (arity < 0) {
        /* An array of heap values (spec 2026-11-14-elya-arrays-and-borrowing
         * D6), `[tag][length][capacity][words]`: its first `length` words,
         * and nothing of the capacity past them (never written). */
        for (int64_t i = obj[1]; i-- > 0;) {
            gc_gray_push((void *)(intptr_t)obj[3 + i]);
        }
        return;
    }
    /* Last field first: popped last, so a list's tail (its last field) is
     * taken after its head's leaf, and the worklist stays short. */
    for (int64_t f = arity; f-- > 0;) {
        if (gc_field_is_heap(tag, f)) {
            gc_gray_push((void *)(intptr_t)obj[1 + f]);
        }
    }
}

/* An object is fetched into the cache when it leaves the worklist, and
 * scanned a few objects later (F3): the ones between are what it waits on. */
enum { GC_AHEAD = 8 };
static void gc_drain(void) {
    void *ahead[GC_AHEAD] = {0};
    uint32_t at = 0, waiting = 0;
    for (;;) {
        void *next = NULL;
        if (gc_gray_top > 0) {
            next = gc_gray[--gc_gray_top];
            __builtin_prefetch(next);
            waiting++;
        } else if (waiting == 0) {
            return;
        }
        void *now = ahead[at];
        ahead[at] = next;
        at = (at + 1) % GC_AHEAD;
        if (now) {
            waiting--;
            gc_scan((int64_t *)now);
        }
    }
}

/* After an overflow: scan the marked objects of each page that held one left
 * gray (scanning is idempotent: marked children are skipped), until no page
 * is left (D5). Only those pages, never the whole heap. */
static void gc_rescan(void) {
    while (gc_rescan_pages) {
        Page *pg = gc_rescan_pages;
        gc_rescan_pages = pg->rescan_next;
        pg->rescan = 0;
        if (gc_kind_of(pg) == PAGE_ARENA) {
            /* Its objects in a row, each after its size word, to
             * `slot_words` words used. */
            int64_t *h = page_slots(pg), *end = page_slots(pg) + pg->slot_words;
            while (h < end) {
                if (bit_get(gc_bits(pg, gc_into), (uint32_t)(h + 1 - page_slots(pg)))) {
                    gc_scan(h + 1);
                    gc_drain();
                }
                h += h[0] + 1;
            }
            continue;
        }
        if (pg->large) {
            gc_scan(page_slots(pg));
            gc_drain();
            continue;
        }
        for (uint32_t s = 0; s < pg->nslots; s++) {
            if (bit_get(gc_bits(pg, gc_into), s)) {
                gc_scan(page_slots(pg) + (size_t)s * pg->slot_words);
                gc_drain();
            }
        }
    }
    gc_overflow = 0;
}

#ifdef __wasm__
extern void *elya_page_next; /* runtime/boards/wasm32/board.c */
#endif
static void gc_mark(int minor) {
    if (minor) {
        for (int64_t i = 0; i < gc_n_wrote; i++) {
            gc_scan(gc_wrote[i]);
            gc_drain();
            gc_again += elya_gc_words(gc_wrote[i]);
        }
    }
    for (int64_t i = 0; i < gc_shadow_top; i++) {
        gc_gray_push(gc_shadow[i]);
    }
#ifdef __wasm__
    /* What the page runs next (spec 2026-12-24-elya-window N4). */
    gc_gray_push(elya_page_next);
#endif
    for (int64_t *b = gc_scratch_held; b; b = (int64_t *)(intptr_t)b[2]) {
        gc_gray_push(b);
    }
    gc_drain();
    gc_rescan();
}

/* Defined with the handler protocol in runtime.c. */
extern void *elya_current_handler;

/* Finish the last collection's sweeping. */
static void gc_finish_sweeping(void) {
    for (int k = 0; k < gc_n_classes; k++) {
        Class *c = &gc_classes[k];
        while (c->unswept) {
            Page *pg = c->unswept;
            c->unswept = pg->next;
            uint32_t live = gc_sweep_page(pg, gc_active);
            /* (C2: a page is not given away while a second thread marks.) */
            if (live == 0 && !gc_active && !gc_page_has_dead(pg) && pg != c->cur) {
                gc_release_pages(pg, pg->npages);
            } else {
                gc_put_swept(c, pg);
            }
        }
    }
}

/* Large runs are swept at once: one object each. */
static void gc_sweep_large(void) {
    Page **link = &gc_large;
    while (*link) {
        Page *pg = *link;
        if (bit_get(gc_marks(pg), 0)) {
            link = &pg->next;
            continue;
        }
        if (gc_stress > 0 && !bit_get(pg->dead, 0)) {
            gc_freed++;
            bit_set(pg->dead, 0);
            gc_poison(page_slots(pg), pg->slot_words);
            link = &pg->next;
            continue;
        }
        if (gc_stress > 0) {
            gc_check_poison(page_slots(pg), pg->slot_words);
            link = &pg->next;
            continue;
        }
        gc_freed++;
        *link = pg->next;
        gc_release_pages(pg, pg->npages);
    }
}

/* Every object young again, for a major collection. */
static void gc_clear_marks(void) { gc_set[gc_cur]++; }

static void gc_wait_for_sweep(Class *c, Page *all) {
    while (all) {
        Page *next = all->next;
        all->unswept = 1;
        all->next = c->unswept;
        c->unswept = all;
        all = next;
    }
}

static void gc_after_mark(int minor);

static void gc_collect_as(int minor) {
    if (gc_no_collect) {
        return;
    }
    if (!minor) {
        gc_concurrent_stop();
    }
    gc_collections++;
    gc_last_minor = minor;
    if (minor) {
        gc_minors++;
    }
    /* A minor one leaves the pages the last left unswept as they are: what
     * is unmarked in them stays so. Stress mode checks each page each time. */
    if (!minor || gc_stress > 0) {
        gc_finish_sweeping();
    }
    if (!minor) {
        gc_forget_writes();
        gc_clear_marks();
        gc_live = 0;
    }
    /* The current handler is a root (spec 2026-10-22-elya-multi-shot-sharing
     * D3), grayed before the shadow stack. */
    gc_gray_push(elya_current_handler);
    if (gc_in_cont_copy) {
        gc_copy_collections++;
    }
    gc_again = gc_shadow_top;
    gc_work = -gc_live;
    gc_mark(minor);
    gc_work += gc_live + gc_again;
    gc_forget_writes();
    gc_wrote_full = 0;
    if (!minor) {
        gc_major_at = 2 * gc_live > GC_MAJOR_WORDS ? 2 * gc_live : GC_MAJOR_WORDS;
    }
    gc_after_mark(minor);
}

/* What is marked is known: the rest is let go. */
static inline int64_t gc_budget(void);
static void gc_after_mark(int minor) {
    if (!minor) {
        gc_majors++;
    }
    if (!gc_active) {
        gc_sweep_large(); /* (C2: else it waits, young and dead) */
    }
    if (!minor && gc_region == GC_REGION_FULL && gc_arena_depth == 1) {
        gc_region_aged = 1;
    }
    /* An open arena frees nothing: its marks only kept the marking finite. */
    for (int64_t d = 0; d < gc_arena_depth; d++) {
        for (Page *pg = gc_arenas[d].pages; pg; pg = pg->next) {
            memset(pg->bits, 0, sizeof pg->bits);
        }
    }
    /* Every class's pages wait to be swept, lazily (D6); its current page's
     * free list is dropped: its unmarked slots are found again by its sweep. */
    for (int k = 0; k < gc_n_classes; k++) {
        Class *c = &gc_classes[k];
        c->cur = NULL;
        /* A minor one frees nothing in a page not allocated from since the
         * last: it stays swept. The ones that were go first, their memory
         * the latest used (G4). */
        if (!minor) {
            /* All of them at once, whatever their number. */
            if (c->swept) {
                c->swept_last->next = c->unswept;
                c->unswept = c->swept;
                c->swept = NULL;
            }
        } else if (gc_stress > 0) {
            gc_wait_for_sweep(c, c->swept);
            c->swept = NULL;
        }
        gc_wait_for_sweep(c, c->used);
        c->used = NULL;
    }
    gc_total += gc_allocated;
    gc_allocated = 0;
    gc_due = gc_budget();
}

/* A full one, for whoever needs memory now. */
static void gc_collect(void) { gc_collect_as(0); }

#ifndef ELYA_FREESTANDING
/* ---- the second thread's own (nothing here is the program's thread's) ---- */

static Chunk mk_chunks[ELYA_MAX_CHUNKS]; /* the chunks as it began */
static size_t mk_n_chunks = 0, mk_last = 0;
static void **mk_stack = NULL; /* its worklist, with the roots to begin with */
static int64_t mk_top = 0, mk_cap = 0;
static int64_t mk_live = 0;
/* Of what it begins with, the values to mark; after them are objects written
 * into since the pass before, to scan again (C4). */
static int64_t mk_values = 0;
static int64_t **mk_again = NULL; /* objects to scan again */
static int64_t mk_n_again = 0, mk_again_cap = 0;
static int mk_failed = 0; /* no memory for the worklist */
static int mk_stop = 0, mk_done = 0; /* read and written across threads */
static void *mk_thread = NULL;

static int mk_grow(int64_t need) {
    int64_t cap = mk_cap ? mk_cap : 1 << 14;
    while (cap < need) {
        cap *= 2;
    }
    if (cap == mk_cap) {
        return 1;
    }
    void **more = (void **)elya_platform_pages((size_t)cap * sizeof(void *), 8);
    if (!more) {
        return 0;
    }
    if (mk_stack) {
        memcpy(more, mk_stack, (size_t)mk_top * sizeof(void *));
        elya_platform_release(mk_stack, (size_t)mk_cap * sizeof(void *));
    }
    mk_stack = more;
    mk_cap = cap;
    return 1;
}

/* The chunk holding `p`, or NULL. */
static inline Chunk *mk_chunk_of(const char *at) {
    Chunk *c = mk_last < mk_n_chunks ? &mk_chunks[mk_last] : NULL;
    if (c && at >= c->base && at < c->base + c->npages * ELYA_PAGE_BYTES) {
        return c;
    }
    size_t lo = 0, hi = mk_n_chunks;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        Chunk *m = &mk_chunks[mid];
        if (at < m->base) {
            hi = mid;
        } else if (at >= m->base + m->npages * ELYA_PAGE_BYTES) {
            lo = mid + 1;
        } else {
            mk_last = mid;
            return m;
        }
    }
    int late = __atomic_load_n(&gc_n_late, __ATOMIC_ACQUIRE);
    if (late > GC_LATE) {
        mk_failed = 1;
        return NULL;
    }
    for (int i = 0; i < late; i++) {
        if (at >= gc_late[i].base && at < gc_late[i].base + gc_late[i].npages * ELYA_PAGE_BYTES) {
            return &gc_late[i];
        }
    }
    return NULL;
}

/* A value found: reached, if it names an old object. Else 1 if the heap
 * holds it: new since this began, or not known old yet, a minor collection
 * being under way. */
static inline int mk_push(void *p) {
    Chunk *c = mk_chunk_of((const char *)p);
    if (!c) {
        return 0;
    }
    size_t k = chunk_index(c, p);
    uint8_t kind = __atomic_load_n(&c->kinds[k], __ATOMIC_ACQUIRE);
    if (kind == PAGE_TAIL) {
        k -= c->back[k];
        kind = __atomic_load_n(&c->kinds[k], __ATOMIC_ACQUIRE);
    }
    if (kind != PAGE_SMALL && kind != PAGE_LARGE) {
        return 1;
    }
    Page *pg = chunk_page(c, k);
    uint32_t i = pg->large ? 0 : gc_slot_index(pg, p);
    if (i >= pg->nslots || (int64_t *)p != page_slots(pg) + (size_t)i * (pg->large ? 0 : pg->slot_words)) {
        return 1;
    }
    int cur = gc_cur;
    if (__atomic_load_n(&pg->set_of[cur], __ATOMIC_ACQUIRE) != gc_set[cur] ||
        !((__atomic_load_n(&pg->bits[cur][i >> 6], __ATOMIC_ACQUIRE) >> (i & 63)) & 1)) {
        return 1;
    }
    uint64_t *reached = gc_bits(pg, 1 - cur);
    if (bit_get(reached, i)) {
        return 0;
    }
    if (mk_top == mk_cap && !mk_grow(mk_cap + 1)) {
        mk_failed = 1;
        return 0;
    }
    bit_set(reached, i);
    mk_live += (int64_t)pg->slot_words;
    __builtin_prefetch(p);
    mk_stack[mk_top++] = p;
    return 0;
}

/* An old object with something new in it: to be scanned again (its new values
 * may have grown old by then, and be named by nothing else). */
static void mk_put_again(int64_t *obj) {
    if (mk_n_again == mk_again_cap) {
        int64_t cap = mk_again_cap ? 2 * mk_again_cap : 1024;
        int64_t **more = (int64_t **)elya_platform_pages((size_t)cap * sizeof(int64_t *), 8);
        if (!more) {
            mk_failed = 1;
            return;
        }
        if (mk_again) {
            memcpy(more, mk_again, (size_t)mk_n_again * sizeof(int64_t *));
            elya_platform_release(mk_again, (size_t)mk_again_cap * sizeof(int64_t *));
        }
        mk_again = more;
        mk_again_cap = cap;
    }
    mk_again[mk_n_again++] = obj;
}

static void mk_scan(int64_t *obj) {
    int64_t tag = obj[0];
    if (tag < 0 || tag >= gc_n_ctors) {
        return;
    }
    int64_t arity = gc_descriptors[2 * tag];
    int some_new = 0;
    if (arity < 0) {
        /* The length first: what it counts was written before it was. */
        for (int64_t i = __atomic_load_n(&obj[1], __ATOMIC_ACQUIRE); i-- > 0;) {
            some_new |= mk_push((void *)(intptr_t)__atomic_load_n(&obj[3 + i], __ATOMIC_ACQUIRE));
        }
    } else {
        for (int64_t f = arity; f-- > 0;) {
            if (gc_field_is_heap(tag, f)) {
                some_new |= mk_push((void *)(intptr_t)__atomic_load_n(&obj[1 + f], __ATOMIC_ACQUIRE));
            }
        }
    }
    if (some_new) {
        mk_put_again(obj);
    }
}

static void mk_main(void *arg) {
    /* The roots, copied at the bottom of the worklist: each looked at as any
     * value found is. */
    int64_t roots = (int64_t)(intptr_t)arg, n = 0, steps = 0;
    void **from = mk_stack;
    mk_stack = NULL;
    mk_cap = mk_top = 0;
    while (n < roots && !mk_failed && !__atomic_load_n(&mk_stop, __ATOMIC_RELAXED)) {
        if (n >= mk_values) {
            mk_scan((int64_t *)from[n++]);
        } else {
            mk_push(from[n++]);
        }
        while (mk_top > 0) {
            if (mk_failed || (++steps % 256 == 0 && __atomic_load_n(&mk_stop, __ATOMIC_RELAXED))) {
                break;
            }
            mk_scan((int64_t *)mk_stack[--mk_top]);
        }
    }
    elya_platform_release(from, (size_t)(roots ? roots : 1) * sizeof(void *));
    __atomic_store_n(&mk_done, 1, __ATOMIC_RELEASE);
}

/* ---- the program's side ---- */

/* C1: just after a minor collection, no arena open. `pass` 1 begins; pass 2
 * goes on from where the first ended (C4), with what has grown old since and
 * what was written into, so that the finishing pause has little left. */
static void gc_concurrent_start(int pass) {
    int64_t values = gc_shadow_top + 1, roots = values + (pass > 1 ? gc_n_written + mk_n_again : 0);
    void **copy = (void **)elya_platform_pages((size_t)roots * sizeof(void *), 8);
    if (!copy) {
        /* No first pass; or, with one done, a finish that fails: a full one. */
        mk_failed = 1;
        gc_active = pass > 1 ? 2 : 0;
        return;
    }
    copy[0] = elya_current_handler;
    if (gc_shadow_top > 0) {
        memcpy(copy + 1, gc_shadow, (size_t)gc_shadow_top * sizeof(void *));
    }
    if (pass > 1) {
        for (int64_t i = 0; i < gc_n_written; i++) {
            copy[values + i] = gc_written[i];
        }
        for (int64_t i = 0; i < mk_n_again; i++) {
            copy[values + gc_n_written + i] = mk_again[i];
        }
    } else {
        mk_live = 0;
        gc_set[1 - gc_cur]++;
        gc_since = 0;
        mk_failed = 0;
    }
    gc_n_written = 0;
    mk_n_again = 0;
    gc_n_late = 0;
    memcpy(mk_chunks, gc_chunks, gc_n_chunks * sizeof(Chunk));
    mk_n_chunks = gc_n_chunks;
    mk_last = 0;
    if (mk_stack) {
        elya_platform_release(mk_stack, (size_t)mk_cap * sizeof(void *));
    }
    mk_stack = copy;
    mk_values = values;
    mk_stop = mk_done = 0;
    gc_active = pass;
    mk_thread = elya_platform_spawn(mk_main, (void *)(intptr_t)roots);
    if (!mk_thread) {
        gc_active = 0;
        elya_platform_release(copy, (size_t)roots * sizeof(void *));
        mk_stack = NULL;
        mk_cap = 0;
        gc_concurrent_words = -1; /* there are none to be had */
    }
}

/* Never mind it: a full collection is wanted now. */
static void gc_concurrent_stop(void) {
    if (gc_active) {
        __atomic_store_n(&mk_stop, 1, __ATOMIC_RELAXED);
        if (mk_thread) {
            elya_platform_join(mk_thread);
            mk_thread = NULL;
        }
        gc_active = 0;
        gc_n_written = 0;
    }
}

/* The current list's objects, which are about to leave it, are still to be
 * looked at when this marking is finished. */
static void gc_keep_writes(void) {
    if (gc_n_written + gc_n_wrote > gc_written_cap) {
        int64_t cap = gc_written_cap ? gc_written_cap * 2 : 4 * ELYA_WROTE_MAX;
        int64_t **more = (int64_t **)elya_platform_pages((size_t)cap * sizeof(int64_t *), 8);
        if (!more) {
            mk_failed = 1; /* read once its thread is joined */
            return;
        }
        if (gc_written) {
            memcpy(more, gc_written, (size_t)gc_n_written * sizeof(int64_t *));
            elya_platform_release(gc_written, (size_t)gc_written_cap * sizeof(int64_t *));
        }
        gc_written = more;
        gc_written_cap = cap;
    }
    for (int64_t i = 0; i < gc_n_wrote; i++) {
        gc_written[gc_n_written++] = gc_wrote[i];
    }
}

/* An object written into since: what it names now, if it was reached (if it
 * is only reached now, it is looked at as it is). */
static void gc_scan_written(int64_t *obj) {
    Page *pg = gc_page_of(obj);
    if (bit_get(gc_bits(pg, gc_into), pg->large ? 0 : gc_slot_index(pg, obj))) {
        gc_scan(obj);
        gc_drain();
    }
}

/* C3: 0 when it could not be, for want of memory. */
static int gc_concurrent_finish(void) {
    if (mk_thread) {
        elya_platform_join(mk_thread);
        mk_thread = NULL;
    }
    if (mk_failed || gc_wrote_full) {
        gc_active = 0;
        gc_n_written = 0;
        return 0;
    }
    gc_keep_writes();
    gc_active = 0;
    if (mk_failed) {
        gc_n_written = 0;
        return 0;
    }
    gc_collections++;
    gc_concurrents++;
    gc_last_minor = 0;
    if (gc_stress > 0) {
        gc_finish_sweeping();
    }
    gc_into = 1 - gc_cur;
    gc_live = mk_live;
    gc_again = gc_shadow_top;
    gc_work = -gc_live;
    for (int64_t i = 0; i < gc_n_written; i++) {
        gc_scan_written(gc_written[i]);
    }
    for (int64_t i = 0; i < mk_n_again; i++) {
        gc_scan_written(mk_again[i]);
    }
    mk_n_again = 0;
    gc_n_written = 0;
    gc_gray_push(elya_current_handler);
    gc_mark(0);
    gc_work += gc_live + gc_again;
    gc_forget_writes();
    gc_cur = gc_into;
    gc_major_at = 2 * gc_live > GC_MAJOR_WORDS ? 2 * gc_live : GC_MAJOR_WORDS;
    gc_after_mark(0);
    return 1;
}
#endif

/* The one the budget asks for: minor while what is live has not doubled since
 * the last major one. An open arena's objects have no age, and name the
 * heap's: major. */
static void gc_collect_due(void) {
#ifdef ELYA_FREESTANDING
    gc_collect_as(0);
#else
    /* Under stress mode every fourth is major, so both are tried. */
    int64_t began = elya_platform_now_us();
    int major = gc_stress > 0 ? gc_collections % 4 == 0 : gc_live >= gc_major_at;
    int full = gc_wrote_full || gc_arena_depth > gc_region_aged;
    if (gc_active) {
        /* Finished once it has marked; or waited for, when the program has
         * allocated four times what lived, or a full one is due anyway. */
        gc_since += gc_allocated;
        int64_t most = 4 * gc_live > ((int64_t)1 << 23) ? 4 * gc_live : (int64_t)1 << 23;
        int done = __atomic_load_n(&mk_done, __ATOMIC_ACQUIRE);
        if (done && gc_active == 1 && !full) {
            elya_platform_join(mk_thread);
            mk_thread = NULL;
            gc_collect_as(1);
            gc_concurrent_start(2);
        } else if (done || full || gc_since > most) {
            if (!gc_concurrent_finish()) {
                gc_collect_as(0);
            }
        } else {
            gc_collect_as(1);
        }
    } else if (major && !full && gc_arena_depth == 0 && gc_concurrent_words >= 0 && gc_live >= gc_concurrent_words) {
        gc_collect_as(1);
        gc_concurrent_start(1);
    } else {
        gc_collect_as(!(major || full));
    }
    int64_t took = elya_platform_now_us() - began;
    gc_longest_pause = took > gc_longest_pause ? took : gc_longest_pause;
#endif
}

/* The classes' spans, and the medium classes themselves (see above). */
static void gc_make_classes(void) {
    for (int i = 0; i < GC_SMALL_CLASSES; i++) {
        size_t m = 1;
        while ((m * ELYA_PAGE_BYTES - GC_PAGE_HEADER) / ((size_t)gc_class_words[i] * 8) < 4) {
            m++;
        }
        gc_class_pages[i] = (uint32_t)m;
    }
    gc_n_classes = GC_SMALL_CLASSES;
    size_t w = 128;
    while (gc_n_classes < GC_N_CLASSES) {
        size_t target = w + w / 8 + 1, best = 0, best_m = 0;
        if (target > 4096) {
            break;
        }
        /* The span, of eight pages at most (more only if fewer hold no two
         * slots), whose exact fill is nearest above the target. */
        for (size_t m = 1; m <= 64; m++) {
            size_t room = (m * ELYA_PAGE_BYTES - GC_PAGE_HEADER) / 8, k = room / target;
            if (k >= 2 && k <= GC_MAX_SLOTS && (best == 0 || room / k < best)) {
                best = room / k;
                best_m = m;
            }
            if (m >= 8 && best) {
                break;
            }
        }
        if (!best) {
            break;
        }
        gc_class_words[gc_n_classes] = (uint32_t)best;
        gc_class_pages[gc_n_classes] = (uint32_t)best_m;
        gc_n_classes++;
        w = best;
    }
}

void elya_gc_setup(const int64_t *descriptors, int64_t n_ctors, int64_t stress) {
    gc_descriptors = (int64_t *)descriptors;
    gc_n_ctors = n_ctors;
    gc_stress = stress;
    gc_due = gc_budget();
    gc_make_classes();
    for (int64_t w = 0; w <= 128; w++) {
        int c = 0;
        while ((int64_t)gc_class_words[c] < w) {
            c++;
        }
        gc_class_for[w] = (int8_t)c;
    }
}

/* ---- allocation (D4) ---- */

static void *gc_alloc_large(int64_t words) {
    if ((uint64_t)words > ((size_t)-1 - GC_PAGE_HEADER) / 16 || (uint64_t)words > 0xFFFFFFFFu) {
        elya_platform_fail("elya: out of memory\n");
    }
    size_t bytes = GC_PAGE_HEADER + (size_t)words * 8;
    size_t n = (bytes + ELYA_PAGE_BYTES - 1) / ELYA_PAGE_BYTES;
    Page *pg = gc_take_run(n);
    if (!pg) {
        /* Empty pages may wait in other classes' unswept lists. */
        gc_finish_sweeping();
        pg = gc_take_run(n);
    }
    if (!pg && gc_grow(n * ELYA_PAGE_BYTES)) {
        pg = gc_take_run(n);
    }
    if (!pg) {
        gc_collect();
        gc_finish_sweeping();
        pg = gc_take_run(n);
    }
    if (!pg) {
        elya_platform_fail(gc_oom_what);
    }
    gc_set_kind(pg, PAGE_LARGE);
    pg->large = 1;
    pg->rescan = 0;
    pg->slot_words = (uint32_t)words;
    pg->nslots = 1;
    pg->npages = (uint32_t)n;
    pg->unswept = 0;
    pg->major = gc_majors;
    memset(pg->set_of, 0, sizeof pg->set_of);
    memset(pg->dead, 0, sizeof pg->dead);
    pg->next = gc_large;
    gc_large = pg;
    int64_t *p = page_slots(pg);
    memset(p, 0, (size_t)words * 8);
    return p;
}

#ifdef ELYA_FREESTANDING
/* The pages free in every chunk (a board has one or a few). */
static size_t gc_free_pages(void) {
    size_t n = 0;
    for (size_t i = 0; i < gc_n_chunks; i++) {
        n += gc_chunks[i].nfree;
    }
    return n;
}
#endif

/* The words a program may allocate before the next collection: the larger
 * of the floor and the last live level, as above, on a board; hosted, of the
 * floor and twice the live level (spec 2026-12-12-elya-faster-roots R2: the
 * compiler in Elya checking itself spent a third of its time collecting, a
 * fifth less with this; the heap peaks near three times what is live, not
 * two). Since the generations (G3), of 128 Ki words, which a cache holds, and
 * twice what the last collection looked at, so collecting costs a bounded
 * share whatever is live; what is live may double before a major one. */
static inline int64_t gc_budget(void) {
#ifdef ELYA_FREESTANDING
    return gc_live > GC_THRESHOLD_WORDS ? gc_live : GC_THRESHOLD_WORDS;
#else
    /* Of what it marked, no more than 8 MB: the next pause is for what lives
     * of that much. The roots and what was written are looked at each time, so
     * they count in full. */
    int64_t work = gc_work - gc_again < GC_MOST_WORDS / 2 ? gc_work - gc_again : GC_MOST_WORDS / 2;
    work = 2 * (work > gc_again ? work : gc_again);
    return work > 2 * GC_THRESHOLD_WORDS ? work : 2 * GC_THRESHOLD_WORDS;
#endif
}

/* `words` 8-byte words, zeroed: the contract the constructor code relies on. */
static void *gc_arena_alloc(int64_t depth, int64_t words);

void *elya_alloc(int64_t words) {
    if (gc_arena_depth > 0 && !gc_no_collect && !gc_heap_only &&
        (gc_region != GC_REGION_FULL || gc_arena_depth > 1)) {
        return gc_arena_alloc(gc_arena_depth, words < 1 ? 1 : words);
    }
    /* Roots for a collection triggered here are already on the shadow stack;
     * the new object is not yet a mark target. */
    if (gc_no_collect) {
        /* a working block: no collection, and none counted toward the next */
    } else if (gc_allocated >= gc_due) {
        gc_collect_due();
    } else if (gc_stress > 0 && ++gc_stress_count >= gc_stress) {
        gc_stress_count = 0;
        gc_collect_due();
    }
    if (words < 1) {
        words = 1;
    }
    if (!gc_no_collect) {
        gc_allocated += words;
    }
    int cls = gc_class_of(words);
    if (cls < 0) {
        return gc_alloc_large(words);
    }
    Class *c = &gc_classes[cls];
    if (!c->cur || !c->cur->free) {
#ifdef ELYA_FREESTANDING
        /* Keep the reserve for working blocks (above); not again before as
         * much as the reserve has been allocated, so a region nearly full of
         * live values does not collect at every page. */
        if (!gc_no_collect && gc_allocated >= (int64_t)(ELYA_RESERVE_PAGES * (ELYA_PAGE_BYTES / 8)) &&
            gc_free_pages() < ELYA_RESERVE_PAGES) {
            gc_collect();
        }
#endif
        c->cur = gc_next_page_of(c);
        if (!c->cur) {
            c->cur = gc_new_small_page(cls);
        }
        if (!c->cur) {
            /* Empty pages may wait in other classes' unswept lists. */
            gc_finish_sweeping();
            c->cur = gc_new_small_page(cls);
        }
        if (!c->cur && gc_grow(ELYA_PAGE_BYTES)) {
            /* No page left: more memory where the platform has it (hosted;
             * the budget, D7, already decides when to collect)... */
            c->cur = gc_new_small_page(cls);
        }
        if (!c->cur) {
            /* ...else a collection may free some (a board's fixed region). */
            gc_collect();
            c->cur = gc_next_page_of(c);
            if (!c->cur) {
                gc_finish_sweeping();
                c->cur = gc_new_small_page(cls);
            }
            if (!c->cur) {
                elya_platform_fail(gc_oom_what);
            }
        }
    }
    Page *pg = c->cur;
    int64_t *s = (int64_t *)pg->free;
    pg->free = *(void **)s;
    for (int64_t i = 0; i < words; i++) {
        s[i] = 0;
        __asm__("" : : "r"(i)); /* a few stores, not a call of memset (F4) */
    }
    return s;
}

/* Working memory outside the program's values, from the same heap (spec
 * 2026-11-13-elya-platform-layer D5): `realloc`'s contract ((NULL, n) a new
 * block, (p, n) p grown, (p, 0) p freed, NULL returned). A board has one
 * memory; this is how the runtime's own lists and texts live in it. A block is
 * kept while held, and free memory again as soon as it is freed. Allocating
 * one never collects (the caller's values may be on no root), so it needs
 * pages free now; none is the out-of-memory failure. */
void *elya_gc_scratch(void *p, size_t bytes) {
    int64_t *old = p ? (int64_t *)p - 3 : NULL;
    int64_t *fresh = NULL;
    if (old && bytes && ((size_t)elya_gc_words(old) - 3) * 8 >= bytes) {
        return p; /* its slot already holds `bytes` (a class rounds up) */
    }
    if (bytes) {
        if (bytes > ((size_t)-1) / 2) {
            elya_platform_fail("elya: out of memory\n");
        }
        gc_no_collect = 1;
        fresh = (int64_t *)elya_alloc(3 + (int64_t)((bytes + 7) / 8));
        gc_no_collect = 0;
        fresh[0] = -1;
        fresh[1] = 0;
        fresh[2] = ELYA_WORD(gc_scratch_held);
        if (gc_scratch_held) {
            gc_scratch_held[1] = ELYA_WORD(fresh);
        }
        gc_scratch_held = fresh;
        if (old) {
            size_t had = ((size_t)elya_gc_words(old) - 3) * 8;
            memcpy(fresh + 3, old + 3, had < bytes ? had : bytes);
        }
    }
    if (old) {
        int64_t *prev = (int64_t *)(intptr_t)old[1], *next = (int64_t *)(intptr_t)old[2];
        if (prev) {
            prev[2] = ELYA_WORD(next);
        } else {
            gc_scratch_held = next;
        }
        if (next) {
            next[1] = ELYA_WORD(prev);
        }
        /* A freed block is free memory at once: the next working block may
         * be allocated before any collection (none runs under one), and a
         * board's region holds little garbage of its own making (the review's
         * B1: 250 `==` on two-field values filled 256 KiB). A run's pages go
         * back; a slot goes on its page's free list, its mark (it was a root)
         * cleared, and its page allocates next if the class's current one is
         * full and the page was swept since the last collection (an unswept
         * page is never allocated from: its sweep would free what was). Under
         * stress mode the collector frees it, poisoned. */
        Page *pg = gc_page_of(old);
        if (pg && pg->large && gc_stress == 0) {
            for (Page **link = &gc_large; *link; link = &(*link)->next) {
                if (*link == pg) {
                    *link = pg->next;
                    gc_release_pages(pg, pg->npages);
                    break;
                }
            }
        } else if (pg && gc_stress == 0) {
            bit_clear(gc_marks(pg), gc_slot_index(pg, old));
            *(void **)old = pg->free;
            pg->free = old;
            Class *c = &gc_classes[pg->cls];
            if ((!c->cur || !c->cur->free) && !gc_waits(pg)) {
                c->cur = pg;
            }
        }
    }
    return fresh ? (void *)(fresh + 3) : NULL;
}

/* ---- arenas (spec 2026-12-19-elya-arenas) ---- */

/* `n` pages for an arena: free ones, or after a collection (unless one may
 * not run: copying out), or the platform's (hosted). */
static Page *gc_arena_pages(size_t n) {
    Page *pg = gc_take_run(n);
    if (!pg && !gc_no_collect) {
        gc_collect();
        gc_finish_sweeping();
        pg = gc_take_run(n);
    }
    if (!pg && gc_grow(n * ELYA_PAGE_BYTES)) {
        pg = gc_take_run(n);
    }
    if (!pg) {
        elya_platform_fail(gc_oom_what);
    }
    return pg;
}

/* R3: whether a region has all its pages and wants `n` more: from here on the
 * program allocates in the heap. What the second thread marks may come to name
 * the region's objects, so it is stopped. */
static int64_t gc_region_pages = 0;
#ifndef ELYA_REGION_PAGES
#define ELYA_REGION_PAGES ((int64_t)(((size_t)8 << 20) / ELYA_PAGE_BYTES))
#endif
static int gc_region_ends(int64_t depth, int64_t n) {
    if (depth != 1 || gc_region != GC_REGION_OPEN) {
        return 0;
    }
    gc_region_pages += n;
    if (gc_region_pages <= ELYA_REGION_PAGES) {
        return 0;
    }
    gc_concurrent_stop();
    gc_region = GC_REGION_FULL;
    gc_region_aged = 0;
    return 1;
}

/* `words` zeroed words in the arena at `depth`, after their size word (A2). */
static void *gc_arena_alloc(int64_t depth, int64_t words) {
    Arena *a = &gc_arenas[depth - 1];
    const int64_t room = (int64_t)((ELYA_PAGE_BYTES - GC_PAGE_HEADER) / 8);
    int64_t need = words + 1;
    Page *pg = a->cur;
    if (need > room) {
        /* A run of its own, the one object in it. */
        if (gc_region_ends(depth, (int64_t)(((size_t)need * 8 + GC_PAGE_HEADER) / ELYA_PAGE_BYTES) + 1)) {
            return elya_alloc(words);
        }
        size_t n = ((size_t)need * 8 + GC_PAGE_HEADER + ELYA_PAGE_BYTES - 1) / ELYA_PAGE_BYTES;
        pg = gc_arena_pages(n);
        memset(pg, 0, sizeof(Page));
        pg->npages = (uint32_t)n;
        pg->cls = (uint32_t)depth;
        gc_set_kind(pg, PAGE_ARENA);
        pg->next = a->pages;
        a->pages = pg;
    } else if (!pg || room - (int64_t)pg->slot_words < need) {
        if (gc_region_ends(depth, 1)) {
            return elya_alloc(words);
        }
        pg = gc_arena_pages(1);
        memset(pg, 0, sizeof(Page));
        pg->npages = 1;
        pg->cls = (uint32_t)depth;
        gc_set_kind(pg, PAGE_ARENA);
        pg->next = a->pages;
        a->pages = pg;
        a->cur = pg;
    }
    int64_t *h = page_slots(pg) + pg->slot_words;
    pg->slot_words += (uint32_t)need;
    h[0] = words;
    for (int64_t i = 1; i <= words; i++) {
        h[i] = 0;
    }
    return h + 1;
}

/* The region a word names: an arena's depth, or 0 (the heap, a static block,
 * or not a pointer at all). */
static int64_t gc_region_of(int64_t w) {
    void *p = (void *)(intptr_t)w;
    if (!w || gc_kind_of(p) != PAGE_ARENA) {
        return 0;
    }
    return (int64_t)gc_page_of(p)->cls;
}

/* Copying out (A3): every object reachable from `w` in an arena deeper than
 * `to` is copied into region `to`, sharing kept (a copied object's size word
 * names its copy until the copy is done, then is put back), no collection
 * meanwhile. The copies wait in `todo` to have their own fields copied. */
static int64_t *gc_copy_todo = NULL;
static size_t gc_copy_n = 0, gc_copy_cap = 0;
static int64_t *gc_copy_done = NULL; /* the originals and their sizes, to restore */
static size_t gc_done_n = 0, gc_done_cap = 0;

static int64_t gc_forward(int64_t w, int64_t to) {
    if (gc_region_of(w) <= to) {
        return w;
    }
    int64_t *p = (int64_t *)(intptr_t)w;
    if (p[-1] < 0) {
        return ~p[-1];
    }
    int64_t words = p[-1];
    int64_t *q = to == 0 ? (gc_heap_only = 1, (int64_t *)elya_alloc(words)) : (int64_t *)gc_arena_alloc(to, words);
    gc_heap_only = 0;
    memcpy(q, p, (size_t)words * 8);
    if (gc_done_n + 2 > gc_done_cap) {
        gc_done_cap = gc_done_cap ? 2 * gc_done_cap : 128;
        gc_copy_done = (int64_t *)elya_gc_scratch(gc_copy_done, gc_done_cap * sizeof(int64_t));
        gc_no_collect = 1; /* elya_gc_scratch clears it */
    }
    gc_copy_done[gc_done_n++] = ELYA_WORD(p);
    gc_copy_done[gc_done_n++] = words;
    p[-1] = ~ELYA_WORD(q);
    if (gc_copy_n == gc_copy_cap) {
        gc_copy_cap = gc_copy_cap ? 2 * gc_copy_cap : 64;
        gc_copy_todo = (int64_t *)elya_gc_scratch(gc_copy_todo, gc_copy_cap * sizeof(int64_t));
        gc_no_collect = 1;
    }
    gc_copy_todo[gc_copy_n++] = ELYA_WORD(q);
    return ELYA_WORD(q);
}

static int64_t gc_copy_out(int64_t w, int64_t to) {
    int held = gc_no_collect;
    gc_no_collect = 1;
    int64_t r = gc_forward(w, to);
    while (gc_copy_n > 0) {
        int64_t *q = (int64_t *)(intptr_t)gc_copy_todo[--gc_copy_n];
        int64_t tag = q[0];
        if (tag < 0 || tag >= gc_n_ctors) {
            continue;
        }
        int64_t arity = gc_descriptors[2 * tag];
        if (arity < 0) {
            for (int64_t i = 0; i < q[1]; i++) {
                q[3 + i] = gc_forward(q[3 + i], to);
            }
            continue;
        }
        for (int64_t f = 0; f < arity; f++) {
            if (gc_field_is_heap(tag, f)) {
                q[1 + f] = gc_forward(q[1 + f], to);
            }
        }
    }
    /* The originals' size words back: their arena may go on (A4). */
    for (size_t i = 0; i < gc_done_n; i += 2) {
        ((int64_t *)(intptr_t)gc_copy_done[i])[-1] = gc_copy_done[i + 1];
    }
    gc_done_n = 0;
    gc_copy_todo = (int64_t *)elya_gc_scratch(gc_copy_todo, 0);
    gc_copy_cap = 0;
    gc_copy_done = (int64_t *)elya_gc_scratch(gc_copy_done, 0);
    gc_done_cap = 0;
    gc_no_collect = held;
    return r;
}

int64_t elya_arena_begin(void) {
    if (gc_arena_depth == ELYA_MAX_ARENAS) {
        elya_platform_fail("elya: arena: more than 64 open at once\n");
    }
    Arena *a = &gc_arenas[gc_arena_depth];
    a->pages = NULL;
    a->cur = NULL;
    a->handler = elya_current_handler;
    return ++gc_arena_depth;
}

/* The arena's end (A3): the result copied out if it is a heap value, then
 * every page given back. A collection first, with the result a root, so the
 * copy finds the room the heap's garbage held. */
int64_t elya_arena_finish(int64_t token, int64_t w, int64_t is_ptr) {
    if (token != gc_arena_depth || token <= 0) {
        elya_platform_fail("elya: arena: finished out of order\n");
    }
    Arena *a = &gc_arenas[token - 1];
    if (a->handler != elya_current_handler) {
        elya_platform_fail("elya: arena: a handler outlived its arena\n");
    }
    if (is_ptr && gc_region_of(w) >= token) {
        elya_gc_push((void *)(intptr_t)w);
        gc_collect();
        gc_finish_sweeping();
        w = ELYA_WORD(gc_shadow[gc_shadow_top - 1]);
        elya_gc_pop();
        w = gc_copy_out(w, token - 1);
    }
    for (Page *pg = a->pages; pg;) {
        Page *next = pg->next;
        gc_release_pages(pg, pg->npages);
        pg = next;
    }
    a->pages = NULL;
    a->cur = NULL;
    gc_arena_depth--;
    return w;
}

/* A heap value `x` stored into `holder` (an array, in place: A4): copied out
 * first if it is in an arena deeper than the holder's region. */
int64_t elya_arena_store(void *holder, int64_t x) {
    int64_t to = gc_region_of(ELYA_WORD(holder));
    return gc_region_of(x) > to ? gc_copy_out(x, to) : x;
}

/* Whether an arena is open (the runtime's barrier asks first, cheaply). */
int elya_arena_open(void) { return gc_arena_depth > 0; }

/* Room for `words` where nothing holds `cell` any more (spec
 * 2026-12-24-elya-ownership O5), an object of as many: `cell` itself, unless
 * it is old. An old one written into would have to be scanned again, and a
 * second thread may be reading it. */
void *elya_own(void *cell, int64_t words) {
    Chunk *c = gc_chunk_of(cell);
    if (!c) {
        return elya_alloc(words);
    }
    if (gc_arena_depth == 0) {
#ifndef ELYA_FREESTANDING
        /* A constructor's object is small: its page is the one it is in. */
        Page *pg = chunk_page(c, chunk_index(c, cell));
        if (pg->set_of[gc_cur] == gc_set[gc_cur] && bit_get(pg->bits[gc_cur], gc_slot_index(pg, cell))) {
            return elya_alloc(words);
        }
#endif
        return cell;
    }
    if (gc_arena_depth == 1 && gc_region == GC_REGION_OPEN) {
        return c->kinds[chunk_index(c, cell)] == PAGE_ARENA ? cell : elya_alloc(words);
    }
    uint8_t kind;
    Page *pg = gc_page_kind(cell, &kind);
    /* Not in a full region: its objects are old. */
    return pg && kind == PAGE_ARENA && gc_arena_depth == pg->cls && (gc_region != GC_REGION_FULL || pg->cls > 1)
               ? cell
               : elya_alloc(words);
}

/* ---- regions the compiler found (spec 2026-12-24-elya-regions) ----
 *
 * Around a call of pure functions that gives a number. One at a time, never in
 * an arena. A call that filled its region once is not given one again. */
#ifdef ELYA_FREESTANDING
int64_t elya_region_open(int64_t site) {
    (void)site;
    return 0;
}
int64_t elya_region_shut(int64_t token) {
    (void)token;
    return 0;
}
#else
/* By site (R5): how often in a row the call allocated enough that a collection
 * would keep some of it, and not more than a region might hold; from
 * GC_REGION_MISSED on, how often it did not, and at GC_REGION_NEVER only asked
 * now and then; one that filled its region never is (GC_REGION_BAD). A call is given a region after two that were so. */
enum { GC_REGION_USED = 2, GC_REGION_MISSED = 100, GC_REGION_NEVER = 116, GC_REGION_BAD = 255, GC_REGION_WATCHED = 2 };
static uint8_t gc_region_at[1024];
#define GC_REGION_LEAST ((int64_t)1 << 15) /* words */
/* Twice a region: in one, more objects are used again (`elya_own`). */
#define GC_REGION_MOST (ELYA_REGION_PAGES * (int64_t)(ELYA_PAGE_BYTES / 8) * 2)
static void gc_region_took(int64_t site, int64_t words) {
    uint8_t *at = &gc_region_at[site];
    if (words >= GC_REGION_LEAST && words <= GC_REGION_MOST) {
        *at = *at >= GC_REGION_MISSED ? 1 : *at < GC_REGION_USED ? *at + 1 : *at;
    } else {
        *at = *at == GC_REGION_NEVER ? *at : *at >= GC_REGION_MISSED ? *at + 1 : GC_REGION_MISSED;
    }
}
static int64_t gc_region_site = 0, gc_region_wrote = 0;
/* The last region's first page, for the next: most need no more. */
static Page *gc_region_page = NULL;
static int64_t gc_regions = 0, gc_region_from = 0;
static uint32_t gc_region_asked = 0;
/* ELYA_REGIONS=1: every one, for tests.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
static int gc_region_always = 0;

int64_t elya_region_open(int64_t site) {
    site &= 1023;
    if (gc_arena_depth > 0 || (gc_region_at[site] >= GC_REGION_NEVER && (gc_region_at[site] == GC_REGION_BAD || ++gc_region_asked % 64)) ||
        gc_no_collect) {
        return 0;
    }
    if (gc_region_at[site] != GC_REGION_USED && gc_region_always == 0) {
        gc_region_site = site;
        gc_region_from = gc_total + gc_allocated;
        return GC_REGION_WATCHED;
    }
    Arena *a = &gc_arenas[0];
    a->pages = a->cur = gc_region_page;
    a->handler = elya_current_handler;
    if (gc_region_page) {
        gc_region_page->next = NULL;
        gc_region_page->slot_words = 0;
    }
    gc_region_pages = gc_region_page ? 1 : 0;
    gc_region_page = NULL;
    gc_region = GC_REGION_OPEN;
    gc_region_site = site;
    gc_region_wrote = gc_n_wrote;
    gc_regions++;
    gc_arena_depth = 1;
    return 1;
}

int64_t elya_region_shut(int64_t token) {
    if (token != 1) {
        if (token) {
            gc_region_took(gc_region_site, gc_total + gc_allocated - gc_region_from);
        }
        return 0;
    }
    Arena *a = &gc_arenas[0];
    if (gc_region == GC_REGION_FULL) {
        gc_region_at[gc_region_site] = GC_REGION_BAD;
    } else {
        gc_region_took(gc_region_site, gc_region_pages * (int64_t)(ELYA_PAGE_BYTES / 8));
    }
    /* An old object written into, dead now, may name what goes: forgotten by
     * a collection that begins at the roots. */
    int64_t kept = 0;
    for (int64_t i = 0; gc_region_aged && i < gc_n_wrote; i++) {
        if (gc_kind_of(gc_wrote[i]) != PAGE_ARENA) {
            gc_wrote[kept++] = gc_wrote[i];
        }
    }
    gc_n_wrote = gc_region_aged ? kept : gc_n_wrote;
    if (gc_n_wrote > 0 && (gc_region == GC_REGION_FULL || gc_n_wrote != gc_region_wrote)) {
        gc_wrote_full = 1;
    }
    for (Page *pg = a->pages; pg;) {
        Page *next = pg->next;
        if (!next && pg->npages == 1) {
            gc_region_page = pg;
        } else {
            gc_release_pages(pg, pg->npages);
        }
        pg = next;
    }
    a->pages = NULL;
    a->cur = NULL;
    gc_region = GC_REGION_NONE;
    gc_region_aged = 0;
    gc_arena_depth = 0;
    return 0;
}
#endif
