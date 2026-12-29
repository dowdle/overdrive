/* main.c - JagJongg: Four Winds, mahjong for four on the Atari Jaguar. Tiles after KMahjongg of the KDE project (GPL-2.0-or-later),
 * so this game is GPL-2.0-or-later too. The rules and the computer players are in rules.c, the tutorial in lessons.c; Tom draws.
 * Everything that waits calls idle(): it follows the mouse, and once per field tick() reads the pads and moves the pointer. */
#include <stdint.h>
#include "gfx.h"
#include "rules.h"
#include "lessons.h"
#include "mouse.h"
#include "ground.h"
#include "sounds.h"
#include "../overdrive/collection.h"
#include "../overdrive/save.h"

extern const uint8_t tiles_pix[], lens_pix[], small_pix[], logo_pix[], winds_pix[], pointer_pix[];
extern const uint32_t snd_tick[], snd_clack[], snd_rattle[], snd_pluck[];
int  mark_place(void);                /* reset.s: returns 0; go_back() makes it return 1 */
void go_back(void);

#define WHITE  0xFFFFu
#define YELLOW 0xF83Fu
#define GREY   0xB5ADu
#define LIGHT  0xD6B4u
#define CYAN   0x47FFu
#define GREEN  0x4A3Fu
#define PINK   0xFD30u
#define PANEL  0x0086u
#define CHOSEN 0x0B14u

int mode;                             /* for the tests: 0 title, 1 lesson, 2 table: my turn, 3 a question, 4 others, 5 result, 6 options */
int thinking;                         /* the most fields a computer player needed */
static struct table t;
static int back = 1;
static uint32_t held, pending, rng;
static int buttons_held, ticked, px = 160, py = 120, moved, clicked, pointer_on, repeat;

/* the settings */
enum { COACH, CLAIMS, CLOSE, OPEN, SKILL, SPEED, MUSIC, GROUND_, SETTINGS };
static const uint8_t most[SETTINGS] = { 2, 2, 2, 2, 3, 3, 2, 4 };      /* values of each */
static uint8_t set[SETTINGS] = { 1, 1, 1, 0, 0, 1, 1, 0 };

/* what stays when the power is off */
#define SAVE_FILE "/4WINDS.SAV"
#define SAVE_ID 0x3401u               /* another number when the meaning changes */
struct save { uint8_t set[16], done[32]; uint32_t lesson, played, won, spare[4]; };
static uint8_t done[LESSONS];
static int lesson;
static uint32_t played, won;          /* whole hands, without the one of the last lesson */
static void remember(void)            /* written only when something is new */
{
    struct save s = { 0 };
    int i;
    for (i = 0; i < SETTINGS; i++)
        s.set[i] = set[i];
    for (i = 0; i < LESSONS; i++)
        s.done[i] = done[i];
    s.lesson = (uint32_t)lesson;
    s.played = played;
    s.won = won;
    save_store(SAVE_FILE, SAVE_ID, &s, sizeof s);
}
static void recall(void)
{
    struct save s;
    int i;
    save_begin(!in_collection());
    if (!save_load(SAVE_FILE, SAVE_ID, &s, sizeof s))
        return;
    for (i = 0; i < SETTINGS; i++)
        if (s.set[i] < most[i])
            set[i] = s.set[i];
    for (i = 0; i < LESSONS; i++)
        done[i] = s.done[i] != 0;
    if (s.lesson < LESSONS)
        lesson = (int)s.lesson;
    played = s.played;
    won = s.won;
}

static void sfx(int voice, const uint32_t *s, uint32_t len, uint32_t step, uint32_t vol) { jc_gpu_call(JC_GPU_sfx, 4u + (uint32_t)voice, (uint32_t)s, len, step, vol); }
static void s_tick(void) { sfx(0, snd_tick, LEN_TICK, 0x10000u, 70); }
static void s_clack(void) { sfx(1, snd_clack, LEN_CLACK, 0xF800u + (rng & 0xFFF), 190); }
static void s_good(void) { sfx(2, snd_pluck, LEN_PLUCK, 0x10223u, 120); sfx(3, snd_pluck, LEN_PLUCK, 0x182C4u, 120); }
static void s_bad(void) { sfx(2, snd_pluck, LEN_PLUCK, 0x8112u, 120); }
static void music(void) { jc_gpu_call(JC_GPU_music, set[MUSIC] ? JC_DRAM_song : 0u, 60u); }

