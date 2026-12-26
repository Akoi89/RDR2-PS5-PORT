/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * The player's own files instead of the game's (src/files.h, core/files.c): the payload's real code puts
 * the real x86 part into a game in this process, whose thread opens files all the time.
 *   test_files              a made-up game
 *   test_files <folder>     1.32 itself: what test/real_image.py made of your own eboot.bin. The game's
 *                           own functions attach folders, open files and announce textures. */
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int g_bad, g_all, g_quiet;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)printf("FAIL line %d: %s\n", __LINE__, #ok)))

#define GAME_SIZE 0x9c00000u
#define TLS_AT (GAME_SIZE - 0x100u) /* where the real game's code finds its thread's memory here */
static uint8_t *g_base;
static uint64_t g_given, g_given_size;
static int g_maps, g_real, g_closed;
static char g_dir[256]; /* stands for the console: app0 and mods are in it */

static const void *g_place; /* the made-up table of texts */
static size_t g_place_size;
static int in_game(uint64_t at) {
    if (g_place && at - (uint64_t)g_place < g_place_size)
        return 1;
    return at - (uint64_t)g_base < GAME_SIZE || (g_given && at - g_given < g_given_size);
}
#include "fake_proc.h"
/* Rosetta stops now and then when two threads come to changed code at the same moment, which a real
 * processor doesn't mind. So they take turns, until everything has run once: g_together. */
static pthread_mutex_t g_running = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_together;
static int proc_write(uint32_t pid, uint64_t at, const uint8_t *data, uint32_t len) {
    if (!proc_mapped(pid, at, len))
        return -1;
    pthread_mutex_lock(&g_running);
    memcpy((void *)at, data, len);
    return pthread_mutex_unlock(&g_running);
}
static char g_log[65536];
static void logmsg(const char *level, const char *fmt, ...) {
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    strlcat(g_log, line, sizeof(g_log)), strlcat(g_log, "\n", sizeof(g_log));
    if (!g_quiet)
        printf("  [%s] %s\n", level, line);
}
static int kernel_dynlib_handle(pid_t pid, const char *name, uint32_t *handle) {
    return (void)pid, *handle = 1, strcmp(name, "libkernel.sprx");
}
static void *game_mmap(void *at, size_t size, int prot, int flags, int fd, off_t off) {
    CHECK(prot == 3 && flags == 0x1002 && fd == -1 && !off);
    void *p = mmap(at, size, prot, MAP_PRIVATE | MAP_ANON, fd, off);
    g_maps++;
    if (p == at && !g_given)
        g_given_size = size, g_given = (uint64_t)p;
    return p;
}
static int g_naps;
static int game_nap(unsigned us) {
    g_naps++;
    pthread_mutex_unlock(&g_running);
    usleep(us);
    return pthread_mutex_lock(&g_running);
}
static intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name) {
    (void)pid, (void)handle;
    return !strcmp(name, "mmap") ? (intptr_t)game_mmap : !strcmp(name, "munmap") ? (intptr_t)munmap
         : !strcmp(name, "sceKernelUsleep") ? (intptr_t)game_nap : 0;
}

#define FAKE_GAME
#include "../../core/host.h"
static uint32_t FN_PLACE[F_COUNT];
#include "../../src/inject.h"
static char MODS_AT[300], LIST_AT[300], WORDS_AT[300], TEXTS_AT[300];
#define MODS_DIR MODS_AT
#define FILES_LIST LIST_AT
#define WORDS_PATH WORDS_AT
#define TEXTS_PATH TEXTS_AT
#include "../../src/files.h"

static int g_shown;
static const char *files_show(const char *title) { return CHECK(!strcmp(title, "CUSA08519")), g_shown = 1, NULL; }
static void files_hide(void) { g_shown = 0; }

/* ---- the console's files: /app0 is the game's, /usbrdr2 the mods, once they are shown ---- */

static int console_path(const char *path, char out[1024]) {
    out[0] = 0;
    if (!strncmp(path, "/app0/", 6))
        snprintf(out, 1024, "%s/app0/%s", g_dir, path + 6);
    else if (!strncmp(path, FILES_SEEN "/", sizeof(FILES_SEEN)) && g_shown)
        snprintf(out, 1024, "%s/%s", MODS_AT, path + sizeof(FILES_SEEN));
    if (!out[0])
        return -1;
    /* this Mac may not care for large and small letters, the console does */
    for (char *s = strchr(out + strlen(g_dir) + 1, '/'); s; s = strchr(s + 1, '/')) {
        char dir[1024], want[256];
        struct dirent *e;
        int same = 0;
        DIR *d;
        snprintf(dir, sizeof(dir), "%.*s", (int)(s - out), out);
        snprintf(want, sizeof(want), "%.*s", (int)strcspn(s + 1, "/"), s + 1);
        for (d = opendir(dir); d && (e = readdir(d));)
            same |= !strcmp(e->d_name, want);
        if (d)
            closedir(d);
        if (!same)
            return -1;
    }
    return 0;
}
static int ps4_open(const char *path, int flags, int mode) {
    char p[1024];
    (void)mode;
    return console_path(path, p) ? (int)0x80020002 : open(p, flags & 3);
}
static int ps4_stat(const char *path, uint8_t *out) {
    char p[1024];
    struct stat st;
    if (console_path(path, p) || stat(p, &st))
        return (int)0x80020002;
    memset(out, 0, 120);
    memcpy(out + 8, &st.st_mode, 2), memcpy(out + 0x48, &st.st_size, 8);
    return 0;
}

