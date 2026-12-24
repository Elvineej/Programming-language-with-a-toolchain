/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* Talking to other programs (spec 2026-12-24-elya-net), for std/net.elya: TCP
 * connections, and programs started beside this one. Called as C functions, so a
 * program that has none names none. Windows' library is found when first wanted. */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET NetSock;
#define NET_NONE INVALID_SOCKET
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
typedef int NetSock;
#define NET_NONE (-1)
#endif

typedef struct {
    NetSock s;
    char *in; /* what came and was not taken yet: in[from..to] */
    size_t from, to, room;
    int ended, used;
} NetLink;
static NetLink *net_links;
static int64_t net_count;
static int net_said;   /* 0 got it, 1 the other side is gone, 2 nothing in time, 3 not text */
static char *net_text; /* the last text given back */

#ifdef _WIN32
#define NET_FNS(X)                                                                                  \
    X(int, WSAStartup, (WORD, LPWSADATA)) X(SOCKET, socket, (int, int, int))                        \
    X(int, bind, (SOCKET, const struct sockaddr *, int)) X(int, listen, (SOCKET, int))              \
    X(SOCKET, accept, (SOCKET, struct sockaddr *, int *))                                           \
    X(int, connect, (SOCKET, const struct sockaddr *, int))                                         \
    X(int, send, (SOCKET, const char *, int, int)) X(int, recv, (SOCKET, char *, int, int))         \
    X(int, closesocket, (SOCKET)) X(int, WSAPoll, (LPWSAPOLLFD, ULONG, INT))                        \
    X(int, setsockopt, (SOCKET, int, int, const char *, int))                                       \
    X(int, getsockopt, (SOCKET, int, int, char *, int *))                                           \
    X(int, getsockname, (SOCKET, struct sockaddr *, int *)) X(int, ioctlsocket, (SOCKET, long, u_long *)) \
    X(int, getaddrinfo, (const char *, const char *, const ADDRINFOA *, ADDRINFOA **))              \
    X(void, freeaddrinfo, (ADDRINFOA *))
#define X(r, n, a) static r(WSAAPI *w_##n) a;
NET_FNS(X)
#undef X
#define socket w_socket
#define bind w_bind
#define listen w_listen
#define accept w_accept
#define connect w_connect
#define send w_send
#define recv w_recv
#define setsockopt w_setsockopt
#define getsockopt w_getsockopt
#define getsockname w_getsockname
#define getaddrinfo w_getaddrinfo
#define freeaddrinfo w_freeaddrinfo
#define poll w_WSAPoll
typedef WSAPOLLFD NetPoll;
#else
typedef struct pollfd NetPoll;
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

static _Noreturn void net_fail(const char *what, const char *more) {
    elya_platform_flush();
    fprintf(stderr, "elya: net: %s%s\n", what, more);
    elya_platform_exit(1);
    abort();
}
static void net_begin(void) {
#ifdef _WIN32
    static int begun;
    WSADATA d;
    if (begun) {
        return;
    }
    void *m = elya_platform_library("ws2_32.dll", NULL);
#define X(r, n, a) w_##n = (r(WSAAPI *) a)(uintptr_t)elya_platform_symbol(m, #n);
    if (m) {
        NET_FNS(X)
    }
#undef X
    if (!w_WSAStartup || !w_WSAPoll || w_WSAStartup(MAKEWORD(2, 2), &d)) {
        net_fail("this computer has no network library", "");
    }
    begun = 1;
#endif
}
static void net_shut(NetSock s) {
#ifdef _WIN32
    w_closesocket(s);
#else
    close(s);
#endif
}
/* Not for the programs this one starts. */
static void net_own(NetSock s) {
#ifdef _WIN32
    SetHandleInformation((HANDLE)s, HANDLE_FLAG_INHERIT, 0);
#else
    fcntl(s, F_SETFD, FD_CLOEXEC);
#endif
}
static void net_waiting(NetSock s, int waits) {
#ifdef _WIN32
    u_long v = !waits;
    w_ioctlsocket(s, FIONBIO, &v);
#else
    int f = fcntl(s, F_GETFL);
    fcntl(s, F_SETFL, waits ? f & ~O_NONBLOCK : f | O_NONBLOCK);
#endif
}
static int64_t net_add(NetSock s) {
    int64_t i = 0;
    while (i < net_count && net_links[i].used) {
        i++;
    }
    if (i == net_count) {
        NetLink *more = (NetLink *)realloc(net_links, (size_t)(net_count + 1) * sizeof *more);
        if (!more) {
            net_fail("no memory", "");
        }
        net_links = more;
        net_count++;
    }
    memset(&net_links[i], 0, sizeof net_links[i]);
    net_links[i].s = s;
    net_links[i].used = 1;
    net_own(s);
    return i;
}
static NetLink *net_at(int64_t h) {
    if (h < 0 || h >= net_count || !net_links[h].used) {
        net_fail("this connection was closed", "");
    }
    return &net_links[h];
}
/* Waits until something can be read (or written); 0 when nothing in time. */
static int net_wait(NetSock s, int write, int64_t ms) {
    elya_platform_flush(); /* what was printed is seen before a long wait */
    int64_t until = elya_platform_now_us() / 1000 + ms;
    for (;;) {
        NetPoll p;
        memset(&p, 0, sizeof p);
        p.fd = s;
        p.events = write ? POLLOUT : POLLIN;
        int64_t left = until - elya_platform_now_us() / 1000;
        int r = poll(&p, 1, ms < 0 ? -1 : left < 0 ? 0 : left > 1000000000 ? 1000000000 : (int)left);
        if (r > 0) {
            return 1;
        }
        if (ms >= 0 && elya_platform_now_us() / 1000 >= until) {
            return 0;
        }
    }
}

