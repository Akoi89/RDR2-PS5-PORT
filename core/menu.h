/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * menu.h: the menu inside the game: pages of rows, moved through with the D-pad and drawn with the
 * game's own ink, icons and letters. How 1.32 wants its text wrapped was published in
 * ricardoofnl/cowboy-menu; text up to a right edge is from Halen84's RDR2-Native-Menu-Base (MIT). */
#ifndef PORT_MENU_H
#define PORT_MENU_H

#include "lists.h"
#include "natives.h"

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* the game's texture dictionaries; tools/make_lists.py knows the first ones */
enum { D_NONE, D_ITEMS, D_ANIMALS, D_FISH, D_HORSES, D_GENERIC, D_MENU, D_BLIPS, D_SATCHEL, D_SOCIAL, D_OVERHEAD, D_COUNT };
static const char *const DICT[D_COUNT] = {
    "", "inventory_items", "cmpndm_animals", "cmpndm_fish", "cmpndm_horses", "generic_textures", "menu_textures", "blips",
    "satchel_textures", "Social_Club", "overhead"};
typedef struct {
    int dict;
    const char *name;
} picture;
static picture picture_of(uint32_t more) { return (picture){(int)(more >> 24), TEXT + (more & 0xffffff)}; }

enum { ROW_SWITCH, ROW_NUMBER, ROW_CHOICE, ROW_DO, ROW_PAGE, ROW_HEAD };
enum { KEEP_OPTION, KEEP_NOT, KEEP_ALWAYS }; /* an option is only kept when the player wants that */

typedef struct page page;
typedef struct {
    int kind;
    const char *name, *help, *extra; /* extra: on the right of a ROW_DO or ROW_PAGE */
    picture icon, card; /* card: shown large beside the menu */
    int *value; /* a switch's, a number's, a choice's */
    int low, high, step, point; /* point: the number's digits behind the point */
    const char *unit, *const *names;
    void (*run)(int arg); /* ROW_DO: on Cross. The others: after the value changed */
    int arg;
    const page *to; /* `arg` goes to it */
    int fn; /* the function it can't do without: greyed out when the game's isn't known. 0 = none */
    int keep; /* KEEP_*, for a row with a value */
    int passing; /* here only for now, so it can't be a favourite */
    const char *shown; /* the game's own word, shown in place of `name` */
} row;
struct page {
    const char *title; /* 0: the name of the row that opened it */
    const row *rows;
    int count;
    int (*size)(int arg); /* pages made as they are shown */
    void (*fill)(int arg, int i, row *out);
    const char *empty; /* what it says without rows */
};

enum { PAD_L3 = 2, PAD_R3 = 4, PAD_OPTIONS = 8, PAD_UP = 0x10, PAD_RIGHT = 0x20, PAD_DOWN = 0x40, PAD_LEFT = 0x80,
       PAD_L2 = 0x100, PAD_R2 = 0x200, PAD_L1 = 0x400, PAD_R1 = 0x800, PAD_CIRCLE = 0x2000, PAD_CROSS = 0x4000,
       PAD_SQUARE = 0x8000 };
#define MENU_WAY (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)
#define MENU_ROWS 11 /* on the screen at a time */
#define MENU_DEEP 8
#define MENU_STARS 12

static struct {
    struct {
        const page *page;
        const char *title;
        int arg, row, top;
        uint32_t key; /* the way here, as one number */
    } at[MENU_DEEP];
    int depth, open, walking; /* walking: only names count now, nobody looks at the rows */
    uint32_t last, eaten; /* eaten: held since the menu had it, so not the game's yet */
    uint64_t again_us, note_us;
    int repeats;
    float bar, in; /* the lit row's place; how far the panel is in, 0..1 */
    char note[112];
    uint32_t held, asked; /* the dictionaries we have from the game, and those we asked for in this frame */
    int idle; /* frames since the last picture */
    int stars;
    struct {
        uint32_t key;
        row row;
    } star[MENU_STARS];
} g_menu;

/* what the player chose for the menu itself */
static struct {
    int left, colour, size, sounds, quick;
} g_look = {0, 0, 100, 1, 0};
static void menu_starred(void); /* favourites changed: keep them */

/* ---- text without a library ---- */