/* ---- the game's file code, 1.32's own or made up ---- */

#define IN(place) ((void *)(g_base + (place)))
typedef void *(*device_fn)(const char *, int, int, int);
typedef int (*object_fn)(uint32_t, int, uint32_t, uint32_t, int, int);
#define GET_DEVICE ((device_fn)IN(FILES_PLACE))
#define CALL(device, slot, type) ((type)(*(void ***)(device))[slot])

/* what the game gets when it opens a name: the text in the file, "" when there is none */
static const char *reads(const char *path) {
    static _Thread_local char text[4096];
    text[0] = 0;
    void *d = GET_DEVICE(path, 1, 1, 1);
    if (!d || CALL(d, 44, int (*)(void *, const char *))(d, path) == -1) /* GetAttributes */
        return "";
    const int64_t size = CALL(d, 32, int64_t (*)(void *, const char *))(d, path); /* GetFileSize */
    const int64_t file = CALL(d, 2, int64_t (*)(void *, const char *, int))(d, path, 1); /* Open */
    if (file == -1)
        return "";
    const int n = CALL(d, 11, int (*)(void *, int64_t, void *, int))(d, file, text, sizeof(text) - 1); /* Read */
    CALL(d, 19, int (*)(void *, int64_t))(d, file); /* Close */
    CHECK(n == size);
    text[n > 0 ? n : 0] = 0;
    return text;
}

static const char *game_reads(const char *path) {
    const int alone = !g_together;
    if (alone)
        pthread_mutex_lock(&g_running);
    path = reads(path);
    if (alone)
        pthread_mutex_unlock(&g_running);
    return path;
}

static void put(uint32_t place, const void *data, size_t len) { memcpy(IN(place), data, len); }
static void put_jump(uint32_t place, const void *to) { /* movabs rax, to; jmp rax */
    uint8_t code[12] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
    memcpy(code + 2, &to, 8), put(place, code, sizeof(code));
}

/* the made-up one: a folder device as the game's, on top of one for plain files */
static int64_t plain_open(void *d, const char *path, int read_only) {
    const int file = ps4_open(path, 0, 0);
    (void)d;
    CHECK(read_only);
    return file < 0 ? -1 : file;
}
static int plain_read(void *d, int64_t f, void *to, int n) { return (void)d, (int)read((int)f, to, (size_t)n); }
static int plain_close(void *d, int64_t f) { return (void)d, close((int)f); }
static int64_t plain_size(void *d, const char *path) {
    uint8_t st[120];
    int64_t size = 0;
    (void)d;
    if (!ps4_stat(path, st))
        memcpy(&size, st + 0x48, 8);
    return size;
}
static int plain_attributes(void *d, const char *path) {
    uint8_t st[120];
    return (void)d, ps4_stat(path, st) ? -1 : 0;
}
static void *g_plain_table[70], *g_folder_table[70], *g_plain = g_plain_table;
static const char *folder_path(files_folder *d, const char *path) {
    static _Thread_local char full[512];
    snprintf(full, sizeof(full), "%s%s", d->path, path + d->skip);
    return full;
}
static int64_t folder_open(files_folder *d, const char *p, int r) { return plain_open(0, folder_path(d, p), r); }
static int64_t folder_size(files_folder *d, const char *p) { return plain_size(0, folder_path(d, p)); }
static int folder_attributes(files_folder *d, const char *p) { return plain_attributes(0, folder_path(d, p)); }
static files_folder g_own = {0, 0, "/app0/common", 7, 1, {0}};
static void *own_device(const char *path, int read_only, int root, int more) {
    CHECK(read_only == 1 && root == 1 && more == 1);
    if (!strncmp(path, FILES_SEEN "/", sizeof(FILES_SEEN)))
        return &g_plain;
    return !strncasecmp(path, "common:/", 8) ? &g_own : NULL;
}

