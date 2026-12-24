/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md) */
/* `elya debug` (spec 2026-12-24-elya-debugger): only in a program built to be debugged. The program
 * says before each statement where it is (`elya_debug_at`, selfhost/debug.elya); this decides whether to stop
 * there, and talks: with a person at a terminal, or with an editor over a connection (ELYA_DEBUG=<port>).
 *
 * Who called whom is told from where the calls stand in the machine's stack: a function's
 * own call to `elya_debug_at` always comes from the same height, one that it called from lower down. So
 * nothing has to be said when a function ends, and a call in tail position stays one. */

#include <stdarg.h>

typedef struct {
    int file, line, first;
    const char *fn;
} DbgStop;
typedef struct {
    uintptr_t at;
    int stop;
} DbgFrame;
enum { DBG_RUN, DBG_IN, DBG_NEXT, DBG_OUT };

static char *dbg_table;
static char **dbg_files, **dbg_texts;
static int dbg_nfiles;
static DbgStop *dbg_stops;
static unsigned char *dbg_on; /* by stop: a breakpoint is on its line */
static int dbg_nstops;
static DbgFrame *dbg_stack;
static int dbg_depth, dbg_room;
static int dbg_mode, dbg_from_line, dbg_from_depth, dbg_from_file; /* what `next` and the others go by */
static int dbg_last = -1, dbg_last_depth;
static int dbg_line_no, dbg_file_no; /* what `list` showed last */
static int64_t dbg_link = -1;
static int dbg_over; /* the other side is gone, or `quit` */
static FILE *dbg_in;
static const char *dbg_why;
static uint64_t dbg_ticks;
/* The names seen at this stop: `name\0text\0` one after the other. */
static char *dbg_vars;
static size_t dbg_vars_n, dbg_vars_room, dbg_left;
static int dbg_vars_open, dbg_cut;

static void *dbg_mem(void *p, size_t n) {
    p = realloc(p, n);
    if (!p) {
        fputs("elya: debug: no memory\n", stderr);
        _exit(1);
    }
    return p;
}

/* ---- The names and their values ---- */

static void dbg_add(const char *s, size_t n) {
    if (dbg_vars_n + n + 2 > dbg_vars_room) {
        dbg_vars_room = (dbg_vars_n + n + 2) * 2;
        dbg_vars = (char *)dbg_mem(dbg_vars, dbg_vars_room);
    }
    memcpy(dbg_vars + dbg_vars_n, s, n);
    dbg_vars_n += n;
}
static void dbg_shut_var(void) {
    if (dbg_vars_open) {
        if (dbg_cut) {
            dbg_add("...", 3);
        }
        dbg_add("", 1);
        dbg_vars_open = 0;
    }
}
void elya_debug_local(const char *name) {
    dbg_shut_var();
    dbg_add(name, strlen(name) + 1);
    dbg_vars_open = 1;
    dbg_cut = 0;
    dbg_left = 2000;
}
int64_t elya_debug_room(void) {
    if (!dbg_left) {
        dbg_cut = 1;
    }
    return dbg_left > 0;
}
static void dbg_put(const char *s, size_t n) {
    if (dbg_cut) {
        return;
    }
    if (n > dbg_left) {
        n = dbg_left;
        while (n && (s[n] & 0xC0) == 0x80) {
            n--; /* not in the middle of a character */
        }
        dbg_left = 0;
        dbg_cut = 1;
    } else {
        dbg_left -= n;
    }
    dbg_add(s, n);
}
void elya_debug_put(const char *s) { dbg_put(s, strlen(s)); }
void elya_debug_int(int64_t n) {
    char b[32];
    dbg_put(b, (size_t)snprintf(b, sizeof b, "%lld", (long long)n));
}
void elya_debug_float(double d) {
    char b[64];
    int k;
    if (d != d) {
        dbg_put("NaN", 3);
        return;
    }
    /* The shortest that is this number again. */
    for (int p = 1; p <= 17; p++) {
        k = snprintf(b, sizeof b, "%.*g", p, d);
        if (strtod(b, NULL) == d) {
            break;
        }
    }
    if (!strpbrk(b, ".einf")) {
        strcat(b, ".0");
    }
    dbg_put(b, strlen(b));
}
void elya_debug_string(const char *s, int64_t n) {
    dbg_put("\"", 1);
    for (int64_t i = 0; i < n && !dbg_cut; i++) {
        char c = s[i], e[2] = {'\\', c};
        if (c == '\n' || c == '\t' || c == '\r' || c == '"' || c == '\\' || !c) {
            e[1] = c == '\n' ? 'n' : c == '\t' ? 't' : c == '\r' ? 'r' : c ? c : '0';
            dbg_put(e, 2);
        } else {
            int64_t k = 1;
            while (i + k < n && (s[i + k] & 0xC0) == 0x80) {
                k++;
            }
            dbg_put(s + i, (size_t)k);
            i += k - 1;
        }
    }
    dbg_put("\"", 1);
}