static char *put(char *to, const char *end, const char *s)
{
    while (*s && to + 1 < end)
        *to++ = *s++;
    *to = 0;
    return to;
}
static char *put_int(char *to, const char *end, int v)
{
    char s[12];
    int n = sizeof(s);
    uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    s[--n] = 0;
    do
        s[--n] = (char)('0' + u % 10), u /= 10;
    while (u);
    if (v < 0)
        s[--n] = '-';
    return put(to, end, s + n);
}
static char *put_point(char *to, const char *end, int v, int digits)
{
    int whole = 1;
    for (int i = 0; i < digits; i++)
        whole *= 10;
    if (v < 0)
        to = put(to, end, "-"), v = -v;
    to = put_int(to, end, v / whole);
    if (!digits)
        return to;
    to = put(to, end, ".");
    for (v %= whole, whole /= 10; whole; v %= whole, whole /= 10)
        to = put_int(to, end, v / whole);
    return to;
}
static char *put_hex(char *to, const char *end, uint32_t v)
{
    char s[9];
    for (int i = 0; i < 8; i++)
        s[i] = "0123456789abcdef"[v >> (28 - 4 * i) & 15];
    s[8] = 0;
    return put(to, end, s);
}
static uint32_t text_key(uint32_t key, const char *s)
{
    while (*s)
        key = (key ^ (uint8_t)*s++) * 16777619u;
    return key;
}

/* ---- drawing, in pixels of a 1920x1080 screen; the panel's own have its size and place ---- */

typedef struct {
    int r, g, b, a;
} colour;
typedef struct {
    const char *name, *hex; /* hex: small headings and values */
    colour head, bar, line;
} theme;
static const theme THEMES[] = {
    {"Oxblood", "E8B66B", {122, 16, 18, 250}, {156, 22, 24, 240}, {232, 182, 107, 255}},
    {"Gunmetal", "C9D3DA", {44, 54, 62, 250}, {72, 88, 100, 240}, {201, 211, 218, 255}},
    {"Prairie", "E9D27C", {74, 84, 34, 250}, {104, 118, 44, 240}, {233, 210, 124, 255}},
    {"Midnight", "9CC4F2", {18, 38, 82, 250}, {28, 62, 134, 240}, {156, 196, 242, 255}},
    {"Whiskey", "F2C078", {120, 62, 14, 250}, {164, 88, 20, 240}, {242, 192, 120, 255}},
};
static const colour INK = {9, 7, 7, 238}, PAPER = {240, 230, 212, 255}, FAINT = {240, 230, 212, 56}, DIM = {150, 138, 124, 255};
#define PAPER_HEX "F0E6D4"
#define DIM_HEX "968A7C"
#define FAR_HEX "5E564E"

static struct {
    float x, y, size; /* the panel's top left corner */
} g_panel = {0, 0, 1};
static const theme *look(void) { return &THEMES[g_look.colour]; }

static void box(float left, float top, float w, float h, colour c)
{
    const float s = g_panel.size;
    DRAW_RECT((g_panel.x + (left + w / 2) * s) / 1920, (g_panel.y + (top + h / 2) * s) / 1080, w * s / 1920, h * s / 1080, c.r, c.g, c.b, c.a, 0, 1);
}

/* Is the dictionary in memory? Asks for it in every frame, as the game's scripts do: it goes when the script
 * it was asked for ends, and the core runs in another one then. */
static int have(int dict)
{
    if (!(g_menu.asked >> dict & 1))
        g_menu.asked |= 1u << dict, REQUEST_STREAMED_TEXTURE_DICT(DICT[dict], 0);
    g_menu.held |= g_menu.asked, g_menu.idle = 0;
    return HAS_STREAMED_TEXTURE_DICT_LOADED(DICT[dict]);
}
/* Once a frame. The pictures are the game's again when the menu is closed, but not at once: what was drawn last
 * reaches the graphics chip some frames later. The game uses the memory again right away when it is short of it,
 * and then it stops ("Subrender", while travelling). */
static void menu_pictures(void)
{
    g_menu.asked = 0;
    if (!g_menu.held || ++g_menu.idle < 30)
        return;
    for (int d = 1; d < D_COUNT; d++)
        if (g_menu.held >> d & 1)
            SET_STREAMED_TEXTURE_DICT_AS_NO_LONGER_NEEDED(DICT[d]);
    g_menu.held = 0;
}
static int draw(picture p, float left, float top, float w, float h, float turn, colour c)
{
    const float s = g_panel.size;
    if (!p.dict || !have(p.dict))
        return 0;
    DRAW_SPRITE(DICT[p.dict], p.name, (g_panel.x + (left + w / 2) * s) / 1920, (g_panel.y + (top + h / 2) * s) / 1080, w * s / 1920, h * s / 1080,
                turn, c.r, c.g, c.b, c.a, 0);
    return 1;
}
/* a piece of the game's ink; before it is loaded, a plain rectangle a little smaller */
static void ink(int dict, const char *name, float left, float top, float w, float h, colour c)
{
    if (!draw((picture){dict, name}, left, top, w, h, 0, c))
        box(left + 5, top + 3, w - 10, h - 6, c);
}