/* the streaming list: a number for each name and ending, and where it comes from */
static struct {
    uint32_t name, handle;
    int kind;
} g_object[64];
static int g_objects, g_announced;
static char g_loose[8][64];
static int own_object(uint32_t name, int kind, uint32_t handle, uint32_t image, int a, int b) {
    int i;
    (void)image, (void)a, (void)b;
    for (i = 0; i < g_objects && (g_object[i].name != name || g_object[i].kind != kind); i++) {}
    if (i == g_objects)
        g_objects++;
    g_object[i].name = name, g_object[i].kind = kind, g_object[i].handle = handle;
    return i;
}
static _Bool own_known(const char *path) { return !strncasecmp(path, "common", 6) || !strncmp(path, "update:/", 8) || !strncmp(path, "dlc", 3); }
static int own_kind(const char *ending) { return !strcmp(ending, "otd") ? 9 : !strcmp(ending, "odr") ? 3 : 255; }
static int own_announce(const char *path, const char *as, int must, int over) {
    const char *dot = strrchr(as, '.');
    CHECK(!must && !over && GET_DEVICE(path, 1, 1, 1) != NULL);
    strcpy(g_loose[g_announced], path);
    return ((object_fn)IN(FILES_OBJECT_PLACE))(files_name(as, (uint32_t)(dot - as)), own_kind(dot + 1), (uint32_t)g_announced++, 0, 1, 0);
}
/* A function that begins as in 1.32, `rest` ends its last instruction, and whose work ours does. */
static void put_function(uint32_t place, const uint8_t start[32], const char *rest, const void *to) {
    static const uint8_t END[] = {0xff, 0xd0, 0x48, 0x8d, 0x65, 0xd8, 0x5b, 0x41, 0x5c, 0x41, 0x5d, 0x41, 0x5e, 0x41, 0x5f, 0x5d, 0xc3};
    put(place, start, 32), put(place + 32, rest, 2), put(place + 34, "\x48\xb8", 2), put(place + 36, &to, 8);
    put(place + 44, END, sizeof(END)); /* call rax; lea rsp, [rbp - 0x28]; pop what the start pushed; ret */
}

/* ---- 1.32 itself ---- */

typedef struct {
    const char *id;
    void *to;
} import;
static int no_lock(void *m) { return (void)m, 0; }
static uint64_t g_guard = 0x1122334455667788u;
static void guard_failed(void) { puts("FAIL: the stack guard"), exit(2); }
static char (*g_import_name)[64];
static void unknown_import(unsigned i) {
    printf("FAIL: a function this test doesn't have: %s\n", g_import_name ? g_import_name[i] : "of a device");
    fflush(stdout), _exit(2);
}
static const import IMPORTS[] = {
    {"aesyjrHVWy4", (void *)strncmp}, {"Ovb2dSJOAuE", (void *)strcmp}, {"j4ViWNHEgww", (void *)strlen},
    {"ob5xAW4ln-0", (void *)strchr}, {"9yDWMxEFdJU", (void *)strrchr}, {"SfQIZcqvvms", (void *)strlcpy},
    {"ByfjUZsWiyg", (void *)strlcat}, {"Q3VBxCXhUHs", (void *)memcpy}, {"8zTFvBIAIN8", (void *)memset},
    {"AV6ipCNa4Rw", (void *)strcasecmp}, {"pXvbDfchu6k", (void *)strncasecmp}, {"6sJWiWSRuqk", (void *)strncpy},
    {"kiZSXIWd9vg", (void *)strcpy}, {"8u8lPzUEq+U", (void *)memchr}, {"q0F6yS-rCms", (void *)strcspn}, {"kHg45qPC6f0", (void *)strncat}, {"9UK1vLZQft4", (void *)no_lock},
    {"tn3VlD0hG60", (void *)no_lock}, {"Ou3iL1abvng", (void *)guard_failed}, {"=f7uOxY9mM1U", &g_guard},
    {"1G3lF1Gg1k8", (void *)ps4_open}, {"UK2Tl2DWUns", (void *)close}, {"Cg4srZ6TKbU", (void *)read},
    {"+r3rMFwItV4", (void *)pread}, {"oib76F-12fk", (void *)lseek}, {"eV9wAD2riIA", (void *)ps4_stat},
};

static void *game_alloc(void *self, size_t size, size_t align, int more) { return (void)self, (void)align, (void)more, calloc(1, size + 64); }
static void game_free(void *self, void *p) { (void)self, free(p); }
static void *g_heap_table[8] = {[4] = (void *)game_alloc, [6] = (void *)game_free}, *g_heap = g_heap_table;