/* ---- Saying and hearing ---- */

static void dbg_say(const char *f, ...) {
    char b[8192];
    va_list v;
    va_start(v, f);
    int n = vsnprintf(b, sizeof b, f, v);
    va_end(v);
    n = n < 0 ? 0 : n >= (int)sizeof b ? (int)sizeof b - 1 : n;
    if (dbg_link >= 0) {
        if (!net_put(dbg_link, b, (size_t)n)) {
            dbg_over = 1;
        }
    } else {
        fwrite(b, 1, (size_t)n, stderr);
    }
}
/* A text for an editor: one line, a tab between two. */
static void dbg_say_text(const char *s) {
    char b[8192];
    size_t n = 0;
    for (; *s && n + 3 < sizeof b; s++) {
        if (*s == '\n' || *s == '\t' || *s == '\\' || *s == '\r') {
            b[n++] = '\\';
            b[n++] = *s == '\n' ? 'n' : *s == '\t' ? 't' : *s == '\r' ? 'r' : '\\';
        } else {
            b[n++] = *s;
        }
    }
    b[n] = 0;
    dbg_say("%s", b);
}
/* The next line that was said to it, without its end; NULL when there will be none. */
static char *dbg_hear(void) {
    static char *line;
    static size_t room;
    size_t n = 0;
    for (;;) {
        int c;
        if (dbg_link >= 0) {
            NetLink *l = net_at(dbg_link);
            if (l->from == l->to && !net_more(l, -1)) {
                return NULL;
            }
            l = net_at(dbg_link);
            c = (unsigned char)l->in[l->from++];
        } else {
            c = fgetc(dbg_in);
            if (c == EOF && !n) {
                return NULL;
            }
            if (c == EOF) {
                c = '\n';
            }
        }
        if (n + 1 >= room) {
            room = room ? room * 2 : 256;
            line = (char *)dbg_mem(line, room);
        }
        if (c == '\n') {
            break;
        }
        if (c != '\r') {
            line[n++] = (char)c;
        }
    }
    line[n] = 0;
    return line;
}

/* ---- Where things are ---- */

static int dbg_lines(int f) { /* starts, kept in dbg_texts as text; the count */
    int n = 1;
    for (const char *s = dbg_texts[f]; *s; s++) {
        n += *s == '\n' && s[1];
    }
    return n;
}
static void dbg_source(int f) {
    if (dbg_texts[f]) {
        return;
    }
    void *file = elya_platform_path_open(dbg_files[f]);
    size_t n = 0, room = 0;
    char *b = NULL;
    for (;;) {
        if (n + 1 >= room) {
            room = room ? room * 2 : 65536;
            b = (char *)dbg_mem(b, room);
        }
        int64_t k = file ? elya_platform_file_read(file, b + n, (int64_t)(room - n - 1)) : 0;
        if (k <= 0) {
            break;
        }
        n += (size_t)k;
    }
    if (file) {
        elya_platform_file_close(file);
    }
    b[n] = 0;
    dbg_texts[f] = b;
}
static void dbg_show_line(int f, int line, int here) {
    dbg_source(f);
    const char *s = dbg_texts[f];
    for (int i = 1; i < line && *s; s++) {
        i += *s == '\n';
    }
    int n = (int)strcspn(s, "\r\n");
    dbg_say("%s%5d  %.*s\n", here ? "->" : "  ", line, n > 4000 ? 4000 : n, s);
}
static const char *dbg_base(const char *p) {
    const char *b = p;
    for (; *p; p++) {
        if (*p == '/' || *p == '\\') {
            b = p + 1;
        }
    }
    return b;
}
/* A breakpoint on a line, or the next one that has a statement: that line, 0 for none. */
static int dbg_break(int f, int line, int on) {
    int best = 0;
    for (int i = 0; i < dbg_nstops; i++) {
        if (dbg_stops[i].file == f && dbg_stops[i].line >= line && (!best || dbg_stops[i].line < best)) {
            best = dbg_stops[i].line;
        }
    }
    for (int i = 0; best && i < dbg_nstops; i++) {
        if (dbg_stops[i].file == f && dbg_stops[i].line == best) {
            dbg_on[i] = (unsigned char)on;
        }
    }
    return best;
}
static void dbg_go(int mode) {
    dbg_mode = mode;
    dbg_from_depth = dbg_depth;
    dbg_from_line = dbg_depth ? dbg_stops[dbg_stack[dbg_depth - 1].stop].line : 0;
    dbg_from_file = dbg_depth ? dbg_stops[dbg_stack[dbg_depth - 1].stop].file : 0;
}