enum { LEFT, CENTRE, RIGHT, TITLE = 4, SPACED = 8 };
/* Between `left` and `right`, `middle` the first line's; wraps at the right edge. */
static void words(const char *text, float left, float right, float middle, int size, const char *hex, int how)
{
    char buf[768], *to = buf;
    const char *const end = buf + sizeof(buf);
    const float s = g_panel.size;
    const int wide = g_host->wide ? (int)*g_host->wide : 0;
    const float unit = wide >= 1280 && wide <= 3840 ? (float)wide / 1920 : 1; /* everything inside the text is in the picture's own pixels */
    const int px = (int)((float)size * s * unit + 0.5f);
    to = put(to, end, "<TEXTFORMAT RIGHTMARGIN='"), to = put_int(to, end, (int)((1920 - (g_panel.x + right * s)) * unit));
    to = put(to, end, (how & 3) == LEFT ? "'><P ALIGN='LEFT'>" : (how & 3) == RIGHT ? "'><P ALIGN='RIGHT'>" : "'><P ALIGN='CENTER'>");
    to = put(to, end, how & TITLE ? "<FONT FACE='$title' COLOR='#" : "<FONT FACE='$body' COLOR='#"), to = put(to, end, hex);
    if (how & SPACED)
        to = put(to, end, "' LETTERSPACING='"), to = put_int(to, end, px / 7);
    to = put(to, end, "' SIZE='"), to = put_int(to, end, px), to = put(to, end, "'>");
    for (; *text && to < end - 40; text++) {
        const char one[2] = {*text, 0};
        to = put(to, end, *text == '&' ? "&amp;" : *text == '<' ? "&lt;" : *text == '>' ? "&gt;" : one);
    }
    put(to, end, "</FONT></P></TEXTFORMAT>");
    slot ret[4];
    const char *line = call_n(ret, F_VAR_STRING, 3, (slot[16]){arg_i(10), arg_p("LITERAL_STRING"), arg_p(buf)})->p;
    line = call_n(ret, F_VAR_STRING, 4, (slot[16]){arg_i(42), arg_p("COLOR_STRING"), arg_i(0), arg_p(line)})->p;
    if (line)
        _BG_DISPLAY_TEXT(line, (g_panel.x + left * s) / 1920, (g_panel.y + middle * s) / 1080 - (float)px / unit * 0.00055f);
}

/* One line: smaller when it is long, and cut when it is longer still. */
static void line(const char *text, float left, float right, float middle, int size, const char *hex, int how)
{
    char s[96];
    int n = 0;
    while (text[n])
        n++;
    int fits = (int)((right - left) / 0.53f);
    if (n && fits / n < size)
        size = fits / n > size * 7 / 10 ? fits / n : size * 7 / 10;
    fits /= size;
    if (n > fits && fits > 3)
        put(put(s, s + (fits - 2 < 90 ? fits - 2 : 90), text), s + sizeof(s), "..."), text = s;
    words(text, left, right, middle, size, hex, how);
}

/* ---- rows ---- */

static const page stars_page;
/* the same number at every start */
static uint32_t row_key(int i, const row *r)
{
    return g_menu.at[g_menu.depth].page == &stars_page ? g_menu.star[i].key : text_key(g_menu.at[g_menu.depth].key, r->name);
}
static const char *row_name(const row *r) { return r->shown ? r->shown : r->name; }
static int row_works(const row *r) { return r->kind != ROW_HEAD && (!r->fn || has(r->fn)); }

static void (*menu_tell)(const char *what, const char *text); /* into the log; 0 = no */

static void menu_say(const char *text)
{
    if (menu_tell)
        menu_tell("menu says: ", text);
    put(g_menu.note, g_menu.note + sizeof(g_menu.note), text);
    g_menu.note_us = g_host->time_us();
}

static void menu_sound(const char *name)
{
    if (g_look.sounds)
        PLAY_SOUND_FRONTEND(name, "HUD_PLAYER_MENU", 1, 0);
}

static int page_size(const page *p, int arg) { return p->size ? p->size(arg) : p->count; }
static row page_row(const page *p, int arg, int i)
{
    row r = {0};
    if (p->fill)
        r.kind = ROW_DO, p->fill(arg, i, &r);
    else
        r = p->rows[i];
    return r;
}