static void *slurp(const char *name, size_t *len) {
    char path[512];
    struct stat st;
    snprintf(path, sizeof(path), "%s/%s", getenv("REAL"), name);
    FILE *f = fopen(path, "rb");
    if (!f || fstat(fileno(f), &st))
        printf("FAIL: no %s\n", path), exit(2);
    char *data = malloc((size_t)st.st_size + 1);
    *len = fread(data, 1, (size_t)st.st_size, f), data[*len] = 0;
    return fclose(f), data;
}
static void load_real(void) {
    static uint8_t tls[0x4000];
    size_t n, i, reads = 0;
    char *line, *next;
    uint8_t *image = slurp("image", &n);
    memcpy(g_base, image, n), free(image);
    uint32_t *address = slurp("addresses", &n);
    for (i = 0; i < n / 4; i++)
        *(uint64_t *)IN(address[i]) += (uint64_t)g_base;
    free(address);
    uint8_t *say = mmap(NULL, 0x20000, 7, MAP_PRIVATE | MAP_ANON, -1, 0); /* one that knows its name for each */
    unsigned names = 0;
    g_import_name = calloc(4096, sizeof(*g_import_name));
    for (next = slurp("imports", &n); (line = strsep(&next, "\n")) && *line && names < 4096; names++) {
        char id[64];
        unsigned place;
        void *to = say + names * 32;
        void *const handler = (void *)unknown_import;
        snprintf(g_import_name[names], sizeof(*g_import_name), "%s", line);
        memcpy(to, "\xbf", 1), memcpy((char *)to + 1, &names, 4), memcpy((char *)to + 5, "\x48\xb8", 2);
        memcpy((char *)to + 7, &handler, 8), memcpy((char *)to + 15, "\xff\xe0", 2);
        if (sscanf(line, "%x %63s", &place, id) == 2) {
            for (i = 0; i < sizeof(IMPORTS) / sizeof(IMPORTS[0]); i++)
                if (!strcmp(id, IMPORTS[i].id))
                    to = IMPORTS[i].to;
            *(void **)IN(place) = to;
        }
    }
    /* mov rax, fs:[0]: a Mac has no such thing, so it reads the same address from a place of ours */
    *(void **)IN(TLS_AT) = tls + 0x3000;
    static const uint8_t THREAD[9] = {0x64, 0x48, 0x8b, 0x04, 0x25, 0, 0, 0, 0};
    for (uint8_t *p = g_base; (p = memmem(p, 0x7548088 - (size_t)(p - g_base), THREAD, 9)); p += 9, reads++) {
        const int32_t d = (int32_t)((uint8_t *)IN(TLS_AT) - (p + 7));
        while (p[-1] == 0x66)
            *--p = 0x90;
        p = memmem(p, 16, THREAD, 9);
        memcpy(p, "\x48\x8b\x05", 3), memcpy(p + 3, &d, 4), p[7] = p[8] = 0x90;
    }
    CHECK(reads > 1000);
    /* what its own start would have set up: the memory, and the device for plain files */
    *(void **)(tls + 0x3000 - 0x830) = &g_heap, *(void **)(tls + 0x3000 - 0x828) = &g_heap;
    *(void **)IN(0x9120c20) = &g_heap, *(void **)IN(0x7b57bb0) = &g_heap;
    *(int *)(tls + 0x3000 - 0x8c4) = 1;
    *(void **)IN(FILES_PARENT) = IN(0x77e52a8);
}
#define ATTACH ((int (*)(const char *, void *, int))IN(0x52d20c0))
#define DETACH ((int (*)(void *))IN(0x52e17c0))
#define FOLDER ((void (*)(void *, const char *, int, void *))IN(0x52e0790))

/* What the streaming list needs: the place for each kind of resource, and one archive. */
typedef struct {
    void **table;
    uint32_t first, count;
    uint32_t names[64];
    int size[64];
} module;
static int module_add(module *m, uint32_t name) {
    uint32_t i;
    for (i = 0; i < m->count && m->names[i] != name; i++) {}
    if (i == m->count)
        m->names[m->count++] = name;
    return (int)i;
}
static void module_size(module *m, int i, int size) { m->size[i] = size; }
static int archive_is_resource(void *a, uint32_t h) { return (void)a, (void)h, 0; }
static int archive_size(void *a, uint32_t h) { return (void)a, (int)(h & 0xffff) * 1000; }
static void *g_module_table[32] = {[2] = (void *)module_add, [3] = (void *)module_size};
static void *g_archive_table[128] = {[0x360 / 8] = (void *)archive_is_resource, [0x340 / 8] = (void *)archive_size}, *g_archive = g_archive_table;
static module g_textures = {g_module_table, 100, 0, {0}, {0}};
static uint32_t g_infos[512][2];
static uint8_t g_images[8][0x90];
static void *g_collections[64];

/* ---- the game's texts: a table as it lies in its files, which 1.32's own function turns into one it can use ---- */

typedef struct {
    files_book book;
    files_entry *first[4], entry[6];
    files_text text[6];
    char chars[6][64];
} table_file;
typedef struct {
    files_moves moves;
    uint64_t list[4];
} table_moves;
enum { MOVED_FROM_FILE = 0x50000000 };
static const char *const TEXT_NAMES[6] = {"PM_STORY", "PM_ONLINE", "PM_QUIT", "HELP_PAD", "HELP_PAD_2", "PM_LONG"};
static const char *const TEXTS[6] = {"Story", "Online", "Quit", ("Use the DUALSHOCK\xc2\xae" "4 wireless controller."),
                                     "DualShock 4 or DUALSHOCK\xe2\x84\xa2 4: DUALS", "A text\nwith two lines"};