/* ---- pads, mouse, waiting ---- */
#define DIRS (JC_PAD_UP | JC_PAD_DOWN | JC_PAD_LEFT | JC_PAD_RIGHT)
static int reset_wanted, at_title;
static int clamp(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }
static void tick(void)
{
    static uint32_t last;
    uint32_t now, hit, f = jc_fields();
    int dx, dy, b;
    if (f == last)
        return;
    last = f;
    mouse_field();
    now = (not_a_pad(0) ? 0 : jc_pad(0)) | (not_a_pad(1) ? 0 : pad2());
    hit = now & ~held;
    if (now & DIRS && now == held) {  /* a held D-pad goes on by itself */
        if (++repeat >= 20) {
            hit |= now & DIRS;
            repeat = 14;
        }
    } else
        repeat = 0;
    held = now;
    if ((now & (JC_PAD_STAR | JC_PAD_HASH)) == (JC_PAD_STAR | JC_PAD_HASH))
        reset_wanted = 1;
    jc_eep_serve();                   /* a word for the save chip */
    if (collection_tick(COLLECTION_HELD(jc_pad(0)) | COLLECTION_HELD(pad2()), at_title) && !at_title)
        reset_wanted = 1;   /* the press leads to the title, there everything is saved */
    if (hit & JC_PAD_6) {
        set[MUSIC] ^= 1;
        music();
    }
    b = mouse_read(&dx, &dy);
    if (dx || dy) {
        px = clamp(px + dx * 2, 319);
        py = clamp(py + dy * 2, 237);
        moved = pointer_on = 1;
    }
    if (b & ~buttons_held & 1)
        clicked = pointer_on = 1;
    if (b & ~buttons_held & 2)
        hit |= JC_PAD_A;
    buttons_held = b;
    if (hit & DIRS && pointer_on) {
        pointer_on = 0;
        jc_gpu_call(JC_GPU_hide, 1u);
    }
    if (pointer_on)
        jc_gpu_call(JC_GPU_spr, 1u, (uint32_t)pointer_pix, 20u, 26u, (uint32_t)px, (uint32_t)py);
    pending |= hit;
    rng = rng * 5 + now + (uint32_t)(dx * 31 + dy) + 1;
    ticked = 1;
}
static void idle(void) { mouse_poll(); tick(); }
static void reset_check(void) { if (reset_wanted && !at_title) go_back(); }
static uint32_t keys(void)            /* waits for the next field; what was pressed since the last time */
{
    uint32_t k;
    ticked = 0;
    while (!ticked)
        idle();
    reset_check();
    k = pending;
    pending = 0;
    return k;
}
static void forget(void) { pending = 0; clicked = moved = 0; }
static int under(int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }

/* ---- drawing: always the whole picture into the hidden buffer ---- */
static uint32_t room[24];          /* words for Tom must begin at a multiple of 4 */
static uint32_t list_room[162];
#define ALIGN4(p) ((uint32_t *)(((uint32_t)(p) + 3) & ~3u))
#define list ALIGN4(list_room)
static uint32_t buffer(void) { return JC_DRAM_scr + (uint32_t)back * 153600u; }
static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void print(const char *s, int x, int y, uint32_t colour)        /* x < 0: in the middle */
{
    char *to = (char *)ALIGN4(room);
    int i;
    if (!s || !*s)
        return;
    for (i = 0; s[i] && i < 60; i++)
        to[i] = s[i];
    to[i] = 0;
    if (x < 0)
        x = 160 - i * 3;
    jc_gpu_call(JC_GPU_print, buffer(), (uint32_t)to, (uint32_t)x + 1, (uint32_t)y + 1, colour);
}
static void box(int x, int y, int w, int h, uint32_t c) { plain_box(buffer(), x & ~1, y, (w + 3) & ~3, h, c); }
static void show(void)
{
    JC_CTL[0] = (uint32_t)back;
    while (JC_CTL[2] != (uint32_t)back)
        idle();
    back ^= 1;
    reset_check();
}
void make_scene(int hour);           /* scene.c */
static int painted = 99, hour = -1;    /* hour: the landscape of the lessons instead, -1: not */
static void background(void)
{
    static const uint8_t kind[4] = { FELT, TWILIGHT, EMBER, NIGHT };
    uint32_t i, to = buffer();
    if (hour >= 0) {
        if (painted != 100 + hour)
            make_scene(hour);
        painted = 100 + hour;
    } else {
        if (painted != set[GROUND_])
            make_ground(kind[set[GROUND_]]);
        painted = set[GROUND_];
    }
    for (i = 0; i < 153600; i += 25600) {
        jc_gpu_call(JC_GPU_copy, to + i, GROUND + i, 6400u);
        idle();
    }
}
static int tiles_n, small_n;
static uint32_t small_room[162];
#define smalls ALIGN4(small_room)
enum { NORMAL, PICKED, ADVISED };
static void tile(int face, int how, int x, int y) { list[tiles_n++] = (uint32_t)(how * 42 + face) << 20 | (uint32_t)x << 10 | (uint32_t)y; }
enum { THROWN, LAID, JUST };
#define BACK 34
static void small(int face, int how, int x, int y) { smalls[small_n++] = (uint32_t)(how * 35 + face) << 20 | (uint32_t)x << 10 | (uint32_t)y; }
static void flush(void)
{
    int i;
    for (i = 0; i < tiles_n; i += 8) {
        jc_gpu_call(JC_GPU_draw_tiles, buffer(), (uint32_t)(list + i), (uint32_t)(tiles_n - i < 8 ? tiles_n - i : 8), (uint32_t)tiles_pix);
        idle();
    }
    for (i = 0; i < small_n; i += 16) {
        jc_gpu_call(JC_GPU_draw_small, buffer(), (uint32_t)(smalls + i), (uint32_t)(small_n - i < 16 ? small_n - i : 16), (uint32_t)small_pix);
        idle();
    }
    tiles_n = small_n = 0;
}
static void picture(const uint8_t *p, int w, int h, int x, int y) { jc_gpu_call(JC_GPU_pic, buffer(), (uint32_t)p, (uint32_t)w, (uint32_t)h, (uint32_t)x, (uint32_t)y); }
static void lens(int face, int x, int y) { picture(lens_pix + face * 4160, 40, 52, x, y); }