static void row_value(const row *r, char *to, const char *end)
{
    *to = 0;
    if (r->kind == ROW_NUMBER)
        to = put_point(to, end, *r->value, r->point), put(to, end, r->unit ? r->unit : "");
    else if (r->kind == ROW_CHOICE)
        put(to, end, r->names[*r->value]);
}

static void row_change(const row *r, int way)
{
    const int span = r->high - r->low;
    if (r->kind == ROW_SWITCH)
        *r->value = !*r->value;
    else if (r->kind == ROW_NUMBER) /* stops at its ends */
        *r->value = *r->value + way * r->step > r->high ? r->high
                  : *r->value + way * r->step < r->low ? r->low : *r->value + way * r->step;
    else if (r->kind == ROW_CHOICE) /* goes round */
        *r->value = r->low + (*r->value - r->low + way + span + 1) % (span + 1);
    if (menu_tell) {
        char s[120];
        char *to = put(put(s, s + sizeof(s), row_name(r)), s + sizeof(s), " = ");
        if (r->kind == ROW_SWITCH)
            put(to, s + sizeof(s), *r->value ? "on" : "off");
        else
            row_value(r, to, s + sizeof(s));
        menu_tell("menu: ", s);
    }
    if (r->run)
        r->run(r->arg);
}

static void menu_keep_in_view(void)
{
    const int at = g_menu.at[g_menu.depth].row;
    int *top = &g_menu.at[g_menu.depth].top;
    if (at < *top)
        *top = at;
    if (at >= *top + MENU_ROWS)
        *top = at - MENU_ROWS + 1;
    if (*top == 1 && at < MENU_ROWS && page_row(g_menu.at[g_menu.depth].page, g_menu.at[g_menu.depth].arg, 0).kind == ROW_HEAD)
        *top = 0; /* the first heading comes back into view */
}
static void menu_move(int way)
{
    const page *p = g_menu.at[g_menu.depth].page;
    const int arg = g_menu.at[g_menu.depth].arg, n = page_size(p, arg);
    int *at = &g_menu.at[g_menu.depth].row;
    if (n < 1)
        return;
    for (int i = 0; i < n; i++) {
        *at = (*at + way + n) % n;
        if (page_row(p, arg, *at).kind != ROW_HEAD)
            break;
    }
    menu_keep_in_view();
}
static void menu_leap(int way) /* a screen at a time, not round */
{
    const page *p = g_menu.at[g_menu.depth].page;
    const int arg = g_menu.at[g_menu.depth].arg, n = page_size(p, arg);
    int *at = &g_menu.at[g_menu.depth].row, to = *at + way * (MENU_ROWS - 1);
    to = to < 0 ? 0 : to >= n ? n - 1 : to;
    while (to > 0 && to < n - 1 && page_row(p, arg, to).kind == ROW_HEAD)
        to += way;
    if (to >= 0 && page_row(p, arg, to).kind != ROW_HEAD)
        *at = to;
    menu_keep_in_view();
}

static void menu_go(const page *p, int arg, const char *title)
{
    if (g_menu.depth + 1 >= MENU_DEEP)
        return;
    const uint32_t from = g_menu.depth < 0 ? 2166136261u : g_menu.at[g_menu.depth].key;
    g_menu.depth++;
    g_menu.at[g_menu.depth].page = p, g_menu.at[g_menu.depth].arg = arg;
    g_menu.at[g_menu.depth].title = p->title ? p->title : title, g_menu.at[g_menu.depth].key = g_menu.depth ? text_key(from, title) : from;
    g_menu.at[g_menu.depth].row = -1, g_menu.at[g_menu.depth].top = 0, g_menu.bar = -1, g_menu.note[0] = 0;
    menu_move(1);
    if (menu_tell)
        menu_tell("menu page: ", g_menu.depth ? g_menu.at[g_menu.depth].title : "opened");
}

static void menu_close(void)
{
    g_menu.open = 0, g_menu.eaten |= g_menu.last;
}

static void row_press(const row *r)
{
    if (!row_works(r))
        menu_say("Not available in this version of the game");
    else if (r->to)
        menu_go(r->to, r->arg, r->name);
    else if (r->value)
        row_change(r, 1);
    else if (r->run) {
        if (menu_tell)
            menu_tell("menu: ", row_name(r));
        r->run(r->arg);
    }
}