int64_t elya_net_said(void) { return net_said; }

/* A place where others can connect; port 0 is any free one. -1 when it is taken. */
int64_t elya_net_listen(int64_t port, int64_t anywhere) {
    net_begin();
    NetSock s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a;
    int one = 1;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = (unsigned short)(((port & 255) << 8) | (port >> 8 & 255));
    a.sin_addr.s_addr = anywhere ? 0 : ((union { unsigned char b[4]; unsigned int n; }){{127, 0, 0, 1}}).n;
    if (s == NET_NONE) {
        return -1;
    }
#ifndef _WIN32
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
#else
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&one, sizeof one);
#endif
    if (port < 0 || port > 65535 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 64)) {
        net_shut(s);
        return -1;
    }
    return net_add(s);
}
int64_t elya_net_port(int64_t h) {
    struct sockaddr_in a;
    socklen_t n = sizeof a;
    memset(&a, 0, sizeof a);
    getsockname(net_at(h)->s, (struct sockaddr *)&a, &n);
    const unsigned char *b = (const unsigned char *)&a.sin_port;
    return b[0] * 256 + b[1];
}
static void net_ready(NetSock s) {
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
#ifdef SO_NOSIGPIPE
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (const char *)&one, sizeof one);
#endif
}
/* The next to connect; -1 when none does in time (below 0: for ever). */
int64_t elya_net_accept(int64_t h, int64_t ms) {
    NetSock l = net_at(h)->s;
    if (!net_wait(l, 0, ms)) {
        return -1;
    }
    NetSock s = accept(l, NULL, NULL);
    if (s == NET_NONE) {
        return -1;
    }
    net_ready(s);
    return net_add(s);
}
int64_t elya_net_connect(const char *host, int64_t port, int64_t ms) {
    net_begin();
    char service[16];
    struct addrinfo want, *all = NULL;
    memset(&want, 0, sizeof want);
    want.ai_family = AF_UNSPEC;
    want.ai_socktype = SOCK_STREAM;
    snprintf(service, sizeof service, "%lld", (long long)port);
    if (getaddrinfo(host, service, &want, &all)) {
        return -1;
    }
    int64_t got = -1;
    for (struct addrinfo *a = all; a && got < 0; a = a->ai_next) {
        NetSock s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == NET_NONE) {
            continue;
        }
        net_waiting(s, 0);
        int e = connect(s, a->ai_addr, (int)a->ai_addrlen);
        if (e && net_wait(s, 1, ms)) {
            int why = 0;
            socklen_t n = sizeof why;
            getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&why, &n);
            e = why;
        }
        if (e) {
            net_shut(s);
        } else {
            net_waiting(s, 1);
            net_ready(s);
            got = net_add(s);
        }
    }
    freeaddrinfo(all);
    return got;
}
void elya_net_close(int64_t h) {
    NetLink *l = net_at(h);
    net_shut(l->s);
    free(l->in);
    memset(l, 0, sizeof *l);
}