/* ---- With an editor: one line, one command (spec D7) ---- */

/* 1: go on. */
static int dbg_editor(char *c) {
    int f, l;
    if (!strcmp(c, "c")) {
        dbg_go(DBG_RUN);
        return 1;
    }
    if (!strcmp(c, "s") || !strcmp(c, "n") || !strcmp(c, "o")) {
        dbg_go(*c == 's' ? DBG_IN : *c == 'n' ? DBG_NEXT : DBG_OUT);
        return 1;
    }
    if (sscanf(c, "clear %d", &f) == 1) {
        for (int i = 0; i < dbg_nstops; i++) {
            if (dbg_stops[i].file == f) {
                dbg_on[i] = 0;
            }
        }
    } else if (sscanf(c, "b %d %d", &f, &l) == 2) {
        dbg_say("bound\t%d\t%d\t%d\n", f, l, dbg_break(f, l, 1));
    } else if (!strcmp(c, "pause")) {
        dbg_go(DBG_IN);
        dbg_from_line = -1;
        dbg_why = "pause";
    }
    return 0;
}
static void dbg_tell_editor(const char *why, const char *more) {
    dbg_say("stopped\t%s\t", why);
    dbg_say_text(more);
    dbg_say("\n");
    for (int i = dbg_depth - 1; i >= 0 && i >= dbg_depth - 1000; i--) {
        DbgStop *s = &dbg_stops[dbg_stack[i].stop];
        dbg_say("frame\t%d\t%d\t%s\n", s->file, s->line, s->fn);
    }
    for (size_t i = 0; i < dbg_vars_n;) {
        dbg_say("var\t%s\t", dbg_vars + i);
        i += strlen(dbg_vars + i) + 1;
        dbg_say_text(dbg_vars + i);
        dbg_say("\n");
        i += strlen(dbg_vars + i) + 1;
    }
    dbg_say("waiting\n");
}

/* ---- With a person ---- */