static int menu_star_of(uint32_t key)
{
    for (int i = 0; i < g_menu.stars; i++)
        if (g_menu.star[i].key == key)
            return i;
    return -1;
}
static void menu_star(const row *r, uint32_t key)
{
    const int had = menu_star_of(key);
    if (had < 0 && r->passing) {
        menu_say("This one can't be a favourite");
        return;
    }
    if (had >= 0) {
        for (int i = had; i + 1 < g_menu.stars; i++)
            g_menu.star[i] = g_menu.star[i + 1];
        g_menu.stars--, menu_say("Taken off your favourites");
    } else if (g_menu.stars == MENU_STARS) {
        menu_say("Your favourites are full: take one off first");
        return;
    } else {
        g_menu.star[g_menu.stars].key = key, g_menu.star[g_menu.stars].row = *r;
        g_menu.star[g_menu.stars].row.extra = g_menu.star[g_menu.stars].row.shown = 0, g_menu.stars++;
        menu_say("Added to your favourites, at the top of the menu");
    }
    menu_starred();
}

static int stars_size(int arg) { return (void)arg, g_menu.walking ? 0 : g_menu.stars; }
static void stars_fill(int arg, int i, row *r) { (void)arg, *r = g_menu.star[i].row; }
static const page stars_page = {.title = "Favourites", .size = stars_size, .fill = stars_fill,
                                .empty = "Press Square on any row to put it here"};

/* Calls `f` for every row there is, with its key. */
static void menu_walk(const page *p, int arg, uint32_t key, int deep, void (*f)(const row *, uint32_t key))
{
    for (int i = 0, n = page_size(p, arg); i < n; i++) {
        const row r = page_row(p, arg, i);
        if (r.kind == ROW_HEAD || !r.name)
            continue;
        const uint32_t own = text_key(key, r.name);
        f(&r, own);
        if (r.to && deep + 1 < MENU_DEEP)
            menu_walk(r.to, r.arg, own, deep + 1, f);
    }
}

/* The buttons as they are held now. Gives the ones the game mustn't see this frame. */
static uint32_t menu_input(const page *first, uint32_t held, uint64_t now, int allowed)
{
    uint32_t press = held & ~g_menu.last;
    const uint32_t combo = PAD_R3 | PAD_RIGHT;
    g_menu.last = held;
    g_menu.eaten &= held; /* let go: the game's again */
    if (!allowed) {
        if (g_menu.open)
            menu_close();
        return g_menu.eaten;
    }
    if ((held & combo) == combo && press & combo) {
        if (g_menu.open) {
            menu_close(), menu_sound("MENU_CLOSE");
        } else {
            g_menu.open = 1, g_menu.in = 0, g_menu.depth = -1;
            menu_go(first, 0, ""), menu_sound("MENU_ENTER");
        }
        g_menu.eaten |= combo;
        return g_menu.eaten;
    }
    if (!g_menu.open) { /* the D-pad belongs to a combo that has begun */
        if (g_look.quick && held & PAD_R3 && press & (PAD_LEFT | PAD_UP | PAD_DOWN)) {
            const int i = press & PAD_LEFT ? 0 : press & PAD_UP ? 1 : 2;
            if (i < g_menu.stars && !g_menu.star[i].row.to)
                row_press(&g_menu.star[i].row), menu_sound("SELECT");
            if (i < g_menu.stars && !g_menu.note[0])
                menu_say(g_menu.star[i].row.name);
            g_menu.eaten |= PAD_R3 | (press & MENU_WAY);
        }
        return g_menu.eaten | (held & PAD_R3 ? g_look.quick ? MENU_WAY : PAD_RIGHT : 0);
    }
    if (press & MENU_WAY)
        g_menu.again_us = now + 380000, g_menu.repeats = 0;
    else if (held & MENU_WAY && now >= g_menu.again_us)
        press |= held & MENU_WAY, g_menu.again_us = now + (g_menu.repeats++ < 12 ? 90000 : 34000);
    const page *p = g_menu.at[g_menu.depth].page;
    const int arg = g_menu.at[g_menu.depth].arg, n = page_size(p, arg);
    if (g_menu.at[g_menu.depth].row >= n) /* a list that got shorter */
        g_menu.at[g_menu.depth].row = 0, menu_move(-1), menu_keep_in_view();
    const int at = g_menu.at[g_menu.depth].row;
    row r = {.kind = ROW_HEAD};
    if (at >= 0 && at < n)
        r = page_row(p, arg, at);
    if (press & (PAD_UP | PAD_DOWN))
        menu_move(press & PAD_UP ? -1 : 1), menu_sound(press & PAD_UP ? "NAV_UP" : "NAV_DOWN");
    else if (press & (PAD_L1 | PAD_R1))
        menu_leap(press & PAD_L1 ? -1 : 1), menu_sound(press & PAD_L1 ? "NAV_UP" : "NAV_DOWN");
    else if (press & (PAD_LEFT | PAD_RIGHT) && row_works(&r) && r.value)
        row_change(&r, press & PAD_LEFT ? -1 : 1), menu_sound("NAV_LEFT");
    else if (press & PAD_CROSS && r.kind != ROW_HEAD)
        menu_sound("SELECT"), row_press(&r);
    else if (press & PAD_SQUARE && r.kind != ROW_HEAD && r.name)
        menu_star(&r, row_key(at, &r)), menu_sound("SELECT");
    else if (press & PAD_CIRCLE) {
        menu_sound(g_menu.depth ? "BACK" : "MENU_CLOSE");
        if (g_menu.depth)
            g_menu.depth--, g_menu.bar = -1, g_menu.note[0] = 0;
        else
            menu_close();
    }
    return g_menu.eaten | MENU_WAY | PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_L1 | PAD_R1;
}

