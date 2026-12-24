/*
 * Dual-Studio v0.1 - a lightweight terminal code editor for the Dual language.
 * Build: gcc -O2 -Wall -Wextra studio.c -o dual-studio
 * Usage: ./dual-studio [file.dual | directory]
 */
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#define _XOPEN_SOURCE 700

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define PATH_CAP 4096
#define TAB_WIDTH 4
#define MAX_FILE_SIZE (16 * 1024 * 1024)
#define OUTPUT_LIMIT (1024 * 1024)
#define MESSAGE_SECONDS 5
#define CTRL_KEY(k) ((k) & 0x1f)

/* ---------- 24-bit color theme ---------- */

#define FG(r, g, b) "\x1b[38;2;" #r ";" #g ";" #b "m"
#define BG(r, g, b) "\x1b[48;2;" #r ";" #g ";" #b "m"
#define C_RESET      "\x1b[0m"
#define C_EDITOR_BG  BG(30, 30, 30)
#define C_LINE_BG    BG(42, 42, 46)
#define C_SIDE_BG    BG(37, 37, 38)
#define C_SIDE_SEL   BG(55, 55, 61)
#define C_SIDE_FOCUS BG(4, 57, 94)
#define C_TABBAR_BG  BG(45, 45, 45)
#define C_STATUS_BG  BG(0, 122, 204)
#define C_PANEL_BG   BG(24, 24, 24)
#define C_TEXT       FG(212, 212, 212)
#define C_DIM        FG(133, 133, 133)
#define C_BRIGHT     FG(255, 255, 255)
#define C_DIR        FG(220, 182, 122)
#define C_DUAL       FG(78, 201, 176)
#define C_CONTROL    FG(197, 134, 192)
#define C_DECL       FG(86, 156, 214)
#define C_TYPE       FG(78, 201, 176)
#define C_BUILTIN    FG(220, 220, 170)
#define C_STRING     FG(206, 145, 120)
#define C_NUMBER     FG(181, 206, 168)
#define C_COMMENT    FG(106, 153, 85)

/* ---------- Types ---------- */

typedef struct {
    char *data;
    int len;
    int cap;
} Buf;

typedef struct {
    Buf *lines;
    int count;
    int cap;
    char path[PATH_CAP];
    bool dirty;
    bool crlf;
    bool final_newline;
    bool was_empty;
} Document;

typedef struct {
    char *name;
    bool is_dir;
} Entry;

typedef enum { FOCUS_EDITOR, FOCUS_SIDEBAR, FOCUS_OUTPUT } Focus;

typedef enum { TOK_OTHER, TOK_WORD, TOK_NUMBER, TOK_STRING, TOK_COMMENT } TokenKind;

typedef struct {
    const char *english;
    const char *spanish;
    const char *color;
} Keyword;

typedef struct {
    int side_w;
    int edit_x;
    int edit_w;
    int body_h;
    int panel_h;
    int text_h;
    int gutter;
    int text_w;
} Layout;

enum {
    KEY_NONE = 0,
    KEY_ESC = 1000,
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_HOME,
    KEY_END,
    KEY_PGUP,
    KEY_PGDN,
    KEY_DELETE,
    KEY_F5,
    KEY_PASTE,
    KEY_MOUSE
};

typedef struct {
    Document doc;
    int cx, cy;              /* cursor: byte offset and line index */
    int goal_col;            /* preferred display column for vertical moves */
    int row_off, col_off;
    Entry *entries;
    int entry_count, entry_cap;
    int selected, side_scroll;
    char dir[PATH_CAP];
    Buf output;
    int out_scroll;
    bool out_follow;
    bool panel_open;
    bool running;
    Focus focus;
    bool sidebar_on;
    bool follow_cursor;
    bool follow_selection;
    bool quit_armed;
    bool quit;
    char pending_open[PATH_CAP];
    char message[512];
    time_t message_time;
    int rows, cols;
} Editor;

static const Keyword keywords[] = {
    {"task", "tarea", C_DECL},
    {"if", "si", C_CONTROL},
    {"else", "sino", C_CONTROL},
    {"repeat", "repetir", C_CONTROL},
    {"while", "mientras", C_CONTROL},
    {"print", "imprimir", C_BUILTIN},
    {"return", "devolver", C_CONTROL},
    {"text", "texto", C_TYPE},
    {"number", "numero", C_TYPE}
};
#define KEYWORD_COUNT ((int)(sizeof keywords / sizeof keywords[0]))

static Editor E;
static struct termios original_termios;
static volatile sig_atomic_t raw_active = 0;
static volatile sig_atomic_t resized = 0;
static volatile sig_atomic_t terminate_requested = 0;
static struct {
    int button, x, y;
    bool press;
} mouse;

/* ---------- Low-level helpers ---------- */

static bool write_all(int fd, const char *s, size_t n)
{
    while (n > 0) {
        ssize_t written = write(fd, s, n);
        if (written < 0) {
            if (errno == EINTR)
                continue;
            return false;
        }
        s += written;
        n -= (size_t)written;
    }
    return true;
}

static void restore_terminal(void)
{
    static const char reset[] =
        "\x1b[?2004l\x1b[?1006l\x1b[?1000l\x1b[?7h\x1b[0m\x1b[?25h\x1b[?1049l";
    if (!raw_active)
        return;
    raw_active = 0;
    write_all(STDOUT_FILENO, reset, sizeof reset - 1);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

static void die(const char *what)
{
    int saved = errno;
    restore_terminal();
    errno = saved;
    perror(what);
    exit(EXIT_FAILURE);
}

static void *xrealloc(void *ptr, size_t size)
{
    void *result = realloc(ptr, size);
    if (!result)
        die("out of memory");
    return result;
}

static char *xstrdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = xrealloc(NULL, n);
    memcpy(copy, s, n);
    return copy;
}

static int clamp(int value, int low, int high)
{
    if (high < low)
        high = low;
    if (value < low)
        return low;
    return value > high ? high : value;
}