/* ---- Sending: 1, or 0 when the other side is gone ---- */
static int64_t net_put(int64_t h, const char *b, size_t n) {
    NetSock s = net_at(h)->s;
    while (n > 0) {
        int k = (int)send(s, b, n > 1 << 20 ? 1 << 20 : (int)n, MSG_NOSIGNAL);
        if (k <= 0) {
#ifndef _WIN32
            if (k < 0 && errno == EINTR) {
                continue;
            }
#endif
            net_at(h)->ended = 1;
            return 0;
        }
        b += k;
        n -= (size_t)k;
    }
    return 1;
}
int64_t elya_net_send(int64_t h, const char *s, int64_t n) { return net_put(h, s, (size_t)n); }
int64_t elya_net_send_bytes(int64_t h, const int64_t *xs, int64_t n) {
    char b[4096];
    for (int64_t i = 0; i < n; i += (int64_t)sizeof b) {
        int64_t k = n - i < (int64_t)sizeof b ? n - i : (int64_t)sizeof b;
        for (int64_t j = 0; j < k; j++) {
            b[j] = (char)xs[i + j];
        }
        if (!net_put(h, b, (size_t)k)) {
            return 0;
        }
    }
    return 1;
}
/* Eight bytes each, as they are in memory: lowest first on every computer here. */
int64_t elya_net_send_words(int64_t h, const void *xs, int64_t n) { return net_put(h, (const char *)xs, (size_t)n * 8); }

/* ---- Receiving ---- */
/* More into the buffer; 0 with `net_said` set when there is none. */
static int net_more(NetLink *l, int64_t ms) {
    if (l->ended) {
        net_said = 1;
        return 0;
    }
    if (l->from == l->to) {
        l->from = l->to = 0;
    }
    if (l->to == l->room) {
        if (l->from > l->room / 2) {
            memmove(l->in, l->in + l->from, l->to - l->from);
            l->to -= l->from;
            l->from = 0;
        } else {
            size_t room = l->room ? l->room * 2 : 16384;
            char *b = (char *)realloc(l->in, room);
            if (!b) {
                net_fail("no memory for what came", "");
            }
            l->in = b;
            l->room = room;
        }
    }
    if (!net_wait(l->s, 0, ms)) {
        net_said = 2;
        return 0;
    }
    int k = (int)recv(l->s, l->in + l->to, (int)(l->room - l->to > 1 << 20 ? 1 << 20 : l->room - l->to), 0);
    if (k <= 0) {
        l->ended = 1;
        net_said = 1;
        return 0;
    }
    l->to += (size_t)k;
    return 1;
}
/* Bytes as a text: a zero among them is no text, a wrong byte becomes `?`. */
static const char *net_give(NetLink *l, size_t n, size_t skip) {
    char *t = (char *)realloc(net_text, n + 1);
    if (!t) {
        net_fail("no memory for what came", "");
    }
    net_text = t;
    memcpy(t, l->in + l->from, n);
    t[n] = 0;
    l->from += n + skip;
    net_said = memchr(t, 0, n) ? 3 : 0;
    for (size_t i = 0; i < n;) {
        unsigned char c = (unsigned char)t[i];
        size_t more = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : 9;
        int ok = more < 9 && i + more < n;
        for (size_t j = 1; ok && j <= more; j++) {
            unsigned char d = (unsigned char)t[i + j];
            ok = (d & 0xc0) == 0x80 && !(j == 1 && ((c == 0xe0 && d < 0xa0) || (c == 0xed && d > 0x9f) || (c == 0xf0 && d < 0x90) || (c == 0xf4 && d > 0x8f)));
        }
        if (ok) {
            i += more + 1;
        } else {
            t[i++] = '?';
        }
    }
    return t;
}
/* Up to the end of a line, which is not given; "" with `said` when none comes whole. */
const char *elya_net_line(int64_t h, int64_t ms) {
    NetLink *l = net_at(h);
    size_t seen = 0;
    for (;;) {
        char *e = l->to > l->from + seen ? (char *)memchr(l->in + l->from + seen, '\n', l->to - l->from - seen) : NULL;
        if (e) {
            size_t n = (size_t)(e - (l->in + l->from));
            int cr = n > 0 && l->in[l->from + n - 1] == '\r';
            return net_give(l, n - (size_t)cr, 1 + (size_t)cr);
        }
        seen = l->to - l->from;
        if (seen > 1 << 26) {
            net_fail("a line of more than 64 million bytes", "");
        }
        if (!net_more(l, ms)) {
            return "";
        }
    }
}
static int net_all(NetLink *l, size_t n, int64_t ms) {
    while (l->to - l->from < n) {
        if (!net_more(l, ms)) {
            return 0;
        }
    }
    return 1;
}
const char *elya_net_take(int64_t h, int64_t n, int64_t ms) {
    NetLink *l = net_at(h);
    return n >= 0 && net_all(l, (size_t)n, ms) ? net_give(l, (size_t)n, 0) : "";
}
void elya_net_take_words(void *xs, int64_t h, int64_t n, int64_t ms) {
    NetLink *l = net_at(h);
    char *to = (char *)xs;
    size_t left = (size_t)n * 8;
    while (left > 0) {
        size_t k = l->to - l->from < left ? l->to - l->from : left;
        memcpy(to, l->in + l->from, k);
        to += k;
        left -= k;
        l->from += k;
        if (left > 0 && !net_more(l, ms)) {
            return;
        }
    }
    net_said = 0;
}
void elya_net_take_bytes(int64_t *xs, int64_t h, int64_t n, int64_t ms) {
    NetLink *l = net_at(h);
    if (net_all(l, (size_t)n, ms)) {
        for (int64_t i = 0; i < n; i++) {
            xs[i] = (unsigned char)l->in[l->from + (size_t)i];
        }
        l->from += (size_t)n;
        net_said = 0;
    }
}
/* Which of these has something to read (or is gone); -1 when none in time. Those
 * below 0 are passed over. */