/* ---- the panel ---- */

static float menu_ease(float v, float to, float dt, float speed)
{
    const float step = dt * speed;
    return v + (to - v) * (step < 1 ? step : 1);
}

enum { WIDE = 580, HEADER = 136, TITLE_BAR = 62, TALL = 50, EDGE = 28, FOOT = 54 };

static void draw_header(void)
{
    const theme *t = look();
    ink(D_GENERIC, "hud_menu_5a", -8, -6, WIDE + 16, HEADER + 14, t->head);
    draw((picture){D_GENERIC, "menu_header_1a"}, 14, 8, WIDE - 28, HEADER - 16, 0, t->line);
    words("RDR2", 0, WIDE, 54, 66, PAPER_HEX, CENTRE | TITLE);
    words("TRAINER MENU", 6, WIDE, 101, 21, t->hex, CENTRE | SPACED);
    for (int side = 0; side < 2; side++) {
        draw((picture){D_GENERIC, "star"}, side ? WIDE - 142 : 114, 40, 28, 28, 0, t->line);
        box(side ? WIDE / 2 + 104 : WIDE / 2 - 160, 100, 56, 2, t->line);
    }
}

/* The controller's buttons as a DualSense has them: one light sign, no colours. */
static const colour KEY_LIGHT = {236, 236, 242, 255}, KEY_DARK = {30, 29, 33, 255}, KEY_RIM = {150, 149, 158, 255};
/* `x` and `y`: its middle. The game's picture is 23 of 32 pixels wide, half a pixel right and below. */
static void disc(float x, float y, float across, colour c)
{
    const float w = across * 32 / 23, middle = w * 16.5f / 32;
    draw((picture){D_MENU, "menu_icon_circle"}, x - middle, y - middle, w, w, 0, c);
}
static void draw_button(uint32_t button, float x, float middle, const char *what)
{
    x += 16;
    disc(x, middle, 33, KEY_RIM);
    disc(x, middle, 30, KEY_DARK);
    if (button == PAD_CROSS)
        for (int i = -6; i <= 6; i++) { /* dots: the game's cross is painted, one arm longer than the other */
            disc(x + 1.1f * (float)i, middle + 1.1f * (float)i, 2.6f, KEY_LIGHT);
            if (i)
                disc(x + 1.1f * (float)i, middle - 1.1f * (float)i, 2.6f, KEY_LIGHT);
        }
    else if (button == PAD_CIRCLE) {
        disc(x, middle, 19, KEY_LIGHT);
        disc(x, middle, 14.6f, KEY_DARK);
    } else
        for (int side = -1; side <= 1; side += 2) {
            box(x - 8, middle - 1 + 7 * (float)side, 16, 2, KEY_LIGHT);
            box(x - 1 + 7 * (float)side, middle - 6, 2, 12, KEY_LIGHT);
        }
    words(what, x + 24, x + 184, middle, 20, DIM_HEX, LEFT);
}
static void draw_shoulder(const char *name, float x, float middle)
{
    box(x, middle - 11, 32, 22, KEY_RIM);
    box(x + 1.5f, middle - 9.5f, 29, 19, KEY_DARK);
    words(name, x, x + 32, middle, 16, "ECECF2", CENTRE);
}

