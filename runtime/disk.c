/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* Arrays in files (spec 2026-12-24-elya-out-of-core), for std/disk.elya: a
 * file seen as memory, which the system reads and writes a page at a time as
 * it is used. Called as C functions, so a program that has none names none. */

typedef struct {
    unsigned char *at; /* NULL when there are no elements */
    int64_t n, w;
#ifdef _WIN32
    HANDLE file, map;
#else
    int file;
#endif
} ElyaDisk;

static _Noreturn void disk_fail(const char *what, const char *path) {
    elya_platform_flush();
    fprintf(stderr, "elya: disk: %s `%s`\n", what, path);
    elya_platform_exit(1);
    abort();
}
static void disk_in(const ElyaDisk *d, int64_t at, int64_t n) {
    if (n < 0 || at < 0 || at > d->n || n > d->n - at) {
        elya_platform_flush();
        fprintf(stderr, "elya: disk: elements %lld to %lld are not all there (the file has %lld)\n",
                (long long)at, (long long)(n < 0 || at > INT64_MAX - n ? at : at + n), (long long)d->n);
        elya_platform_exit(1);
    }
}

/* `n` elements of `w` bytes, made 0; or, below 0, those the file has. */
int64_t elya_disk_open(const char *path, int64_t n, int64_t w) {
    ElyaDisk *d = (ElyaDisk *)calloc(1, sizeof *d);
    if (!d) {
        disk_fail("no memory for", path);
    }
    if (n > INT64_MAX / 16) {
        disk_fail("too many elements for", path);
    }
    d->w = w;
#ifdef _WIN32
    wchar_t *wide = elya_wide_path(path);
    d->file = wide ? CreateFileW(wide, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL,
                                 n < 0 ? OPEN_EXISTING : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)
                   : INVALID_HANDLE_VALUE;
    free(wide);
    if (d->file == INVALID_HANDLE_VALUE) {
        disk_fail(n < 0 ? "cannot open" : "cannot make", path);
    }
    LARGE_INTEGER size;
    if (n < 0) {
        if (!GetFileSizeEx(d->file, &size)) {
            disk_fail("cannot open", path);
        }
        n = size.QuadPart / w;
    } else {
        size.QuadPart = n * w;
        if (!SetFilePointerEx(d->file, size, NULL, FILE_BEGIN) || !SetEndOfFile(d->file)) {
            disk_fail("no room for", path);
        }
    }
    if (n > 0) {
        d->map = CreateFileMappingW(d->file, NULL, PAGE_READWRITE, 0, 0, NULL);
        d->at = d->map ? (unsigned char *)MapViewOfFile(d->map, FILE_MAP_ALL_ACCESS, 0, 0, 0) : NULL;
        if (!d->at) {
            disk_fail("cannot map", path);
        }
    }
#else
    d->file = open(path, O_RDWR | (n < 0 ? 0 : O_CREAT | O_TRUNC), 0666);
    if (d->file < 0) {
        disk_fail(n < 0 ? "cannot open" : "cannot make", path);
    }
    if (n < 0) {
        struct stat st;
        if (fstat(d->file, &st) != 0 || !S_ISREG(st.st_mode)) {
            disk_fail("cannot open", path);
        }
        n = (int64_t)st.st_size / w;
    } else if (ftruncate(d->file, (off_t)(n * w)) != 0) {
        disk_fail("no room for", path);
    }
    if (n > 0) {
        void *p = mmap(NULL, (size_t)(n * w), PROT_READ | PROT_WRITE, MAP_SHARED, d->file, 0);
        if (p == MAP_FAILED) {
            disk_fail("cannot map", path);
        }
        d->at = (unsigned char *)p;
    }
#endif
    d->n = n;
    return (int64_t)(intptr_t)d;
}
int64_t elya_disk_length(int64_t h) { return ((ElyaDisk *)(intptr_t)h)->n; }
void elya_disk_close(int64_t h) {
    ElyaDisk *d = (ElyaDisk *)(intptr_t)h;
    int bad = 0;
#ifdef _WIN32
    if (d->at) {
        bad |= !FlushViewOfFile(d->at, 0);
        UnmapViewOfFile(d->at);
        CloseHandle(d->map);
    }
    bad |= !FlushFileBuffers(d->file);
    CloseHandle(d->file);
#else
    if (d->at) {
        bad |= msync(d->at, (size_t)(d->n * d->w), MS_SYNC) != 0;
        munmap(d->at, (size_t)(d->n * d->w));
    }
    bad |= close(d->file) != 0;
#endif
    free(d);
    if (bad) {
        disk_fail("not all could be written to", "the file");
    }
}
int64_t elya_disk_get(int64_t h, int64_t i) {
    const ElyaDisk *d = (const ElyaDisk *)(intptr_t)h;
    if (i < 0 || i >= d->n) {
        disk_in(d, i, 1);
    }
    if (d->w == 4) {
        uint32_t x;
        memcpy(&x, d->at + 4 * i, 4);
        return x;
    }
    int64_t x;
    memcpy(&x, d->at + 8 * i, 8);
    return x;
}
void elya_disk_set(int64_t h, int64_t i, int64_t x) {
    ElyaDisk *d = (ElyaDisk *)(intptr_t)h;
    if (i < 0 || i >= d->n) {
        disk_in(d, i, 1);
    }
    if (d->w == 4) {
        uint32_t y = (uint32_t)x;
        memcpy(d->at + 4 * i, &y, 4);
    } else {
        memcpy(d->at + 8 * i, &x, 8);
    }
}
/* `xs` is the array's first element. */
void elya_disk_load(void *xs, int64_t h, int64_t at, int64_t n) {
    const ElyaDisk *d = (const ElyaDisk *)(intptr_t)h;
    disk_in(d, at, n);
    if (n > 0) {
        memcpy(xs, d->at + at * d->w, (size_t)(n * d->w));
    }
}
void elya_disk_store(const void *xs, int64_t h, int64_t at, int64_t n) {
    ElyaDisk *d = (ElyaDisk *)(intptr_t)h;
    disk_in(d, at, n);
    if (n > 0) {
        memcpy(d->at + at * d->w, xs, (size_t)(n * d->w));
    }
}