int64_t elya_net_which(const int64_t *hs, int64_t n, int64_t ms) {
    NetPoll *ps = (NetPoll *)calloc((size_t)n + 1, sizeof *ps);
    int64_t *at = (int64_t *)calloc((size_t)n + 1, sizeof *at), got = -1;
    int k = 0;
    if (!ps || !at) {
        net_fail("no memory", "");
    }
    for (int64_t i = 0; i < n && got < 0; i++) {
        if (hs[i] >= 0) {
            NetLink *l = net_at(hs[i]);
            if (l->to > l->from || l->ended) {
                got = i;
            }
            ps[k].fd = l->s;
            ps[k].events = POLLIN;
            at[k++] = i;
        }
    }
    elya_platform_flush();
    if (got < 0 && k > 0) {
        if (poll(ps, (unsigned)k, ms < 0 ? -1 : (int)(ms > 1000000000 ? 1000000000 : ms)) > 0) {
            for (int j = 0; j < k && got < 0; j++) {
                if (ps[j].revents) {
                    got = at[j];
                }
            }
        }
    } else if (got < 0 && ms > 0) {
        elya_time_sleep_ms(ms);
    }
    free(ps);
    free(at);
    return got;
}

/* A word nobody can guess: 32 hexadecimal digits from the system. */
const char *elya_net_secret(void) {
    static char t[33];
    unsigned char b[16];
#ifdef _WIN32
    BOOLEAN(APIENTRY * random)(void *, ULONG) = (BOOLEAN(APIENTRY *)(void *, ULONG))(uintptr_t)elya_platform_symbol(elya_platform_library("advapi32.dll", NULL), "SystemFunction036");
    if (!random || !random(b, sizeof b)) {
        net_fail("the system gave no chance", "");
    }
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f || fread(b, 1, sizeof b, f) != sizeof b) {
        net_fail("the system gave no chance", "");
    }
    fclose(f);
#endif
    for (int i = 0; i < 16; i++) {
        snprintf(t + 2 * i, 3, "%02x", b[i]);
    }
    return t;
}

/* ---- Programs beside this one ---- */
typedef struct {
#ifdef _WIN32
    HANDLE p;
#else
    pid_t p;
#endif
    int used, done;
    int64_t status;
} NetBeside;
static NetBeside *net_beside;
static int64_t net_besides;

/* Starts a program: its name and arguments, a byte 31 between two. What it prints
 * goes to the file `out`, or where this one's does. -1 when it cannot be started. */