/* ---- text ---- */
static char *put(char *to, const char *s) { while (*s) *to++ = *s++; *to = 0; return to; }
static char *put_n(char *to, int n)
{
    if (n > 99) *to++ = (char)('0' + n / 100);
    if (n > 9) *to++ = (char)('0' + n / 10 % 10);
    *to++ = (char)('0' + n % 10);
    *to = 0;
    return to;
}
static char *put_tile(char *to, int f)
{
    static const char *const suit[3] = { " of characters", " of bamboos", " of dots" };
    static const char *const other[7] = { "north wind", "south wind", "east wind", "west wind", "white dragon", "green dragon", "red dragon" };
    if (f >= 27)
        return put(to, other[f - 27]);
    to = put_n(to, RANK(f) + 1);
    return put(to, suit[SUIT(f)]);
}
static const char *const name[4] = { "You", "Lin", "Mei", "Jun" };             /* seats: right, across, left */
static const char *const wind[4] = { "East", "South", "West", "North" };

/* ---- buttons: a row of answers ---- */
static struct { char label[24]; int x, w; } button[7];
static int buttons, chosen;
#define BUTTON_Y 183
static void add_button(const char *s)
{
    int i;
    for (i = 0; s[i] && i < 23; i++)
        button[buttons].label[i] = s[i];
    button[buttons].label[i] = 0;
    button[buttons].w = i * 6 + 12;
    buttons++;
}
static void draw_buttons(int y)
{
    int i, x = 0;
    for (i = 0; i < buttons; i++)
        x += button[i].w + 6;
    x = (320 - x + 6) / 2;
    for (i = 0; i < buttons; i++) {
        button[i].x = x;
        box(x, y, button[i].w, 13, i == chosen ? YELLOW : 0x4A92u);
        box(x + 2, y + 1, button[i].w - 4, 11, i == chosen ? CHOSEN : PANEL);
        print(button[i].label, x + 6, y + 2, i == chosen ? YELLOW : WHITE);
        x += button[i].w + 6;
    }
}
static void (*scene)(void);
static void refresh(void) { background(); scene(); show(); }
static int ask(int first, int cancel, int y)                           /* the button chosen; A = cancel */
{
    int i;
    chosen = first;
    refresh();
    forget();
    for (;;) {
        uint32_t k = keys();
        int was = chosen, hit = 0;
        if (k & JC_PAD_LEFT && chosen) chosen--;
        if (k & JC_PAD_RIGHT && chosen < buttons - 1) chosen++;
        if (moved || clicked)
            for (i = 0; i < buttons; i++)
                if (under(button[i].x, y - 2, button[i].w, 17)) {
                    chosen = i;
                    hit = clicked;
                }
        moved = clicked = 0;
        if (chosen != was) {
            s_tick();
            refresh();
        }
        if (k & JC_PAD_A) { buttons = 0; return cancel; }
        if (k & JC_PAD_B || hit) { i = chosen; buttons = 0; return i; }
    }
}

/* ---- the table ---- */
static uint8_t hand[14];              /* my tiles from left to right, the drawn one last */
static int hand_x[14], hand_n, cur, hand_apart;
static int advised = NONE;            /* the tile the coach would throw, NONE: not shown */
static int guided;                    /* the hand of the last lesson: all help is on */
static char msg[5][56];
static uint32_t msg_colour[5];
static int big = NONE;                /* the tile shown large */
static int last_thrown;               /* seat that has just thrown a tile, NONE */
static uint8_t wait_for[KINDS];
static int waiting;                   /* I am ready: show the tiles in wait_for */
static int help_on(int what) { return guided ? what != OPEN : set[what]; }

static void say(int row, const char *s, uint32_t colour)
{
    put(msg[row], s);
    msg_colour[row] = colour;
}
static void hush(void) { int i; for (i = 0; i < 5; i++) msg[i][0] = 0; waiting = 0; }

static void sort_hand(void)
{
    const struct player *p = &t.p[0];
    int i, k, x, d = t.turn == 0 && t.phase == TO_THROW ? t.drawn : NONE, first = d != NONE;
    hand_n = 0;
    for (i = 0; i < KINDS; i++)
        for (k = p->count[i]; k > 0; k--)
            if (i == d && first)
                first = 0;
            else
                hand[hand_n++] = (uint8_t)i;
    hand_apart = d != NONE;
    if (d != NONE)
        hand[hand_n++] = (uint8_t)d;
    x = (320 - hand_n * 18 - p->melds * 60 - 8) / 2;
    for (i = 0; i < hand_n; i++) {
        hand_x[i] = x + (hand_apart && i == hand_n - 1 ? 8 : 0);
        x += 18;
    }
    if (cur >= hand_n)
        cur = hand_n - 1;
}

static void draw_meld(const struct meld *m, int x, int y)
{
    int k;
    for (k = 0; k < 3; k++)
        tile(m->what == CHOW ? m->face + k : m->face, NORMAL, x + k * 18, y);
    if (m->what >= KONG)
        tile(m->face, NORMAL, x + 18, y - 5);     /* the fourth lies on top */
}

static void draw_other(int seat, int x)
{
    const struct player *p = &t.p[seat];
    char s[24], *e;
    int i, k, n = 0, now = t.turn == seat && t.phase != OVER;
    int open = help_on(OPEN) || t.phase == OVER;
    e = put(s, name[seat]);
    e = put(e, "  ");
    put(e, wind[seat_wind(&t, seat)]);
    print(s, x, 22, now ? YELLOW : WHITE);
#define PLACE x + (n & 7) * 12, 32 + (n >> 3) * 15
    for (i = 0; i < p->melds; i++)
        for (k = 0; k < (p->meld[i].what >= KONG ? 4 : 3) && n < 16; k++, n++)
            small(p->meld[i].what == CHOW ? p->meld[i].face + k : p->meld[i].face, LAID, PLACE);
    for (i = 0; i < KINDS; i++)
        for (k = p->count[i]; k > 0 && n < 16; k--, n++)
            small(open ? i : BACK, THROWN, PLACE);
    k = p->thrown > 24 ? p->thrown - 24 : 0;
    for (n = 0; k < p->thrown; k++, n++)
        small(p->river[k], last_thrown == seat && k == p->thrown - 1 ? JUST : THROWN, x + (n & 7) * 12, 65 + (n >> 3) * 15);
}