/* ---- A file's bytes, one to an element (std/bytes.elya) ----⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */

static _Noreturn void bytes_fail(const char *what, const char *path) {
    elya_platform_flush();
    fprintf(stderr, "elya: cannot %s `%s`\n", what, path);
    elya_platform_exit(1);
}
static FILE *bytes_open(const char *path, const char *how) {
    FILE *f = fopen(path, how);
    if (f == NULL) {
        bytes_fail(how[0] == 'w' ? "write" : "read", path);
    }
    return f;
}
void elya_bytes_write(const int64_t *xs, const char *path, int64_t n) {
    unsigned char part[4096];
    FILE *f = bytes_open(path, "wb");
    int64_t i = 0;
    while (i < n) {
        size_t k = 0;
        while (k < sizeof part && i < n) {
            part[k++] = (unsigned char)xs[i++];
        }
        if (fwrite(part, 1, k, f) != k) {
            bytes_fail("write", path);
        }
    }
    if (fclose(f) != 0) {
        bytes_fail("write", path);
    }
}
int64_t elya_bytes_size(const char *path) {
    unsigned char part[4096];
    FILE *f = bytes_open(path, "rb");
    int64_t n = 0;
    size_t k;
    while ((k = fread(part, 1, sizeof part, f)) > 0) {
        n += (int64_t)k;
    }
    fclose(f);
    return n;
}
void elya_bytes_read(int64_t *xs, const char *path, int64_t n) {
    unsigned char part[4096];
    FILE *f = bytes_open(path, "rb");
    int64_t i = 0;
    size_t k;
    while (i < n && (k = fread(part, 1, sizeof part, f)) > 0) {
        for (size_t j = 0; j < k && i < n; j++) {
            xs[i++] = part[j];
        }
    }
    fclose(f);
}