static void buf_insert(Buf *b, int at, const char *s, int n)
{
    if (n <= 0)
        return;
    if (b->len + n + 1 > b->cap) {
        int cap = b->cap ? b->cap : 32;
        while (cap < b->len + n + 1)
            cap *= 2;
        b->data = xrealloc(b->data, (size_t)cap);
        b->cap = cap;
    }
    memmove(b->data + at + n, b->data + at, (size_t)(b->len - at));
    memcpy(b->data + at, s, (size_t)n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void buf_add(Buf *b, const char *s, int n)
{
    buf_insert(b, b->len, s, n);
}

static void buf_str(Buf *b, const char *s)
{
    buf_add(b, s, (int)strlen(s));
}

static void buf_fmt(Buf *b, const char *fmt, ...)
{
    char tmp[256];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(tmp, sizeof tmp, fmt, args);
    va_end(args);
    if (n > 0)
        buf_add(b, tmp, n < (int)sizeof tmp ? n : (int)sizeof tmp - 1);
}

static void buf_erase(Buf *b, int at, int n)
{
    if (n <= 0 || at + n > b->len)
        return;
    memmove(b->data + at, b->data + at + n, (size_t)(b->len - at - n + 1));
    b->len -= n;
}

static void buf_free(Buf *b)
{
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static const char *buf_text(const Buf *b)
{
    return b->data ? b->data : "";
}

static void set_message(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(E.message, sizeof E.message, fmt, args);
    va_end(args);
    E.message_time = time(NULL);
}

/* ---------- UTF-8 and display columns ---------- */

static int utf8_decode(const char *s, int len, int *cp)
{
    const unsigned char *u = (const unsigned char *)s;
    int n, value, minimum;
    *cp = -1;
    if (u[0] < 0x80) {
        *cp = u[0];
        return 1;
    }
    if ((u[0] & 0xE0) == 0xC0) {
        n = 2;
        value = u[0] & 0x1F;
        minimum = 0x80;
    } else if ((u[0] & 0xF0) == 0xE0) {
        n = 3;
        value = u[0] & 0x0F;
        minimum = 0x800;
    } else if ((u[0] & 0xF8) == 0xF0) {
        n = 4;
        value = u[0] & 0x07;
        minimum = 0x10000;
    } else {
        return 1;
    }
    if (n > len)
        return 1;
    for (int i = 1; i < n; i++) {
        if ((u[i] & 0xC0) != 0x80)
            return 1;
        value = (value << 6) | (u[i] & 0x3F);
    }
    if (value < minimum || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
        return 1;
    *cp = value;
    return n;
}

static bool is_unsafe(int cp)
{
    return cp < 0 || (cp < 32 && cp != '\t') || (cp >= 127 && cp < 160) ||
           (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069);
}

static int glyph_width(int cp, int col)
{
    if (cp == '\t')
        return TAB_WIDTH - col % TAB_WIDTH;
    if (is_unsafe(cp))
        return 1;
    if ((cp >= 0x300 && cp <= 0x36F) || (cp >= 0x200B && cp <= 0x200F) ||
        (cp >= 0xFE00 && cp <= 0xFE0F))
        return 0;
    if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) ||
        (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
        (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
        (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F300 && cp <= 0x1F64F) ||
        (cp >= 0x1F900 && cp <= 0x1F9FF) || (cp >= 0x20000 && cp <= 0x3FFFD))
        return 2;
    return 1;
}

static int col_of(const Buf *line, int offset)
{
    int col = 0;
    for (int i = 0; i < offset && i < line->len;) {
        int cp;
        i += utf8_decode(line->data + i, line->len - i, &cp);
        col += glyph_width(cp, col);
    }
    return col;
}

static int offset_of(const Buf *line, int target)
{
    int col = 0, i = 0;
    while (i < line->len) {
        int cp;
        int n = utf8_decode(line->data + i, line->len - i, &cp);
        int width = glyph_width(cp, col);
        if (col + width > target)
            break;
        col += width;
        i += n;
    }
    return i;
}

static int prev_offset(const Buf *line, int offset)
{
    int previous = 0;
    for (int i = 0; i < offset && i < line->len;) {
        int cp;
        previous = i;
        i += utf8_decode(line->data + i, line->len - i, &cp);
    }
    return previous;
}

static int next_offset(const Buf *line, int offset)
{
    int cp;
    if (offset >= line->len)
        return line->len;
    return offset + utf8_decode(line->data + offset, line->len - offset, &cp);
}

/* Emits the glyphs of s that fall inside the window [skip, skip + width). */
static void emit_span(Buf *out, const char *s, int len, int *col, int skip, int width)
{
    for (int i = 0; i < len;) {
        int cp;
        int n = utf8_decode(s + i, len - i, &cp);
        int start = *col;
        int end = start + glyph_width(cp, start);
        if (end > skip && start < skip + width) {
            if (cp == '\t' || start < skip || end > skip + width) {
                int from = start < skip ? skip : start;
                int to = end > skip + width ? skip + width : end;
                for (int c = from; c < to; c++)
                    buf_add(out, " ", 1);
            } else if (is_unsafe(cp)) {
                buf_add(out, "?", 1);
            } else {
                buf_add(out, s + i, n);
            }
        }
        *col = end;
        i += n;
    }
}

static void pad_to(Buf *out, int col, int skip, int width)
{
    for (int used = clamp(col - skip, 0, width); used < width; used++)
        buf_add(out, " ", 1);
}

static void draw_field(Buf *out, const char *s, int len, int width)
{
    int col = 0;
    emit_span(out, s, len, &col, 0, width);
    pad_to(out, col, 0, width);
}

/* ---------- Lexer shared by highlighting and translation ---------- */

static bool is_word_byte(unsigned char c)
{
    return isalnum(c) || c == '_' || c >= 0x80;
}

static int next_token(const char *s, int len, int i, TokenKind *kind)
{
    unsigned char c = (unsigned char)s[i];
    int j = i + 1;
    *kind = TOK_OTHER;
    if (c == '#') {
        *kind = TOK_COMMENT;
        return len;
    }
    if (c == '"') {
        *kind = TOK_STRING;
        while (j < len) {
            if (s[j] == '\\' && j + 1 < len) {
                j += 2;
                continue;
            }
            if (s[j++] == '"')
                break;
        }
        return j;
    }
    if (isdigit(c)) {
        while (j < len && isdigit((unsigned char)s[j]))
            j++;
        if (j + 1 < len && s[j] == '.' && isdigit((unsigned char)s[j + 1])) {
            j++;
            while (j < len && isdigit((unsigned char)s[j]))
                j++;
        }
        *kind = TOK_NUMBER;
        while (j < len && is_word_byte((unsigned char)s[j])) {
            *kind = TOK_OTHER;
            j++;
        }
        return j;
    }
    if (is_word_byte(c)) {
        while (j < len && is_word_byte((unsigned char)s[j]))
            j++;
        *kind = TOK_WORD;
    }
    return j;
}

static int find_keyword(const char *s, int n, bool *is_spanish)
{
    for (int k = 0; k < KEYWORD_COUNT; k++) {
        if ((int)strlen(keywords[k].english) == n && memcmp(s, keywords[k].english, (size_t)n) == 0) {
            *is_spanish = false;
            return k;
        }
        if ((int)strlen(keywords[k].spanish) == n && memcmp(s, keywords[k].spanish, (size_t)n) == 0) {
            *is_spanish = true;
            return k;
        }
    }
    return -1;
}

static bool is_dual_file(const char *path)
{
    size_t n = strlen(path);
    return n >= 5 && strcasecmp(path + n - 5, ".dual") == 0;
}

/* ---------- Paths and the explorer ---------- */

static bool copy_path(char *out, const char *source)
{
    size_t n = strlen(source);
    if (n >= PATH_CAP)
        return false;
    memmove(out, source, n + 1);
    return true;
}

static bool join_path(char *out, const char *dir, const char *name)
{
    size_t dir_len = strcmp(dir, ".") == 0 ? 0 : strlen(dir);
    size_t name_len = strlen(name);
    bool slash = dir_len > 0 && dir[dir_len - 1] != '/';
    if (dir_len + (slash ? 1 : 0) + name_len >= PATH_CAP)
        return false;
    memcpy(out, dir, dir_len);
    if (slash)
        out[dir_len++] = '/';
    memcpy(out + dir_len, name, name_len + 1);
    return true;
}

static void parent_dir(char *dir)
{
    size_t n = strlen(dir);
    if (strcmp(dir, "/") == 0)
        return;
    while (n > 1 && dir[n - 1] == '/')
        dir[--n] = '\0';
    if (strcmp(dir, ".") == 0) {
        memcpy(dir, "..", 3);
        return;
    }
    char *slash = strrchr(dir, '/');
    if (strcmp(slash ? slash + 1 : dir, "..") == 0) {
        if (n + 4 <= PATH_CAP)
            memcpy(dir + n, "/..", 4);
    } else if (!slash) {
        memcpy(dir, ".", 2);
    } else if (slash == dir) {
        dir[1] = '\0';
    } else {
        *slash = '\0';
    }
}

static int compare_entries(const void *a, const void *b)
{
    const Entry *x = a, *y = b;
    bool x_up = strcmp(x->name, "..") == 0;
    bool y_up = strcmp(y->name, "..") == 0;
    if (x_up != y_up)
        return x_up ? -1 : 1;
    if (x->is_dir != y->is_dir)
        return x->is_dir ? -1 : 1;
    return strcasecmp(x->name, y->name);
}

static void free_entries(void)
{
    for (int i = 0; i < E.entry_count; i++)
        free(E.entries[i].name);
    E.entry_count = 0;
}

static void scan_directory(void)
{
    DIR *handle = opendir(E.dir);
    free_entries();
    if (!handle) {
        set_message("Cannot open directory %s: %s", E.dir, strerror(errno));
        return;
    }
    struct dirent *item;
    while ((item = readdir(handle)) != NULL) {
        const char *name = item->d_name;
        char full[PATH_CAP];
        struct stat info;
        if (name[0] == '.' && strcmp(name, "..") != 0)
            continue;
        if (!join_path(full, E.dir, name))
            continue;
        if (E.entry_count == E.entry_cap) {
            E.entry_cap = E.entry_cap ? E.entry_cap * 2 : 64;
            E.entries = xrealloc(E.entries, (size_t)E.entry_cap * sizeof *E.entries);
        }
        E.entries[E.entry_count].name = xstrdup(name);
        E.entries[E.entry_count].is_dir = stat(full, &info) == 0 && S_ISDIR(info.st_mode);
        E.entry_count++;
    }
    closedir(handle);
    if (E.entry_count > 1)
        qsort(E.entries, (size_t)E.entry_count, sizeof *E.entries, compare_entries);
    E.selected = clamp(E.selected, 0, E.entry_count - 1);
}

/* ---------- Document ---------- */

static void doc_insert_line(Document *d, int at, const char *s, int n)
{
    Buf line = {0};
    buf_add(&line, s, n);
    if (d->count == d->cap) {
        d->cap = d->cap ? d->cap * 2 : 64;
        d->lines = xrealloc(d->lines, (size_t)d->cap * sizeof *d->lines);
    }
    memmove(d->lines + at + 1, d->lines + at, (size_t)(d->count - at) * sizeof *d->lines);
    d->lines[at] = line;
    d->count++;
}

static void doc_remove_line(Document *d, int at)
{
    buf_free(&d->lines[at]);
    memmove(d->lines + at, d->lines + at + 1, (size_t)(d->count - at - 1) * sizeof *d->lines);
    d->count--;
}

static void doc_free(Document *d)
{
    for (int i = 0; i < d->count; i++)
        buf_free(&d->lines[i]);
    free(d->lines);
    d->lines = NULL;
    d->count = 0;
    d->cap = 0;
}

static bool doc_load(const char *path)
{
    Document next = {0};
    Buf raw = {0};
    struct stat info;
    const char *error = NULL;

    next.final_newline = true;
    if (!copy_path(next.path, path)) {
        set_message("Path is too long");
        return false;
    }
    if (stat(path, &info) == 0) {
        if (!S_ISREG(info.st_mode)) {
            error = "not a regular file";
        } else if (info.st_size > MAX_FILE_SIZE) {
            error = "file is too large";
        } else {
            FILE *file = fopen(path, "rb");
            if (!file) {
                error = strerror(errno);
            } else {
                char chunk[4096];
                size_t n;
                while (raw.len <= MAX_FILE_SIZE && (n = fread(chunk, 1, sizeof chunk, file)) > 0)
                    buf_add(&raw, chunk, (int)n);
                if (ferror(file))
                    error = "read error";
                else if (raw.len > MAX_FILE_SIZE)
                    error = "file is too large";
                else if (raw.len > 0 && memchr(raw.data, '\0', (size_t)raw.len))
                    error = "binary file";
                fclose(file);
                next.was_empty = raw.len == 0;
            }
        }
    } else if (errno != ENOENT) {
        error = strerror(errno);
    }
    if (error) {
        set_message("Cannot open %s: %s", path, error);
        buf_free(&raw);
        return false;
    }

    int newlines = 0, crlf_count = 0;
    for (int i = 0; i < raw.len; i++) {
        if (raw.data[i] == '\n') {
            newlines++;
            if (i > 0 && raw.data[i - 1] == '\r')
                crlf_count++;
        }
    }
    next.crlf = newlines > 0 && crlf_count == newlines;

    int start = 0;
    for (int i = 0; i < raw.len; i++) {
        if (raw.data[i] == '\n') {
            int end = next.crlf ? i - 1 : i;
            doc_insert_line(&next, next.count, raw.data + start, end - start);
            start = i + 1;
        }
    }
    if (start < raw.len) {
        doc_insert_line(&next, next.count, raw.data + start, raw.len - start);
        next.final_newline = false;
    }
    if (next.count == 0)
        doc_insert_line(&next, 0, "", 0);
    buf_free(&raw);

    doc_free(&E.doc);
    E.doc = next;
    E.cx = E.cy = E.goal_col = E.row_off = E.col_off = 0;
    E.follow_cursor = true;
    return true;
}

/* Atomic save: write a temporary file, then rename it over the target. */
static bool doc_save(void)
{
    Document *d = &E.doc;
    char *resolved = realpath(d->path, NULL);
    const char *target = resolved ? resolved : d->path;
    struct stat info;
    mode_t mode;

    if (stat(target, &info) == 0) {
        if (!S_ISREG(info.st_mode) || access(target, W_OK) != 0) {
            set_message("Save failed: %s is not a writable file", d->path);
            free(resolved);
            return false;
        }
        mode = info.st_mode & 07777;
    } else {
        mode_t mask = umask(0);
        umask(mask);
        mode = 0666 & ~mask;
    }

    size_t n = strlen(target);
    char *temp = xrealloc(NULL, n + 8);
    memcpy(temp, target, n);
    memcpy(temp + n, ".XXXXXX", 8);

    int fd = mkstemp(temp);
    bool ok = fd >= 0;
    bool keep_empty = d->was_empty && d->count == 1 && d->lines[0].len == 0;
    for (int i = 0; ok && i < d->count; i++) {
        ok = write_all(fd, buf_text(&d->lines[i]), (size_t)d->lines[i].len);
        if (ok && (i + 1 < d->count || (d->final_newline && !keep_empty)))
            ok = write_all(fd, d->crlf ? "\r\n" : "\n", d->crlf ? 2 : 1);
    }
    if (ok)
        ok = fchmod(fd, mode) == 0;
    if (ok)
        ok = fsync(fd) == 0;
    if (fd >= 0 && close(fd) != 0)
        ok = false;
    if (ok)
        ok = rename(temp, target) == 0;

    if (ok) {
        d->dirty = false;
        E.pending_open[0] = '\0';
        set_message("Saved %s", d->path);
        scan_directory();
    } else {
        set_message("Save failed: %s", strerror(errno));
        if (fd >= 0)
            unlink(temp);
    }
    free(temp);
    free(resolved);
    return ok;
}

static bool same_file(const char *a, const char *b)
{
    struct stat x, y;
    if (strcmp(a, b) == 0)
        return true;
    return stat(a, &x) == 0 && stat(b, &y) == 0 && x.st_dev == y.st_dev && x.st_ino == y.st_ino;
}

static void request_open(const char *path)
{
    if (same_file(path, E.doc.path)) {
        E.focus = FOCUS_EDITOR;
        return;
    }
    if (E.doc.dirty && strcmp(E.pending_open, path) != 0) {
        copy_path(E.pending_open, path);
        set_message("Unsaved changes! Open again to discard them, or press Ctrl+S first");
        return;
    }
    E.pending_open[0] = '\0';
    if (doc_load(path)) {
        E.focus = FOCUS_EDITOR;
        set_message("Opened %s", path);
    }
}

static void go_parent(void)
{
    parent_dir(E.dir);
    E.selected = 0;
    E.side_scroll = 0;
    E.follow_selection = true;
    scan_directory();
}

static void activate_selected(void)
{
    char path[PATH_CAP];
    if (E.entry_count == 0)
        return;
    const Entry *entry = &E.entries[E.selected];
    if (strcmp(entry->name, "..") == 0) {
        go_parent();
        return;
    }
    if (!join_path(path, E.dir, entry->name)) {
        set_message("Path is too long");
        return;
    }
    if (entry->is_dir) {
        copy_path(E.dir, path);
        E.selected = 0;
        E.side_scroll = 0;
        E.follow_selection = true;
        scan_directory();
    } else {
        request_open(path);
    }
}

/* ---------- Editing ---------- */

static void mark_dirty(void)
{
    E.doc.dirty = true;
    E.pending_open[0] = '\0';
    E.follow_cursor = true;
}

static void insert_at_cursor(const char *s, int n)
{
    if (n <= 0)
        return;
    buf_insert(&E.doc.lines[E.cy], E.cx, s, n);
    E.cx += n;
    mark_dirty();
}

static void split_line(void)
{
    const Buf *line = &E.doc.lines[E.cy];
    const char *tail = buf_text(line) + E.cx;
    int tail_len = line->len - E.cx;
    doc_insert_line(&E.doc, E.cy + 1, tail, tail_len);
    buf_erase(&E.doc.lines[E.cy], E.cx, tail_len);
    E.cy++;
    E.cx = 0;
    mark_dirty();
}

static void insert_newline(void)
{
    const Buf *line = &E.doc.lines[E.cy];
    const char *s = buf_text(line);
    int indent = 0, last = E.cx - 1;
    Buf padding = {0};

    while (indent < E.cx && (s[indent] == ' ' || s[indent] == '\t'))
        indent++;
    while (last >= 0 && s[last] == ' ')
        last--;
    buf_add(&padding, s, indent);
    if (last >= 0 && (s[last] == '{' || s[last] == ':'))
        buf_str(&padding, "    ");
    split_line();
    insert_at_cursor(padding.data, padding.len);
    buf_free(&padding);
}

static void delete_backward(void)
{
    Buf *line = &E.doc.lines[E.cy];
    if (E.cx > 0) {
        int previous = prev_offset(line, E.cx);
        int spaces = 0;
        while (spaces < E.cx && line->data[spaces] == ' ')
            spaces++;
        if (spaces == E.cx)
            previous = (E.cx - 1) / TAB_WIDTH * TAB_WIDTH;
        buf_erase(line, previous, E.cx - previous);
        E.cx = previous;
    } else if (E.cy > 0) {
        Buf *above = &E.doc.lines[E.cy - 1];
        E.cx = above->len;
        buf_add(above, buf_text(line), line->len);
        doc_remove_line(&E.doc, E.cy);
        E.cy--;
    } else {
        return;
    }
    mark_dirty();
}

static void delete_forward(void)
{
    Buf *line = &E.doc.lines[E.cy];
    if (E.cx < line->len) {
        buf_erase(line, E.cx, next_offset(line, E.cx) - E.cx);
    } else if (E.cy + 1 < E.doc.count) {
        const Buf *below = &E.doc.lines[E.cy + 1];
        buf_add(line, buf_text(below), below->len);
        doc_remove_line(&E.doc, E.cy + 1);
    } else {
        return;
    }
    mark_dirty();
}

static void insert_text(const char *s, int n)
{
    Buf piece = {0};
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\r' || c == '\n') {
            insert_at_cursor(piece.data, piece.len);
            piece.len = 0;
            split_line();
            if (c == '\r' && i + 1 < n && s[i + 1] == '\n')
                i++;
        } else if (c == '\t' || (c >= 32 && c != 127)) {
            buf_add(&piece, s + i, 1);
        }
    }
    insert_at_cursor(piece.data, piece.len);
    buf_free(&piece);
    E.goal_col = col_of(&E.doc.lines[E.cy], E.cx);
}

static void translate_keywords(void)
{
    Document *d = &E.doc;
    int english = 0, spanish = 0, changed = 0;

    if (!is_dual_file(d->path)) {
        set_message("Translation is only available for .dual files");
        return;
    }
    for (int y = 0; y < d->count; y++) {
        const Buf *line = &d->lines[y];
        for (int i = 0; i < line->len;) {
            TokenKind kind;
            bool is_spanish = false;
            int end = next_token(line->data, line->len, i, &kind);
            if (kind == TOK_WORD && find_keyword(line->data + i, end - i, &is_spanish) >= 0) {
                if (is_spanish)
                    spanish++;
                else
                    english++;
            }
            i = end;
        }
    }
    if (english == 0 && spanish == 0) {
        set_message("No keywords to translate");
        return;
    }

    /* The dominant language decides the direction. */
    bool to_spanish = english >= spanish;
    for (int y = 0; y < d->count; y++) {
        Buf *line = &d->lines[y];
        Buf result = {0};
        int new_cx = -1;
        for (int i = 0; i < line->len;) {
            TokenKind kind;
            int end = next_token(line->data, line->len, i, &kind);
            const char *piece = line->data + i;
            int n = end - i;
            if (kind == TOK_WORD) {
                bool is_spanish = false;
                int k = find_keyword(piece, n, &is_spanish);
                if (k >= 0 && is_spanish != to_spanish) {
                    piece = to_spanish ? keywords[k].spanish : keywords[k].english;
                    n = (int)strlen(piece);
                    changed++;
                }
            }
            if (y == E.cy && E.cx >= i && E.cx < end)
                new_cx = result.len + (E.cx - i < n ? E.cx - i : n);
            buf_add(&result, piece, n);
            i = end;
        }
        if (y == E.cy)
            E.cx = new_cx >= 0 ? new_cx : result.len;
        buf_free(line);
        *line = result;
    }
    if (changed > 0)
        mark_dirty();
    E.goal_col = col_of(&d->lines[E.cy], E.cx);
    set_message("Translated %d keyword(s) to %s", changed, to_spanish ? "Spanish" : "English");
}

/* ---------- Layout and rendering ---------- */

static void update_window_size(void)
{
    struct winsize size;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 && size.ws_row > 0) {
        E.cols = size.ws_col;
        E.rows = size.ws_row;
    } else {
        E.cols = 80;
        E.rows = 24;
    }
}

static Layout compute_layout(void)
{
    Layout l;
    l.side_w = E.sidebar_on && E.cols >= 50 ? clamp(E.cols / 4, 18, 28) : 0;
    l.edit_x = l.side_w ? l.side_w + 2 : 1;
    l.edit_w = E.cols - l.edit_x + 1;
    l.body_h = E.rows - 3;
    l.panel_h = 0;
    if (E.panel_open) {
        l.panel_h = clamp(l.body_h / 3, 4, 15);
        if (l.panel_h > l.body_h - 2)
            l.panel_h = l.body_h - 2;
    }
    l.text_h = l.body_h - l.panel_h;
    int digits = 1;
    for (int n = E.doc.count; n >= 10; n /= 10)
        digits++;
    l.gutter = (digits < 3 ? 3 : digits) + 2;
    l.text_w = l.edit_w - l.gutter;
    return l;
}

static int output_line_count(void)
{
    int count = 0;
    for (int i = 0; i < E.output.len; i++)
        if (E.output.data[i] == '\n')
            count++;
    if (E.output.len > 0 && E.output.data[E.output.len - 1] != '\n')
        count++;
    return count;
}

/* Copies one output line without ANSI sequences and returns the next offset. */
static int read_output_line(Buf *clean, int offset)
{
    const char *s = buf_text(&E.output);
    int len = E.output.len, i = offset;
    clean->len = 0;
    while (i < len && s[i] != '\n') {
        if (s[i] == '\x1b') {
            i++;
            if (i < len && s[i] == '[') {
                i++;
                while (i < len && s[i] != '\n' && (s[i] < 0x40 || s[i] > 0x7e))
                    i++;
            }
            if (i < len && s[i] != '\n')
                i++;
            continue;
        }
        if (s[i] != '\r')
            buf_add(clean, s + i, 1);
        i++;
    }
    return i < len ? i + 1 : len;
}

static void apply_scroll(const Layout *l)
{
    if (E.follow_cursor) {
        int col = col_of(&E.doc.lines[E.cy], E.cx);
        if (E.cy < E.row_off)
            E.row_off = E.cy;
        if (E.cy >= E.row_off + l->text_h)
            E.row_off = E.cy - l->text_h + 1;
        if (col < E.col_off)
            E.col_off = col;
        if (col >= E.col_off + l->text_w)
            E.col_off = col - l->text_w + 1;
        E.follow_cursor = false;
    }
    E.row_off = clamp(E.row_off, 0, E.doc.count - 1);

    int visible = l->body_h - 1;
    if (E.follow_selection) {
        if (E.selected < E.side_scroll)
            E.side_scroll = E.selected;
        if (E.selected >= E.side_scroll + visible)
            E.side_scroll = E.selected - visible + 1;
        E.follow_selection = false;
    }
    E.side_scroll = clamp(E.side_scroll, 0, E.entry_count - visible);

    if (l->panel_h > 0) {
        int maximum = output_line_count() - (l->panel_h - 1);
        if (maximum < 0)
            maximum = 0;
        if (E.out_follow)
            E.out_scroll = maximum;
        E.out_scroll = clamp(E.out_scroll, 0, maximum);
    }
}

static void move_to(Buf *out, int y, int x)
{
    buf_fmt(out, "\x1b[%d;%dH", y, x);
}

static void draw_top_bar(Buf *out, const Layout *l)
{
    move_to(out, 1, 1);
    if (l->side_w) {
        buf_str(out, C_SIDE_BG C_BRIGHT);
        draw_field(out, " EXPLORER", 9, l->side_w);
        buf_str(out, C_DIM "│");
    }
    const char *slash = strrchr(E.doc.path, '/');
    Buf label = {0};
    buf_str(&label, " ");
    buf_str(&label, slash ? slash + 1 : E.doc.path);
    buf_str(&label, E.doc.dirty ? " *  " : "  ");
    int tab_w = clamp(col_of(&label, label.len), 0, l->edit_w);
    buf_str(out, C_EDITOR_BG C_BRIGHT);
    draw_field(out, label.data, label.len, tab_w);
    buf_str(out, C_TABBAR_BG);
    draw_field(out, "", 0, l->edit_w - tab_w);
    buf_free(&label);
}

static void draw_sidebar_row(Buf *out, const Layout *l, int row)
{
    Buf label = {0};
    buf_str(out, C_SIDE_BG);
    if (row == 0) {
        buf_str(out, C_BRIGHT);
        buf_str(&label, "▾ ");
        buf_str(&label, strcmp(E.dir, ".") == 0 ? "./" : E.dir);
    } else if (E.side_scroll + row - 1 < E.entry_count) {
        int index = E.side_scroll + row - 1;
        const Entry *entry = &E.entries[index];
        if (index == E.selected)
            buf_str(out, E.focus == FOCUS_SIDEBAR ? C_SIDE_FOCUS : C_SIDE_SEL);
        if (entry->is_dir)
            buf_str(out, C_DIR);
        else
            buf_str(out, is_dual_file(entry->name) ? C_DUAL : C_TEXT);
        buf_str(&label, entry->is_dir ? " ▸ " : "   ");
        buf_str(&label, entry->name);
        if (entry->is_dir)
            buf_str(&label, "/");
    }
    draw_field(out, buf_text(&label), label.len, l->side_w);
    buf_str(out, C_SIDE_BG C_DIM "│");
    buf_free(&label);
}

static void draw_code_row(Buf *out, const Layout *l, int row)
{
    int y = E.row_off + row;
    bool current = y == E.cy;
    buf_str(out, current ? C_LINE_BG : C_EDITOR_BG);
    if (y >= E.doc.count) {
        draw_field(out, "", 0, l->edit_w);
        return;
    }
    buf_str(out, current ? C_TEXT : C_DIM);
    buf_fmt(out, " %*d ", l->gutter - 2, y + 1);
    buf_str(out, C_TEXT);

    const Buf *line = &E.doc.lines[y];
    bool highlight = is_dual_file(E.doc.path);
    int col = 0;
    for (int i = 0; i < line->len && col < E.col_off + l->text_w;) {
        TokenKind kind = TOK_OTHER;
        int end = highlight ? next_token(line->data, line->len, i, &kind) : line->len;
        const char *color = C_TEXT;
        if (kind == TOK_COMMENT) {
            color = C_COMMENT;
        } else if (kind == TOK_STRING) {
            color = C_STRING;
        } else if (kind == TOK_NUMBER) {
            color = C_NUMBER;
        } else if (kind == TOK_WORD) {
            bool is_spanish = false;
            int k = find_keyword(line->data + i, end - i, &is_spanish);
            if (k >= 0)
                color = keywords[k].color;
        }
        buf_str(out, color);
        emit_span(out, line->data + i, end - i, &col, E.col_off, l->text_w);
        i = end;
    }
    pad_to(out, col, E.col_off, l->text_w);
}

static void draw_bottom_bars(Buf *out)
{
    Buf left = {0}, right = {0};
    buf_str(&left, " ");
    buf_str(&left, E.doc.path);
    if (E.doc.dirty)
        buf_str(&left, " *");
    buf_fmt(&right, "Ln %d, Col %d  |  %s  |  %s  |  UTF-8 ",
            E.cy + 1, col_of(&E.doc.lines[E.cy], E.cx) + 1,
            is_dual_file(E.doc.path) ? "Dual" : "Plain Text",
            E.doc.crlf ? "CRLF" : "LF");
    int right_w = clamp(right.len, 0, E.cols);

    move_to(out, E.rows - 1, 1);
    buf_str(out, C_STATUS_BG C_BRIGHT);
    draw_field(out, left.data, left.len, E.cols - right_w);
    draw_field(out, right.data, right.len, right_w);

    const char *help = " ^S Save  ^Q Quit  ^T Translate  F5/^R Run  ^E Explorer  "
                       "^B Sidebar  ^L Refresh  Esc Close";
    if (E.running)
        help = " Running... press Esc or Ctrl+C to stop";
    else if (E.message[0])
        help = E.message;
    move_to(out, E.rows, 1);
    buf_str(out, C_SIDE_BG C_TEXT);
    draw_field(out, help, (int)strlen(help), E.cols);
    buf_free(&left);
    buf_free(&right);
}

static void render(void)
{
    Buf out = {0};
    update_window_size();
    buf_str(&out, "\x1b[?2026h\x1b[?25l");
    if (E.cols < 20 || E.rows < 8) {
        buf_str(&out, C_RESET "\x1b[2J\x1b[HTerminal too small\x1b[?2026l");
        write_all(STDOUT_FILENO, out.data, (size_t)out.len);
        buf_free(&out);
        return;
    }

    Layout l = compute_layout();
    if (!l.side_w && E.focus == FOCUS_SIDEBAR)
        E.focus = FOCUS_EDITOR;
    apply_scroll(&l);
    draw_top_bar(&out, &l);

    Buf clean = {0};
    int offset = 0;
    if (l.panel_h > 0)
        for (int i = 0; i < E.out_scroll; i++)
            offset = read_output_line(&clean, offset);

    for (int row = 0; row < l.body_h; row++) {
        move_to(&out, row + 2, 1);
        if (l.side_w)
            draw_sidebar_row(&out, &l, row);
        if (row < l.text_h) {
            draw_code_row(&out, &l, row);
        } else if (row == l.text_h) {
            const char *title = E.focus == FOCUS_OUTPUT ? " ● OUTPUT" : "   OUTPUT";
            buf_str(&out, C_TABBAR_BG C_BRIGHT);
            draw_field(&out, title, (int)strlen(title), l.edit_w - 4);
            draw_field(&out, " × ", (int)strlen(" × "), 4);
        } else {
            buf_str(&out, C_PANEL_BG C_TEXT);
            if (offset < E.output.len)
                offset = read_output_line(&clean, offset);
            else
                clean.len = 0;
            draw_field(&out, buf_text(&clean), clean.len, l.edit_w);
        }
    }
    buf_free(&clean);
    draw_bottom_bars(&out);
    buf_str(&out, C_RESET);

    if (E.focus == FOCUS_EDITOR) {
        int screen_y = E.cy - E.row_off;
        int screen_x = col_of(&E.doc.lines[E.cy], E.cx) - E.col_off;
        if (screen_y >= 0 && screen_y < l.text_h && screen_x >= 0 && screen_x < l.text_w) {
            move_to(&out, screen_y + 2, l.edit_x + l.gutter + screen_x);
            buf_str(&out, "\x1b[?25h");
        }
    }
    buf_str(&out, "\x1b[?2026l");
    write_all(STDOUT_FILENO, out.data, (size_t)out.len);
    buf_free(&out);
}

/* ---------- Running programs ---------- */

static void run_program(void)
{
    char argument[PATH_CAP + 2];
    int fds[2];

    if (E.doc.dirty || access(E.doc.path, F_OK) != 0) {
        if (!doc_save())
            return;
    }
    size_t prefix = E.doc.path[0] == '-' ? 2 : 0;
    memcpy(argument, "./", prefix);
    memcpy(argument + prefix, E.doc.path, strlen(E.doc.path) + 1);

    if (pipe(fds) != 0) {
        set_message("Run failed: %s", strerror(errno));
        return;
    }
    pid_t pid = fork();
    if (pid < 0) {
        set_message("Run failed: %s", strerror(errno));
        close(fds[0]);
        close(fds[1]);
        return;
    }
    if (pid == 0) {
        char program[] = "./dual";
        char command[] = "run";
        char *args[] = {program, command, argument, NULL};
        static const char failure[] =
            "Cannot execute ./dual (it must be an executable in the launch directory)\n";
        setpgid(0, 0);
        int null_fd = open("/dev/null", O_RDONLY);
        if (null_fd >= 0) {
            dup2(null_fd, STDIN_FILENO);
            close(null_fd);
        }
        dup2(fds[1], STDOUT_FILENO);
        dup2(fds[1], STDERR_FILENO);
        close(fds[0]);
        close(fds[1]);
        execv(program, args);
        write_all(STDERR_FILENO, failure, sizeof failure - 1);
        _exit(127);
    }

    setpgid(pid, pid);
    close(fds[1]);
    E.output.len = 0;
    buf_str(&E.output, "$ ./dual run ");
    buf_str(&E.output, argument);
    buf_str(&E.output, "\n");
    E.panel_open = true;
    E.out_follow = true;
    E.running = true;
    E.follow_cursor = true;
    render();

    int status = 0;
    bool exited = false, end_of_output = false, cancelled = false, truncated = false;
    while (!(exited && end_of_output)) {
        fd_set set;
        struct timeval timeout = {0, 100000};
        bool received = false;
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        if (!end_of_output)
            FD_SET(fds[0], &set);
        int ready = select(fds[0] + 1, &set, NULL, NULL, &timeout);

        if (ready > 0 && !end_of_output && FD_ISSET(fds[0], &set)) {
            char chunk[4096];
            ssize_t n = read(fds[0], chunk, sizeof chunk);
            if (n > 0) {
                received = true;
                if (E.output.len < OUTPUT_LIMIT)
                    buf_add(&E.output, chunk, (int)n);
                else
                    truncated = true;
            } else if (n == 0 || errno != EINTR) {
                end_of_output = true;
            }
        }
        if (ready > 0 && FD_ISSET(STDIN_FILENO, &set)) {
            char input[64];
            ssize_t n = read(STDIN_FILENO, input, sizeof input);
            if (n == 0)
                terminate_requested = 1;
            else if (n > 0 && ((n == 1 && input[0] == 27) || memchr(input, 3, (size_t)n)))
                cancelled = true;
        }
        if (cancelled || terminate_requested) {
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
            break;
        }
        if (!exited)
            exited = waitpid(pid, &status, WNOHANG) == pid;
        else if (!received)
            break;
        render();
    }
    close(fds[0]);
    if (!exited) {
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
        }
    }

    if (E.output.len > 0 && E.output.data[E.output.len - 1] != '\n')
        buf_str(&E.output, "\n");
    if (truncated)
        buf_str(&E.output, "[Output truncated]\n");
    if (cancelled)
        buf_str(&E.output, "[Process cancelled]\n");
    else if (WIFEXITED(status))
        buf_fmt(&E.output, "[Process exited with code %d]\n", WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        buf_fmt(&E.output, "[Process terminated by signal %d]\n", WTERMSIG(status));
    E.running = false;
    set_message("Run finished");
    scan_directory();
}

/* ---------- Input ---------- */

static int read_byte(int timeout_ms)
{
    fd_set set;
    struct timeval timeout = {timeout_ms / 1000, (timeout_ms % 1000) * 1000};
    unsigned char c;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    if (select(STDIN_FILENO + 1, &set, NULL, NULL, &timeout) <= 0)
        return -1;
    ssize_t n = read(STDIN_FILENO, &c, 1);
    if (n == 1)
        return c;
    if (n == 0 || (errno != EINTR && errno != EAGAIN))
        terminate_requested = 1;
    return -1;
}

static int read_key(void)
{
    char sequence[32];
    int n = 0;
    int c = read_byte(200);
    if (c < 0)
        return KEY_NONE;
    if (c != 27)
        return c;

    int second = read_byte(50);
    if (second < 0 || second == 27)
        return KEY_ESC;
    if (second != '[' && second != 'O')
        return KEY_NONE;

    int b = read_byte(50);
    if (second == '[' && b == '[')
        return read_byte(50) == 'E' ? KEY_F5 : KEY_NONE;
    while (b >= 0 && n < (int)sizeof sequence - 1) {
        sequence[n++] = (char)b;
        if (b >= 0x40 && b <= 0x7e)
            break;
        b = read_byte(50);
    }
    if (n == 0)
        return KEY_NONE;
    sequence[n] = '\0';
    char last = sequence[n - 1];

    if (sequence[0] == '<') {
        if ((last == 'M' || last == 'm') &&
            sscanf(sequence + 1, "%d;%d;%d", &mouse.button, &mouse.x, &mouse.y) == 3) {
            mouse.press = last == 'M';
            return KEY_MOUSE;
        }
        return KEY_NONE;
    }
    switch (last) {
    case 'A': return KEY_UP;
    case 'B': return KEY_DOWN;
    case 'C': return KEY_RIGHT;
    case 'D': return KEY_LEFT;
    case 'H': return KEY_HOME;
    case 'F': return KEY_END;
    case '~':
        switch (atoi(sequence)) {
        case 1:
        case 7: return KEY_HOME;
        case 4:
        case 8: return KEY_END;
        case 3: return KEY_DELETE;
        case 5: return KEY_PGUP;
        case 6: return KEY_PGDN;
        case 15: return KEY_F5;
        case 200: return KEY_PASTE;
        default: return KEY_NONE;
        }
    default:
        return KEY_NONE;
    }
}

static void read_paste(Buf *pasted)
{
    static const char terminator[] = "\x1b[201~";
    const int size = (int)sizeof terminator - 1;
    int c;
    while (pasted->len <= MAX_FILE_SIZE && (c = read_byte(1000)) >= 0) {
        char byte = (char)c;
        buf_add(pasted, &byte, 1);
        if (pasted->len >= size && memcmp(pasted->data + pasted->len - size, terminator, (size_t)size) == 0) {
            pasted->len -= size;
            pasted->data[pasted->len] = '\0';
            return;
        }
    }
}

static void scroll_output(int delta)
{
    Layout l = compute_layout();
    int maximum = output_line_count() - (l.panel_h - 1);
    if (maximum < 0)
        maximum = 0;
    E.out_scroll = clamp(E.out_scroll + delta, 0, maximum);
    E.out_follow = E.out_scroll == maximum;
}

static void handle_mouse(void)
{
    Layout l = compute_layout();
    int row = mouse.y - 2;
    int button = mouse.button & ~(4 | 8 | 16);
    if (!mouse.press || row < 0 || row >= l.body_h)
        return;
    bool in_sidebar = l.side_w && mouse.x <= l.side_w;
    bool in_panel = !in_sidebar && row >= l.text_h;

    if (button == 64 || button == 65) {
        int step = button == 65 ? 3 : -3;
        if (in_sidebar)
            E.side_scroll += step;
        else if (in_panel)
            scroll_output(step);
        else
            E.row_off += step;
        return;
    }
    if (button != 0)
        return;
    E.quit_armed = false;

    if (in_sidebar) {
        E.focus = FOCUS_SIDEBAR;
        int index = E.side_scroll + row - 1;
        if (row >= 1 && index < E.entry_count) {
            E.selected = index;
            activate_selected();
        }
    } else if (in_panel) {
        if (row == l.text_h && mouse.x >= E.cols - 3) {
            E.panel_open = false;
            E.focus = FOCUS_EDITOR;
        } else {
            E.focus = FOCUS_OUTPUT;
        }
    } else {
        int target = E.col_off + mouse.x - l.edit_x - l.gutter;
        E.focus = FOCUS_EDITOR;
        E.cy = clamp(E.row_off + row, 0, E.doc.count - 1);
        E.cx = offset_of(&E.doc.lines[E.cy], target < 0 ? 0 : target);
        E.goal_col = col_of(&E.doc.lines[E.cy], E.cx);
        E.follow_cursor = true;
    }
}

static void move_vertical(int delta)
{
    E.cy = clamp(E.cy + delta, 0, E.doc.count - 1);
    E.cx = offset_of(&E.doc.lines[E.cy], E.goal_col);
}

static void type_character(int first)
{
    char bytes[4];
    int n = 1;
    int need = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : first >= 0xC0 ? 2 : 1;
    bytes[0] = (char)first;
    while (n < need) {
        int c = read_byte(50);
        if (c < 0)
            break;
        bytes[n++] = (char)c;
    }
    insert_at_cursor(bytes, n);
}

static void editor_key(int key)
{
    Layout l = compute_layout();
    const Buf *line = &E.doc.lines[E.cy];
    int page = l.text_h > 1 ? l.text_h - 1 : 1;
    bool vertical = false;

    switch (key) {
    case KEY_UP:
    case KEY_DOWN:
        move_vertical(key == KEY_UP ? -1 : 1);
        vertical = true;
        break;
    case KEY_PGUP:
    case KEY_PGDN:
        move_vertical(key == KEY_PGUP ? -page : page);
        vertical = true;
        break;
    case KEY_LEFT:
        if (E.cx > 0) {
            E.cx = prev_offset(line, E.cx);
        } else if (E.cy > 0) {
            E.cy--;
            E.cx = E.doc.lines[E.cy].len;
        }
        break;
    case KEY_RIGHT:
        if (E.cx < line->len) {
            E.cx = next_offset(line, E.cx);
        } else if (E.cy + 1 < E.doc.count) {
            E.cy++;
            E.cx = 0;
        }
        break;
    case KEY_HOME: {
        int indent = 0;
        while (indent < line->len && (line->data[indent] == ' ' || line->data[indent] == '\t'))
            indent++;
        E.cx = E.cx == indent ? 0 : indent;
        break;
    }
    case KEY_END:
        E.cx = line->len;
        break;
    case '\r':
    case '\n':
        insert_newline();
        break;
    case 127:
    case CTRL_KEY('h'):
        delete_backward();
        break;
    case KEY_DELETE:
        delete_forward();
        break;
    case '\t':
        insert_at_cursor("    ", TAB_WIDTH - col_of(line, E.cx) % TAB_WIDTH);
        break;
    default:
        if (key < 32 || key > 255)
            return;
        type_character(key);
        break;
    }
    E.follow_cursor = true;
    if (!vertical)
        E.goal_col = col_of(&E.doc.lines[E.cy], E.cx);
}

static void sidebar_key(int key)
{
    int page = E.rows > 6 ? E.rows - 5 : 1;
    switch (key) {
    case KEY_UP: E.selected--; break;
    case KEY_DOWN: E.selected++; break;
    case KEY_PGUP: E.selected -= page; break;
    case KEY_PGDN: E.selected += page; break;
    case KEY_HOME: E.selected = 0; break;
    case KEY_END: E.selected = E.entry_count - 1; break;
    case '\r':
    case '\n':
    case KEY_RIGHT:
        activate_selected();
        return;
    case KEY_LEFT:
    case 127:
    case CTRL_KEY('h'):
        go_parent();
        return;
    case '\t':
        E.focus = FOCUS_EDITOR;
        return;
    default:
        return;
    }
    E.selected = clamp(E.selected, 0, E.entry_count - 1);
    E.follow_selection = true;
}

static void output_key(int key)
{
    switch (key) {
    case KEY_UP: scroll_output(-1); break;
    case KEY_DOWN: scroll_output(1); break;
    case KEY_PGUP: scroll_output(-10); break;
    case KEY_PGDN: scroll_output(10); break;
    case KEY_HOME: scroll_output(-OUTPUT_LIMIT * 2); break;
    case KEY_END: scroll_output(OUTPUT_LIMIT * 2); break;
    case '\t': E.focus = FOCUS_EDITOR; break;
    default: break;
    }
}

static void process_key(int key)
{
    if (key == KEY_MOUSE) {
        handle_mouse();
        return;
    }
    if (key == CTRL_KEY('q')) {
        if (E.doc.dirty && !E.quit_armed) {
            E.quit_armed = true;
            set_message("Unsaved changes! Press Ctrl+Q again to quit without saving");
        } else {
            E.quit = true;
        }
        return;
    }
    E.quit_armed = false;

    switch (key) {
    case CTRL_KEY('s'):
        doc_save();
        return;
    case CTRL_KEY('t'):
        translate_keywords();
        return;
    case CTRL_KEY('r'):
    case KEY_F5:
        run_program();
        return;
    case CTRL_KEY('e'):
        if (E.focus == FOCUS_SIDEBAR) {
            E.focus = FOCUS_EDITOR;
        } else if (E.cols >= 50) {
            E.sidebar_on = true;
            E.focus = FOCUS_SIDEBAR;
            E.follow_selection = true;
        } else {
            set_message("Terminal is too narrow for the explorer");
        }
        return;
    case CTRL_KEY('b'):
        E.sidebar_on = !E.sidebar_on;
        E.focus = FOCUS_EDITOR;
        E.follow_cursor = true;
        return;
    case CTRL_KEY('l'):
        scan_directory();
        set_message("Explorer refreshed");
        return;
    case KEY_ESC:
        if (E.focus != FOCUS_SIDEBAR)
            E.panel_open = false;
        E.focus = FOCUS_EDITOR;
        E.follow_cursor = true;
        return;
    case KEY_PASTE: {
        Buf pasted = {0};
        read_paste(&pasted);
        if (E.focus == FOCUS_EDITOR)
            insert_text(buf_text(&pasted), pasted.len);
        buf_free(&pasted);
        return;
    }
    default:
        break;
    }

    if (E.focus == FOCUS_SIDEBAR)
        sidebar_key(key);
    else if (E.focus == FOCUS_OUTPUT)
        output_key(key);
    else
        editor_key(key);
}

/* ---------- Setup and main loop ---------- */

static void on_resize(int signal_number)
{
    (void)signal_number;
    resized = 1;
}

static void on_terminate(int signal_number)
{
    (void)signal_number;
    terminate_requested = 1;
}

static void on_crash(int signal_number)
{
    restore_terminal();
    signal(signal_number, SIG_DFL);
    raise(signal_number);
}

static void install_handler(int signal_number, void (*handler)(int))
{
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = handler;
    sigemptyset(&action.sa_mask);
    sigaction(signal_number, &action, NULL);
}

static void setup_terminal(void)
{
    static const char enable[] =
        "\x1b[?1049h\x1b[?7l\x1b[?1000h\x1b[?1006h\x1b[?2004h\x1b[2J";
    if (tcgetattr(STDIN_FILENO, &original_termios) != 0)
        die("tcgetattr");
    atexit(restore_terminal);
    install_handler(SIGWINCH, on_resize);
    install_handler(SIGTERM, on_terminate);
    install_handler(SIGHUP, on_terminate);
    install_handler(SIGINT, on_terminate);
    install_handler(SIGSEGV, on_crash);
    install_handler(SIGABRT, on_crash);

    struct termios raw = original_termios;
    raw.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INLCR | IGNCR | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(tcflag_t)OPOST;
    raw.c_cflag |= (tcflag_t)CS8;
    raw.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0)
        die("tcsetattr");
    raw_active = 1;
    write_all(STDOUT_FILENO, enable, sizeof enable - 1);
}