int64_t elya_beside_start(const char *line, const char *out) {
    size_t n = 1, len = strlen(line);
    char *copy = (char *)malloc(len + 1);
    for (size_t i = 0; i < len; i++) {
        n += line[i] == 31;
    }
    char **argv = (char **)calloc(n + 1, sizeof *argv);
    if (!copy || !argv) {
        net_fail("no memory", "");
    }
    memcpy(copy, line, len + 1);
    argv[0] = copy;
    for (size_t i = 0, k = 1; i < len; i++) {
        if (copy[i] == 31) {
            copy[i] = 0;
            argv[k++] = copy + i + 1;
        }
    }
    elya_platform_flush();
    fflush(NULL);
    NetBeside b;
    memset(&b, 0, sizeof b);
    int ok = 0;
#ifdef _WIN32
    size_t room = 1;
    wchar_t **ws = (wchar_t **)calloc(n, sizeof *ws);
    for (size_t i = 0; ws && i < n; i++) {
        wchar_t *w = elya_wide_path(argv[i]);
        ws[i] = w ? elya_quote_arg(w) : NULL;
        free(w);
        room += (ws[i] ? wcslen(ws[i]) : 0) + 1;
    }
    wchar_t *all = (wchar_t *)calloc(room, sizeof *all), *wout = *out ? elya_wide_path(out) : NULL;
    if (!ws || !all) {
        net_fail("no memory", "");
    }
    for (size_t i = 0; i < n; i++) {
        if (i) {
            wcscat(all, L" ");
        }
        wcscat(all, ws[i] ? ws[i] : L"\"\"");
        free(ws[i]);
    }
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    HANDLE f = INVALID_HANDLE_VALUE;
    if (wout) {
        SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
        f = CreateFileW(wout, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = NULL;
        si.hStdOutput = si.hStdError = f;
    }
    if ((!wout || f != INVALID_HANDLE_VALUE) && CreateProcessW(NULL, all, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        b.p = pi.hProcess;
        ok = 1;
    }
    if (f != INVALID_HANDLE_VALUE) {
        CloseHandle(f);
    }
    free(ws);
    free(all);
    free(wout);
#else
    posix_spawn_file_actions_t a;
    posix_spawn_file_actions_init(&a);
    if (*out) {
        posix_spawn_file_actions_addopen(&a, 0, "/dev/null", O_RDONLY, 0);
        posix_spawn_file_actions_addopen(&a, 1, out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        posix_spawn_file_actions_adddup2(&a, 1, 2);
    }
    ok = posix_spawnp(&b.p, argv[0], &a, NULL, argv, environ) == 0;
    posix_spawn_file_actions_destroy(&a);
#endif
    free(argv);
    free(copy);
    if (!ok) {
        return -1;
    }
    NetBeside *more = (NetBeside *)realloc(net_beside, (size_t)(net_besides + 1) * sizeof *more);
    if (!more) {
        net_fail("no memory", "");
    }
    net_beside = more;
    b.used = 1;
    net_beside[net_besides] = b;
    return net_besides++;
}
/* Its status once it has ended; -1 while it runs.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
int64_t elya_beside_status(int64_t h) {
    if (h < 0 || h >= net_besides) {
        net_fail("no such program was started", "");
    }
    NetBeside *b = &net_beside[h];
    if (!b->done) {
#ifdef _WIN32
        DWORD s = 0;
        if (WaitForSingleObject(b->p, 0) != WAIT_OBJECT_0) {
            return -1;
        }
        GetExitCodeProcess(b->p, &s);
        CloseHandle(b->p);
        b->status = (int64_t)s;
#else
        int s = 0;
        if (waitpid(b->p, &s, WNOHANG) == 0) {
            return -1;
        }
        b->status = WIFSIGNALED(s) ? 128 + WTERMSIG(s) : WEXITSTATUS(s);
#endif
        b->done = 1;
    }
    return b->status;
}
void elya_beside_stop(int64_t h) {
    if (elya_beside_status(h) < 0) {
#ifdef _WIN32
        TerminateProcess(net_beside[h].p, 1);
        WaitForSingleObject(net_beside[h].p, 5000);
#else
        kill(net_beside[h].p, SIGKILL);
        while (waitpid(net_beside[h].p, NULL, 0) < 0 && errno == EINTR) {
        }
        net_beside[h].done = 1;
        net_beside[h].status = 137;
#endif
        (void)elya_beside_status(h);
    }
}