static void dbg_help(void) {
    dbg_say("  n, next          to the next line, over calls\n"
            "  s, step          to the next line, into calls\n"
            "  o, out           until this function is done\n"
            "  c, continue      until a breakpoint\n"
            "  b 12, b f.elya:12   stop at that line; b alone lists them\n"
            "  d 12, d          take that one away; or all\n"
            "  p, p name        the names here, or one of them\n"
            "  w, where         which call this is in\n"
            "  l, l 30          the program around here, or around line 30\n"
            "  q, quit          stop the program\n"
            "  (Enter does the last one again.)\n");
}
/* `12` or `file:12`: the file, and the line in *line; -1 when there is none such. */
static int dbg_place(char *a, int here, int *line) {
    char *colon = strrchr(a, ':');
    if (!colon) {
        *line = atoi(a);
        return *line > 0 ? here : -1;
    }
    *line = atoi(colon + 1);
    *colon = 0;
    for (int i = 0; i < dbg_nfiles && *line > 0; i++) {
        const char *b = dbg_base(dbg_files[i]);
        size_t n = strlen(a);
        if (!strcmp(dbg_files[i], a) || !strcmp(b, a) || (!strncmp(b, a, n) && !strcmp(b + n, ".elya"))) {
            for (int k = 0; k < dbg_nstops; k++) {
                if (dbg_stops[k].file == i) {
                    return i;
                }
            }
        }
    }
    return -1;
}
static int dbg_failed;
static const char *dbg_number(int n) {
    static char b[16];
    snprintf(b, sizeof b, "%d", n);
    return b;
}
static void dbg_person(void) {
    static char last[256];
    DbgStop here = {0, 1, 0, ""};
    if (dbg_depth) {
        here = dbg_stops[dbg_stack[dbg_depth - 1].stop];
    }
    for (;;) {
        dbg_say("(elya) ");
        fflush(stderr);
        char *c = dbg_hear();
        if (!c || !strcmp(c, "q") || !strcmp(c, "quit")) {
            if (!c) {
                dbg_say("\n");
            }
            dbg_over = 1;
            elya_platform_flush();
            _exit(0);
        }
        char line[256];
        snprintf(line, sizeof line, "%s", *c ? c : last);
        snprintf(last, sizeof last, "%s", line);
        char *a = line + strcspn(line, " ");
        while (*a == ' ') {
            *a++ = 0;
        }
        int l, f;
#define IS(x, y) (!strcmp(line, x) || !strcmp(line, y))
        if (!*line) {
            continue;
        }
        if (IS("n", "next") || IS("s", "step") || IS("o", "out")) {
            dbg_go(*line == 'n' ? DBG_NEXT : *line == 's' ? DBG_IN : DBG_OUT);
            return;
        }
        if (IS("c", "continue")) {
            dbg_go(DBG_RUN);
            return;
        }
        if (IS("b", "break")) {
            if (!*a) {
                int none = 1, was = 0, wf = -1;
                for (int i = 0; i < dbg_nstops; i++) {
                    if (dbg_on[i] && (dbg_stops[i].line != was || dbg_stops[i].file != wf)) {
                        was = dbg_stops[i].line;
                        wf = dbg_stops[i].file;
                        none = 0;
                        dbg_say("  %s:%d\n", dbg_base(dbg_files[wf]), was);
                    }
                }
                if (none) {
                    dbg_say("no breakpoints\n");
                }
            } else if ((f = dbg_place(a, here.file, &l)) < 0 || !(l = dbg_break(f, l, 1))) {
                dbg_say("no such place\n");
            } else {
                dbg_say("breakpoint at %s:%d\n", dbg_base(dbg_files[f]), l);
            }
        } else if (IS("d", "delete")) {
            if (!*a) {
                memset(dbg_on, 0, (size_t)dbg_nstops);
                dbg_say("no breakpoints\n");
            } else if ((f = dbg_place(a, here.file, &l)) < 0 || !(l = dbg_break(f, l, 0))) {
                dbg_say("no such place\n");
            }
        } else if (IS("p", "print")) {
            int found = 0;
            for (size_t i = 0; i < dbg_vars_n;) {
                const char *name = dbg_vars + i, *v = name + strlen(name) + 1;
                if (!*a || !strcmp(a, name)) {
                    dbg_say("  %s = %s\n", name, v);
                    found = 1;
                }
                i += strlen(name) + strlen(v) + 2;
            }
            if (!found) {
                dbg_say(dbg_failed ? "a failure does not say its values: stop here first, with b %s\n"
                        : *a       ? "no `%s` that can be seen here\n"
                                   : "no names here\n",
                        dbg_failed ? dbg_number(here.line) : a);
            }
        } else if (IS("w", "where") || IS("bt", "where")) {
            for (int i = dbg_depth - 1; i >= 0; i--) {
                DbgStop *s = &dbg_stops[dbg_stack[i].stop];
                if (dbg_depth > 40 && i < dbg_depth - 30 && i >= 5) {
                    if (i == 5) {
                        dbg_say("  ... %d more\n", dbg_depth - 35);
                    }
                    continue;
                }
                dbg_say("  %s at %s:%d\n", s->fn, dbg_base(dbg_files[s->file]), s->line);
            }
        } else if (IS("l", "list")) {
            f = here.file;
            dbg_source(f);
            int n = dbg_lines(f), at = *a ? atoi(a) : c[0] ? here.line : dbg_line_no + 11;
            int from = at > 5 ? at - 5 : 1;
            for (int i = from; i < from + 11 && i <= n; i++) {
                dbg_show_line(f, i, i == here.line);
            }
            dbg_line_no = from + 5;
        } else if (IS("h", "help") || IS("?", "help")) {
            dbg_help();
        } else {
            dbg_say("`%s` is not a command; h says which there are\n", line);
        }
#undef IS
    }
}