static void table_make(table_file *t, uint64_t at) { /* as if it lay at `at` */
    memset(t, 0, sizeof(*t));
#define THERE(p) ((void *)(at + (uint64_t)((uint8_t *)(p) - (uint8_t *)t)))
    t->book.first = THERE(t->first), t->book.count = 4;
    for (int i = 0; i < 6; i++) {
        files_entry *e = &t->entry[i];
        e->key = files_name(TEXT_NAMES[i], (uint32_t)strlen(TEXT_NAMES[i]));
        e->next = t->first[e->key % 4], t->first[e->key % 4] = THERE(e);
        e->text = THERE(&t->text[i]), t->text[i].chars = (uint64_t)THERE(t->chars[i]);
        strcpy(t->chars[i], TEXTS[i]);
    }
}
static void table_moved(table_moves *m, uint64_t from, uint64_t to) {
    memset(m, 0, sizeof(*m));
    m->moves.part[0].from = from, m->moves.part[0].size = sizeof(table_file);
    m->moves.now[0].from = to, m->moves.now[0].size = sizeof(table_file);
    m->moves.parts = 1, m->moves.list = m->list, m->list[2] = from, m->list[3] = to;
    if (g_real) /* the game's own code finds it through its thread's memory too */
        *(void **)(*(uint8_t **)IN(TLS_AT) - 0x15e0) = &m->moves;
}
/* the made-up game's one */
static void own_texts(files_book *b, const files_moves *m) {
    const uint64_t from = m->part[0].from, by = m->list[3] - m->list[2];
#define MOVE(p) do { CHECK((uint64_t)(p) - from < sizeof(table_file)), *(uint64_t *)&(p) += by; } while (0)
    MOVE(b->first);
    for (uint32_t i = 0; i < b->count; i++) {
        if (b->first[i])
            MOVE(b->first[i]);
        for (files_entry *e = b->first[i]; e; e = e->next) {
            MOVE(e->text);
            MOVE(e->text->chars);
            if (e->next)
                MOVE(e->next);
        }
    }
}
#define TEXTS_IN ((void (*)(files_book *, const files_moves *))IN(FILES_TEXTS_PLACE))
static struct {
    uint64_t at[76][3];
    uint8_t flags[76], gap[256];
    table_file place[3];
    uint8_t end[256];
} g_tables;
#define g_table_at g_tables.at
#define g_table_flags g_tables.flags
static int32_t tables_size(void *store) { return (void)store, 76; }
static void *g_store_table[64] = {[0x130 / 8] = (void *)tables_size};
/* what the game shows for a text's name: 1.32's own look into all tables, or the same made up */
static const char *game_text(const char *name) {
    const uint32_t key = files_name(name, (uint32_t)strlen(name));
    if (g_real)
        return ((const char *(*)(uint32_t))IN(0x2454060))(key);
    for (int i = 0; i < 76; i++) {
        const files_book *b = (const files_book *)g_table_at[i][0];
        for (const files_entry *e = b ? b->first[key % b->count] : NULL; e; e = e->next)
            if (e->key == key)
                return (const char *)e->text->chars;
    }
    return "";
}
static void test_words(void) {
    table_file *const place = g_tables.place;
    static table_moves m;
    char line[300];
    int found = 0, lines = 0;
    pthread_mutex_lock(&g_running);
    *(void **)IN(0x9420a80) = g_store_table;
    *(void **)IN(FILES_BOOKS) = g_table_at, *(void **)IN(FILES_BOOKS + 8) = g_table_flags;
    *(int *)IN(FILES_BOOKS + 16) = 76, *(int *)IN(FILES_BOOKS + 20) = 24;
    memset(g_table_flags, 0x80, sizeof(g_table_flags)), g_table_flags[5] = 1, g_table_flags[9] = 1;
    /* loaded */
    table_make(&place[0], MOVED_FROM_FILE), table_moved(&m, MOVED_FROM_FILE, (uint64_t)&place[0]);
    TEXTS_IN(&place[0].book, &m.moves), g_table_at[5][0] = (uint64_t)&place[0];
    CHECK(!strcmp(game_text("PM_STORY"), "A much longer word than the game's own, which has five letters"));
    CHECK(!strcmp(game_text("pm_quit"), "Go\nhome") && !strcmp(game_text("PM_ONLINE"), "Online") && !strcmp(game_text("PM_NONE"), ""));
    CHECK(!strcmp(game_text("HELP_PAD"), "Use the DualSense wireless controller."));
    CHECK(!strcmp(game_text("HELP_PAD_2"), "DualSense or DualSense: DUALS"));
    CHECK(!strcmp(game_text("PM_LONG"), "A text\nwith two lines"));
    /* moved, twice: the game's function stops at an address that isn't in the table */
    for (int i = 0; i < 2; i++) {
        memcpy(&place[i + 1], &place[i], sizeof(place[0])), table_moved(&m, (uint64_t)&place[i], (uint64_t)&place[i + 1]);
        memset(&place[i], 0xee, sizeof(place[0]));
        TEXTS_IN(&place[i + 1].book, &m.moves), g_table_at[5][0] = (uint64_t)&place[i + 1];
        CHECK(!strcmp(game_text("PM_STORY"), "A much longer word than the game's own, which has five letters"));
        CHECK(!strcmp(game_text("PM_QUIT"), "Go\nhome") && !strcmp(game_text("PM_ONLINE"), "Online"));
        CHECK(!strcmp(game_text("HELP_PAD"), "Use the DualSense wireless controller."));
    }
    /* freed, and another one loaded */
    g_table_at[5][0] = 0, memset(&place[2], 0xee, sizeof(place[0])), CHECK(!strcmp(game_text("PM_STORY"), ""));
    table_make(&place[0], MOVED_FROM_FILE), table_moved(&m, MOVED_FROM_FILE, (uint64_t)&place[0]);
    TEXTS_IN(&place[0].book, &m.moves), g_table_at[9][0] = (uint64_t)&place[0];
    CHECK(!strcmp(game_text("PM_QUIT"), "Go\nhome"));
    pthread_mutex_unlock(&g_running);
    /* the list of them */
    g_place = &g_tables, g_place_size = sizeof(g_tables);
    files_texts_list(1, (uint64_t)g_base, TEXTS_AT);
    FILE *f = fopen(TEXTS_AT, "r");
    snprintf(line, sizeof(line), "0x%08X = A text\\nwith two lines\n", files_name("PM_LONG", 7));
    for (char got[300]; f && fgets(got, sizeof(got), f); lines++)
        found += !strcmp(got, line);
    CHECK(f && found == 1 && lines == 6);
    if (f)
        fclose(f);
}