static void draw_table(void)
{
    const struct player *p = &t.p[0];
    char s[40], *e;
    int i, k, n, y;
    e = put(s, wind[t.round]);
    e = put(e, " round   hand ");
    put_n(e, t.hands + 1);
    print(s, 8, 11, WHITE);
    e = put(s, "wall: ");
    put_n(e, left(&t));
    print(s, 262, 11, left(&t) < 16 ? PINK : WHITE);
    draw_other(3, 8);
    draw_other(2, 112);
    draw_other(1, 216);
    print("You", 8, 114, t.turn == 0 ? YELLOW : WHITE);
    print(wind[seat_wind(&t, 0)], 8, 123, t.turn == 0 ? YELLOW : WHITE);
    k = p->thrown > 22 ? p->thrown - 22 : 0;
    for (n = 0; k < p->thrown; k++, n++)
        small(p->river[k], last_thrown == 0 && k == p->thrown - 1 ? JUST : THROWN, 44 + n * 12, 115);
    box(4, 133, 312, 66, PANEL);
    if (big != NONE)
        lens(big, 10, 139);
    for (i = 0; i < 5; i++)
        print(msg[i], big != NONE ? 58 : 12, 136 + i * 10, msg_colour[i]);
    if (waiting)
        for (i = n = 0; i < KINDS; i++)
            if (wait_for[i] && n < 13)
                small(i, THROWN, 154 + n++ * 12, 173);
    sort_hand();
    for (i = 0; i < hand_n; i++) {
        int mine = t.turn == 0 && t.phase == TO_THROW && !buttons;
        y = mine && i == cur ? 201 : 208;
        tile(hand[i], mine && i == cur ? PICKED : hand[i] == advised && mine ? ADVISED : NORMAL, hand_x[i], y);
    }
    k = hand_n ? hand_x[hand_n - 1] + 30 : 40;
    for (i = 0; i < p->melds; i++)
        draw_meld(&p->meld[i], k + i * 60, 208);
    flush();
    if (buttons)
        draw_buttons(BUTTON_Y);
}

static void pause_(int fields)        /* B or a click goes on at once */
{
    forget();
    while (fields-- > 0) {
        uint32_t k = keys();
        if (k & (JC_PAD_B | JC_PAD_A) || clicked)
            break;
    }
    forget();
}
static int slow(void) { static const uint8_t f[3] = { 110, 60, 25 }; return f[set[SPEED]]; }

static void how_close(int d, int row) /* 13 tiles, or what 14 will be after the best throw */
{
    char *e;
    if (!help_on(CLOSE))
        return;
    if (d <= 0) {
        uint8_t see[KINDS], c[KINDS];
        int i, melds = t.p[0].melds;
        for (i = 0; i < KINDS; i++)
            c[i] = t.p[0].count[i];
        if (t.phase == TO_THROW && t.turn == 0) {
            say(row, "You will be READY: one tile to win!", GREEN);
            return;
        }
        unseen(&t, 0, see);
        i = helpful(c, melds, see, wait_for);
        e = put(msg[row], "READY! ");
        e = put_n(e, i);
        put(e, " left of:");
        msg_colour[row] = GREEN;
        waiting = 1;
        return;
    }
    e = put(msg[row], "You need ");
    e = put_n(e, d);
    put(e, d == 1 ? " more tile to be ready." : " more tiles to be ready.");
    msg_colour[row] = GREY;
}

static void explain(const struct advice *a, int row, const char *who)          /* two rows: what and why */
{
    char *e = put(msg[row], who);
    e = put_tile(e, a->face);
    put(e, ".");
    msg_colour[row] = CYAN;
    e = msg[row + 1];
    *e = 0;
    switch (a->why) {
    case WHY_READY:
        e = put(e, "Then you are ready; ");
        e = put_n(e, a->tiles);
        put(e, a->tiles == 1 ? " tile wins." : " tiles win.");
        break;
    case WHY_HONOUR: put(e, "A single one: no chows, only a pung."); break;
    case WHY_GONE: put(e, "Most of the others are already gone."); break;
    case WHY_ALONE: put(e, "It has no neighbors in the hand."); break;
    case WHY_EDGE: put(e, "1 and 9 are harder to use."); break;
    default:
        e = put(e, "Without it ");
        e = put_n(e, a->tiles);
        put(e, " tiles still help you.");
    }
    msg_colour[row + 1] = CYAN;
}