static void draw_row(const row *r, float y, int lit, int icons, int starred)
{
    const theme *t = look();
    const int works = row_works(r);
    const float middle = y + TALL / 2, right = WIDE - EDGE;
    const char *hex = !works ? (lit ? DIM_HEX : FAR_HEX) : PAPER_HEX;
    const colour tint = !works ? (colour){94, 86, 78, 255} : lit ? (colour){255, 255, 255, 255} : PAPER;
    if (r->kind == ROW_HEAD) {
        words(r->name, EDGE, WIDE - EDGE, middle + 5, 20, t->hex, LEFT | SPACED);
        box(EDGE, y + TALL - 5, WIDE - 2 * EDGE, 1.5f, FAINT);
        return;
    }
    float text = EDGE;
    if (icons) {
        if (r->icon.dict)
            draw(r->icon, EDGE - 6, y + 3, 44, 44, 0, tint);
        text += 54;
    }
    const int field = r->kind == ROW_NUMBER || r->kind == ROW_CHOICE;
    char value[56];
    float room = 0; /* a long value pushes its left arrow out */
    if (field) {
        row_value(r, value, value + sizeof(value));
        for (const char *c = value; *c; c++)
            room += 11;
        room = room < 142 ? 0 : room - 142;
    }
    line(row_name(r), text, field ? right - 190 - room : right - (r->extra ? 110 : r->kind == ROW_DO ? 0 : 34), middle, 25, hex, LEFT);
    if (starred)
        draw((picture){D_GENERIC, "star"}, text - (icons ? 20 : 21), y + 5, 15, 15, 0, t->line);
    if (r->kind == ROW_SWITCH) {
        draw((picture){D_GENERIC, "tick_box"}, right - 30, y + 10, 30, 30, 0, lit ? PAPER : DIM);
        if (*r->value && !draw((picture){D_GENERIC, "tick"}, right - 33, y + 3, 40, 40, 0, t->line))
            words("On", right - 60, right, middle, 22, t->hex, RIGHT);
    } else if (field) {
        const int ends = r->kind == ROW_NUMBER; /* a number's arrow goes out at its end */
        words(value, right - 184 - room, right, middle, 23, works ? t->hex : hex, CENTRE);
        if (lit && works) {
            draw((picture){D_GENERIC, "selection_arrow_left"}, right - 192 - room, y + 16, 18, 18, 0, ends && *r->value <= r->low ? FAINT : PAPER);
            draw((picture){D_GENERIC, "selection_arrow_right"}, right - 14, y + 16, 18, 18, 0, ends && *r->value >= r->high ? FAINT : PAPER);
        }
    } else {
        if (r->extra)
            words(r->extra, right - 220, right - (r->kind == ROW_PAGE ? 26 : 0), middle, 21, t->hex, RIGHT);
        if (r->kind == ROW_PAGE)
            draw((picture){D_GENERIC, "selection_arrow_right"}, right - 16, y + 15, 20, 20, 0, lit ? t->line : (colour){150, 138, 124, 200});
    }
}

/* the lit row's picture, on a sheet of its own beside the panel */
static void draw_card(const row *r, float top)
{
    const float w = 330, x = g_look.left ? WIDE + 26 : -w - 26;
    const int wide = r->card.dict != D_ITEMS;
    ink(D_MENU, "translate_bg_1a", x, top, w, 386, INK);
    draw((picture){D_GENERIC, "hud_menu_grid"}, x + 34, top + 32, w - 68, 252, 0, (colour){240, 230, 212, 14});
    draw(r->card, x + (wide ? 45 : 50), top + (wide ? 36 : 40), wide ? 240 : 230, wide ? 240 : 230, 0, (colour){255, 255, 255, 255});
    draw((picture){D_MENU, "divider_line"}, x + 36, top + 300, w - 72, 4, 0, look()->line);
    line(row_name(r), x + 20, x + w - 20, top + 340, 25, PAPER_HEX, CENTRE);
}

static void draw_note(const char *text, float top, int note)
{
    int length = 0;
    for (const char *c = text; *c; c++)
        length++;
    const int lines = 1 + (length > 52) + (length > 104);
    ink(D_GENERIC, "help_text_1a", -6, top, WIDE + 12, 34 + 28 * (float)lines, note ? look()->head : INK);
    words(text, EDGE, WIDE - EDGE, top + 31, 21, note ? PAPER_HEX : "C9BCA8", LEFT);
}