static void new_untitled(void)
{
    char name[32] = "untitled.dual";
    char path[PATH_CAP] = "untitled.dual";
    for (int i = 2; i < 1000; i++) {
        if (!join_path(path, E.dir, name) || access(path, F_OK) != 0)
            break;
        snprintf(name, sizeof name, "untitled-%d.dual", i);
    }
    if (!doc_load(path)) {
        copy_path(E.doc.path, "untitled.dual");
        E.doc.final_newline = true;
        doc_insert_line(&E.doc, 0, "", 0);
    }
}

static void open_initial(const char *argument)
{
    bool opened = false;
    struct stat info;
    if (argument && stat(argument, &info) == 0 && S_ISDIR(info.st_mode)) {
        if (!copy_path(E.dir, argument))
            set_message("Path is too long");
    } else if (argument && strlen(argument) < PATH_CAP) {
        const char *slash = strrchr(argument, '/');
        if (slash) {
            size_t n = slash == argument ? 1 : (size_t)(slash - argument);
            memcpy(E.dir, argument, n);
            E.dir[n] = '\0';
        }
        opened = doc_load(argument);
    }
    if (!opened)
        new_untitled();
    scan_directory();
}

int main(int argc, char **argv)
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "Dual-Studio must run in an interactive terminal.\n");
        return EXIT_FAILURE;
    }
    copy_path(E.dir, ".");
    E.sidebar_on = true;
    E.follow_cursor = true;
    E.follow_selection = true;
    E.focus = FOCUS_EDITOR;
    open_initial(argc > 1 ? argv[1] : NULL);
    setup_terminal();

    bool redraw = true;
    while (!E.quit && !terminate_requested) {
        if (resized) {
            resized = 0;
            E.follow_cursor = true;
            redraw = true;
        }
        if (E.message[0] && time(NULL) - E.message_time >= MESSAGE_SECONDS) {
            E.message[0] = '\0';
            redraw = true;
        }
        if (redraw)
            render();
        int key = read_key();
        redraw = key != KEY_NONE;
        if (redraw)
            process_key(key);
    }

    restore_terminal();
    doc_free(&E.doc);
    free_entries();
    free(E.entries);
    buf_free(&E.output);
    return EXIT_SUCCESS;
}