static void options(void);
static void my_turn(void)
{
    struct advice a;
    int i, f, shown = 0, refused[2] = { NONE, NONE };
    mode = 2;
    advised = NONE;
    last_thrown = NONE;
    big = t.drawn;
    hush();
    cur = 13;
    sort_hand();
    cur = hand_n - 1;
    if (can_win(&t)) {
        say(0, "MAHJONG! Your hand is complete.", GREEN);
        add_button("Mahjong!");
        add_button("Play on");
        mode = 3;
        if (ask(0, 0, BUTTON_Y) == 0) {
            do_win(&t);
            return;
        }
        mode = 2;
        hush();
    }
    for (f = 0; f < KINDS; f++)
        if (can_kong(&t, f) && f != refused[0] && f != refused[1]) {
            char *e = put(msg[0], "You have all four: ");
            put_tile(e, f);
            msg_colour[0] = WHITE;
            say(1, "A kong is one set and gives you a new tile.", GREY);
            add_button("Kong");
            add_button("No");
            mode = 3;
            i = ask(computer_kong(&t) == f ? 0 : 1, 1, BUTTON_Y);
            mode = 2;
            hush();
            if (i == 0) {
                s_clack();
                do_kong(&t, f);
                return;
            }
        }
    if (t.drawn != NONE) {
        char *e = put(msg[0], "You draw the ");
        put(put_tile(e, t.drawn), ".");
        msg_colour[0] = WHITE;
    } else
        say(0, "Your set lies on the table.", WHITE);
    say(1, "Throw a tile: left, right, then B.", GREY);
    refresh();
    advise(&t, 0, 1, &a);
    how_close(a.away, 4);
    shown = help_on(COACH);
    for (;;) {
        uint32_t k;
        int was, hit = 0;
        if (shown) {
            advised = a.face;
            explain(&a, 2, "Coach: throw the ");
        } else {
            advised = NONE;
            say(2, "C: ask the coach", GREY);
            msg[3][0] = 0;
        }
        refresh();
        forget();
        for (;;) {
            k = keys();
            was = cur;
            if (k & JC_PAD_LEFT && cur) cur--;
            if (k & JC_PAD_RIGHT && cur < hand_n - 1) cur++;
            if (moved || clicked)
                for (i = 0; i < hand_n; i++)
                    if (under(hand_x[i], 198, 18, 40)) {
                        cur = i;
                        hit = clicked;
                    }
            moved = clicked = 0;
            if (k & JC_PAD_B || hit) {
                advised = NONE;
                s_clack();
                throw_tile(&t, hand[cur]);
                last_thrown = 0;
                return;
            }
            if (k & JC_PAD_C) {
                shown ^= 1;
                break;
            }
            if (k & (JC_PAD_OPTION | JC_PAD_PAUSE)) {
                options();
                mode = 2;
                scene = draw_table;
                shown = help_on(COACH);
                msg[4][0] = 0;
                how_close(a.away, 4);
                break;
            }
            if (cur != was) {
                s_tick();
                refresh();
            }
        }
    }
}

static void computer_turn(void)
{
    struct advice a;
    uint32_t start = jc_fields();
    int f, s = t.turn;
    char *e;
    mode = 4;
    if (can_win(&t)) {
        do_win(&t);
        return;
    }
    f = computer_kong(&t);
    if (f != NONE) {
        do_kong(&t, f);
        hush();
        e = put(msg[0], name[s]);
        e = put(e, " makes a kong: ");
        put_tile(e, f);
        msg_colour[0] = YELLOW;
        big = f;
        s_clack();
        refresh();
        pause_(slow() * 2);
        return;
    }
    advise(&t, s, set[SKILL], &a);
    if ((int)(jc_fields() - start) > thinking)
        thinking = (int)(jc_fields() - start);
    while ((int)(jc_fields() - start) < slow() / 2)
        idle();
    throw_tile(&t, a.face);
    s_clack();
    last_thrown = s;
    big = a.face;
    hush();
    e = put(msg[0], name[s]);
    e = put(e, " throws the ");
    put(put_tile(e, a.face), ".");
    msg_colour[0] = WHITE;
    if (help_on(OPEN)) {
        static const char *const why[8] = { "", "is ready to win now", "a single wind or dragon", "the others like it are gone", "it had no neighbors",
            "1 and 9 are harder to use", "it is safe", "the rest fits better" };
        e = put(msg[1], "Why: ");
        put(e, why[a.why]);
        msg_colour[1] = CYAN;
    }
}

static const char *set_name(int bit) { return bit == C_WIN ? "Mahjong!" : bit == C_KONG ? "Kong" : bit == C_PUNG ? "Pung" : "Chow"; }
static int my_claim(int can)          /* what I want of the tile on offer */
{
    struct claim_advice a;
    int bit[7], n = 0, b, first, r = t.thrown < 27 ? RANK(t.thrown) + 1 : 0;
    char s[24], *e;
    advise_claim(&t, 0, can, 1, &a);
    say(1, can & C_WIN ? "With it your hand is complete!" : "You may take it.", GREEN);
    if (help_on(CLAIMS) && !(can & C_WIN)) {
        if (a.take) {
            e = put(msg[2], "Coach: ");
            e = put(e, a.take == C_KONG ? "make a kong" : a.take == C_PUNG ? "take it for the pung" : "take it for the chow");
            put(e, ".");
            say(3, a.then == 0 ? "Then you are ready to win!" : a.then < a.now ? "It brings you a step closer." : "It costs nothing and gives you a tile.", CYAN);
        } else {
            put(msg[2], "Coach: let it go.");
            say(3, "It would not bring you closer.", CYAN);
        }
        msg_colour[2] = CYAN;
    }
    for (b = C_WIN; b; b >>= 1)
        if (can & b) {
            bit[n++] = b;
            e = put(s, set_name(b));
            if (b & C_CHOW) {
                int low = b == C_CHOW1 ? r : b == C_CHOW2 ? r - 1 : r - 2;
                *e++ = ' ';
                e = put_n(e, low);
                *e++ = '-';
                e = put_n(e, low + 1);
                *e++ = '-';
                e = put_n(e, low + 2);
            }
            add_button(s);
        }
    bit[n] = 0;
    add_button("No");
    first = n;
    for (b = 0; b < n; b++)
        if (bit[b] == C_WIN || (help_on(CLAIMS) && bit[b] == a.take))
            first = b;
    mode = 3;
    b = ask(first, n, BUTTON_Y);
    mode = 4;
    return bit[b];
}

