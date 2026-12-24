// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
/* The platform layer, hosted (spec 2026-11-13-elya-platform-layer D2): the
 * hooks runtime.c and gc.c declare, over the C library and the operating
 * system (Linux, macOS, Windows), and the program's own stack. Included at the
 * end of runtime.c unless ELYA_FREESTANDING is defined; never compiled alone. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <wchar.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#include <shellapi.h>
/* `CommandLineToArgvW`, for the arguments as UTF-8 (MSVC's linker reads the
 * request; MinGW links shell32 by default). */
#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#endif
#else
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>
#include <setjmp.h>
#include <signal.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif

#ifdef ELYA_JIT
void elya_jit_report(void);
#endif

/* Memory from the operating system (the collector's page source). */
void *elya_platform_pages(size_t bytes, size_t align) {
    size_t want = bytes + (align > 4096 ? align : 0);
#ifdef _WIN32
    char *m = (char *)VirtualAlloc(NULL, want, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
    char *m = (char *)mmap(NULL, want, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (m == (char *)MAP_FAILED) {
        m = NULL;
    }
#endif
    if (!m) {
        return NULL;
    }
    return (void *)(((uintptr_t)m + align - 1) & ~(uintptr_t)(align - 1));
}

void elya_platform_release(void *p, size_t bytes) {
#ifdef _WIN32
    (void)bytes;
    VirtualFree(p, 0, MEM_RELEASE);
#else
    munmap(p, bytes);
#endif
}

void elya_platform_init(void) {
#ifdef _WIN32
    /* The shim calls this first, so stdout is byte-exact for the WHOLE run --
     * including main's value line, which a program that never prints would
     * otherwise write in text mode as "\r\n" (found by the Windows gate on the
     * non-printing CPS-rooting corpus, 2026-10-04). elya_println keeps its own
     * call; it is now redundant but harmless. stderr too (2026-10-30): a
     * failure is one line, "elya: ...\n", which text mode wrote as "\r\n"
     * (the Windows gate on main: three native_any.rs tests read a stray "\r"). */
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
    /* Standard input as Rust reads a pipe: bytes, `\r\n` kept (spec
     * 2026-11-14-elya-files-and-arguments D5). */
    _setmode(_fileno(stdin), _O_BINARY);
    /* A console shows the program's bytes as UTF-8, as every other terminal
     * does: the box drawing of a diagnostic, any non-ASCII text (a console
     * on its legacy code page showed "ÔöÇ" for "─"). No effect on a pipe. */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

/* stdout buffered as the C library buffers it (flushed at exit and before a
 * failure's line); stderr as it comes. */
void elya_platform_write(int stream, const char *bytes, size_t n) {
#ifdef ELYA_DEBUGGED
    if (stream != 1) {
        dbg_hears(bytes, n);
    }
#endif
    fwrite(bytes, 1, n, stream == 1 ? stdout : stderr);
}

void elya_platform_flush(void) { fflush(stdout); }

void elya_platform_exit(int code) {
#ifdef ELYA_JIT
    /* Its second thread may be compiling: nothing of LLVM's is taken down. */
    if (getenv("ELYA_JIT_STATS")) {
        elya_jit_report();
    }
    fflush(NULL);
    _exit(code);
#else
#ifdef ELYA_DEBUGGED
    dbg_leaving(code);
#endif
    exit(code);
#endif
}

const char *elya_platform_getenv(const char *name) { return getenv(name); }

/* `io.set_env` (spec 2026-12-12-elya-driver-parity P2): the variable for this
 * process and the programs it runs. 1 set, 0 not (errno says why). */
int elya_platform_setenv(const char *name, const char *value) {
#ifdef _WIN32
    if (_putenv_s(name, value) != 0) {
        return 0;
    }
    return SetEnvironmentVariableA(name, value) != 0;
#else
    return setenv(name, value, 1) == 0;
#endif
}

void *elya_platform_scratch(void *p, size_t bytes) {
    if (bytes == 0) {
        free(p);
        return NULL;
    }
    return realloc(p, bytes);
}

/* A thread of the runtime's own (none runs Elya code). */
typedef struct {
    void (*f)(void *);
    void *arg;
#ifdef _WIN32
    HANDLE t;
#else
    pthread_t t;
#endif
} ElyaThread;

#ifdef _WIN32
static DWORD WINAPI elya_thread_main(LPVOID p) {
    ElyaThread *t = (ElyaThread *)p;
    t->f(t->arg);
    return 0;
}
#else
static void *elya_thread_main(void *p) {
    ElyaThread *t = (ElyaThread *)p;
    t->f(t->arg);
    return NULL;
}
#endif

void *elya_platform_spawn(void (*f)(void *), void *arg) {
    ElyaThread *t = (ElyaThread *)malloc(sizeof *t);
    if (!t) {
        return NULL;
    }
    t->f = f;
    t->arg = arg;
#ifdef _WIN32
    t->t = CreateThread(NULL, 0, elya_thread_main, t, 0, NULL);
    if (!t->t) {
        free(t);
        return NULL;
    }
#else
    /* The program's signals are its own thread's. */
    sigset_t all, was;
    sigfillset(&all);
    pthread_sigmask(SIG_SETMASK, &all, &was);
    int bad = pthread_create(&t->t, NULL, elya_thread_main, t);
    pthread_sigmask(SIG_SETMASK, &was, NULL);
    if (bad) {
        free(t);
        return NULL;
    }
#endif
    return t;
}

void elya_platform_join(void *thread) {
    ElyaThread *t = (ElyaThread *)thread;
#ifdef _WIN32
    WaitForSingleObject(t->t, INFINITE);
    CloseHandle(t->t);
#else
    pthread_join(t->t, NULL);
#endif
    free(t);
}

/* A thread that is not joined: whether it began. */
int elya_platform_start(void (*f)(void *), void *arg) {
    ElyaThread *t = (ElyaThread *)elya_platform_spawn(f, arg);
    if (!t) {
        return 0;
    }
    /* `t` is the thread's too, so it is not freed: a few words. */
#ifdef _WIN32
    CloseHandle(t->t);
#else
    pthread_detach(t->t);
#endif
    return 1;
}

/* Waiting until something is so, which another thread makes so and tells. */
typedef struct {
#ifdef _WIN32
    CRITICAL_SECTION m;
    CONDITION_VARIABLE c;
#else
    pthread_mutex_t m;
    pthread_cond_t c;
#endif
} ElyaSignal;
void *elya_platform_signal(void) {
    ElyaSignal *s = (ElyaSignal *)malloc(sizeof *s);
    if (s) {
#ifdef _WIN32
        InitializeCriticalSection(&s->m);
        InitializeConditionVariable(&s->c);
#else
        pthread_mutex_init(&s->m, NULL);
        pthread_cond_init(&s->c, NULL);
#endif
    }
    return s;
}
void elya_platform_wake(void *signal) {
    ElyaSignal *s = (ElyaSignal *)signal;
#ifdef _WIN32
    EnterCriticalSection(&s->m);
    WakeAllConditionVariable(&s->c);
    LeaveCriticalSection(&s->m);
#else
    pthread_mutex_lock(&s->m);
    pthread_cond_broadcast(&s->c);
    pthread_mutex_unlock(&s->m);
#endif
}
/* One less, told: what waits for 0 may then end the signal. */
void elya_platform_less(void *signal, int64_t *n) {
    ElyaSignal *s = (ElyaSignal *)signal;
#ifdef _WIN32
    EnterCriticalSection(&s->m);
    --*n;
    WakeAllConditionVariable(&s->c);
    LeaveCriticalSection(&s->m);
#else
    pthread_mutex_lock(&s->m);
    --*n;
    pthread_cond_broadcast(&s->c);
    pthread_mutex_unlock(&s->m);
#endif
}
void elya_platform_wait(void *signal, int (*so)(void *), void *arg) {
    ElyaSignal *s = (ElyaSignal *)signal;
#ifdef _WIN32
    EnterCriticalSection(&s->m);
    while (!so(arg)) {
        SleepConditionVariableCS(&s->c, &s->m, INFINITE);
    }
    LeaveCriticalSection(&s->m);
#else
    pthread_mutex_lock(&s->m);
    while (!so(arg)) {
        pthread_cond_wait(&s->c, &s->m);
    }
    pthread_mutex_unlock(&s->m);
#endif
}
void elya_platform_signal_end(void *signal) {
    ElyaSignal *s = (ElyaSignal *)signal;
#ifdef _WIN32
    DeleteCriticalSection(&s->m);
#else
    pthread_mutex_destroy(&s->m);
    pthread_cond_destroy(&s->c);
#endif
    free(s);
}

/* How many threads can run at once here. */
int64_t elya_platform_cores(void) {
#ifdef _WIN32
    SYSTEM_INFO i;
    GetSystemInfo(&i);
    return (int64_t)i.dwNumberOfProcessors;
#else
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n < 1 ? 1 : (int64_t)n;
#endif
}

/* A library of the system's, by either name, or NULL; and a name in it. */
void *elya_platform_library(const char *name, const char *other) {
#ifdef _WIN32
    HMODULE m = LoadLibraryA(name);
    return (void *)(m || !other ? m : LoadLibraryA(other));
#else
    void *m = dlopen(name, RTLD_NOW | RTLD_LOCAL);
    return m || !other ? m : dlopen(other, RTLD_NOW | RTLD_LOCAL);
#endif
}
void *elya_platform_symbol(void *library, const char *name) {
#ifdef _WIN32
    return (void *)(uintptr_t)GetProcAddress((HMODULE)library, name);
#else
    return dlsym(library, name);
#endif
}

int64_t elya_platform_now_us(void) {
#ifdef _WIN32
    LARGE_INTEGER n, f;
    QueryPerformanceCounter(&n);
    QueryPerformanceFrequency(&f);
    return (int64_t)((double)n.QuadPart * 1e6 / (double)f.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#endif
}

int64_t elya_platform_now_ms(void) {
#ifdef _WIN32
    return (int64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + (int64_t)(ts.tv_nsec / 1000000);
#endif
}

void elya_platform_sleep_ms(int64_t ms) {
#ifdef _WIN32
    /* `Sleep` may return before its interval, and `GetTickCount64` moves in
     * 10-16 ms steps, so wait on the clock `time.now_ms` reads until it has
     * moved by `ms` (the 2026-10-16 review). */
    int64_t end = elya_platform_now_ms() + ms;
    for (;;) {
        int64_t left = end - elya_platform_now_ms();
        if (left <= 0) {
            break;
        }
        Sleep(left > 0x7fffffff ? 0x7fffffff : (DWORD)left);
    }
#else
    /* An interrupted nanosleep goes on with what remains. */
    struct timespec req = {(time_t)(ms / 1000), (long)((ms % 1000) * 1000000L)};
    while (nanosleep(&req, &req) == -1 && errno == EINTR) {
    }
#endif
}

static FILE *elya_trace_file;

int elya_platform_trace_create(const char *path) {
    elya_trace_file = fopen(path, "wb");
    return elya_trace_file != NULL;
}

int elya_platform_trace_append(const char *bytes, size_t n) {
    fwrite(bytes, 1, n, elya_trace_file);
    return fflush(elya_trace_file) == 0 && !ferror(elya_trace_file);
}

void *elya_platform_file_open(const char *path) { return fopen(path, "rb"); }

int64_t elya_platform_file_read(void *file, char *into, int64_t n) {
    size_t got = fread(into, 1, (size_t)n, (FILE *)file);
    return ferror((FILE *)file) ? -1 : (int64_t)got;
}

void elya_platform_file_close(void *file) { fclose((FILE *)file); }

const char *elya_platform_error(void) { return strerror(errno); }

/* ---- A program's files, input and arguments (spec
 * 2026-11-14-elya-files-and-arguments D5). Paths are UTF-8; on Windows the
 * wide functions take them, so a path outside the ANSI code page means what it
 * means to Rust's standard library. The Windows half was written by ChatGPT
 * (OpenAI) to Claude's brief, checked here and by the Windows gate. */
#ifdef _WIN32
/* The path as the wide functions take it (malloc'd), or NULL with errno set. */
static wchar_t *elya_wide_path(const char *path) {
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (len == 0) {
        errno = GetLastError() == ERROR_NO_UNICODE_TRANSLATION ? EILSEQ : EINVAL;
        return NULL;
    }
    wchar_t *wide = (wchar_t *)malloc((size_t)len * sizeof(*wide));
    if (!wide) {
        errno = ENOMEM;
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, len) == 0) {
        DWORD error = GetLastError();
        free(wide);
        errno = error == ERROR_NO_UNICODE_TRANSLATION ? EILSEQ : EINVAL;
        return NULL;
    }
    return wide;
}

static FILE *elya_path_fopen(const char *path, const wchar_t *mode) {
    wchar_t *wide = elya_wide_path(path);
    if (!wide) {
        return NULL;
    }
    FILE *f = _wfopen(wide, mode);
    int saved = errno;
    free(wide);
    errno = saved;
    return f;
}

/* The file's kind (`_S_IFREG`, `_S_IFDIR`), or 0 when it cannot be asked. */
static int elya_path_kind(const char *path) {
    wchar_t *wide = elya_wide_path(path);
    if (!wide) {
        return 0;
    }
    struct __stat64 st;
    int found = _wstat64(wide, &st);
    free(wide);
    return found == 0 ? (int)(st.st_mode & _S_IFMT) : 0;
}

void *elya_platform_path_open(const char *path) { return elya_path_fopen(path, L"rb"); }
int elya_platform_path_exists(const char *path) { return elya_path_kind(path) == _S_IFREG; }
static int elya_path_is_dir(const char *path) { return elya_path_kind(path) == _S_IFDIR; }
static FILE *elya_path_create(const char *path) { return elya_path_fopen(path, L"wb"); }

/* The narrow `argv` is in the ANSI code page: the command line, as UTF-8. */
char **elya_platform_args(int argc, char **argv, int *count) {
    *count = argc;
    int n = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!wide) {
        return argv;
    }
    char **utf8 = (char **)calloc((size_t)n + 1, sizeof(*utf8));
    if (!utf8) {
        LocalFree(wide);
        return argv;
    }
    for (int i = 0; i < n; i++) {
        int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide[i], -1, NULL, 0, NULL, NULL);
        utf8[i] = len > 0 ? (char *)malloc((size_t)len) : NULL;
        if (!utf8[i] ||
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide[i], -1, utf8[i], len, NULL,
                                NULL) == 0) {
            for (int k = 0; k <= i; k++) {
                free(utf8[k]);
            }
            free(utf8);
            LocalFree(wide);
            return argv;
        }
    }
    LocalFree(wide);
#ifdef ELYA_JIT
    /* The command line is the program that runs this one's: its own name is
     * the second. */
    *count = n - 1;
    return utf8 + 1;
#else
    *count = n;
    return utf8;
#endif
}
#else
void *elya_platform_path_open(const char *path) { return fopen(path, "rb"); }

int elya_platform_path_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int elya_path_is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static FILE *elya_path_create(const char *path) { return fopen(path, "wb"); }

char **elya_platform_args(int argc, char **argv, int *count) {
    *count = argc;
    return argv;
}
#endif

/* `io.run` (spec 2026-11-27-elya-the-switch D1). */
static int elya_run_errno = 0;
const char *elya_platform_run_error(void) {
    int e = elya_run_errno;
    return e == ENOENT ? "no such file or directory"
           : (e == EACCES || e == EPERM) ? "permission denied"
                                         : strerror(e);
}
#ifdef _WIN32
/* One argument as `CommandLineToArgvW` reads it back: quoted when it holds a
 * space, a tab or a quote (or is empty), its backslashes doubled before a
 * quote. */
static wchar_t *elya_quote_arg(const wchar_t *a) {
    size_t n = wcslen(a);
    int plain = n > 0 && !wcspbrk(a, L" \t\"");
    wchar_t *q = (wchar_t *)malloc((2 * n + 3) * sizeof(wchar_t));
    if (!q) {
        return NULL;
    }
    if (plain) {
        wcscpy(q, a);
        return q;
    }
    size_t k = 0;
    q[k++] = L'"';
    for (size_t i = 0;; i++) {
        size_t bs = 0;
        while (i < n && a[i] == L'\\') {
            bs++;
            i++;
        }
        if (i == n) {
            for (size_t j = 0; j < 2 * bs; j++) {
                q[k++] = L'\\';
            }
            break;
        }
        if (a[i] == L'"') {
            for (size_t j = 0; j < 2 * bs + 1; j++) {
                q[k++] = L'\\';
            }
        } else {
            for (size_t j = 0; j < bs; j++) {
                q[k++] = L'\\';
            }
        }
        q[k++] = a[i];
    }
    q[k++] = L'"';
    q[k] = 0;
    return q;
}
int64_t elya_platform_run(char *const *argv) {
    size_t n = 0;
    while (argv[n]) {
        n++;
    }
    wchar_t **wide = (wchar_t **)calloc(n + 1, sizeof(*wide));
    if (!wide) {
        elya_run_errno = ENOMEM;
        return -1;
    }
    int ok = 1;
    /* The file as it is; its name in the command line quoted as the rest,
     * or a folder with a space in it makes two arguments. */
    wchar_t *file = NULL;
    for (size_t i = 0; i < n && ok; i++) {
        wchar_t *w = elya_wide_path(argv[i]);
        wide[i] = w ? elya_quote_arg(w) : NULL;
        if (i == 0) {
            file = w;
        } else {
            free(w);
        }
        ok = wide[i] != NULL;
    }
    intptr_t status = -1;
    if (ok) {
        fflush(NULL);
        errno = 0;
        status = _wspawnvp(_P_WAIT, file, (const wchar_t *const *)wide);
        elya_run_errno = errno;
    } else {
        elya_run_errno = EINVAL;
    }
    for (size_t i = 0; i < n; i++) {
        free(wide[i]);
    }
    free(file);
    free(wide);
    return status < 0 ? -1 : (int64_t)status;
}
#else
extern char **environ;
int64_t elya_platform_run(char *const *argv) {
    fflush(NULL);
    pid_t pid;
    int e = posix_spawnp(&pid, argv[0], NULL, NULL, argv, environ);
    if (e != 0) {
        elya_run_errno = e;
        return -1;
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            elya_run_errno = errno;
            return -1;
        }
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
#endif

/* The first failure of the writes or the close is the one kept: a write's
 * failure can surface only at the close. */
int elya_platform_path_write(const char *path, const char *bytes, int64_t n) {
    FILE *f = elya_path_create(path);
    if (!f) {
        return 0;
    }
    int failure = 0;
    if (n > 0 && fwrite(bytes, 1, (size_t)n, f) != (size_t)n) {
        failure = errno ? errno : EIO;
    }
    errno = 0;
    if (fclose(f) != 0 && failure == 0) {
        failure = errno ? errno : EIO;
    }
    errno = failure;
    return failure == 0;
}

/* `io.remove_file` (spec 2026-12-12-elya-cli-tests C3): 1 removed, 0 not
 * (errno says why); a directory is refused, never removed. */
int elya_platform_path_remove(const char *path) {
    if (elya_path_is_dir(path)) {
        errno = EISDIR;
        return 0;
    }
#ifdef _WIN32
    wchar_t *wide = elya_wide_path(path);
    if (!wide) {
        return 0;
    }
    /* A program that has just exited can keep its file locked for a moment
     * (its image unmapped late, or a virus scanner reading it): "permission
     * denied" is tried again for up to two seconds before it is the answer
     * (`elya run` removes the program it ran right after it ends). */
    int ok = _wremove(wide) == 0;
    for (int tries = 0; !ok && errno == EACCES && tries < 40; tries++) {
        Sleep(50);
        ok = _wremove(wide) == 0;
    }
    int saved = errno;
    free(wide);
    errno = saved;
    return ok;
#else
    return remove(path) == 0;
#endif
}

/* D2's reason, the evaluator's words: a directory is asked after the failure,
 * which keeps its errno. */
const char *elya_platform_path_error(const char *path) {
    int e = errno;
    const char *reason = elya_path_is_dir(path) ? "it is a directory"
                         : e == ENOENT          ? "no such file or directory"
                         : (e == EACCES || e == EPERM) ? "permission denied"
                                                      : strerror(e);
    errno = e;
    return reason;
}

int64_t elya_platform_stdin_read(char *into, int64_t n) {
    size_t got = fread(into, 1, (size_t)n, stdin);
    return ferror(stdin) ? -1 : (int64_t)got;
}

/* The program's own stack (spec 2026-10-16-elya-native-stack). `@main` calls
 * `elya_start` with `@elya_entry`, which calls `main`'s function; it runs on a
 * thread whose stack is a fixed, documented size (D1: 1 GiB, or ELYA_STACK_MIB,
 * D2), reserved, not committed, so a shallow program pays nothing. Reaching its
 * end is a NAMED failure, never a bare signal (D5). The collector never looks at
 * the machine stack (its roots are the shadow stack), so it is unaffected. */
#define ELYA_STACK_DEFAULT_MIB 1024
#define ELYA_STACK_MAX_MIB 1048576

typedef int64_t (*elya_entry_fn)(void);
static elya_entry_fn elya_entry_ptr;
static int64_t elya_entry_result;
static int64_t elya_stack_mib = ELYA_STACK_DEFAULT_MIB;

/* Output already written stays written (flushed first), then the one line,
 * exit status 1 like every runtime trap. */
static void elya_stack_overflowed(void) {
    fflush(stdout);
    fprintf(stderr, "elya: native stack overflow: recursion deeper than the %lld MiB stack\n",
            (long long)elya_stack_mib);
    fflush(stderr);
    exit(1);
}

__attribute__((noreturn)) static void elya_stack_unavailable(void) {
    fprintf(stderr, "elya: cannot reserve a stack of %lld MiB (ELYA_STACK_MIB sets a smaller one)\n",
            (long long)elya_stack_mib);
    exit(1);
}

/* A line is seen as it is printed, though not on a terminal (a notebook asks for it). */
static void elya_lines(void) {
    if (getenv("ELYA_LINES")) {
#ifdef _WIN32
        setvbuf(stdout, NULL, _IONBF, 0); /* its "line" buffering is none at all */
#else
        setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
#endif
    }
}

/* D2: a whole number of MiB, 1 to ELYA_STACK_MAX_MIB, or the default when the
 * variable is unset. Anything else stops here, before the program runs. */
static int64_t elya_stack_size_mib(void) {
    const char *s = getenv("ELYA_STACK_MIB");
    if (!s) {
        return ELYA_STACK_DEFAULT_MIB;
    }
    int64_t v = 0;
    int ok = *s != '\0';
    for (const char *p = s; ok && *p; p++) {
        if (*p < '0' || *p > '9') {
            ok = 0;
        } else {
            v = v * 10 + (*p - '0');
            if (v > ELYA_STACK_MAX_MIB) {
                ok = 0;
            }
        }
    }
    if (!ok || v < 1) {
        fputs("elya: ELYA_STACK_MIB must be a whole number of MiB from 1 to 1048576\n", stderr);
        exit(1);
    }
    return v;
}

#ifdef _WIN32
/* Room for the handler to run on the overflowed thread. */
static DWORD WINAPI elya_program_thread(LPVOID arg) {
    (void)arg;
    ULONG guarantee = 64 * 1024;
    SetThreadStackGuarantee(&guarantee);
    elya_entry_result = elya_entry_ptr();
    return 0;
}

static LONG CALLBACK elya_overflow_handler(PEXCEPTION_POINTERS e) {
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW) {
        elya_stack_overflowed();
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

int64_t elya_start(elya_entry_fn entry) {
    elya_lines();
    elya_stack_mib = elya_stack_size_mib();
    elya_trace_init();
    elya_entry_ptr = entry;
    AddVectoredExceptionHandler(1, elya_overflow_handler);
    HANDLE t = CreateThread(NULL, (SIZE_T)elya_stack_mib << 20, elya_program_thread, NULL,
                            STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (!t) {
        elya_stack_unavailable();
    }
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
    elya_trace_finish();
#ifdef ELYA_DEBUGGED
    dbg_leaving(0);
#endif
    return elya_entry_result;
}
#else
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
/* D5: 1 MiB of PROT_NONE below the stack, so no frame can step over it. */
#define ELYA_GUARD_BYTES ((size_t)1 << 20)

static char *elya_guard_lo;
static char *elya_guard_hi;
static sigjmp_buf elya_overflow_jump;
static char elya_signal_stack[64 * 1024];

/* On the alternate stack. A fault in the guard is the overflow: jump back to
 * the thread's entry, whose stack is intact, and report from there. Any other
 * fault is not ours to name: restore the default action and return, so the
 * faulting instruction runs again and the process dies by the signal, as it
 * always did. */
static void elya_fault(int sig, siginfo_t *info, void *uc) {
    (void)uc;
    char *a = (char *)info->si_addr;
    if (a >= elya_guard_lo && a < elya_guard_hi) {
        siglongjmp(elya_overflow_jump, 1);
    }
    struct sigaction dfl;
    memset(&dfl, 0, sizeof dfl);
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    sigaction(sig, &dfl, NULL);
    /* A signal SENT (kill, raise: si_code <= 0) has no instruction to run
     * again; send it once more, now to the default action (the 2026-10-16
     * review, L1). It is blocked while this handler runs, so it is delivered,
     * and kills, as the handler returns. */
    if (info->si_code <= 0) {
        raise(sig);
    }
}

static void *elya_program_thread(void *arg) {
    (void)arg;
    stack_t ss;
    ss.ss_sp = elya_signal_stack;
    ss.ss_size = sizeof elya_signal_stack;
    ss.ss_flags = 0;
    if (sigaltstack(&ss, NULL) != 0) {
        elya_stack_unavailable();
    }
    if (sigsetjmp(elya_overflow_jump, 1)) {
        elya_stack_overflowed();
    }
    elya_entry_result = elya_entry_ptr();
    return NULL;
}

int64_t elya_start(elya_entry_fn entry) {
    elya_lines();
    elya_stack_mib = elya_stack_size_mib();
    elya_trace_init();
    elya_entry_ptr = entry;
    size_t size = (size_t)elya_stack_mib << 20;
    int flags = MAP_PRIVATE | MAP_ANONYMOUS;
#ifdef MAP_NORESERVE
    flags |= MAP_NORESERVE;
#endif
    char *base = (char *)mmap(NULL, size + ELYA_GUARD_BYTES, PROT_READ | PROT_WRITE, flags, -1, 0);
    if (base == (char *)MAP_FAILED) {
        elya_stack_unavailable();
    }
    if (mprotect(base, ELYA_GUARD_BYTES, PROT_NONE) != 0) {
        elya_stack_unavailable();
    }
    elya_guard_lo = base;
    elya_guard_hi = base + ELYA_GUARD_BYTES;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = elya_fault;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL); /* macOS reports a guard page as SIGBUS */
    pthread_attr_t attr;
    pthread_t t;
    if (pthread_attr_init(&attr) != 0 || pthread_attr_setstack(&attr, base + ELYA_GUARD_BYTES, size) != 0 ||
        pthread_create(&t, &attr, elya_program_thread, NULL) != 0) {
        elya_stack_unavailable();
    }
    pthread_attr_destroy(&attr);
    pthread_join(t, NULL);
    elya_trace_finish();
#ifdef ELYA_DEBUGGED
    dbg_leaving(0);
#endif
    return elya_entry_result;
}
#endif

/* For the compiler itself (`elya fmt`, `elya add`; spec 2026-12-24-elya-format): what is in a folder,
 * one to a line in the order of its bytes, a folder with `/` after its name; "" where there is none.
 * The text is the caller's to copy before the next call. */
static int elya_by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
const char *elya_list_dir(const char *path) {
    static char *text = NULL;
    char **names = NULL;
    size_t n = 0, room = 0, bytes = 1;
    free(text);
    text = NULL;
#ifdef _WIN32
    size_t len = strlen(path);
    char *all = (char *)malloc(len + 3);
    if (!all) {
        return "";
    }
    memcpy(all, path, len);
    memcpy(all + len, "/*", 3);
    wchar_t *w = elya_wide_path(all);
    free(all);
    WIN32_FIND_DATAW d;
    HANDLE h = w ? FindFirstFileW(w, &d) : INVALID_HANDLE_VALUE;
    free(w);
    if (h == INVALID_HANDLE_VALUE) {
        return "";
    }
    do {
        char name[1100];
        int dir = (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        /* A link elsewhere is not followed. */
        if ((d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 && dir) {
            continue;
        }
        if (!WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, name, 1090, NULL, NULL)) {
            continue;
        }
#else
    DIR *h = opendir(path);
    struct dirent *d;
    if (!h) {
        return "";
    }
    while ((d = readdir(h)) != NULL) {
        char name[1100];
        struct stat st;
        size_t a = strlen(path), b = strlen(d->d_name);
        if (b > 1090) {
            continue;
        }
        char *full = (char *)malloc(a + b + 2);
        if (!full) {
            break;
        }
        memcpy(full, path, a);
        full[a] = '/';
        memcpy(full + a + 1, d->d_name, b + 1);
        int seen = lstat(full, &st) == 0;
        /* A link to a file is that file; one to a folder is not followed. */
        if (seen && S_ISLNK(st.st_mode)) {
            seen = stat(full, &st) == 0 && !S_ISDIR(st.st_mode);
        }
        free(full);
        if (!seen) {
            continue;
        }
        int dir = S_ISDIR(st.st_mode);
        memcpy(name, d->d_name, b + 1);
#endif
        if (!strcmp(name, ".") || !strcmp(name, "..") || strchr(name, '\n')) {
            continue;
        }
        size_t k = strlen(name);
        if (dir) {
            name[k++] = '/';
            name[k] = 0;
        }
        if (n == room) {
            size_t more = room ? room * 2 : 64;
            char **grown = (char **)realloc(names, more * sizeof(char *));
            if (!grown) {
                break;
            }
            names = grown;
            room = more;
        }
        names[n] = (char *)malloc(k + 1);
        if (!names[n]) {
            break;
        }
        memcpy(names[n++], name, k + 1);
        bytes += k + 1;
#ifdef _WIN32
    } while (FindNextFileW(h, &d));
    FindClose(h);
#else
    }
    closedir(h);
#endif
    if (n) {
        qsort(names, n, sizeof(char *), elya_by_name);
    }
    text = (char *)malloc(bytes);
    size_t at = 0;
    for (size_t i = 0; i < n; i++) {
        size_t k = strlen(names[i]);
        if (text) {
            memcpy(text + at, names[i], k);
            text[at + k] = '\n';
            at += k + 1;
        }
        free(names[i]);
    }
    free(names);
    if (!text) {
        return "";
    }
    text[at] = 0;
    return text;
}
/* 1 where the path is a folder. */
int64_t elya_is_dir(const char *path) { return elya_path_is_dir(path) ? 1 : 0; }
/* The folder and those it is in, made where they are not. 1 where it is there afterwards. */
int64_t elya_make_dir(const char *path) {
    size_t n = strlen(path);
    char *p = (char *)malloc(n + 1);
    if (!p) {
        return 0;
    }
    memcpy(p, path, n + 1);
    for (size_t i = 1; i <= n; i++) {
        if (p[i] == '/' || p[i] == '\\' || p[i] == 0) {
#ifndef _WIN32
            if (p[i] == '\\') {
                continue;
            }
#endif
            char c = p[i];
            p[i] = 0;
#ifdef _WIN32
            wchar_t *w = elya_wide_path(p);
            if (w) {
                CreateDirectoryW(w, NULL);
                free(w);
            }
#else
            mkdir(p, 0777);
#endif
            p[i] = c;
        }
    }
    free(p);
    return elya_path_is_dir(path) ? 1 : 0;
}
/* 1 where the path is a link to something else. */
int64_t elya_is_link(const char *path) {
#ifdef _WIN32
    wchar_t *w = elya_wide_path(path);
    DWORD a = w ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES;
    free(w);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
    struct stat st;
    return lstat(path, &st) == 0 && S_ISLNK(st.st_mode);
#endif
}
/* SHA-256 (FIPS 180-4) of `n` bytes, as 64 digits; for `elya.lock`. */
const char *elya_sha256(const char *text, int64_t n) {
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    static char out[65];
    uint64_t size = (uint64_t)n, all = (size + 9 + 63) / 64;
    for (uint64_t b = 0; b < all; b++) {
        uint32_t w[64], v[8];
        for (int i = 0; i < 16; i++) {
            uint32_t x = 0;
            for (int j = 0; j < 4; j++) {
                uint64_t at = b * 64 + (uint64_t)(i * 4 + j);
                unsigned char c = at < size ? (unsigned char)text[at] : at == size ? 0x80 : 0;
                if (b == all - 1 && i >= 14) {
                    c = (unsigned char)((size * 8) >> (8 * (7 - ((i - 14) * 4 + j))));
                }
                x = x << 8 | c;
            }
            w[i] = x;
        }
#define ROT(x, r) ((x) >> (r) | (x) << (32 - (r)))
        for (int i = 16; i < 64; i++) {
            uint32_t a = w[i - 15], c = w[i - 2];
            w[i] = w[i - 16] + (ROT(a, 7) ^ ROT(a, 18) ^ a >> 3) + w[i - 7] + (ROT(c, 17) ^ ROT(c, 19) ^ c >> 10);
        }
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; i++) {
            uint32_t t = v[7] + (ROT(v[4], 6) ^ ROT(v[4], 11) ^ ROT(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
            uint32_t u = (ROT(v[0], 2) ^ ROT(v[0], 13) ^ ROT(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            memmove(v + 1, v, 7 * sizeof *v);
            v[4] += t;
            v[0] = t + u;
        }
#undef ROT
        for (int i = 0; i < 8; i++) {
            h[i] += v[i];
        }
    }
    for (int i = 0; i < 8; i++) {
        snprintf(out + i * 8, 9, "%08x", (unsigned)h[i]);
    }
    return out;
}
/* An empty folder taken away. */
int64_t elya_remove_dir(const char *path) {
#ifdef _WIN32
    wchar_t *w = elya_wide_path(path);
    int ok = w && RemoveDirectoryW(w);
    free(w);
    return ok;
#else
    return rmdir(path) == 0;
#endif
}

/* `io.os` (spec 2026-11-28-elya-io-os D3).⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
const char *elya_platform_os(void) {
#if defined(_WIN32)
    return "windows";
#elif defined(__APPLE__)
    return "macos";
#elif defined(__linux__)
    return "linux";
#else
    return "unix";
#endif
}

/* `io.exe_path` (spec 2026-12-11-elya-the-seed E3): the running executable's
 * absolute path, or "" where it cannot be told. Asked once; the answer is
 * kept. */
const char *elya_platform_exe_path(void) {
    static char path[4096];
    static int asked = 0;
    if (asked) {
        return path;
    }
    asked = 1;
    path[0] = 0;
#if defined(_WIN32)
    wchar_t wide[4096];
    DWORD n = GetModuleFileNameW(NULL, wide, 4096);
    /* A program started by a `\\?\` path is named with it; a drive's path is
     * answered without, as the platform's other functions take it. */
    const wchar_t *w = wide;
    if (n > 6 && wide[0] == L'\\' && wide[1] == L'\\' && wide[2] == L'?' && wide[3] == L'\\' && wide[5] == L':') {
        w = wide + 4;
        n -= 4;
    }
    if (n == 0 || n >= 4096 ||
        WideCharToMultiByte(CP_UTF8, 0, w, (int)n + 1, path, (int)sizeof(path), NULL, NULL) == 0) {
        path[0] = 0;
    }
#elif defined(__APPLE__)
    char raw[4096];
    uint32_t size = sizeof(raw);
    if (_NSGetExecutablePath(raw, &size) != 0 || !realpath(raw, path)) {
        path[0] = 0;
    }
#elif defined(__linux__)
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
    path[n > 0 ? n : 0] = 0;
#endif
    return path;
}