static void menu_draw(float dt, uint64_t now)
{
    const float s = (float)g_look.size / 100;
    if (g_menu.note[0] && now - g_menu.note_us > 3500000)
        g_menu.note[0] = 0;
    g_panel.size = s, g_panel.y = 46;
    g_panel.x = g_look.left ? 54 : 1920 - 54 - WIDE * s;
    if (!g_menu.open) {
        if (g_menu.note[0]) /* what a quick button did */
            draw_note(g_menu.note, 0, 1);
        return;
    }
    g_menu.in = menu_ease(g_menu.in, 1, dt, 13);
    g_panel.x += (1 - g_menu.in) * (g_look.left ? -110 : 110);
    const theme *t = look();
    const page *p = g_menu.at[g_menu.depth].page;
    const int arg = g_menu.at[g_menu.depth].arg, n = page_size(p, arg), at = g_menu.at[g_menu.depth].row, first = g_menu.at[g_menu.depth].top;
    const int shown = n - first < MENU_ROWS ? n - first : MENU_ROWS;
    const float list = HEADER + TITLE_BAR, high = (float)((shown > 1 ? shown : 1) * TALL);
    row rows[MENU_ROWS];
    int icons = 0;
    for (int i = 0; i < shown; i++)
        rows[i] = page_row(p, arg, first + i), icons |= rows[i].icon.dict;

    ink(D_GENERIC, "inkroller_1a", -14, HEADER - 14, WIDE + 28, TITLE_BAR + high + FOOT + 36, INK);
    draw_header();
    words(g_menu.at[g_menu.depth].title, EDGE, WIDE - 130, HEADER + 34, 33, PAPER_HEX, LEFT | TITLE);
    if (n) {
        int heads = 0, above = 0; /* the headings don't count */
        for (int i = 0; p->rows && i < n; i++)
            if (p->rows[i].kind == ROW_HEAD)
                heads++, above += i < at;
        char c[32], *to = put_int(c, c + sizeof(c), at + 1 - above);
        put_int(put(to, c + sizeof(c), " / "), c + sizeof(c), n - heads);
        int length = 0;
        while (g_menu.at[g_menu.depth].title[length])
            length++;
        if (n > MENU_ROWS && length < 25) { /* L1 and R1 turn the pages of a long list */
            draw_shoulder("L1", WIDE - 194, HEADER + 34), draw_shoulder("R1", WIDE - EDGE - 30, HEADER + 34);
            words(c, WIDE - 160, WIDE - 60, HEADER + 35, 21, DIM_HEX, CENTRE);
        } else
            words(c, WIDE - 200, WIDE - EDGE, HEADER + 35, 21, DIM_HEX, RIGHT);
    }
    draw((picture){D_GENERIC, "list_item_h_line_wide"}, EDGE - 8, list - 4, WIDE - 2 * EDGE + 16, 3, 0, t->line);

    if (!n)
        words(p->empty ? p->empty : "Nothing here yet", EDGE, WIDE - EDGE, list + TALL / 2, 24, DIM_HEX, LEFT);
    else {
        const float want = list + (float)((at - first) * TALL);
        g_menu.bar = g_menu.bar < 0 ? want : menu_ease(g_menu.bar, want, dt, 24);
        ink(D_GENERIC, "selection_box_bg_1c", 8, g_menu.bar + 1, WIDE - 16, TALL - 2, t->bar);
        draw((picture){D_GENERIC, "title_divider"}, 9, g_menu.bar + 4, 10, TALL - 8, 0, t->line);
    }
    for (int i = 0; i < shown; i++)
        draw_row(&rows[i], list + (float)(i * TALL), first + i == at, icons,
                 rows[i].name && rows[i].kind != ROW_HEAD && menu_star_of(row_key(first + i, &rows[i])) >= 0);
    if (n > MENU_ROWS) {
        const float part = high * MENU_ROWS / (float)n, bar = part < 28 ? 28 : part;
        box(WIDE - 9, list + 4, 3, high - 8, FAINT);
        box(WIDE - 10, list + 4 + (high - 8 - bar) * (float)first / (float)(n - MENU_ROWS), 5, bar, t->line);
    }

    const float foot = list + high + 31;
    box(EDGE - 8, list + high + 5, WIDE - 2 * EDGE + 16, 1.5f, FAINT);
    draw_button(PAD_CROSS, EDGE - 6, foot, "Select");
    draw_button(PAD_CIRCLE, 128, foot, "Back");
    draw_button(PAD_SQUARE, 220, foot, "Favourite");
    if (has(F_GET_CLOCK_HOURS)) {
        char c[16], *to = c;
        const int hour = GET_CLOCK_HOURS(), minute = GET_CLOCK_MINUTES();
        to = put_int(to, c + sizeof(c), hour), to = put(to, c + sizeof(c), minute < 10 ? ":0" : ":"), put_int(to, c + sizeof(c), minute);
        words(c, WIDE - 160, WIDE - EDGE, foot, 21, t->hex, RIGHT);
    }

    const char *help = g_menu.note[0] ? g_menu.note : at >= first && at < first + shown ? rows[at - first].help : 0;
    if (help)
        draw_note(help, foot + 40, g_menu.note[0] != 0);
    if (at >= first && at < first + shown && rows[at - first].card.dict)
        draw_card(&rows[at - first], HEADER - 6);
}

#endif