static void claim_turn(void)
{
    struct claim_advice a;
    int want[4] = { 0, 0, 0, 0 }, s, can, before = t.turn, melds = 0, asked = 0, face = t.thrown;
    for (s = 1; s < 4; s++)
        if ((can = claims(&t, s)) != 0) {
            advise_claim(&t, s, can, set[SKILL], &a);
            want[s] = a.take;
        }
    for (s = 0; s < 4; s++)
        melds += t.p[s].melds;
    if (before != 0) {
        can = claims(&t, 0);
        if (!can) {
            how_close(away(t.p[0].count, t.p[0].melds), 4);
            refresh();
            pause_(slow());
        } else {
            want[0] = my_claim(can);
            asked = 1;
        }
    }
    settle(&t, want);
    for (s = 0; s < 4; s++)
        melds -= t.p[s].melds;
    if (t.phase == OVER || !melds)
        return;
    last_thrown = NONE;
    s_clack();
    hush();
    {
        const struct meld *m = &t.p[t.turn].meld[t.p[t.turn].melds - 1];
        char *e = put(msg[0], name[t.turn]);
        e = put(e, t.turn ? " takes the " : " take the ");
        e = put_tile(e, face);
        put(e, m->what == CHOW ? ": chow" : m->what == PUNG ? ": pung" : ": kong");
        msg_colour[0] = YELLOW;
        if (asked && want[0] && t.turn)
            say(1, "Another player was before you.", GREY);
        if (t.turn) {
            refresh();
            pause_(slow() * 3 / 2);
        }
    }
}

/* ---- the end of a hand ---- */
static void draw_result(void)
{
    static const char *const label[4] = { "chow", "pung", "kong", "pair" };
    uint8_t sets[8];
    char s[56], *e;
    int i, k, n, x, y = 66, w = t.winner;
    if (w == NONE) {
        print("The wall is empty.", -1, 60, YELLOW);
        print("Nobody has won this hand.", -1, 76, WHITE);
    } else {
        const struct player *p = &t.p[w];
        e = put(s, w ? name[w] : "You");
        put(e, w ? " wins: MAHJONG!" : " win: MAHJONG!");
        print(s, -1, 28, YELLOW);
        e = put(s, "with the ");
        e = put_tile(e, t.win_tile);
        if (t.win_from == w)
            put(e, w ? " from the wall" : ", drawn from the wall");
        else {
            e = put(e, " from ");
            put(e, t.win_from ? name[t.win_from] : "you");
        }
        print(s, -1, 42, WHITE);
        n = sets_of(p->count, sets);
        if (!n) {                     /* thirteen orphans */
            for (i = 0, x = 34; i < KINDS; i++)
                for (k = p->count[i]; k > 0; k--, x += 18)
                    tile(i, i == t.win_tile && k == 1 ? PICKED : NORMAL, x, y);
            print("Thirteen orphans!", -1, y + 32, CYAN);
        } else {
            int lit = 0;
            x = 16;
            for (i = 0; i < p->melds; i++, x += 62) {
                draw_meld(&p->meld[i], x, y);
                print(label[p->meld[i].what > KONG ? KONG : p->meld[i].what], x + 15, y + 32, GREY);
            }
            for (i = 0; i < n; i++, x += 62) {
                int what = sets[i] >> 6, f = sets[i] & 63;
                for (k = 0; k < (what == 3 ? 2 : 3); k++) {
                    int g = what == CHOW ? f + k : f;
                    tile(g, g == t.win_tile && !lit ? PICKED : NORMAL, x + k * 18, y);
                    lit |= g == t.win_tile;
                }
                print(label[what], x + (what == 3 ? 6 : 15), y + 32, CYAN);
            }
        }
        flush();
    }
    if (!guided) {
        print("Hands won", -1, 122, GREY);
        for (i = 0; i < 4; i++) {
            e = put(s, name[i]);
            *e++ = ' ';
            put_n(e, t.wins[i]);
            print(s, 52 + i * 60, 136, i == w ? YELLOW : WHITE);
        }
    } else if (w == 0)
        print("Well done! You can play mahjong now.", -1, 130, CYAN);
    else
        print("Next time! Each hand teaches you something.", -1, 130, CYAN);
    draw_buttons(BUTTON_Y);
}

static int play_hand(void)            /* 1: go on, 0: to the menu */
{
    deal(&t);
    sfx(1, snd_rattle, LEN_RATTLE, 0x10223u, 170);
    scene = draw_table;
    buttons = 0;
    advised = big = last_thrown = NONE;
    hush();
    cur = 0;
    say(0, "The tiles are dealt.", WHITE);
    {
        char *e = put(msg[1], name[t.dealer]);
        put(e, t.dealer ? " is East and begins." : " are East: you begin!");
        msg_colour[1] = YELLOW;
    }
    refresh();
    pause_(90);
    while (t.phase != OVER) {
        if (t.phase == TO_DRAW)
            draw(&t);
        else if (t.phase == TO_THROW) {
            if (t.turn == 0)
                my_turn();
            else
                computer_turn();
        } else
            claim_turn();
    }
    mode = 5;
    hush();
    last_thrown = NONE;
    if (!guided) {
        played++;
        won += t.winner == 0;
        remember();
    }
    if (t.winner != NONE) {           /* a look at the open table first */
        big = t.win_tile;
        say(0, t.winner ? "MAHJONG!" : "MAHJONG! You have won!", YELLOW);
        if (t.winner)
            say(1, "All hands are open now.", WHITE);
        if (t.winner == 0) s_good(); else s_bad();
        refresh();
        pause_(200);
    }
    scene = draw_result;
    add_button("Next hand");
    add_button("Menu");
    return ask(0, 1, BUTTON_Y) == 0;
}