/* ---- the game's thread ---- */

static volatile int g_run;
static volatile unsigned g_opened;
static void *game_thread(void *unused) {
    (void)unused;
    while (g_run) {
        const char *got = game_reads("common:/data/other.xml");
        CHECK(!strcmp(got, "the game's other"));
        g_opened++;
        usleep(200);
    }
    return NULL;
}
static int waits(uint32_t pid) {
    static int n;
    return (void)pid, g_closed ? -1 : ++n < 5000;
}

static void write_file(const char *path, const char *text, size_t len) {
    char full[700];
    snprintf(full, sizeof(full), "%s/%s", g_dir, path);
    for (char *s = strchr(full + strlen(g_dir) + 1, '/'); s; s = strchr(s + 1, '/'))
        *s = 0, mkdir(full, 0755), *s = '/';
    FILE *f = fopen(full, "wb");
    CHECK(f && fwrite(text, 1, len, f) == len);
    if (f)
        fclose(f);
}
static void write_text(const char *path, const char *text) { write_file(path, text, strlen(text)); }

int main(int argc, char **argv) {
    static const char RESOURCE[] = "RSC8\x02\x01\x00\x00\x00\x20\x00\x00\x00\x40\x00\x00pixels";
    pthread_t thread;
    setvbuf(stdout, NULL, _IOLBF, 0);
    alarm(60); /* nothing here takes that long */
    uint8_t were[2][32];
    char want_words[300];
    const files_want want = {"CUSA08519", 1, 1, 1, 1}, less = {"CUSA08519", 1, 0, 0, 0};
    const char *wrong;
    g_real = argc > 1;
    if (g_real)
        setenv("REAL", argv[1], 1);
    snprintf(g_dir, sizeof(g_dir), "/tmp/files-test-XXXXXX");
    if (!mkdtemp(g_dir))
        return 2;
    snprintf(MODS_AT, sizeof(MODS_AT), "%s/mods", g_dir), snprintf(LIST_AT, sizeof(LIST_AT), "%s/files.txt", g_dir);
    snprintf(WORDS_AT, sizeof(WORDS_AT), "%s/words.txt", g_dir), snprintf(TEXTS_AT, sizeof(TEXTS_AT), "%s/texts.txt", g_dir);
    write_text("app0/common/data/visualsettings.dat", "the game's light");
    write_text("app0/common/data/other.xml", "the game's other");
    write_text("app0/common/data/watertune.xml", "the game's water");

    g_base = mmap((void *)0x200000000, GAME_SIZE, 7, MAP_PRIVATE | MAP_ANON, -1, 0);
    CHECK(g_base != MAP_FAILED);
    static uint8_t game_folder[0x118], update_folder[0x118], more_folder[0x118];
    if (g_real) {
        load_real();
        static const uint32_t KNOWN[F_COUNT] = {
#define FN(name, place, hash) [F_##name] = place,
#include "../../core/functions.h"
#undef FN
        };
        CHECK(!find_functions(1, (uint64_t)g_base) && !memcmp(FN_PLACE, KNOWN, sizeof(KNOWN))); /* all by their hashes alone */
        FOLDER(game_folder, "/app0/common", 1, NULL);
        *(uint64_t *)game_folder = (uint64_t)IN(FILES_FOLDER_TABLE);
        CHECK(ATTACH("common:/", game_folder, 1) == 1);
        *(int *)(game_folder + 0x110) = 7;
        FOLDER(update_folder, "/app0/update", 1, NULL); /* the update lies over it, but hasn't got these files */
        *(uint64_t *)update_folder = (uint64_t)IN(FILES_FOLDER_TABLE), *(int *)(update_folder + 0x110) = 7;
        CHECK(ATTACH("common:/", update_folder, 1) == 1);
        memcpy(more_folder, update_folder, sizeof(more_folder));
        CHECK(ATTACH("commoncrc:/", more_folder, 1) == 1 && ATTACH("update:/", more_folder, 1) == 1);
        *(void **)IN(0x90fe300) = g_collections;
        g_collections[3] = &g_archive;
        ((void **)IN(0x9583a70))[((int (*)(const char *))IN(FILES_KIND))("otd")] = &g_textures;
        *(void **)IN(0x955c9b8) = g_infos, *(void **)IN(0x9576e28) = g_images;
        *(uint16_t *)IN(0x9576e30) = 8, *(uint16_t *)IN(0x957718a) = 0;
    } else {
        for (int i = 0; i < 70; i++)
            g_plain_table[i] = g_folder_table[i] = (void *)unknown_import;
        g_plain_table[2] = (void *)plain_open, g_plain_table[11] = (void *)plain_read, g_plain_table[19] = (void *)plain_close;
        g_plain_table[32] = (void *)plain_size, g_plain_table[44] = (void *)plain_attributes;
        g_folder_table[2] = (void *)folder_open, g_folder_table[11] = (void *)plain_read, g_folder_table[19] = (void *)plain_close;
        g_folder_table[32] = (void *)folder_size, g_folder_table[44] = (void *)folder_attributes;
        memcpy(IN(FILES_FOLDER_TABLE), g_folder_table, sizeof(g_folder_table));
        *(void **)IN(FILES_PARENT) = g_plain_table;
        g_own.table = (uint64_t)IN(FILES_FOLDER_TABLE), g_own.parent = (uint64_t)IN(FILES_PARENT);
        put_function(FILES_PLACE, FILES_START, "\x89\xd5", (void *)own_device);
        put_function(FILES_OBJECT_PLACE, FILES_OBJECT_START, "\x4d\x90", (void *)own_object);
        put_jump(FILES_ANNOUNCE, (void *)own_announce), put_jump(FILES_KIND, (void *)own_kind);
        put_jump(FILES_KNOWN, (void *)own_known);
        put_function(FILES_TEXTS_PLACE, FILES_TEXTS_START, "\xff\x90", (void *)own_texts);
    }
    memcpy(were[0], IN(FILES_PLACE), 32), memcpy(were[1], IN(FILES_OBJECT_PLACE), 32);
    CHECK(!strcmp(game_reads("common:/data/visualsettings.dat"), "the game's light"));
    CHECK(!strcmp(game_reads("common:/data/none.dat"), ""));

    /* what the player has put there */
    write_text("mods/B Light/common/data/VisualSettings.dat", "my light");
    write_text("mods/A Other/common/data/visualsettings.dat", "their light"); /* B comes later */
    write_text("mods/A Other/COMMON/Data/New File.xml", "one the game doesn't have");
    write_text("mods/A Other/platform/data/thing.xml", "of a place that isn't there");
    write_text("mods/-Off/common/data/watertune.xml", "switched off");
    write_text("mods/A Other/readme.txt", "not for the game");
    write_text("mods/A Other/platform/big.rpf", "an archive");
    write_file("mods/B Light/stream/Sky Dome.OTD", RESOURCE, sizeof(RESOURCE) - 1);
    write_file("mods/A Other/stream/deep/grass.otd", RESOURCE, sizeof(RESOURCE) - 1);
    snprintf(want_words, sizeof(want_words), "# mine\npm_story = A much longer word than the game's own, which has five letters\n0x%x = Go\\nhome\nnonsense\n",
             files_name("PM_QUIT", 7));
    write_text("words.txt", want_words);
    write_text("mods/A Other/stream/pc.ytd", "RSC8 of a PC");
    write_text("mods/A Other/stream/wrong.otd", "no resource at all");

    g_run = 1;
    pthread_create(&thread, NULL, game_thread, NULL);
    while (!g_opened)
        usleep(1000);
    wrong = files_in(1, (uint64_t)g_base, &want, waits);
    if (wrong)
        printf("  %s\n", wrong);
    CHECK(!wrong);
    if (!wrong) {
        CHECK(g_shown && g_naps > 0);
        CHECK(strstr(g_log, "mods: 2 folders, 6 files"));
        CHECK(strstr(g_log, "big.rpf: whole archives aren't supported") && strstr(g_log, "pc.ytd isn't a PS4 file") && strstr(g_log, "wrong.otd isn't a PS4 file"));
        /* the same file under each of its names, in any letters */
        CHECK(!strcmp(game_reads("common:/data/visualsettings.dat"), "my light"));
        CHECK(!strcmp(game_reads("commoncrc:/data/visualsettings.dat"), "my light"));
        CHECK(!strcmp(game_reads("update:/common/data/visualsettings.dat"), "my light"));
        CHECK(!strcmp(game_reads("common:/DATA\\VISUALSETTINGS.DAT"), "my light"));
        CHECK(!strcmp(game_reads("common:/data/new file.xml"), "one the game doesn't have"));
        CHECK((uint64_t)GET_DEVICE("common:/data/visualsettings.dat", 1, 1, 1) - g_given < g_given_size);
        CHECK((uint64_t)GET_DEVICE("platform:/data/thing.xml", 1, 1, 1) - g_given >= g_given_size); /* no such place here */
        /* and everything else is the game's */
        CHECK(!strcmp(game_reads("common:/data/other.xml"), "the game's other"));
        CHECK(!strcmp(game_reads("common:/data/watertune.xml"), "the game's water"));
        CHECK(!strcmp(game_reads("common:/data/none.dat"), ""));
        if (g_real) { /* the update is attached again later, after the list of add-ons: it still loses */
            DETACH(update_folder), CHECK(ATTACH("common:/", update_folder, 1) == 1);
            CHECK(!strcmp(game_reads("common:/data/visualsettings.dat"), "my light"));
            CHECK(!strcmp(game_reads("common:/data/other.xml"), "the game's other"));
        }

        /* an archive announces its textures */
        pthread_mutex_lock(&g_running);
        const object_fn object = (object_fn)IN(FILES_OBJECT_PLACE);
        const int otd = ((int (*)(const char *))IN(FILES_KIND))("otd");
        const uint32_t sky = files_name("sky dome", 8), grass = files_name("GRASS", 5), rock = files_name("rock", 4);
        CHECK(files_name("weapon_unarmed", 14) == 0xa2719263); /* a number everybody knows */
        const int at_rock = object(rock, otd, 0x30001, 1, 0, 0), at_sky = object(sky, otd, 0x30002, 1, 0, 0);
        const int at_grass = object(grass, otd, 0x30003, 1, 0, 0);
        CHECK(at_rock != at_sky && at_sky != at_grass && at_rock != -1);
        pthread_mutex_unlock(&g_running);
        const uint32_t from_rock = g_real ? g_infos[at_rock][0] : g_object[at_rock].handle;
        const uint32_t from_sky = g_real ? g_infos[at_sky][0] : g_object[at_sky].handle;
        const uint32_t from_grass = g_real ? g_infos[at_grass][0] : g_object[at_grass].handle;
        CHECK(from_rock == 0x30001);
        CHECK(from_sky < 0x10000 && from_grass < 0x10000 && from_sky != from_grass); /* loose files */
        if (g_real) {
            /* the game's own list of loose files knows the size, and opens the file itself */
            uint8_t *const streamer = *(uint8_t **)IN(0x911fe48);
            uint8_t *const entry = *(uint8_t **)(streamer + 0x5b0 + (from_sky >> 10) * 8) + (from_sky & 0x3ff) * 40;
            uint64_t offset = 1;
            char got[64] = "";
            CHECK(!memcmp(entry, "RSC8", 4) && *(uint32_t *)(entry + 8) == 0x2000 && *(uint32_t *)(entry + 12) == 0x4000);
            CHECK(*(uint64_t *)(entry + 16) == sizeof(RESOURCE) - 1);
            const char *const path = *(const char **)(entry + 32);
            printf("  the game streams it as %s\n", path);
            void *d = GET_DEVICE(path, 1, 1, 1);
            const int64_t file = CALL(d, 6, int64_t (*)(void *, const char *, uint64_t *))(d, path, &offset); /* OpenBulk */
            CHECK(file > 2 && !offset);
            const int n = CALL(d, 13, int (*)(void *, int64_t, uint64_t, void *, int))(d, file, offset, got, 64); /* ReadBulk */
            if (n != sizeof(RESOURCE) - 1 || memcmp(got, RESOURCE, 16))
                printf("  %d bytes: %.4s %02x %02x\n", n, got, got[4], got[8]);
            CHECK(n == sizeof(RESOURCE) - 1);
            CHECK(!memcmp(got, RESOURCE, sizeof(RESOURCE) - 1));
            CALL(d, 20, int (*)(void *, int64_t))(d, file);
        } else {
            CHECK(!strcmp(((files_folder *)GET_DEVICE(g_loose[from_sky], 1, 1, 1))->path, FILES_SEEN "/B Light/stream/Sky Dome.OTD"));
        }

        CHECK(strstr(g_log, "2 words") && strstr(g_log, "words.txt: line 4"));
        test_words();
        files_report(1, LIST_AT);
        CHECK(strstr(g_log, "words: 8 put in, the controller's name changed 6 times, in 4 tables"));
        CHECK(strstr(g_log, "mods: used B Light/common/data/VisualSettings.dat") && strstr(g_log, "2 of 2 textures and models put in"));
        CHECK(!strstr(g_log, "used A Other/common/data/visualsettings.dat"));
        FILE *f = fopen(LIST_AT, "r");
        char line[300];
        int other = 0, none = 0;
        while (f && fgets(line, sizeof(line), f))
            other += !strcmp(line, "common:/data/other.xml\n"), none += !strcmp(line, "common:/data/none.dat\n");
        CHECK(f && other > 1 && none == 1);
        if (f)
            fclose(f);
        /* a second payload finds the first one's work and leaves it alone */
        g_quiet = 1;
        CHECK((wrong = files_in(1, (uint64_t)g_base, &less, waits)) && !strcmp(wrong, "another menu is in the game already"));
        g_quiet = 0;
        g_shown = 1;
        CHECK(!strcmp(game_reads("common:/data/visualsettings.dat"), "my light"));
        g_together = 1;
        const unsigned before = g_opened;
        for (int i = 0; i < 2000 || g_opened < before + 100; i++)
            CHECK(!strcmp(game_reads("common:/data/visualsettings.dat"), "my light"));
    }
    g_run = 0;
    pthread_join(thread, NULL);
    CHECK(g_maps == 1);
    char rm[300];
    snprintf(rm, sizeof(rm), "rm -rf '%s'", g_dir);
    if (!strncmp(g_dir, "/tmp/files-test-", 16) && system(rm))
        return 2;
    printf("%s, %u files opened by the game: %d of %d checks passed\n", g_real ? "1.32's own code" : "a made-up game", g_opened, g_all - g_bad, g_all);
    return g_bad != 0;
}