static void dbg_stopped(const char *why, const char *more) {
    elya_platform_flush();
    if (dbg_link >= 0) {
        dbg_tell_editor(why, more);
        char *c;
        while (!dbg_over) {
            if (!(c = dbg_hear())) {
                dbg_over = 1; /* the editor left: the program goes on by itself */
                memset(dbg_on, 0, (size_t)dbg_nstops);
                dbg_mode = DBG_RUN;
                return;
            }
            if (dbg_editor(c)) {
                return;
            }
        }
        return;
    }
    if (dbg_depth) {
        DbgStop *s = &dbg_stops[dbg_stack[dbg_depth - 1].stop];
        static const char *fn = "";
        if (strcmp(why, "step") || strcmp(fn, s->fn) || dbg_file_no != s->file) {
            dbg_say("%s%s at %s:%d%s\n", !strcmp(why, "breakpoint") ? "breakpoint: " : "", s->fn, dbg_base(dbg_files[s->file]), s->line, "");
        }
        fn = s->fn;
        dbg_file_no = s->file;
        dbg_show_line(s->file, s->line, 1);
    }
    dbg_person();
}

/* ---- What the program calls ---- */

void elya_debug_begin(const char *table) {
    size_t n = strlen(table);
    dbg_table = (char *)dbg_mem(NULL, n + 1);
    memcpy(dbg_table, table, n + 1);
    int files = 0, rows = 0;
    for (size_t i = 0; i < n; i++) {
        if (i == 0 || table[i - 1] == '\n') {
            table[i] == 'F' ? files++ : rows++;
        }
    }
    dbg_files = (char **)dbg_mem(NULL, sizeof(char *) * (size_t)(files + 1));
    dbg_texts = (char **)calloc((size_t)files + 1, sizeof(char *));
    dbg_stops = (DbgStop *)dbg_mem(NULL, sizeof(DbgStop) * (size_t)(rows + 1));
    dbg_on = (unsigned char *)calloc((size_t)rows + 1, 1);
    const char **names = (const char **)dbg_mem(NULL, sizeof(char *) * (size_t)(rows + 1));
    int nnames = 0;
    for (char *p = dbg_table; *p;) {
        char *e = p + strcspn(p, "\n");
        if (*e) {
            *e++ = 0;
        }
        if (*p == 'F') {
            dbg_files[dbg_nfiles++] = p + 2;
        } else {
            DbgStop *s = &dbg_stops[dbg_nstops++];
            int used = 0;
            sscanf(p, "%d %d %d %n", &s->file, &s->line, &s->first, &used);
            s->fn = p + used;
            /* One name, one place in memory: looked for among the latest first, where it nearly always is. */
            int k = nnames;
            while (k > 0 && strcmp(names[k - 1], s->fn)) {
                k--;
            }
            if (k > 0) {
                s->fn = names[k - 1];
            } else {
                names[nnames++] = s->fn;
            }
        }
        p = e;
    }
    free(names);
    const char *port = elya_platform_getenv("ELYA_DEBUG");
    if (port && atoi(port) > 0) {
        dbg_link = elya_net_connect("127.0.0.1", atoi(port), 5000);
        if (dbg_link < 0) {
            fputs("elya: debug: the editor does not answer\n", stderr);
            dbg_over = 1;
            return;
        }
#ifdef _WIN32
        dbg_say("pid\t%lu\n", (unsigned long)GetCurrentProcessId());
#else
        dbg_say("pid\t%ld\n", (long)getpid());
#endif
        for (int i = 0; i < dbg_nfiles; i++) {
            dbg_say("file\t%d\t", i);
            dbg_say_text(dbg_files[i]);
            dbg_say("\n");
        }
        dbg_say("ready\n");
        char *c;
        while ((c = dbg_hear()) && !dbg_editor(c)) {
        }
        if (!c) {
            dbg_over = 1;
        }
        return;
    }
#ifdef _WIN32
    if (_isatty(_fileno(stdin))) {
        dbg_in = fopen("CONIN$", "r");
    }
#else
    if (isatty(0)) {
        dbg_in = fopen("/dev/tty", "r");
    }
#endif
    if (!dbg_in) {
        dbg_in = stdin;
    }
    dbg_say("The program stops before its first line. h says what can be typed.\n");
    dbg_mode = DBG_IN;
    dbg_from_line = -1;
}