/* ---- the options ---- */
static int line_at;
static const char *const option[SETTINGS] = { "Coach suggests a tile", "Explain what you can take", "Show how close you are", "Open hands (practice)",
    "The other players", "Speed", "Music (key 6)", "Background" };
static const char *value(int i)
{
    static const char *const players[3] = { "beginners", "good", "very good" }, *const speed[3] = { "slow", "normal", "fast" },
        *const grounds[4] = { "green felt", "twilight", "ember", "night sky" };
    switch (i) {
    case COACH: return set[i] ? "always" : "with C";
    case SKILL: return players[set[i]];
    case SPEED: return speed[set[i]];
    case GROUND_: return grounds[set[i]];
    }
    return set[i] ? "on" : "off";
}
static void draw_options(void)
{
    char b[60], *e;
    int i;
    print("Options", -1, 11, YELLOW);
    for (i = 0; i < SETTINGS; i++) {
        if (i == line_at)
            box(24, 38 + i * 18, 272, 14, CHOSEN);
        print(option[i], 34, 41 + i * 18, i == line_at ? YELLOW : WHITE);
        print(value(i), 222, 41 + i * 18, i == line_at ? YELLOW : CYAN);
    }
    e = put(b, "Hands played: ");
    e = put_n(e, (int)played);
    e = put(e, "   won: ");
    put_n(e, (int)won);
    print(b, -1, 187, WHITE);
    print("Up, down: choose   B: change   A: back", -1, 204, LIGHT);
}
static void options(void)
{
    int i;
    mode = 6;
    scene = draw_options;
    refresh();
    forget();
    for (;;) {
        uint32_t k = keys();
        int was = line_at, change = 0;
        if (k & JC_PAD_UP) line_at = line_at ? line_at - 1 : SETTINGS - 1;
        if (k & JC_PAD_DOWN) line_at = line_at < SETTINGS - 1 ? line_at + 1 : 0;
        if (moved || clicked)
            for (i = 0; i < SETTINGS; i++)
                if (under(24, 36 + i * 18, 272, 18)) {
                    line_at = i;
                    change = clicked;
                }
        moved = clicked = 0;
        if (k & (JC_PAD_A | JC_PAD_OPTION | JC_PAD_PAUSE)) {
            forget();
            return;
        }
        if (k & (JC_PAD_B | JC_PAD_RIGHT)) change = 1;
        if (k & JC_PAD_LEFT) change = -1;
        if (change) {
            set[line_at] = (uint8_t)((set[line_at] + most[line_at] + change) % most[line_at]);
            if (line_at == MUSIC)
                music();
        }
        if (change || line_at != was) {
            s_tick();
            refresh();
        }
    }
}

/* ---- the tutorial ---- */
static int step;
static struct shown row1, row2;
static int answer;                    /* 0 none yet, 1 right, 2 wrong */
static int row_x(const struct shown *r, int n)
{
    int i, w = r->n * 18, x;
    for (i = 0; i < r->n; i++)
        w += r->gap[i] * 8;
    x = (320 - w) / 2;
    for (i = 0; i <= n; i++)
        x += r->gap[i] * 8;
    return x + n * 18;
}
#define LARGE(s) ((s)->kind == SHOW && (row1.n <= 7 || (row1.n == 9 && !row1.gap[3])))          /* room for large tiles */
static void draw_large(void)          /* nine of a suit in two rows */
{
    int i, first = row1.n == 9 ? 5 : row1.n, gaps = 0, x, y;
    for (i = 0; i < first; i++)
        gaps += row1.gap[i] * 10;
    x = (320 - first * 42 - gaps + 2) / 2;
    y = row1.n == 9 ? 92 : 118;
    for (i = 0; i < row1.n; i++) {
        if (i == first) {
            x = (320 - 4 * 42 + 2) / 2;
            y += 56;
        }
        x += row1.gap[i] * 10;
        lens(row1.face[i], x, y);
        x += 42;
    }
}
#define ROW1_Y (row2.n ? 108 : 122)
#define ROW2_Y (row1.n ? 154 : 128)
static void draw_lesson(void)
{
    const struct lesson *l = &lessons[lesson];
    const struct step *s = &l->step[step];
    char b[48], *e;
    int i;
    e = put(b, "Lesson ");
    e = put_n(e, lesson + 1);
    e = put(e, ": ");
    put(e, l->title);
    print(b, 8, 11, YELLOW);
    e = put_n(b, step + 1);
    e = put(e, " of ");
    put_n(e, l->steps);
    print(b, 274, 11, WHITE);
    for (i = 0; i < LINES && s->text[i]; i++)
        print(s->text[i], 10, 28 + i * 12, WHITE);
    if (LARGE(s))
        draw_large();
    else
        for (i = 0; i < row1.n; i++)
            tile(row1.face[i], NORMAL, row_x(&row1, i), ROW1_Y);
    for (i = 0; i < row2.n; i++)
        tile(row2.face[i], answer == 1 && row2.ok[i] ? ADVISED : i == cur ? PICKED : NORMAL, row_x(&row2, i), ROW2_Y - (i == cur ? 6 : 0));
    flush();
    if (s->kind == ASK && !answer)
        print("Left, right: choose   B: this one   A: back", -1, 212, LIGHT);
    if (answer)
        print(answer == 1 ? s->right : s->wrong, -1, 192, answer == 1 ? GREEN : PINK);
    if (s->kind != ASK || answer == 1)
        print(s->kind == PLAY ? "B: deal the tiles   A: back" : "B: go on   A: back", -1, 212, LIGHT);
}