__attribute__((noinline)) int64_t elya_debug_at(int64_t id) {
    uintptr_t at = (uintptr_t)__builtin_frame_address(0);
    if (id < 0 || id >= dbg_nstops) {
        return 0;
    }
    DbgStop *s = &dbg_stops[id];
    while (dbg_depth && (dbg_stack[dbg_depth - 1].at < at || (s->first && dbg_stack[dbg_depth - 1].at == at))) {
        dbg_depth--;
    }
    if (!dbg_depth || (dbg_stack[dbg_depth - 1].at != at && (s->first || dbg_stops[dbg_stack[dbg_depth - 1].stop].fn != s->fn))) {
        if (dbg_depth == dbg_room) {
            dbg_room = dbg_room ? dbg_room * 2 : 256;
            dbg_stack = (DbgFrame *)dbg_mem(dbg_stack, sizeof(DbgFrame) * (size_t)dbg_room);
        }
        /* Not its beginning, and from another height: it was given an answer (`resume`) and goes on. It is
         * the same call as the one that asked, which no longer stands where it stood. */
        for (int i = s->first ? -1 : dbg_depth - 1; i >= 0; i--) {
            if (dbg_stops[dbg_stack[i].stop].fn == s->fn) {
                memmove(dbg_stack + i, dbg_stack + i + 1, sizeof(DbgFrame) * (size_t)(dbg_depth - 1 - i));
                dbg_from_depth += dbg_from_depth == i + 1 ? dbg_depth - 1 - i : 0;
                dbg_depth--;
                break;
            }
        }
        dbg_stack[dbg_depth++].at = at;
    }
    /* (A part of the same function further down, as what a `handle` has in it: the call stands where it stood.) */
    dbg_stack[dbg_depth - 1].stop = (int)id;
    if (dbg_over) {
        return 0;
    }
    /* Has the editor said something meanwhile? */
    if (dbg_link >= 0 && !(++dbg_ticks & 1023)) {
        while (net_at(dbg_link)->from < net_at(dbg_link)->to || net_wait(net_at(dbg_link)->s, 0, 0)) {
            char *c = dbg_hear();
            if (!c) {
                dbg_over = 1;
                return 0;
            }
            dbg_editor(c);
        }
    }
    int moved = dbg_last < 0 || s->first || dbg_last == id || dbg_last_depth != dbg_depth || dbg_stops[dbg_last].line != s->line || dbg_stops[dbg_last].file != s->file;
    int other = s->line != dbg_from_line || s->file != dbg_from_file || s->first;
    dbg_last = (int)id;
    dbg_last_depth = dbg_depth;
    const char *why = NULL;
    if (dbg_on[id] && moved) {
        why = "breakpoint";
    } else if ((dbg_mode == DBG_IN && (other || dbg_depth != dbg_from_depth)) ||
               (dbg_mode == DBG_NEXT && (dbg_depth < dbg_from_depth || (dbg_depth == dbg_from_depth && other))) ||
               (dbg_mode == DBG_OUT && dbg_depth < dbg_from_depth)) {
        why = dbg_why ? dbg_why : "step";
    }
    if (!why) {
        return 0;
    }
    dbg_why = why;
    dbg_vars_n = 0;
    dbg_vars_open = 0;
    return 1;
}
void elya_debug_wait(void) {
    dbg_shut_var();
    const char *why = dbg_why ? dbg_why : "step";
    dbg_why = NULL;
    dbg_mode = DBG_RUN;
    dbg_stopped(why, "");
}

/* A failure: the last words, then a stop where it happened.⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
static void dbg_hears(const char *s, size_t n) {
    size_t k = strlen(dbg_said);
    if (k && dbg_said[k - 1] == '\n') {
        k = 0;
    }
    n = n < sizeof dbg_said - 1 - k ? n : sizeof dbg_said - 1 - k;
    memcpy(dbg_said + k, s, n);
    dbg_said[k + n] = 0;
}
static void dbg_leaving(int code) {
    static int once;
    if (once++ || dbg_over || !dbg_nstops) {
        return;
    }
    if (code && dbg_said[0]) {
        dbg_said[strcspn(dbg_said, "\n")] = 0;
        dbg_vars_n = 0;
        dbg_failed = 1;
        if (dbg_link < 0) {
            dbg_say("the program failed here:\n");
        }
        dbg_stopped("exception", dbg_said);
    }
    if (dbg_link >= 0 && !dbg_over) {
        dbg_say("ended\t%d\n", code);
    } else if (!dbg_over) {
        dbg_say("the program is done%s\n", code ? ", and failed" : "");
    }
}