static int play_lesson(void)          /* 1: finished */
{
    const struct lesson *l = &lessons[lesson];
    for (step = 0; step < l->steps;) {
        const struct step *s = &l->step[step];
        int i;
        mode = 1;
        hour = lesson;
        scene = draw_lesson;
        read_tiles(s->row, &row1);
        read_tiles(s->row2, &row2);
        cur = answer = 0;
        refresh();
        forget();
        for (;;) {
            uint32_t k = keys();
            int was = cur, go = (k & JC_PAD_B) != 0, open = s->kind == ASK && answer != 1;
            if (open) {
                if (k & JC_PAD_LEFT && cur) cur--;
                if (k & JC_PAD_RIGHT && cur < row2.n - 1) cur++;
                if (moved || clicked)
                    for (i = 0; i < row2.n; i++)
                        if (under(row_x(&row2, i), ROW2_Y - 8, 18, 36)) {
                            cur = i;
                            go |= clicked;
                        }
            } else
                go |= clicked;
            moved = clicked = 0;
            if (k & JC_PAD_A) {       /* a page back, from the first one to the list */
                if (!step)
                    return 0;
                step--;
                break;
            }
            if (go && open) {
                answer = row2.ok[cur] ? 1 : 2;
                if (answer == 1) s_good(); else s_bad();
                refresh();
            } else if (go) {
                if (s->kind == PLAY) {
                    int again;
                    uint8_t skill = set[SKILL];
                    guided = 1;
                    hour = -1;
                    set[SKILL] = 0;
                    new_game(&t);
                    do {
                        again = play_hand();
                        next_deal(&t);
                    } while (again);
                    guided = 0;
                    set[SKILL] = skill;
                }
                step++;
                s_tick();
                break;
            }
            if (cur != was) {
                answer = 0;
                s_tick();
                refresh();
            }
        }
    }
    done[lesson] = 1;
    remember();
    return 1;
}

static void draw_lessons(void)
{
    char b[48], *e;
    int i;
    print("Learn to play", -1, 11, YELLOW);
    for (i = 0; i < LESSONS; i++) {
        if (i == lesson)
            box(56, 32 + i * 16, 208, 13, CHOSEN);
        e = put_n(b, i + 1);
        e = put(e, i < 9 ? ".  " : ". ");
        put(e, lessons[i].title);
        print(b, 66, 34 + i * 16, i == lesson ? YELLOW : WHITE);
        if (done[i])
            print("done", 232, 34 + i * 16, GREEN);
    }
    print("Up, down: choose   B: begin   A: back", -1, 204, LIGHT);
}
static void tutorial(void)
{
    int i;
    for (;;) {
        mode = 1;
        hour = lesson;
        scene = draw_lessons;
        refresh();
        forget();
        for (;;) {
            uint32_t k = keys();
            int was = lesson, go = (k & JC_PAD_B) != 0;
            if (k & JC_PAD_UP) lesson = lesson ? lesson - 1 : LESSONS - 1;
            if (k & JC_PAD_DOWN) lesson = lesson < LESSONS - 1 ? lesson + 1 : 0;
            if (moved || clicked)
                for (i = 0; i < LESSONS; i++)
                    if (under(56, 31 + i * 16, 208, 16)) {
                        lesson = i;
                        go |= clicked;
                    }
            moved = clicked = 0;
            if (k & JC_PAD_A) {
                hour = -1;
                return;
            }
            if (go) {
                s_tick();
                if (play_lesson() && lesson < LESSONS - 1)
                    lesson++;
                break;
            }
            if (lesson != was) {
                s_tick();
                refresh();
            }
        }
    }
}

/* ---- the title ---- */
static void draw_title(void)
{
    static const uint8_t w[4] = { 29, 28, 30, 27 };
    int i;
    picture(logo_pix, 240, 60, 40, 24);
    picture(winds_pix, 240, 40, 40, 80);
    for (i = 0; i < 4; i++)
        lens(w[i], 62 + i * 52, 122);
    draw_buttons(BUTTON_Y);
    print("Left, right: choose   B: go", -1, 206, GREY);
    if (in_collection())
        print("Hold Pause and Option: all games", -1, 219, GREY);
    if (save_bad)
        print("The card could not be written!", -1, 195, PINK);
}

int main(void)
{
    static int choice;
    jc_init();
    rules_idle = idle;
    recall();
    mark_place();                     /* * and # together come back to here */
    reset_wanted = guided = 0;
    hour = -1;
    for (;;) {
        uint32_t go_on = 1;
        at_title = 1;
        remember();
        mode = 0;
        scene = draw_title;
        tiles_n = small_n = buttons = 0;
        music();
        add_button("Learn to play");
        add_button("Play");
        add_button("Options");
        choice = ask(choice, choice, BUTTON_Y);
        while (held & (JC_PAD_STAR | JC_PAD_HASH))
            idle();
        reset_wanted = at_title = 0;
        rules_seed ^= rng ^ jc_fields() << 8;
        if (!rules_seed)
            rules_seed = 1;
        if (choice == 0)
            tutorial();
        else if (choice == 2)
            options();
        else {
            new_game(&t);
            while (go_on) {
                go_on = (uint32_t)play_hand();
                next_deal(&t);
            }
        }
    }
}
