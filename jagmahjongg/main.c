/* main.c - JagJongg: mahjongg solitaire for the Atari Jaguar, after KMahjongg of the KDE project.
 * Tiles and layouts come from KMahjongg / libkmahjongg (GPL-2.0-or-later), so this game is GPL-2.0-or-later too.
 * The 68000 runs this file and the rules in game.c, Tom draws (gfx.jc).
 *
 * Everything that waits calls idle(): it follows the mouse all the time and once per field runs tick(), which moves the
 * pointer and collects the pressed buttons. So the pointer keeps moving while the board is drawn.
 */
#include <stdint.h>
#include "gfx.h"
#include "game.h"
#include "lessons.h"
#include "scores.h"
#include "ground.h"
#include "extras.h"
#include "mouse.h"
#include "sounds.h"
#include "../overdrive/collection.h"
#include "../overdrive/save.h"

extern const uint8_t lens_pix[];      /* pictures.s: 42 pictures of 40 x 52 rgb16 */
extern const uint8_t banner_pix[];    /* 240 x 56 */
static const uint8_t *logo_pix;       /* 240 x 60, behind the tunes; 0: a program without its cartridge */
extern const uint8_t t_head_pix[], t_head2_pix[], t_front_pix[], t_front2_pix[], t_hind_pix[], t_hind2_pix[],
    t_tail_pix[], stars_pix[], cart_pix[],        /* the turtle of the title screen */
    claude_pix[], dowdle_pix[];       /* the makers: 36 x 24, 44 x 44 */
extern const uint8_t tiles_pix[];     /* 7 sets of 42 tiles, 24 x 27: level 0 to 4, selected, hint */
#define SELECTED 5
#define HINT 6

#define WHITE  0xFFFFu
#define YELLOW 0xF83Fu
#define GREY   0xB5ADu
#define CYAN   0x47FFu
#define RED    0xFA10u

/* Tom reads whole longwords at multiples of 4; the compiler puts variables at even addresses only. */
#define ALIGN4(p) ((uint32_t *)(((uint32_t)(p) + 3) & ~3u))
static uint32_t list_room[MAX_TILES + 1];
#define list ALIGN4(list_room)
static int ox = 16, oy;               /* screen place of half tile 0,0 on level 0 (ox also in tools/mklayouts.py) */
static int lens_x, lens_y;            /* place of the magnifier, in the middle of the open area */
static int lesson = -1;               /* 0 and up: the tutorial */
static int duel;                      /* two players: whose turn it is, 1 or 2; 0 = one player */
static int stuck;                     /* no pair is left: ask what to do */
static int view;                      /* 0 to 3: the corner the board is seen from */
static int won;                       /* the last pair is gone: time to celebrate */
static int sel = NONE, hint_a = NONE, hint_b = NONE, hint_no, hover = NONE, lens_on = 1;
static int layout;                    /* the board to play, as chosen; kept in the chip */
static int playing;                   /* the one that is on the table */
static int picked = 1;                /* layout has been chosen and not been dealt yet */
static int next_mode;                 /* what New game deals: 0 = layout, 1 = the one after it in the list, 2 = any */
static int back = 1;                  /* the buffer that is not shown */
static int px = 160, py = 120, pointer, speed = 2;
static int sound_on = 1, music_on = 1, timer_on = 1;
static int board_shown;               /* the board is on the screen: a new view redraws it */
static uint32_t clock, fps = 60;      /* playing time in fields */
static int clock_on;
static const uint8_t turn_time[8] = { 10, 15, 20, 30, 45, 60, 90, 120 };
static int turn_choice = 3;           /* two players: seconds for a turn */
static struct { uint32_t time; int pairs, missed; } player[3];
static char line[56];
static const char *msg = "";

static int sx(int t) { return ox + g.x[t] * 9 + g.z[t] * lift_x; }     /* the face of a tile */
static int sy(int t) { return oy + g.y[t] * 12 + g.z[t] * lift_y; }
static int tx(int t) { return sx(t) - (lift_x > 0 ? LIFT : 0); }       /* its picture: some views show the left or */
static int ty(int t) { return sy(t) - (lift_y > 0 ? LIFT : 0); }       /* upper side */
static void spr(uint32_t i, uint32_t img, uint32_t w, uint32_t h, int x, int y)
{
    jc_gpu_call(JC_GPU_spr, i, img, w, h, (uint32_t)x, (uint32_t)y);
}
static uint32_t tile_pic(int set, int face) { return (uint32_t)(tiles_pix + (set * 42 + face) * 1296); }
/* The pictures show view 0: right and lower side. For the other views one tile of each set is mirrored here; its face
 * is left open and filled from the wanted tile. */
#define TILE_WORDS 648                /* 24 x 27 */
/* 7 mirrored tiles, 3 whole ones for sprites */
static uint16_t *turned(int i) { return (uint16_t *)ABOVE_GROUND + i * TILE_WORDS; }
static int made;                      /* the view they are made for */
static uint8_t order[256];            /* the tiles in drawing order for this view */

static int face_x(int set) { return lift_x > 0 ? LIFT + (set > 4) : 1; }      /* the inner part of a turned tile */
static int face_y(int set) { return lift_y > 0 ? LIFT + (set > 4) : 1; }

static void arrange(void)             /* after loading a board or changing the view */
{
    static uint8_t count[5 * 96 + 1];
    int i, x, y, dx, dy, set, at = 0;
    lift_x = view == 1 || view == 2 ? LIFT : -LIFT;
    lift_y = view >= 2 ? LIFT : -LIFT;
    if (view && made != view)
        for (set = 0; set < 7; set++) {
            const uint16_t *from = (const uint16_t *)tile_pic(set, 0);
            uint16_t *to = turned(set);
            for (y = 0; y < 27; y++) {
                mouse_poll();
                for (x = 0; x < 24; x++)
                    to[y * 24 + x] = x > 20 ? 0 : from[(lift_y > 0 ? 26 - y : y) * 24 + (lift_x > 0 ? 20 - x : x)];
            }
            for (y = 0; y < (set > 4 ? 22 : 23); y++)                  /* the face stays open */
                for (x = 0; x < (set > 4 ? 16 : 17); x++)
                    to[(face_y(set) + y) * 24 + face_x(set) + x] = 0;
        }
    made = view;
    dx = lift_x < 0 ? 1 : -1;         /* a tile comes after those its visible sides cover */
    dy = lift_y < 0 ? 1 : -1;
    for (i = 0; i <= 5 * 96; i++)
        count[i] = 0;
    for (i = 0; i < g.n; i++)
        count[g.z[i] * 96 + 48 + g.x[i] * dx + g.y[i] * dy]++;
    for (i = 0; i < 5 * 96; i++) {
        int c = count[i];
        count[i] = (uint8_t)at;
        at += c;
    }
    for (i = 0; i < g.n; i++)
        order[count[g.z[i] * 96 + 48 + g.x[i] * dx + g.y[i] * dy]++] = (uint8_t)i;
}

static uint32_t tile_image(int slot, int set, int face)                /* a whole tile as a sprite, slot 0 to 2 */
{
    const uint16_t *from = (const uint16_t *)tile_pic(set, face), *side = turned(set);
    uint16_t *to = turned(7 + slot);
    int x, y, w = set > 4 ? 16 : 17, h = set > 4 ? 22 : 23;
    if (!view)
        return (uint32_t)from;
    for (x = 0; x < TILE_WORDS; x++)
        to[x] = side[x];
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            to[(face_y(set) + y) * 24 + face_x(set) + x] = from[(y + 1) * 24 + x + 1];
    return (uint32_t)to;
}

static uint32_t front(void) { return JC_DRAM_scr + (uint32_t)(back ^ 1) * 153600u; }
static int painted = NONE;            /* the background that is in the picture GROUND */
static uint32_t canvas;               /* not 0: draw there, not into the hidden buffer */
static uint32_t buffer(void) { return canvas ? canvas : JC_DRAM_scr + (uint32_t)back * 153600u; }
static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }

/* ---- sound: Jerry plays, this only starts things ---- */
extern const uint32_t snd_tick[], snd_clack[], snd_thud[], snd_rattle[], snd_pluck[];   /* sounds.s */
#define MUSIC_VOL 75                  /* 256 = as written: the music stays behind the effects */
static uint32_t voice;
#define NOTE(n) note_step[n]
static const uint32_t note_step[] = {   /* 16.16 pitch of the string for C D E G A C' D' E' G' (it was made as C) */
    0x8112, 0x90E0, 0xA29A, 0xC162, 0xD912, 0x10223, 0x121C0, 0x14535, 0x182C4 };

static void sfx(const uint32_t *sample, uint32_t length, uint32_t step, uint32_t vol)
{
    if (sound_on)
        jc_gpu_call(JC_GPU_sfx, 4 + (voice++ & 3), (uint32_t)sample, length, step, vol);
}
static uint32_t vary(void) { return 0xF400 + (uint32_t)(jc_fields() * 1777u & 0x1FFF); }   /* no two clicks alike */
static void s_tick(void)   { sfx(snd_tick, LEN_TICK, vary(), 70); }
static void s_take(void)   { sfx(snd_clack, LEN_CLACK, vary() + 0x3000, 110); }
static void s_match(void)  { sfx(snd_clack, LEN_CLACK, vary(), 190); }
static void s_thud(void)   { sfx(snd_thud, LEN_THUD, 0x10223, 170); }
static void s_land(void)   { sfx(snd_clack, LEN_CLACK, vary(), 90); }

/* The fanfare takes the voices of the music, so the music pauses for it. */
#define FANFARE_VOL 85 
#define FANFARE_LEN 375               /* fields until its last tone is gone */
static uint32_t fanfare_end;          /* 0 = not playing */

/* ---- the tunes: the first is part of gfx.jc, the others are copied from the cartridge to free memory at the start ---- */
#define TUNES 4
#define TUNE_ROOM 0x1AA000u           /* above the turned tiles; the stack is far away at $200000 */
static const char *const tune_name[TUNES + 1] = { "Jade Garden", "Evening River", "Market Day", "Moon Garden", "all in turn" };
static const uint32_t tune_from[TUNES - 1] = { TUNE_AT }, tune_longs[TUNES - 1] = { TUNE_LONGS };
static const uint16_t tune_length[TUNES] = { 1024, 1331, 1075, 1254 };                       /* in 1/10 s */
static int extras;                    /* 1 = the cartridge has the other tile sets and tunes */
static int tune_choice, playing_tune; /* TUNES = one after the other */
static uint32_t tune_end;

static void music(void)               /* the background music from its beginning, or silence */
{
    uint32_t at = JC_DRAM_song;
    int i;
    fanfare_end = 0;
    if (tune_choice < TUNES)
        playing_tune = extras ? tune_choice : 0;
    if (playing_tune)
        for (at = TUNE_ROOM, i = 1; i < playing_tune; i++)
            at += tune_longs[i - 1] * 4;
    tune_end = jc_fields() + tune_length[playing_tune] * fps / 10;
    jc_gpu_call(JC_GPU_music, music_on ? at : 0, (uint32_t)MUSIC_VOL);
}

static void next_tune(void)           /* when all have their turn: the tune has come to its end */
{
    if (music_on && extras && tune_choice == TUNES && !fanfare_end && (int32_t)(jc_fields() - tune_end) >= 0) {
        playing_tune = (playing_tune + 1) % TUNES;
        music();
    }
}

static void fanfare(void)
{
    if (sound_on) {
        fanfare_end = jc_fields() + FANFARE_LEN;
        jc_gpu_call(JC_GPU_music, JC_DRAM_fanfare, (uint32_t)FANFARE_VOL);
    }
}

static void s_rattle(void) { sfx(snd_rattle, LEN_RATTLE, 0x10223, 170); }

/* little tunes: pairs of note and fields until the next one, 255 ends */
static const uint8_t t_match[] = { 5, 5, 7, 0, 255 }, t_hint[] = { 3, 6, 4, 0, 255 }, t_undo[] = { 4, 6, 2, 0, 255 },
    t_stuck[] = { 4, 14, 3, 14, 1, 14, 0, 0, 255 },
    t_lesson[] = { 0, 7, 2, 7, 3, 7, 5, 0, 255 };
static const uint8_t *tune;
static uint32_t tune_at;

static void s_tune(const uint8_t *t) { tune = t; tune_at = jc_fields(); }

static void tune_tick(void)           /* once per field from tick() */
{
    while (tune && (int32_t)(jc_fields() - tune_at) >= 0) {
        sfx(snd_pluck, LEN_PLUCK, NOTE(tune[0]), 80);
        tune_at = jc_fields() + tune[1];
        tune += 2;
        if (*tune == 255)
            tune = 0;
    }
}

/* ---- pointer and buttons ---- */
#define RESET (JC_PAD_STAR | JC_PAD_HASH)
static int reset_wanted, at_title;
static int chip_busy(void);
static void card_tick(void);
static void load_settings(void);
static uint32_t held, pending;        /* pending: pressed since the last keys() */
static int buttons_held, click_x, click_y, ticked, run;
static int fx = 160 * 16, fy = 120 * 16;                               /* the pointer in 1/16 pixels */

/* Two tiles (sprites 0 and 1) on their way to or from the board. */
#define FLY 10                        /* fields */
static struct { int x0, y, x1; uint32_t img; } flyer[2];
static uint32_t fly_start;
static int flying, fly_out;

static void fly_tick(uint32_t now)
{
    int i, t = (int)(now - fly_start);
    if (t >= FLY)
        t = FLY;
    for (i = 0; i < 2; i++) {         /* slow near the board: the way left shrinks with the square */
        int r = fly_out ? t : FLY - t;
        spr((uint32_t)i, flyer[i].img, 24, 27,
            flyer[i].x1 + (flyer[i].x0 - flyer[i].x1) * r * r / (FLY * FLY), flyer[i].y);
    }
    if (t == FLY)
        flying = 0;
}

/* The turtle of the title walks: one large sprite, moved in each field, while its next step is drawn. */
#define WALK_Y 36
#define WALK_H 176
static uint32_t walk_img, walk_start; /* 0 = it does not walk */
static int walk_from, walk_to, walk_x;

static void walk_tick(uint32_t now)
{
    walk_x = walk_from + (int)((now - walk_start) * 5 / 4);            /* pixels per field */
    if (walk_x > walk_to)
        walk_x = walk_to;
    spr(0, walk_img, 320, WALK_H, walk_x, WALK_Y);
}

static int clamp(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }

static void tick(void)
{
    static const int16_t fastest[4] = { 0, 56, 88, 136 };              /* 1/16 pixels per field */
    static uint32_t last_field;
    uint32_t now, hit, passed, f = jc_fields();
    int dx, dy, b, press, v, late;
    if (f == last_field)
        return;
    passed = f - last_field;
    late = f - last_field > 4 ? 4 : (int)(f - last_field);             /* fields since the last time, normally 1 */
    last_field = f;
    mouse_field();
    now = (not_a_pad(0) ? 0 : jc_pad(0)) | (not_a_pad(1) ? 0 : pad2());
    hit = now & ~held;
    held = now;
    if ((held & RESET) == RESET)
        reset_wanted = 1;
    card_tick();
    if (collection_tick(COLLECTION_HELD(jc_pad(0)) | COLLECTION_HELD(pad2()), !chip_busy()))
        reset_wanted = 1;                              /* first the save chip, then the menu of a collection */
    dx = (now & JC_PAD_RIGHT ? 1 : 0) - (now & JC_PAD_LEFT ? 1 : 0);
    dy = (now & JC_PAD_DOWN ? 1 : 0) - (now & JC_PAD_UP ? 1 : 0);
    if (dx || dy) {                   /* a tap is one or two pixels, a held D-pad gets faster */
        v = 20 + run * 5;
        if (v > fastest[speed])
            v = fastest[speed];
        else
            run++;
        fx += dx * v * late;
        fy += dy * v * late;
    } else
        run = 0;
    b = mouse_read(&dx, &dy);
    press = b & ~buttons_held;
    buttons_held = b;
    fx = clamp(fx + dx * speed * 16, 319 * 16);
    fy = clamp(fy + dy * speed * 16, 237 * 16);
    px = fx >> 4;
    py = fy >> 4;
    if (press & 1)
        hit |= JC_PAD_B;
    if (press & 2)
        hit |= sel != NONE || hint_a != NONE ? JC_PAD_A : JC_PAD_C;
    if (hit & JC_PAD_B) {
        click_x = px;
        click_y = py;
    }
    pending |= hit & ~(uint32_t)(JC_PAD_UP | JC_PAD_DOWN | JC_PAD_LEFT | JC_PAD_RIGHT);
    rng += now + 1 + (uint32_t)(dx * 31 + dy);                         /* the player's timing makes the deals different */
    if (!rng)
        rng = 1;
    if (pointer)
        spr(5, JC_DRAM_marks + 4 * 1040, 20, 26, px, py);
    if (clock_on)
        clock += passed;
    if (flying)
        fly_tick(f);
    if (walk_img)
        walk_tick(f);
    tune_tick();
    if (fanfare_end && (int32_t)(f - fanfare_end) >= 0)
        music();
    next_tune();
    jc_eep_serve();                   /* one changed setting to the save chip; it needs 10 ms per word */
    ticked = 1;
}

static void point_at(int x, int y) { fx = x * 16; fy = y * 16; px = x; py = y; }

static void idle(void) { mouse_poll(); tick(); }                       /* only while Tom has nothing to do */

static uint32_t keys(void)            /* waits for the next field; the buttons pressed since the last call */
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

/* ---- drawing ---- */
int  mark_place(void);                /* reset.s: like setjmp, returns 0; go_back() makes it return 1 */
void go_back(void);
static void reset_check(void)         /* * and # together lead to the title, as in other Jaguar games */
{
    if (reset_wanted && !at_title)
        go_back();
}

static void show(void)                /* the finished picture on the screen, the other buffer is free then */
{
    JC_CTL[0] = (uint32_t)back;
    while (JC_CTL[2] != (uint32_t)back)
        idle();
    back ^= 1;
    reset_check();
}

/* A hint blinks: one buffer holds the board with the pair in colour, the other one without. */
static int blink;                     /* fields since the start, 0 = off */

static void blink_field(void)
{
    if (blink) {
        int end = ++blink >= 16 * 9;
        JC_CTL[0] = (uint32_t)(back ^ (end || !(blink >> 4 & 1)));     /* in the end the colour stays */
        if (end)
            blink = 0;
    }
}

static void blink_stop(void)
{
    if (blink) {
        blink = 0;
        JC_CTL[0] = (uint32_t)(back ^ 1);
        while (JC_CTL[2] != (uint32_t)(back ^ 1))
            idle();
    }
}

static void copy_picture(uint32_t from)                                /* into the hidden buffer */
{
    uint32_t i, to = buffer();
    for (i = 0; i < 153600; i += 25600) {                              /* in parts: the mouse goes on */
        jc_gpu_call(JC_GPU_copy, to + i, from + i, 6400u);
        idle();
    }
}

/* ---- the tile sets: the one in use lies in memory at lens_pix and tiles_pix, all of them in the cartridge ---- */
#define SETS 4
#define SET_BYTES (42u * 40 * 52 * 2 + 42u * 7 * 24 * 27 * 2)
#define PROGRAM_IN_CART 0x802400u     /* cofcart.py: from there the program is copied to $4000 */
static const char *const set_name[SETS] = { "Default", "Classic", "Traditional", "Imperial Jade" };
static const uint32_t set_from[SETS - 1] = { SET_AT };
static int tile_set;

static void copy_data(uint32_t to, uint32_t from, uint32_t longs)
{
    uint32_t n;
    for (; longs; longs -= n, to += n * 4, from += n * 4) {            /* in parts: the mouse goes on */
        n = longs > 2048 ? 2048 : longs;
        jc_gpu_call(JC_GPU_copy, to, from, n);
        idle();
    }
}

static void load_set(void)
{
    copy_data((uint32_t)lens_pix, tile_set ? set_from[tile_set - 1] : PROGRAM_IN_CART + (uint32_t)lens_pix - 0x4000u,
              SET_BYTES / 4);
    made = 0;                         /* the turned tiles come from these */
}

static void load_extras(void)         /* once at the start; a program without its cartridge has one set and one tune */
{
    uint32_t to = TUNE_ROOM;
    int i;
    extras = *(volatile uint32_t *)EXTRAS == EXTRAS_MARK;
    if (!extras) {
        tile_set = 0;
        return;
    }
    for (i = 0; i < TUNES - 1; i++) {
        copy_data(to, tune_from[i], tune_longs[i]);
        to += tune_longs[i] * 4;
    }
    copy_data(to, LOGO_AT, LOGO_LONGS);
    logo_pix = (const uint8_t *)to;
    if (tile_set)
        load_set();
}

static int ground;                    /* the background of the board, see ground.h */

static void copy_ground(void)
{
    if (painted != ground)
        make_ground(ground);
    painted = ground;
    copy_picture(GROUND);
}

static void felt(uint32_t bar) { blink_stop(); jc_gpu_call(JC_GPU_felt, buffer(), bar); idle(); }

static void draw_list(int n)          /* in small portions, so that the pointer goes on moving */
{
    int i;
    for (i = 0; i < n; i += 8) {
        jc_gpu_call(JC_GPU_draw_tiles, buffer(), (uint32_t)(list + i), (uint32_t)(n - i < 8 ? n - i : 8),
                    (uint32_t)tiles_pix);
        idle();
    }
}

static void draw_board_list(int n)    /* the same for the view that is on */
{
    int i;
    if (!view) {
        draw_list(n);
        return;
    }
    for (i = 0; i < n; i += 6) {
        jc_gpu_call(JC_GPU_draw_turned, buffer(), (uint32_t)(list + i), (uint32_t)(n - i < 6 ? n - i : 6),
                    (uint32_t)tiles_pix, (uint32_t)turned(0), (uint32_t)view);
        idle();
    }
}

static void print_to(uint32_t buf, const char *str, int x, int y, uint32_t colour)
{
    static uint32_t room[17];
    uint32_t *s = ALIGN4(room);
    char *p = (char *)s;
    int i;
    for (i = 0; i < 63 && str[i]; i++)
        p[i] = str[i];
    p[i] = 0;
    jc_gpu_call(JC_GPU_print, buf, (uint32_t)s, (uint32_t)(x + 1), (uint32_t)(y + 1), colour);
    idle();
}

static void print(const char *s, int x, int y, uint32_t colour) { print_to(buffer(), s, x, y, colour); }

static void pic(const uint8_t *img, int w, int h, int x, int y)
{
    jc_gpu_call(JC_GPU_pic, buffer(), (uint32_t)img, (uint32_t)w, (uint32_t)h, (uint32_t)x, (uint32_t)y);
    idle();
}

static void center(const char *s, int y, uint32_t colour) { print(s, 160 - len(s) * 3, y, colour); }

static char *add(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *addnum(char *p, int v)
{
    char b[6];
    int n = 0;
    do {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = b[--n];
    *p = 0;
    return p;
}

static char *addtime(char *p, uint32_t seconds)                        /* 3:07 */
{
    if (seconds > 5999)
        seconds = 5999;
    p = addnum(p, (int)(seconds / 60));
    *p++ = ':';
    *p++ = (char)('0' + seconds % 60 / 10);
    *p++ = (char)('0' + seconds % 10);
    *p = 0;
    return p;
}

/* ---- the words of the save chip, for scores.c ---- */
static uint32_t saved_at;             /* field of the last change, 0 = long ago */
/* With a GameDrive the same 64 words are also a file on the card, which then counts; the chip gets every change too. */
#define SAVE_FILE "/JAGJONGG.SAV"
#define SAVE_ID 0x4A01u
static uint16_t word_[64];
static int on_card;
static uint32_t card_at;              /* field of the last change that is not on the card yet, 0 = none */
uint32_t chip_get(uint32_t w) { return on_card ? word_[w & 63] : jc_gpu_call(JC_GPU_ee_get, w) & 0xFFFF; }
void chip_put(uint32_t w, uint32_t v)
{
    v &= 0xFFFF;
    if (on_card && word_[w & 63] != v) {
        word_[w & 63] = (uint16_t)v;
        saved_at = card_at = jc_fields() | 1;
    }
    if ((jc_gpu_call(JC_GPU_ee_get, w) & 0xFFFF) != v) {
        jc_gpu_call(JC_GPU_ee_put, w, v);
        saved_at = jc_fields() | 1;
    }
}
static void card_tick(void)           /* when no more changes come for a moment, all of them at once */
{
    if (card_at && jc_fields() - card_at > 10) {
        card_at = 0;
        save_store(SAVE_FILE, SAVE_ID, word_, sizeof word_);
    }
}
static void load_all(void)
{
    static struct high_score chip[PLACES];
    uint32_t w;
    int i, found;
    load_scores();
    save_begin(1);
    if (save_place == SAVE_ON_CARD) {
        for (i = 0; i < PLACES; i++)
            chip[i] = best[i];
        for (w = 0; w < 64; w++)      /* no file yet: it begins with what the chip knows */
            word_[w] = (uint16_t)chip_get(w);
        found = save_load(SAVE_FILE, SAVE_ID, word_, sizeof word_);
        on_card = 1;
        if (found) {
            load_scores();
            merge_scores(chip);
            for (w = 0; w < 64; w++)
                chip_put(w, word_[w]);
        } else
            card_at = jc_fields() | 1;
    }
    load_settings();
}

static int chip_busy(void)            /* 64 words, then: Tom's request, words still to write */
{
    volatile uint32_t *ee = (volatile uint32_t *)JC_DRAM_jc_eep;
    return ee[64] || ee[65] || card_at;
}

static int saving(void)               /* "Saving" is to be seen for a moment, also when the chip is quicker */
{
    if (saved_at && !chip_busy() && jc_fields() - saved_at > 45)
        saved_at = 0;
    return saved_at != 0;
}

static int chip_right(void)           /* reads the chip again: does it hold what was written? */
{
    static uint32_t want[64];
    volatile uint32_t *ee = (volatile uint32_t *)JC_DRAM_jc_eep;
    int i, right = 1;
    for (i = 0; i < 64; i++)
        want[i] = ee[i];
    jc_eep_load();
    for (i = 0; i < 64; i++)
        if ((ee[i] ^ want[i]) & 0xFFFF) {
            right = 0;
            ee[i] = want[i];
        }
    return on_card ? !save_bad : right;
}

/* ---- settings in the cartridge's save chip: word 0 the settings, word 1 a check word ---- */
#define EE_CHECK 0x4A31u              /* new number when the meaning of word 0 changes */

#define EE_TURN 0x5D30u              /* word 2 until test-12: the time for a turn, + 8: next layout */
#define EE_LOOKS 0x9800u              /* in test-13 to 15: the same and the background in bits 4 to 8 */
#define EE_MORE 0xC000u               /* word 2 now: also the tile set in bits 9 and 10, the tune in 11 to 13 */

static void save_settings(void)       /* only words that differ are written to the chip */
{
    uint32_t v = (uint32_t)layout | (uint32_t)speed << 7 | (uint32_t)lens_on << 9 | (uint32_t)sound_on << 10 |
                 (uint32_t)music_on << 11 | (uint32_t)(next_mode == 2) << 12 | (uint32_t)!timer_on << 13 | (uint32_t)view << 14;
    chip_put(0, v);
    chip_put(1, v ^ EE_CHECK);
    chip_put(2, EE_MORE | (uint32_t)turn_choice | (uint32_t)(next_mode == 1) << 3 | (uint32_t)ground << 4 |
                (uint32_t)tile_set << 9 | (uint32_t)tune_choice << 11);
}

static void load_settings(void)       /* a new, foreign or half-written chip leaves everything as it is */
{
    uint32_t v = chip_get(0), c = chip_get(1), w = chip_get(2), back_to = w >> 4 & 31;
    int more = (w & 0xC000u) == EE_MORE && back_to < GROUNDS && (w >> 11 & 7) <= TUNES;          /* an empty chip is not */
    if (more) {
        tile_set = (int)(w >> 9 & 3);
        tune_choice = (int)(w >> 11 & 7);
    }
    if (more || ((w & 0xF800u) == EE_LOOKS && back_to < GROUNDS))
        ground = (int)back_to;
    if (more || (w & 0xF800u) == EE_LOOKS || (w & ~15u) == EE_TURN) {
        turn_choice = (int)(w & 7);
        next_mode = (int)(w >> 3 & 1);
    }
    if ((v ^ c) != EE_CHECK || (v & 127) >= (uint32_t)layout_count || !(v >> 7 & 3))
        return;
    playing = layout = (int)(v & 127);
    speed = (int)(v >> 7 & 3);
    lens_on = (int)(v >> 9 & 1);
    sound_on = (int)(v >> 10 & 1);
    music_on = (int)(v >> 11 & 1);
    if (v >> 12 & 1)
        next_mode = 2;
    picked = next_mode != 2;
    timer_on = !(v >> 13 & 1);
    view = (int)(v >> 14 & 3);
}

/* ---- the menu at the top ----
 * MiSTer's core does not show the first 11 lines of the picture, so nothing to read may stand above line 12. */
#define BAR_Y 12
#define BAR_H 21
#define CLOCK_X 284                   /* its place is 32 pixels wide, the text stands at the right */
struct button { char text[7]; int16_t x; uint32_t key; };
/* Buttons that no pad has: chosen in the menus. */
#define K_GAME  0x200000u
#define K_OPTS  0x400000u
#define K_TWO   0x800000u
#define K_TUTOR 0x1000000u
#define K_ABOUT 0x2000000u
#define K_END   0x4000000u
#define K_HELP  0x8000000u
#define K_EXIT  0x10000000u
#define K_TITLE 0x20000000u
#define K_NO    0x40000000u
#define K_YES   0x80000000u
#define K_GROUND JC_PAD_UP            /* the D-pad never comes from keys() */
#define K_TUNE JC_PAD_DOWN
#define K_MENUS (K_GAME | K_OPTS | K_HELP)
static const struct button bar_game[] = {
    { "Game", 6, K_GAME }, { "Options", 42, K_OPTS }, { "Help", 95, K_HELP }, { "Hint", 133, JC_PAD_1 },
    { "Undo", 162, JC_PAD_C }, { "", 191, JC_PAD_5 }, { "", 210, JC_PAD_PAUSE }, { "", 0, 0 } },
    bar_lesson[] = {
    { "Hint", 100, JC_PAD_1 }, { "Undo", 130, JC_PAD_C }, { "Again", 160, JC_PAD_3 }, { "<", 204, JC_PAD_7 },
    { "Next >", 220, JC_PAD_9 }, { "End", 296, K_END }, { "", 0, 0 } },
    bar_duel[] = {
    { "Options", 6, K_OPTS }, { "End", 58, K_END }, { "", 80, JC_PAD_5 }, { "", 97, JC_PAD_PAUSE }, { "", 0, 0 } };

static int demo;                      /* 1 = the game shows itself, nobody plays */

static const struct button *bar(void) { static const struct button none = { "", 0, 0 }; return demo ? &none : duel ? bar_duel : lesson < 0 ? bar_game : bar_lesson; }

static uint32_t bar_key(int x, int y)                                  /* the button at this place, 0 = none */
{
    const struct button *b;
    if (y < BAR_H)
        for (b = bar(); b->key; b++)
            if (x >= b->x - 3 && x < b->x + (b->text[0] ? len(b->text) * 6 : 12) + (b->key & K_MENUS ? 9 : 3))
                return b->key;
    return 0;
}

static void hide(uint32_t i) { jc_gpu_call(JC_GPU_hide, i); }

static void glow(uint32_t slot, int t, int set)
{
    if (t != NONE)
        spr(slot, tile_image((int)slot, set, g.face[t]), 24, 27, tx(t), ty(t));
}

static uint32_t turn_left(void)       /* two players: seconds, rounded up */
{
    uint32_t all = turn_time[turn_choice] * fps;
    return clock >= all ? 0 : (all - clock + fps - 1) / fps;
}

#define SHOWS_SAVE 0xFFFFFFFFu
#define NOT_SHOWN 0xFFFFFFFEu
static uint32_t clock_shown;          /* the seconds at the top right */

static void compose(int hints)        /* the board in the hidden buffer */
{
    int i, k, n = 0;
    char *p;
    const struct button *b;
    for (k = 0; k < g.n; k++)
        if (g.alive[i = order[k]]) {
            int set = i == sel ? SELECTED : hints && (i == hint_a || i == hint_b) ? HINT : g.z[i];
            list[n++] = (view ? (uint32_t)set << 29 : 0) | (uint32_t)(set * 42 + g.face[i]) << 20 |
                        (uint32_t)tx(i) << 10 | (uint32_t)ty(i);
        }
    blink_stop();
    copy_ground();
    draw_board_list(n);
    if (lesson >= 0) {
        const struct lesson *l = &lessons[lesson];
        center(l->title, 30, YELLOW);
        for (i = 0; i < 4; i++)
            center(l->text[i], 46 + i * 11, WHITE);
        center(msg, 206, YELLOW);
        if (!g.left)
            center(lesson + 1 < lesson_count ? "Press B for the next lesson" : "Press B to play", 219, WHITE);
        p = addnum(add(line, "Lesson "), lesson + 1);
        addnum(add(p, " of "), lesson_count);
        print(line, 6, BAR_Y, WHITE);
    } else if (demo) {
        print(layouts[playing].name, 6, BAR_Y, YELLOW);
        print("Press any button", 218, BAR_Y, WHITE);
    } else {
        if (duel)
            for (i = 1; i <= 2; i++) {
                p = addnum(add(line, !won && i == duel ? ">P" : " P"), i);
                addtime(add(p, " "), player[i].time / fps);
                print(line, 58 + i * 54, BAR_Y, i == 1 ? YELLOW : CYAN);
            }
        addnum(add(line, "Tiles "), g.left);
        print(line, 226, BAR_Y, WHITE);
        if (clock_on && saving()) {
            print("SAVE", 290, BAR_Y, RED);
            clock_shown = NOT_SHOWN;
        } else if (duel ? !won : timer_on) {
            addtime(line, duel ? turn_left() : clock / fps);
            print(line, 314 - len(line) * 6, BAR_Y, WHITE);
        }
    }
    for (b = bar(); b->key; b++)
        if (b->text[0]) {
            print(b->text, b->x, BAR_Y, YELLOW);
            if (b->key & K_MENUS)     /* a small triangle: here a menu drops down */
                for (i = 0; i < 3; i++)
                    for (k = i; k < 5 - i; k++)
                        ((volatile uint16_t *)buffer())[(BAR_Y + 3 + i) * 320 + b->x + len(b->text) * 6 + 1 + k] = YELLOW;
        } else
            pic((const uint8_t *)JC_DRAM_icons + 320 * (b->key == JC_PAD_5 ? 5 : 4), 16, 10, b->x, BAR_Y - 1);
}

static void draw(void)
{
    int i;
    glow(0, sel, SELECTED);           /* at once as sprites, until the new picture has the coloured tiles */
    glow(1, hint_a, HINT);
    glow(2, hint_b, HINT);
    compose(1);
    show();
    for (i = 0; i < 3; i++)
        hide((uint32_t)i);
}

static void clock_tick(void)          /* the running clock goes straight into both pictures */
{
    uint32_t s = saving() ? SHOWS_SAVE : duel ? turn_left() : timer_on ? clock / fps : 0;
    int i, x, y;
    if (s == clock_shown || !clock_on || lesson >= 0)
        return;
    clock_shown = s;
    if (duel && s <= 5)
        s_tick();
    mouse_poll();                     /* in small steps: the mouse must be read every 2 ms */
    if (s == SHOWS_SAVE)              /* the cartridge is written: as in other Jaguar games one can see it */
        add(line, "SAVE");
    else if (duel || timer_on)
        addtime(line, s);
    else
        line[0] = 0;
    for (i = 0; i < 2; i++) {
        uint32_t buf = JC_DRAM_scr + (uint32_t)i * 153600u;
        for (y = BAR_Y; y < BAR_Y + 8; y++) {
            volatile uint32_t *p = (volatile uint32_t *)(buf + (uint32_t)y * 640 + CLOCK_X * 2);
            if (!(y & 3))
                mouse_poll();
            for (x = 0; x < 16; x++)
                p[x] = 0x00860086u;   /* the colour of the menu in gfx.jc */
        }
        print_to(buf, line, 314 - len(line) * 6, BAR_Y, (duel && s <= 5) || s == SHOWS_SAVE ? RED : WHITE);
    }
}

static void look(void)                /* every field: what is under the pointer */
{
    int lx = lens_x, ly = lens_y, t;
    hover = tile_at(px - ox, py - oy);
    if (hover != NONE && is_free(hover))
        spr(3, JC_DRAM_marks, 20, 26, sx(hover) - 1, sy(hover) - 1);
    else
        hide(3);
    t = hover != NONE ? hover : sel;  /* the magnifier makes way when the pointer comes */
    if (lens_on && t != NONE && !(px > lx - 10 && px < lx + 44 && py > ly - 14 && py < ly + 56))
        spr(4, (uint32_t)(lens_pix + g.face[t] * 4160), 40, 52, lx, ly);
    else
        hide(4);
}

static void hide_all(void)
{
    uint32_t i;
    for (i = 0; i < 6; i++)
        hide(i);
}

/* ---- the game ---- */
static void clear_marks(void) { sel = hint_a = hint_b = NONE; hint_no = 0; msg = ""; }

static void place_board(void)
{
    ox = 16;
    oy = layouts[playing].view[view].oy;
    lens_x = layouts[playing].view[view].lens_x;
    lens_y = layouts[playing].view[view].lens_y;
    arrange();
}

static uint32_t cheats;               /* as KMahjongg counts: 1 for a hint, 15 for a mix */
static int recorded;                  /* the score of this board has been offered already */

static void deal_layout(void)         /* the layout "playing" */
{
    hide_all();
    pointer = board_shown = clock_on = recorded = 0;
    clock = cheats = 0;
    tune = 0;
    won = stuck = 0;
    if (!demo)
        s_rattle();
    felt(0);
    center(layouts[playing].name, 108, YELLOW);
    center("Dealing...", 124, WHITE);
    if (saving())
        center(on_card ? "Saving to the card..." : "Saving to the cartridge...", 216, RED);
    show();
    load_layout(playing);
    place_board();
    deal();
    clear_marks();
}

static void deal_board(void)          /* the same layout again, or any other one */
{
    if (picked || !next_mode)
        playing = layout;
    else if (next_mode == 1) {
        playing = layout = (layout + 1) % layout_count;
        save_settings();
    } else {
        int r = (int)rnd((uint32_t)(layout_count - 1));
        playing = r < playing ? r : r + 1;
    }
    picked = 0;
    deal_layout();
}

static void new_game(void)
{
    deal_board();
    draw();
    pointer = board_shown = clock_on = 1;
}

static void box(uint32_t buf, int x, int y, int w, int h, uint32_t colour)   /* x and w: multiples of 2 */
{
    int i;
    for (; h > 0; h--, y++) {
        volatile uint32_t *p = (volatile uint32_t *)(buf + (uint32_t)y * 640 + (uint32_t)x * 2);
        for (i = w >> 1; i > 0; i--)
            *p++ = colour << 16 | colour;
        if (!(h & 15))
            idle();
    }
}

static void draw_mini(int which, int x, int y)
{
    const struct layout *l = &layouts[which];
    const uint8_t *t = layout_tiles[l->first];
    int n, i;
    for (n = 0; n < l->count; n++, t += 3)
        list[n] = (uint32_t)t[2] << 20 | (uint32_t)(x + t[0] * 2 - t[2]) << 10 | (uint32_t)(y + t[1] * 3 - t[2]);
    for (i = 0; i < n; i += 48) {
        jc_gpu_call(JC_GPU_draw_minis, buffer(), (uint32_t)(list + i), (uint32_t)(n - i < 48 ? n - i : 48));
        idle();
    }
}

/* The high scores, as in KMahjongg: a tab for each board that has some, and its ten best. */
static int latest = -1;               /* place in best[] of the score that has just been added */

static void high_scores(void)
{
    static uint8_t board[PLACES];
    uint8_t place[PER_BOARD];
    int n = 0, i, at = 0, first = 0, end, tab_x[PLACES + 1], count, wait = 0;
    hide_all();
    for (i = 0; i < layout_count; i++)
        if (worst(i) >= 0) {
            if (i == playing)
                at = n;
            board[n++] = (uint8_t)i;
        }
    for (;;) {
        uint32_t key;
        int own = -1;
        if (at < first)
            first = at;
        for (;; first++) {            /* as many tabs as there is room for, the chosen one among them */
            tab_x[first] = 18;
            for (end = first; end < n; end++) {
                tab_x[end + 1] = tab_x[end] + ((len(layouts[board[end]].name) * 6 + 13) & ~3);
                if (tab_x[end + 1] > 304)
                    break;
            }
            if (at < end || !n)
                break;
        }
        felt(0);
        center("H I G H   S C O R E S", 13, YELLOW);
        for (i = first; i < end; i++) {
            box(buffer(), tab_x[i], i == at ? 26 : 28, tab_x[i + 1] - tab_x[i] - 2, i == at ? 16 : 13, i == at ? YELLOW : GREY);
            box(buffer(), tab_x[i] + 2, i == at ? 27 : 29, tab_x[i + 1] - tab_x[i] - 6, i == at ? 15 : 12, 0x0086u);
        }
        box(buffer(), 8, 41, 304, 174, YELLOW);
        box(buffer(), 10, 42, 300, 172, 0x0086u);
        if (n)
            box(buffer(), tab_x[at] + 2, 41, tab_x[at + 1] - tab_x[at] - 6, 1, 0x0086u);
        idle();
        for (i = first; i < end; i++)
            print(layouts[board[i]].name, tab_x[i] + 5, 31, i == at ? YELLOW : WHITE);
        if (first)
            print("<", 8, 31, YELLOW);
        if (end < n)
            print(">", 308, 31, YELLOW);
        if (!n) {
            center("No high scores yet.", 100, WHITE);
            center("Clear a board with the clock on!", 116, WHITE);
        } else {
            int l = board[at];
            print(layouts[l].name, 52 - len(layouts[l].name) * 3, 52, YELLOW);
            draw_mini(l, 20, 68);
            add(addnum(line, layouts[l].count), " tiles");
            print(line, 52 - len(line) * 3, 128, WHITE);
            print("Rank     Score     Time", 134, 52, CYAN);
            count = sorted(l, place);
            for (i = 0; i < PER_BOARD; i++) {
                const struct high_score *s = &best[place[i < count ? i : 0]];
                int y = 67 + i * 13, mine = i < count && place[i] == latest;
                uint32_t c = mine ? YELLOW : i < count ? WHITE : GREY;
                if (mine) {
                    own = i;
                    print(">", 126, y, YELLOW);
                }
                addnum(line, i + 1);
                print(line, 152 - len(line) * 6, y, c);
                if (i < count)
                    addnum(line, score_of(l, s->time, s->cheats));
                else
                    add(line, "-");
                print(line, 218 - len(line) * 6, y, c);
                if (i < count)
                    addtime(line, s->time);
                else
                    add(line, "-");
                print(line, 272 - len(line) * 6, y, c);
            }
            if (own >= 0)
                center(own ? "Well done! You made it to the high score list!" : "Excellent! You have a new high score!", 201, YELLOW);
        }
        center("Press B to go back", 221, WHITE);
        show();
        for (;;) {
            int to = at;
            key = keys();
            if (key)
                wait = 0;
            else if (latest >= 0 && ++wait > 1200)                     /* nobody is there: on with the show */
                key = JC_PAD_A;
            if (key & (JC_PAD_7 | JC_PAD_STAR) && n)
                to = at ? at - 1 : n - 1;
            if (key & (JC_PAD_9 | JC_PAD_HASH) && n)
                to = at + 1 < n ? at + 1 : 0;
            if (key & JC_PAD_B && click_y >= 24 && click_y < 42) {     /* a tab */
                if (click_x < 18 && first)
                    to = first - 1;
                else if (click_x >= tab_x[end] && end < n)
                    to = end;
                for (i = first; i < end; i++)
                    if (click_x >= tab_x[i] && click_x < tab_x[i + 1])
                        to = i;
                key = 0;
            }
            if (to != at) {
                at = to;
                s_tick();
                break;
            }
            if (key & (JC_PAD_A | JC_PAD_B | JC_PAD_C | JC_PAD_PAUSE)) {
                s_tick();
                latest = -1;
                return;
            }
        }
    }
}

/* The layout chooser: pages of twelve small boards. A click plays that layout from now on, "Random" another one each
 * time. Returns 0 when the player only wants to go back. */
#define CELLS 12
#define CELL_X(i) (8 + 76 * ((i) & 3))
#define CELL_Y(i) (23 + 66 * ((i) >> 2))

static const char *const next_name[] = { "same board", "next board", "random" };

static void draw_page(int page, int pages)
{
    int c, i;
    char *p;
    char name[13];
    felt(BAR_H);
    center("Click a board to play it", 224, YELLOW);
    for (c = 0; c < CELLS && page * CELLS + c < layout_count; c++) {
        const struct layout *l = &layouts[page * CELLS + c];
        draw_mini(page * CELLS + c, CELL_X(c) + 6, CELL_Y(c) + 6);
        for (i = 0; i < 12 && l->name[i]; i++)
            name[i] = l->name[i];
        name[i] = 0;
        print(name, CELL_X(c) + 38 - i * 3, CELL_Y(c) + 56, page * CELLS + c == layout ? YELLOW : WHITE);
    }
    p = addnum(add(line, "< Page "), page + 1);
    addnum(add(p, " of "), pages);
    p = add(p + len(p), " >");
    print(line, 14, BAR_Y, YELLOW);
    add(add(line, "Then: "), next_name[next_mode]);
    print(line, 116, BAR_Y, YELLOW);
    print("Scores", 226, BAR_Y, YELLOW);
    print("Back", 280, BAR_Y, YELLOW);
    show();
}

static int choose(void)
{
    int pages = (layout_count + CELLS - 1) / CELLS, page = layout / CELLS, i;
    hide_all();
    board_shown = clock_on = 0;
    draw_page(page, pages);
    pointer = 1;
    for (;;) {
        uint32_t k = keys();
        int cell = NONE, turn = 0;
        for (i = 0; i < CELLS && page * CELLS + i < layout_count; i++)
            if (px >= CELL_X(i) && px < CELL_X(i) + 76 && py >= CELL_Y(i) && py < CELL_Y(i) + 66)
                cell = i;
        if (cell != NONE)
            spr(3, JC_DRAM_cellframe, 76, 66, CELL_X(cell), CELL_Y(cell));
        else
            hide(3);
        if (k & (JC_PAD_9 | JC_PAD_HASH))
            turn = 1;
        if (k & (JC_PAD_7 | JC_PAD_STAR))
            turn = -1;
        if (k & (JC_PAD_A | JC_PAD_C | JC_PAD_8)) {
            hide(3);
            s_tick();
            return 0;
        }
        if (k & JC_PAD_B) {
            if (click_y < BAR_H) {
                if (click_x < 50)
                    turn = -1;
                else if (click_x < 112)
                    turn = 1;
                else if (click_x < 222) {
                    next_mode = (next_mode + 1) % 3;
                    save_settings();
                    s_tick();
                    draw_page(page, pages);
                } else if (click_x < 268) {
                    high_scores();
                    draw_page(page, pages);
                } else {
                    hide(3);
                    s_tick();
                    return 0;
                }
            } else if (cell != NONE) {
                layout = page * CELLS + cell;
                picked = 1;
                break;
            }
        }
        if (turn) {
            page = (page + turn + pages) % pages;
            s_tick();
            hide(3);
            draw_page(page, pages);
        }
    }
    hide(3);                          /* the frame around the chosen one */
    s_take();
    save_settings();
    return 1;
}

static void judge(void)               /* after a move: won, stuck or go on */
{
    if (duel)
        clock_on = 0;                 /* the turn is over */
    else if (!g.left) {
        if (lesson >= 0) {
            msg = lessons[lesson].done;
            s_tune(t_lesson);
        } else {
            msg = "You won!";
            clock_on = 0;
            won = 1;
        }
    } else if (!count_pairs()) {
        if (lesson >= 0)
            msg = "No more matches! Take it back with Undo (C).";
        else
            stuck = 1;
        s_tune(t_stuck);
    }
}

static void switches(uint32_t k)      /* also on the title screen */
{
    if (k & JC_PAD_0) {               /* effects off: what still sounds dies away within a second */
        sound_on ^= 1;
        tune = 0;
        s_take();
    }
    if (k & JC_PAD_6) {               /* music on: from its beginning */
        music_on ^= 1;
        music();
    }
    if (k & K_TUNE && extras) {       /* at once to be heard, also if the music was off */
        tune_choice = (tune_choice + 1) % (TUNES + 1);
        if (tune_choice == TUNES)
            playing_tune = 0;
        music_on = 1;
        music();
    }
    if (k & (JC_PAD_0 | JC_PAD_6 | K_TUNE))
        save_settings();
}

/* ---- who made what ---- */
static void about(void)
{
    static const struct { const char *text; uint8_t y, colour; } t[] = {
        { "A B O U T   J A G J O N G G", 14, 1 },
        { "Scott Dowdle", 28, 2 }, { "game layout, feature set,", 38, 0 }, { "play testing and bug finding,", 47, 0 },
        { "wrangling (of Claude)", 56, 0 },
        { "Claude (Anthropic)", 68, 2 }, { "program, music, sounds and turtle", 78, 0 },
        { "Game design, boards and tiles", 90, 2 },
        { "KMahjongg by the KDE Games team:", 100, 0 },
        { "Mathias Mueller, Mauricio Piacentini,", 109, 0 },
        { "Christian Krippendorf, alchark and others", 118, 0 },
        { "Tiles: Raquel Ravanini, Robert Buchholz,", 127, 0 }, { "James L. Hammons, Eugene Trounev", 136, 0 },
        { "Two-player game inspired by", 148, 2 }, { "Shanghai, published by Activision", 158, 0 },
        { "Development tools for the Jaguar", 170, 2 }, { "Budfolk: compilers, linker and emulator", 180, 0 },
        { "with Moira, libco, Dear ImGui and SDL", 189, 0 },
        { "Also: Inkscape, Pillow, Python, MiSTer", 198, 0 },
        { "Free software, GNU GPL version 2 or later", 210, 2 }, { "Press B", 222, 1 } };
    static const uint16_t colour[] = { WHITE, YELLOW, CYAN };
    int i;
    hide_all();
    s_tick();
    felt(0);
    for (i = 0; i < (int)(sizeof t / sizeof t[0]); i++)
        center(t[i].text, t[i].y, colour[t[i].colour]);
    pic(dowdle_pix, 44, 44, 10, 14);
    pic(claude_pix, 36, 24, 266, 26);
    show();
    while (!(keys() & (JC_PAD_A | JC_PAD_B | JC_PAD_C | JC_PAD_PAUSE | JC_PAD_OPTION)))
        ;
    s_tick();
}

static void options_screen(void);

/* ---- the title: a turtle with a shell of real tiles swims, a gleam runs over the shell ---- */
#define SHELL 52
#define SHELL_X 88
#define SHELL_Y 74
#define MENU_Y 212
static const struct { const char *text; int x, y; uint32_t key; } title_menu[] = {
    { "Tutorial", 22, MENU_Y, K_TUTOR }, { "Two players", 92, MENU_Y, K_TWO }, { "Layouts", 180, MENU_Y, JC_PAD_8 },
    { "High scores", 244, MENU_Y, JC_PAD_9 }, { "Options", 104, MENU_Y + 13, JC_PAD_OPTION },
    { "About", 180, MENU_Y + 13, K_ABOUT } };
#define TITLE_MENU 6

static void turtle(int frame, const uint8_t *face, int gleam)         /* gleam: where the light is on the shell */
{
    static const uint8_t row[][4] = {                                  /* level, y, first x, number of tiles */
        { 0, 0, 2, 6 }, { 0, 2, 0, 8 }, { 0, 4, 0, 8 }, { 0, 6, 2, 6 }, { 1, 1, 4, 4 }, { 1, 3, 2, 6 }, { 1, 5, 4, 4 },
        { 2, 2, 4, 4 }, { 2, 4, 4, 4 }, { 3, 3, 6, 2 } };
    static const int8_t swing[8] = { 0, 2, 3, 2, 0, -2, -3, -2 };
    int a = swing[frame & 7], b = swing[(frame + 2) & 7], i, k, n = 0;
    pic(t_tail_pix, 32, 16, 62, 115 + a);
    pic(t_hind_pix, 40, 32, 92 - b, 52 + a);
    pic(t_hind2_pix, 40, 32, 92 - b, 162 - a);
    pic(t_front_pix, 56, 48, 172 + a, 38 + b);
    pic(t_front2_pix, 56, 48, 172 + a, 160 - b);
    pic(frame % 24 < 2 ? t_head2_pix : t_head_pix, 64, 56, 224 + (b >> 1), 94);
    for (i = 0; i < 10; i++) {
        mouse_poll();
        for (k = 0; k < row[i][3]; k++, n++) {
            int x = row[i][2] + k * 2, y = row[i][1], z = row[i][0], at = x + y - gleam;
            int set = at == 0 || at == 1 ? SELECTED : z + 1;
            list[n] = (uint32_t)(set * 42 + face[n]) << 20 | (uint32_t)(SHELL_X + x * 9 - z * LIFT) << 10 |
                      (uint32_t)(SHELL_Y + y * 12 - z * LIFT);
        }
    }
    draw_list(n);
}

static void title_words(void)
{
    int i;
    if (logo_pix)
        pic(logo_pix, 240, 60, 40, 10);
    for (i = 0; i < TITLE_MENU; i++)
        print(title_menu[i].text, title_menu[i].x, title_menu[i].y, WHITE);
    if (in_collection())
        print("Hold *#: menu", 12, MENU_Y + 13, WHITE);
}

static void title_picture(int frame, const uint8_t *face)
{
    static const uint8_t star[][2] = { { 46, 14 }, { 262, 18 }, { 140, 12 }, { 98, 44 }, { 224, 46 }, { 178, 24 } };
    int i = frame / 6 % 6;
    felt(0);
    turtle(frame, face, frame % 40);
    title_words();
    pic(stars_pix + (frame % 6 == 2 || frame % 6 == 3 ? 512 : 0), 16, 16, star[i][0], star[i][1]);
    if (frame & 4)
        center("Press B to play", 200, YELLOW);
    show();
}

/* ---- nobody touches the title: its words fade, the turtle walks off to the right, a board is shown, the turtle comes back
 * from the left and stops at its place, the words appear again ---- */
static int demo_x, demo_y;

static int demo_over(void)            /* any button, or the pointer is moved */
{
    return pending || px != demo_x || py != demo_y;
}

#define NO_GLEAM (-9)
#define APART(c) (((c) | (uint32_t)(c) << 16) & 0x07C0F83Fu)           /* the three colours with room between them */

static int fade_words(int frame, const uint8_t *face, int in)          /* 1 = broken off */
{
    static const struct { int16_t x, y, w, h; } part[] = { { 40, 10, 240, 60 }, { 20, MENU_Y, 296, 24 } };
    int step, i, x, y, turn;
    painted = NONE;                   /* the picture with the words is kept in the place of the background */
    felt(0);
    turtle(frame, face, NO_GLEAM);
    if (in) {
        show();                       /* now it stands there without the words, no longer as a sprite */
        walk_img = 0;
        hide(0);
        felt(0);
        turtle(frame, face, NO_GLEAM);
    }
    title_words();
    copy_data(GROUND, buffer(), 38400);
    if (!in)
        show();
    felt(0);
    turtle(frame, face, NO_GLEAM);    /* and the one without them in the hidden buffer */
    for (step = 0; step < 16; step++) {                                /* four times a quarter of the lines, not from the top */
        int part_of = in ? (step >> 2) * 2 + 2 : 6 - (step >> 2) * 2;  /* eighths of the words */
        turn = (step & 1) * 2 + (step >> 1 & 1);                       /* to the bottom, that would look like a curtain */
        for (i = 0; i < 2; i++)
            for (y = part[i].y + turn; y < part[i].y + part[i].h; y += 4) {
                uint32_t at = (uint32_t)y * 640 + (uint32_t)part[i].x * 2;
                const uint16_t *with = (const uint16_t *)(GROUND + at), *without = (const uint16_t *)(buffer() + at);
                volatile uint16_t *to = (volatile uint16_t *)(front() + at);
                for (x = part[i].w; x > 0; x--, with++, without++, to++)
                    if (*with != *without) {
                        uint32_t b = APART(*without), d = APART(*with) - b, v = b << 3;
                        if (part_of & 1)
                            v += d;
                        if (part_of & 2)
                            v += d << 1;
                        if (part_of & 4)
                            v += d << 2;
                        if (part_of & 8)
                            v += d << 3;
                        v = v >> 3 & 0x07C0F83Fu;
                        *to = (uint16_t)(v | v >> 16);
                    }
                idle();
                if (demo_over())
                    return 1;
            }
    }
    return 0;
}

static int walk(int frame, const uint8_t *face, int from, int to)      /* returns the last step, or -1 = broken off */
{
    int i, first = 1;
    uint32_t next = GROUND;
    painted = NONE;
    walk_from = walk_x = from;
    walk_to = to;
    for (;;) {
        canvas = next;                /* a picture of the turtle alone: 0 lets the felt be seen */
        plain_box(canvas, 0, WALK_Y, 320, WALK_H, 0);
        turtle(frame, face, NO_GLEAM);
        canvas = 0;
        if (first)
            walk_start = jc_fields();
        walk_img = next + WALK_Y * 640;
        walk_tick(jc_fields());
        for (i = 0; i < 2; i++) {     /* until the other picture is no longer shown */
            ticked = 0;
            while (!ticked)
                idle();
        }
        if (first) {                  /* the empty felt under the sprite; its buffer is free from now on */
            felt(0);
            show();
            first = 0;
        }
        if (demo_over())
            return -1;
        if (walk_x >= to)
            return frame;
        next = next == GROUND ? buffer() : GROUND;
        frame = (frame + 1) & 7;
        frame += 32;                  /* eyes open */
    }
}

static int show_board(void);
static uint32_t title_time = 60;      /* seconds until the title shows a board; the tests make it shorter */

static uint32_t title(void)           /* returns the button that ended it */
{
    uint32_t since = jc_fields();     /* the last sign of a player */
    int x = px, y = py;
    uint8_t face[SHELL];
    uint32_t k = 0;
    int i, frame = 0;
    for (i = 0; i < SHELL; i++)
        face[i] = (uint8_t)rnd(42);
    title_picture(frame, face);
    music();
    pointer = 1;
    while (!(k & (JC_PAD_B | JC_PAD_A | JC_PAD_C | JC_PAD_8 | K_TWO | K_TUTOR))) {
        title_picture(++frame, face);
        k = keys();
        if (k & JC_PAD_B)
            for (i = 0; i < TITLE_MENU; i++)
                if (click_y >= title_menu[i].y - 3 && click_y < title_menu[i].y + 10 && click_x >= title_menu[i].x - 6 &&
                    click_x < title_menu[i].x + len(title_menu[i].text) * 6 + 6)
                    k = title_menu[i].key;
        if (k & JC_PAD_2)
            k = K_TWO;
        if (k & JC_PAD_7)
            k = K_TUTOR;
        switches(k);
        if (k & JC_PAD_9)
            high_scores();
        if (k & (JC_PAD_1 | K_ABOUT))
            about();
        if (k & JC_PAD_OPTION)
            options_screen();
        if (k || px != x || py != y)
            since = jc_fields();
        else if (jc_fields() - since >= title_time * fps && frame % 40 >= 32 && frame % 24 > 1) {      /* no gleam now */
            demo_x = px;
            demo_y = py;
            pointer = 0;
            hide(5);
            if (!fade_words(frame, face, 0) && walk(frame, face, 0, 262) >= 0) {
                walk_img = 0;
                hide(0);
                if (!show_board() && (i = walk(32, face, -292, 0)) >= 0 && !fade_words(i, face, 1))
                    frame = i;
            }
            walk_img = 0;
            hide_all();
            pending = 0;              /* the button has only called the title */
            pointer = 1;
            since = jc_fields();
        }
        x = px;
        y = py;
    }
    return k;
}

/* ---- drop-down menus and the question when no pair is left ---- */
struct item { const char *text, *name; uint32_t key; int *value; };   /* name of the button on the pad */
static const struct item game_menu[] = {                              /* in the order of KMahjongg's menus */
    { "New game", "3", JC_PAD_3, 0 }, { "Play this board again", "7", JC_PAD_7, 0 },
    { "Choose a layout...", "8", JC_PAD_8, 0 }, { "Two players...", "", K_TWO, 0 },
    { "Mix the tiles (-300)", "2", JC_PAD_2, 0 }, { "High scores", "9", JC_PAD_9, 0 }, { "Pause", "Pause", JC_PAD_PAUSE, 0 },
    { "Exit this game...", "", K_EXIT, 0 } },
    options_menu[] = {
    { "Turn the board", "5", JC_PAD_5, 0 }, { "Magnifier", "4", JC_PAD_4, &lens_on }, { "Music", "6", JC_PAD_6, &music_on },
    { "Sound effects", "0", JC_PAD_0, &sound_on }, { "Tiles, background...", "", K_GROUND, 0 },
    { "Next tune", "", K_TUNE, 0 },
    { "All options...", "Option", JC_PAD_OPTION, 0 } },
    help_menu[] = {
    { "Tutorial", "", K_TUTOR, 0 }, { "Buttons and mouse", "Pause", JC_PAD_PAUSE, 0 }, { "About JagJongg", "", K_ABOUT, 0 } },
    stuck_menu[] = {
    { "Mix the rest (-300)", "2", JC_PAD_2, 0 }, { "Take moves back", "C", JC_PAD_C, 0 },
    { "This board from the start", "7", JC_PAD_7, 0 }, { "New game", "3", JC_PAD_3, 0 },
    { "Another layout...", "8", JC_PAD_8, 0 }, { "Title screen", "", K_TITLE, 0 } },
    exit_menu[] = {
    { "No, go on playing", "A", K_NO, 0 }, { "This board from the start", "7", JC_PAD_7, 0 },
    { "New game", "3", JC_PAD_3, 0 }, { "Another layout...", "8", JC_PAD_8, 0 }, { "Title screen", "", K_TITLE, 0 } },
    won_menu[] = {
    { "New game", "3", JC_PAD_3, 0 }, { "Play this board again", "7", JC_PAD_7, 0 },
    { "Another layout...", "8", JC_PAD_8, 0 }, { "High scores", "9", JC_PAD_9, 0 }, { "Title screen", "", K_TITLE, 0 } },
    sure_menu[] = {
    { "No, go on playing", "A", K_NO, 0 }, { "Yes", "", K_YES, 0 } };
#define MENU_W 196
#define ROW 13

/* Shows a menu over the board and returns the button of the chosen line, 0 = closed. The picture without the menu stays
 * in the other buffer. The clock goes on, as the board can be seen. */
static int menu_limit;                /* fields after which a menu closes by itself, 0 = never */

static uint32_t menu(const struct item *it, int n, int x, int y, const char *head)
{
    int limit = menu_limit;
    int i, at = NONE, top = y + (head ? 22 : 5), h = n * ROW + (head ? 27 : 8), done = 0;
    uint32_t k = 0, buf;
    while (flying)
        idle();
    blink_stop();
    for (i = 0; i < 5; i++)
        hide((uint32_t)i);
    buf = buffer();
    copy_picture(front());
    box(buf, x + 4, y + 4, MENU_W, h, 0x0043u);
    box(buf, x, y, MENU_W, h, YELLOW);
    box(buf, x + 2, y + 1, MENU_W - 4, h - 2, 0x0086u);
    idle();
    if (head)
        print(head, x + MENU_W / 2 - len(head) * 3, y + 8, YELLOW);
    for (i = 0; i < n; i++) {
        print(it[i].text, x + 12, top + i * ROW, WHITE);
        if (it[i].value)
            print(*it[i].value ? "on" : "off", x + 120, top + i * ROW, CYAN);
        print(it[i].name, x + MENU_W - 12 - len(it[i].name) * 6, top + i * ROW, GREY);
    }
    show();
    while (!done) {
        int now = NONE;
        uint32_t own = it == game_menu ? K_GAME : it == options_menu ? K_OPTS : it == help_menu ? K_HELP : 0, over;
        k = keys();
        if (limit && !k && !--limit) {
            k = 0;
            break;
        }
        clock_tick();
        over = bar_key(px, py) & K_MENUS;
        if (!k && over && own && over != own) {           /* along the menu line: the next menu */
            k = over;
            break;
        }
        if (k & (JC_PAD_STAR | JC_PAD_HASH)) {                         /* the pointer goes from line to line */
            i = at == NONE ? (k & JC_PAD_HASH ? 0 : n - 1) : (at + (k & JC_PAD_HASH ? 1 : n - 1)) % n;
            point_at(x + 60, top + i * ROW + 3);
            k = 0;
        }
        if (px >= x && px < x + MENU_W && py >= top - 3 && py < top - 3 + n * ROW)
            now = (py - top + 3) / ROW;
        if (now != at) {
            if (at != NONE)
                print_to(front(), it[at].text, x + 12, top + at * ROW, WHITE);
            if (now != NONE)
                print_to(front(), it[now].text, x + 12, top + now * ROW, YELLOW);
            at = now;
        }
        if (k & JC_PAD_B) {
            uint32_t b = bar_key(click_x, click_y);
            k = 0;
            done = 1;
            if (click_x >= x && click_x < x + MENU_W && click_y >= top - 3 && click_y < top - 3 + n * ROW)
                k = it[(click_y - top + 3) / ROW].key;
            else if (click_x >= x && click_x < x + MENU_W && click_y >= y && click_y < y + h)
                done = 0;             /* on the heading or the frame */
            else if (b != own)
                k = b;                /* another word of the menu line */
        } else if (k & (JC_PAD_A | (it == stuck_menu ? 0 : JC_PAD_C))) {
            k = 0;
            done = 1;
        } else if (k)
            done = 1;
    }
    show();
    return k;
}

static uint32_t menus(uint32_t k)     /* opens the menu that is wanted; one may lead to the other */
{
    while (k & K_MENUS) {
        s_tick();
        k = k & K_GAME ? menu(game_menu, 8, 4, BAR_H, 0) : k & K_HELP ? menu(help_menu, 3, 92, BAR_H, 0) :
            menu(options_menu, 7, duel ? 4 : 40, BAR_H, 0);
    }
    return k;
}

/* A question in the middle. The pointer goes to the first answer (at = 0: "no") or, so that a hasty click does nothing,
 * to the heading (at = -1). Returns one of the answers, 0 = none. */
static uint32_t ask(const struct item *it, int n, const char *head, int at)
{
    uint32_t k, all = 0;
    int i;
    for (i = 0; i < n; i++)
        all |= it[i].key;
    s_tick();
    point_at(160, at < 0 ? 80 : 95);
    k = menu(it, n, 60, 70, head) & all & ~K_NO;
    s_tick();
    return k;
}

static int sure(const char *head) { return ask(sure_menu, 2, head, 0) == K_YES; }

/* ---- the options ---- */
static const char *const speed_name[] = { "", "slow", "normal", "fast" };
static const struct { const char *head, *text, *name; uint32_t key; int y; } option[] = {
    { "Sound", "Music", "6", JC_PAD_6, 38 }, { 0, "Tune", "", K_TUNE, 48 }, { 0, "Sound effects", "0", JC_PAD_0, 58 },
    { "Board", "Default board", "8", JC_PAD_8, 81 }, { 0, "New game deals", "7", JC_PAD_7, 91 },
    { "Looks", "Tiles", "", K_GROUND, 114 }, { 0, "Background", "9", JC_PAD_9, 124 },
    { 0, "Seen from", "5", JC_PAD_5, 134 }, { 0, "Magnifier", "4", JC_PAD_4, 144 },
    { "Play", "Clock and high scores", "1", JC_PAD_1, 167 }, { 0, "Pointer speed", "3", JC_PAD_3, 177 },
    { 0, "Two players: a turn", "2", JC_PAD_2, 187 } };
#define OPTIONS 12

static void options(uint32_t k)       /* 4 and 5, also in the game */
{
    if (k & JC_PAD_4)
        lens_on ^= 1;
    if (k & JC_PAD_5) {
        view = (view + 1) & 3;
        if (board_shown) {
            s_land();
            if (lesson < 0)
                place_board();
            else
                arrange();
            draw();
        }
    }
    if (k & (JC_PAD_4 | JC_PAD_5))
        save_settings();
}

static const char *option_value(uint32_t key)
{
    static const char *const corner[] = { "lower right", "lower left", "upper left", "upper right" };
    static char number[16];
    switch (key) {
    case JC_PAD_6: return music_on ? "on" : "off";
    case JC_PAD_0: return sound_on ? "on" : "off";
    case JC_PAD_4: return lens_on ? "on" : "off";
    case JC_PAD_5: return corner[view];
    case JC_PAD_3: return speed_name[speed];
    case JC_PAD_1: return timer_on ? "on" : "off";
    case JC_PAD_8: return layouts[layout].name;
    case JC_PAD_7: return next_name[next_mode];
    case JC_PAD_9: return ground_name[ground];
    case K_GROUND: return set_name[tile_set];
    case K_TUNE: return tune_name[tune_choice];
    }
    add(addnum(number, turn_time[turn_choice]), " seconds");
    return number;
}

/* ---- the background: a click shows it at once ---- */
#define SET_Y 188
#define PLACE_X(i) ((i) < PLAIN ? 8 + (i) * 62 : 20 + ((i) - PLAIN) % 8 * 36)
#define PLACE_Y(i) ((i) < PLAIN ? 30 : 92 + ((i) - PLAIN) / 8 * 28)
#define PLACE_W(i) ((i) < PLAIN ? 56 : 28)
#define PLACE_H(i) ((i) < PLAIN ? 36 : 20)

static void choose_ground(void)
{
    static const uint8_t sample[10] = { 0, 4, 9, 13, 18, 22, 27, 32, 34, 38 };
    static const char *const name[PLAIN] = { "Felt", "Coat", "Ember", "Twilight", "Night" };
    static const uint8_t set_x[SETS + 1] = { 34, 88, 142, 220, 255 };
    int i, want;
    uint32_t k;
    hide_all();
    for (;;) {
        copy_ground();
        print("Looks", 6, BAR_Y, YELLOW);
        print("Back", 290, BAR_Y, YELLOW);
        add(add(add(line, set_name[tile_set]), " / "), ground_name[ground]);
        center(line, BAR_Y, WHITE);
        for (i = 0; i < GROUNDS; i++) {
            plain_box(buffer(), PLACE_X(i) - 2, PLACE_Y(i) - 2, PLACE_W(i) + 4, PLACE_H(i) + 4, i == ground ? YELLOW : GREY);
            paint_ground(buffer(), i, PLACE_X(i), PLACE_Y(i), PLACE_W(i), PLACE_H(i));
            idle();
            if (i < PLAIN)
                print(name[i], PLACE_X(i) + 28 - len(name[i]) * 3, 72, i == ground ? YELLOW : WHITE);
        }
        for (i = 0; i < 10; i++)
            list[i] = (uint32_t)((i & 3) * 42 + sample[i]) << 20 | (uint32_t)(65 + i * 19) << 10 | 154;
        draw_list(10);
        for (i = 0; i < SETS; i++)
            print(set_name[i], set_x[i], SET_Y, i == tile_set ? YELLOW : extras || !i ? WHITE : GREY);
        center("Click one to see it.   B  go back", 206, WHITE);
        if (saving())
            center(on_card ? "Saving to the card..." : "Saving to the cartridge...", 218, WHITE);
        show();
        i = saving();
        do {
            k = keys();
            if (i && !saving()) {     /* the ground again in the place of the message */
                uint32_t y;
                for (y = 216; y < 230; y++) {
                    jc_gpu_call(JC_GPU_copy, front() + y * 640, GROUND + y * 640, 160u);
                    mouse_poll();
                }
                i = 0;
            }
        } while (!k);
        i = ground;
        want = tile_set;
        if (k & JC_PAD_5)
            want = (tile_set + 1) % SETS;
        else if (k & JC_PAD_B) {
            int at = -1, n;
            for (n = 0; n < SETS; n++)
                if (click_y >= SET_Y - 5 && click_y < SET_Y + 12 && click_x >= set_x[n] - 5 &&
                    click_x < set_x[n] + len(set_name[n]) * 6 + 5) {
                    want = n;
                    at = ground;
                }
            for (n = 0; n < GROUNDS; n++)
                if (click_x >= PLACE_X(n) - 3 && click_x < PLACE_X(n) + PLACE_W(n) + 3 && click_y >= PLACE_Y(n) - 3 &&
                    click_y < PLACE_Y(n) + PLACE_H(n) + (n < PLAIN ? 14 : 3))
                    at = n;
            if (at < 0)
                break;
            i = at;
        } else if (k & (JC_PAD_7 | JC_PAD_STAR))
            i = (ground + GROUNDS - 1) % GROUNDS;
        else if (k & (JC_PAD_9 | JC_PAD_HASH))
            i = (ground + 1) % GROUNDS;
        else if (k & (JC_PAD_A | JC_PAD_C | JC_PAD_OPTION | JC_PAD_PAUSE))
            break;
        s_take();
        if (want != tile_set && extras) {
            tile_set = want;
            load_set();
            save_settings();
        }
        if (i != ground) {
            ground = i;
            if (ground == COAT)
                print_to(front(), "Painting...", 127, 218, WHITE);
            save_settings();
        }
    }
    s_tick();
}

static void options_screen(void)
{
    int i, save_seen;
    uint32_t k;
    hide_all();
    point_at(160, 210);               /* on "go back" */
    s_tick();
    for (;;) {
        felt(0);
        center("O P T I O N S", 14, YELLOW);
        for (i = 0; i < OPTIONS; i++) {
            if (option[i].head)
                print(option[i].head, 40, option[i].y - 11, CYAN);
            print(option[i].name, 52, option[i].y, GREY);
            print(option[i].text, 70, option[i].y, WHITE);
            print(option_value(option[i].key), 206, option[i].y, YELLOW);
        }
        center("Click a line to change it.   B  go back", 209, WHITE);
        save_seen = saving();
        if (save_seen)
            center(on_card ? "Saving to the card..." : "Saving to the cartridge...", 223, RED);
        show();
        do
            k = keys();
        while (!k && (!save_seen || saving()));
        if (!k)
            continue;
        if (k & JC_PAD_B)
            for (i = 0; i < OPTIONS; i++)
                if (click_y >= option[i].y - 1 && click_y < option[i].y + 9 && click_x >= 40 && click_x < 290)
                    k = option[i].key;
        if (k & (JC_PAD_A | JC_PAD_B | JC_PAD_C | JC_PAD_OPTION | JC_PAD_PAUSE))
            break;
        options(k);
        switches(k);
        if (k & JC_PAD_1)
            timer_on ^= 1;
        if (k & JC_PAD_2)
            turn_choice = (turn_choice + 1) & 7;
        if (k & JC_PAD_3)
            speed = speed % 3 + 1;
        if (k & JC_PAD_7)
            next_mode = (next_mode + 1) % 3;
        if (k & JC_PAD_8) {
            choose();
            hide_all();
            point_at(120, 84);
        }
        if (k & (JC_PAD_9 | K_GROUND)) {
            choose_ground();
            hide_all();
            point_at(120, k & K_GROUND ? 117 : 127);
        }
        save_settings();
        if (!(k & JC_PAD_0))
            s_tick();
    }
    s_tick();
}

/* ---- the break: the board is hidden and the clock stands still ---- */
static void pause_screen(void)
{
    char *p;
    hide_all();
    s_tick();
    felt(0);
    center("P A U S E", 24, YELLOW);
    p = addnum(add(line, "Tiles "), g.left);
    p = addnum(add(p, "    Pairs "), count_pairs());
    if (timer_on && !duel)
        addtime(add(p, "    Time "), clock / fps);
    center(line, 40, WHITE);
    print("D-pad  pointer", 46, 66, WHITE);
    print("B      take / match", 46, 78, WHITE);
    print("A      deselect", 46, 90, WHITE);
    print("C      undo", 46, 102, WHITE);
    print("* #    to a free tile", 46, 114, WHITE);
    print("Option options", 46, 126, WHITE);
    print("1  hint (-20)", 186, 66, WHITE);
    print("2  mix (-300)", 186, 78, WHITE);
    print("3  new game", 186, 90, WHITE);
    print("4  magnifier", 186, 102, WHITE);
    print("5  turn the board", 186, 114, WHITE);
    print("6  music", 186, 126, WHITE);
    print("0  sound effects", 186, 138, WHITE);
    print("7  this board again", 186, 150, WHITE);
    print("8  choose a layout", 186, 162, WHITE);
    print("9  high scores", 186, 174, WHITE);
    print("* and # together: title screen", 70, 190, WHITE);
    print("Mouse: left button takes,", 26, 150, WHITE);
    print("right button deselects", 26, 162, WHITE);
    print("or takes back", 26, 174, WHITE);
    center("Press Pause or B to go on", 206, YELLOW);
    show();
    while (!(keys() & (JC_PAD_PAUSE | JC_PAD_B)))
        ;
    s_tick();
}

static void aside(void (*screen)(void))                                /* another screen for a while: the clock stands */
{
    int was_on = clock_on, x = px, y = py;
    clock_on = board_shown = 0;
    screen();
    hide_all();
    point_at(x, y);
    if (lesson < 0)
        place_board();
    else
        arrange();
    draw();
    board_shown = 1;
    clock_on = was_on;
}

static void asides(uint32_t k)
{
    if (k & JC_PAD_OPTION)
        aside(options_screen);
    if (k & JC_PAD_PAUSE)
        aside(pause_screen);
    if (k & K_GROUND)
        aside(choose_ground);
    if (k & JC_PAD_9)
        aside(high_scores);
    if (k & K_ABOUT)
        aside(about);
}

static void click(int t)              /* B or the left mouse button on tile t */
{
    if (t == NONE)
        return;
    if (!is_free(t)) {
        s_thud();
        return;
    }
    if (sel != NONE && t != sel && take(sel, t)) {
        clear_marks();
        s_match();
        s_tune(t_match);
        judge();
    } else if (t == sel) {
        sel = NONE;
        s_tick();
    } else {                          /* no match: go on with this one, as KMahjongg does */
        if (sel == NONE)
            s_take();
        else
            s_thud();
        sel = t;
        hint_a = hint_b = NONE;
    }
    draw();
}

/* ---- the reward: banner, fanfare and a rain of tiles, until a button says what to do next ---- */
#define LEAVE (JC_PAD_C | JC_PAD_3 | JC_PAD_7 | JC_PAD_8 | K_TWO | K_TUTOR | K_END | K_TITLE)

static char question[32];
static int new_rank;                  /* the score of the board just cleared is not saved yet; its rank */

static void store_score(void)
{
    latest = add_score(playing, clock / fps, cheats);
    new_rank = 0;
}

static void saving_screen(void)       /* until the chip has it; then it is read again */
{
    int wait;
    hide_all();
    for (wait = 0; wait < 2; wait++) {
        felt(0);
        pic(cart_pix, 48, 40, 136, 62);
        center(!wait ? on_card ? "Saving to the card..." : "Saving to the cartridge..." : chip_right() ? "Saved." : on_card ? "The card has not kept it!" : "The cartridge has not kept it!", 116,
               wait ? WHITE : RED);
        if (!wait)
            center("Please do not switch the Jaguar off.", 132, WHITE);
        show();
        if (!wait)
            while (saving())
                keys();
        else
            for (wait = 1; wait < 50; wait++)
                keys();
    }
}

static void offer_score(void)         /* KMahjongg asks, too: OK = remember, Cancel = forget */
{
    static const struct item save_menu[] = { { "Yes, save it", "", K_YES, 0 }, { "No, forget it", "", K_NO, 0 } };
    uint32_t k;
    add(addnum(add(line, "Save this score? Rank "), new_rank), "");
    for (k = 0; k < 32; k++)
        question[k] = line[k];
    s_tick();
    point_at(160, 95);                /* on "yes" */
    menu_limit = 1200;                /* without an answer it is saved after 20 seconds */
    k = menu(save_menu, 2, 60, 70, question);
    menu_limit = 0;
    if (k & K_NO) {
        new_rank = 0;
        return;
    }
    store_score();
    saving_screen();
    aside(high_scores);
}

static uint32_t won_keys(uint32_t k)  /* switches at once; returns the buttons that end the show */
{
    if (new_rank && k & ~(uint32_t)(JC_PAD_0 | JC_PAD_6 | JC_PAD_4 | JC_PAD_5)) {
        offer_score();
        if (k & JC_PAD_B) {           /* then: what next? */
            click_x = 160;
            click_y = 200;
        }
    }
    if (k & JC_PAD_B) {
        uint32_t b = bar_key(click_x, click_y);
        k = b ? b : duel ? JC_PAD_3 : K_EXIT;                          /* anywhere else: what next? */
    }
    k = menus(k);
    if (k & K_EXIT)
        k = ask(won_menu, 5, "What next?", -1);
    switches(k);
    if (!(k & LEAVE)) {
        options(k);
        asides(k);
    }
    return k & LEAVE;
}

static int turns(int p) { int n = player[p].pairs + player[p].missed; return n ? n : 1; }

static void draw_score(int y)         /* two players: the table */
{
    int i;
    print("Time   Pairs  Missed", 132, y, WHITE);
    for (i = 1; i <= 2; i++) {
        uint32_t c = i == 1 ? YELLOW : CYAN;
        addnum(add(line, "Player "), i);
        print(line, 62, y + i * 13, c);
        addtime(line, player[i].time / fps);
        print(line, 156 - len(line) * 6, y + i * 13, c);
        addnum(line, player[i].pairs);
        print(line, 200 - len(line) * 6, y + i * 13, c);
        addnum(line, player[i].missed);
        print(line, 248 - len(line) * 6, y + i * 13, c);
    }
}

static void won_picture(int rank)     /* what stands behind the banner and the rain */
{
    char *p;
    hide_all();
    msg = "You won!";
    compose(0);
    if (duel) {
        uint32_t a = player[1].time * (uint32_t)turns(2), b = player[2].time * (uint32_t)turns(1);   /* average time */
        center(a < b ? "P L A Y E R   1" : b < a ? "P L A Y E R   2" : "P L A Y E R S   1   A N D   2", 50,
               b < a ? CYAN : YELLOW);
        draw_score(146);
    } else {
        p = add(add(line, layouts[playing].name), " cleared");
        if (timer_on)
            addtime(add(p, " in "), clock / fps);
        center(line, 146, WHITE);
        if (rank >= 0) {
            addnum(add(line, "Score "), score_of(playing, clock / fps, cheats));
            center(line, 160, WHITE);
        }
        if (rank == 1)
            center("Excellent! You have a new high score!", 176, YELLOW);
        else if (rank > 0)
            center("Well done! You made it to the high score list!", 176, YELLOW);
    }
    center(duel ? "B play again     C back" : "Press B to go on", 194, WHITE);
    show();
}

static uint32_t celebrate(void)
{
    static const uint8_t wave[16] = { 0, 1, 2, 4, 6, 8, 9, 10, 10, 10, 9, 8, 6, 4, 2, 1 };
    int i, t, rank = -1, drop[3], face[3], x[3];
    uint32_t k = 0;
    sel = hint_a = hint_b = NONE;
    if (!duel) {
        if (timer_on && !recorded)
            rank = new_rank = rank_of(playing, clock / fps, cheats);
        recorded = 1;
    }
    won_picture(rank);
    fanfare();
    for (i = 0; i < 3; i++) {
        drop[i] = 236;
        face[i] = x[i] = 0;
    }
    for (t = 0; !k; t++) {
        uint32_t pressed = keys();
        k = won_keys(pressed);
        if (new_rank && t >= 400 && !k) {                              /* nobody has pressed anything: ask */
            offer_score();
            pressed = 1;
        }
        if (k)
            break;
        if (pressed)                  /* there may have been a menu or another screen */
            won_picture(rank);
        for (i = 0; i < 3; i++) {
            drop[i] += 2 + i;
            if (drop[i] >= 236) {
                drop[i] = BAR_H;
                x[i] = 8 + i * 104 + (int)rnd(72);
                face[i] = (int)rnd(42);
            }
            spr((uint32_t)i, tile_pic(4, face[i]), 24, 27, x[i], drop[i]);
        }
        spr(3, (uint32_t)banner_pix, 240, 56, 40, 70 + wave[t >> 2 & 15]);
    }
    for (i = 0; i < 4; i++)
        hide((uint32_t)i);
    if (fanfare_end)
        music();
    msg = "You won!";
    won = 0;
    return k;
}

/* ---- the board of the title's show: taken apart and put together again, each time another one ---- */
static int demo_wait(int fields)
{
    uint32_t start = jc_fields();
    while (!demo_over() && jc_fields() - start < (uint32_t)fields)
        idle();
    return demo_over();
}

static void fly(int a, int b, int out)
{
    int i;
    while (flying)
        idle();
    for (i = 0; i < 2; i++) {
        int t = i ? b : a;
        flyer[i].x1 = tx(t);
        flyer[i].y = ty(t);
        flyer[i].x0 = sx(t) < 148 ? -24 : 320;                         /* the nearer edge */
        flyer[i].img = tile_image(i, g.z[t], g.face[t]);
    }
    fly_out = out;
    fly_start = jc_fields();
    flying = 1;
}

static void demo_pair(int a, int b, int in)
{
    g.left += in ? 2 : -2;
    if (in) {
        g.alive[a] = g.alive[b] = 1;
        fly(a, b, 0);
        compose(0);                   /* with the two, while they are still on their way */
        while (flying)
            idle();
        show();
        hide(0);
        hide(1);
    } else {
        g.alive[a] = g.alive[b] = 0;
        compose(0);
        while (flying)
            idle();
        fly(a, b, 1);
        fly_tick(fly_start);          /* they stand where they were when the picture without them comes */
        show();
    }
}

static int show_board(void)           /* 1 = broken off */
{
    static int which = -1, step;      /* 71 layouts, a prime number: with any step all have their turn before one comes again */
    int i, over, was_playing = playing;
    if (which < 0) {
        which = (int)rnd((uint32_t)layout_count);
        step = 1 + (int)rnd((uint32_t)(layout_count - 1));
    } else
        which = (which + step) % layout_count;
    demo = 1;
    playing = which;
    deal_layout();
    compose(0);
    show();
    over = demo_wait(120);
    for (i = 0; i < solution_n && !over; i += 2) {
        demo_pair(solution[i], solution[i + 1], 0);
        over = demo_over();
    }
    over = over || demo_wait(60);
    for (i = solution_n - 2; i >= 0 && !over; i -= 2) {
        demo_pair(solution[i], solution[i + 1], 1);
        over = demo_over();
    }
    over = over || demo_wait(180);
    while (flying)
        idle();
    hide_all();
    playing = was_playing;
    demo = g.left = 0;
    return over;
}

#define HINT_COST 1                   /* times 20 points, as in KMahjongg */
#define MIX_COST 15

/* ---- playing: the buttons that mean the same in a game and in a lesson ---- */
static void play(uint32_t k)
{
    int a, b;
    if (k & JC_PAD_B)
        click(tile_at(click_x - ox, click_y - oy));
    if (k & (JC_PAD_STAR | JC_PAD_HASH) && g.left) {                   /* the pointer jumps to the next free tile */
        static int at;
        at = cycle(hover != NONE ? hover : at < g.n ? at : 0, k & JC_PAD_HASH ? 1 : -1);
        fx = (sx(at) + 5) * 16;
        fy = (sy(at) + 8) * 16;
        s_tick();
    }
    if (k & JC_PAD_A && (sel != NONE || hint_a != NONE)) {
        sel = hint_a = hint_b = NONE;
        s_tick();
        draw();
    }
    if (k & JC_PAD_C) {
        if (undo(&a, &b)) {
            clear_marks();
            clock_on = lesson < 0;
            s_tune(t_undo);
            draw();
        } else
            s_thud();
    }
    if (k & JC_PAD_1 && lesson < 0 && g.left && !count_pairs())
        stuck = 1;
    if (k & JC_PAD_1 && find_hint(hint_no, &hint_a, &hint_b)) {
        hint_no++;
        if (lesson < 0)
            cheats += HINT_COST;
        sel = NONE;
        s_tune(t_hint);
        draw();
        compose(0);                   /* the hidden buffer: the same without the pair */
        blink = 1;
    }
    options(k);
    switches(k);
}

static uint32_t next_keys(void)       /* one field of a game or lesson; a click on the menu becomes its button */
{
    uint32_t b, k = keys();
    blink_field();
    look();
    clock_tick();
    if (k & JC_PAD_B && (b = bar_key(click_x, click_y)) != 0)
        k = (k & ~(uint32_t)JC_PAD_B) | b;
    return menus(k);
}

/* ---- the tutorial ---- */
static void start_lesson(int which)
{
    const struct lesson *l = &lessons[which];
    uint8_t t[LESSON_TILES][3];
    int i, k, right = 0, bottom = 0;
    lesson = which;
    for (i = 0; i < l->n; i++) {
        for (k = 0; k < 3; k++)
            t[i][k] = l->t[i][k];
        if (t[i][0] > right)
            right = t[i][0];
        if (t[i][1] > bottom)
            bottom = t[i][1];
    }
    load_tiles((const uint8_t (*)[3])t, l->n);
    for (i = 0; i < l->n; i++) {
        g.alive[i] = 1;
        g.face[i] = l->t[i][3];
        solution[i] = l->solution[i];
    }
    g.left = solution_n = l->n;
    g.undo_n = 0;
    ox = 160 - (right * 9 + 18) / 2;
    oy = 148 - (bottom * 12 + 24) / 2;
    lens_x = 264;
    lens_y = 122;
    arrange();
    clear_marks();
    draw();
}

static void back_to_game(int was_on)   /* after something else was played in between */
{
    hide_all();
    clear_marks();
    tune = 0;
    place_board();
    if (!g.left)
        msg = "You won!";
    draw();
    pointer = board_shown = 1;
    clock_on = was_on;
}

static void tutorial(int in_game)     /* a game that is under way is kept */
{
    int was_on = clock_on;
    keep_game();
    hide_all();
    clock_on = 0;
    start_lesson(0);
    pointer = board_shown = 1;
    for (;;) {
        uint32_t k = next_keys();
        int to_lesson = lesson;
        if (k & JC_PAD_B && !g.left)
            k = JC_PAD_9;
        if (k & JC_PAD_9)
            to_lesson++;
        if (k & JC_PAD_7 && lesson)
            to_lesson--;
        if (k & K_END || to_lesson >= lesson_count)
            break;
        if (to_lesson != lesson || k & JC_PAD_3) {
            s_take();
            start_lesson(to_lesson);
        } else {
            play(k & ~(uint32_t)(JC_PAD_7 | JC_PAD_9));
            asides(k & (JC_PAD_OPTION | JC_PAD_PAUSE | K_GROUND));
        }
    }
    s_take();
    lesson = -1;
    give_back_game();
    if (in_game)
        back_to_game(was_on);
    else
        board_shown = 0;
}

/* ---- two players, after the challenge game of Shanghai: they take turns with one mouse or pad (or one each), a turn is
 * one pair. Between the turns the board is covered. The times add up; who is too slow loses the turn. The smaller time
 * wins (the average per turn, as one may have had a turn more). ---- */
static int duel_setup(void)           /* 1 = start, 0 = back */
{
    hide_all();
    board_shown = clock_on = 0;
    point_at(160, 180);               /* on "Press B to start", not on an option */
    pointer = 1;
    for (;;) {
        uint32_t k;
        felt(0);
        center("T W O   P L A Y E R S", 20, YELLOW);
        center("Take turns: each turn is one pair.", 42, WHITE);
        center("After it the board is covered until the", 54, WHITE);
        center("other player clicks. Your times add up,", 66, WHITE);
        center("and the faster player wins.", 78, WHITE);
        center("No pair when the time is up: turn lost!", 90, WHITE);
        print("8  Board", 60, 120, YELLOW);
        print(picked || !next_mode ? layouts[layout].name : next_mode == 1 ? "Next board" : "Random", 186, 120, YELLOW);
        print("5  Time for a turn", 60, 136, YELLOW);
        add(addnum(line, turn_time[turn_choice]), " seconds");
        print(line, 186, 136, YELLOW);
        center("Press B to start", 176, WHITE);
        center("C  back", 192, WHITE);
        show();
        do {
            k = keys();
            switches(k);
        } while (!(k & (JC_PAD_B | JC_PAD_A | JC_PAD_C | JC_PAD_5 | JC_PAD_8)));
        if (k & JC_PAD_B) {
            if (click_y >= 117 && click_y < 132)
                k = JC_PAD_8;
            else if (click_y >= 132 && click_y < 148)
                k = JC_PAD_5;
            else if (click_y >= 189 && click_y < 204)
                return 0;
            else
                return 1;
        }
        if (k & (JC_PAD_A | JC_PAD_C))
            return 0;
        if (k & JC_PAD_5) {
            turn_choice = (turn_choice + 1) & 7;
            save_settings();
            s_tick();
        }
        if (k & JC_PAD_8)
            choose();
    }
}

static void cover(int before, int missed, int mixed)                   /* the board is hidden: over to the other one */
{
    uint32_t c = duel == 1 ? YELLOW : CYAN, k;
    int wait;
    char *p;
    hide_all();
    board_shown = 0;
    felt(0);
    if (before) {
        p = addnum(add(line, "Player "), before);
        if (missed)
            add(p, " was too slow and loses the turn.");
        else
            add(addnum(add(p, " took a pair in "), (int)((clock + fps / 2) / fps)), " s.");
        center(line, 34, before == 1 ? YELLOW : CYAN);
    }
    if (mixed)
        center("No pair was left: the tiles have been mixed.", 50, WHITE);
    draw_score(76);
    addnum(add(line, "Tiles left: "), g.left);
    center(line, 126, WHITE);
    addnum(add(line, "Player "), duel);
    add(line + len(line), ", it is your turn!");
    center(line, 156, c);
    center("When you are ready: click or press B.", 172, WHITE);
    show();
    for (wait = 0; wait < 30; wait++) /* a hasty second click does not count */
        switches(keys());
    do {
        k = keys();
        switches(k);
    } while (!(k & JC_PAD_B));
}

static int duel_game(void)            /* returns 1 to play again */
{
    int i, before = 0, missed = 0, mixed = 0;
    uint32_t k;
    deal_board();
    for (i = 1; i <= 2; i++)
        player[i].time = 0, player[i].pairs = player[i].missed = 0;
    duel = 1;
    for (;;) {
        uint32_t limit = turn_time[turn_choice] * fps;
        pointer = 1;
        cover(before, missed, mixed);
        clear_marks();
        clock = 0;
        draw();
        clock = 0;
        s_take();
        board_shown = clock_on = 1;
        i = g.left;
        while (g.left == i && clock < limit) {
            k = next_keys();
            if (k & K_END && sure("End the game for two?")) {
                clock_on = duel = 0;
                return 0;
            }
            asides(k & (JC_PAD_PAUSE | JC_PAD_OPTION | K_GROUND));
            if (k)
                play(k & (JC_PAD_B | JC_PAD_A | JC_PAD_STAR | JC_PAD_HASH | JC_PAD_0 | JC_PAD_4 | JC_PAD_5 | JC_PAD_6));
        }
        clock_on = 0;
        if (clock > limit)
            clock = limit;
        missed = g.left == i;
        mixed = 0;
        if (missed) {
            player[duel].missed++;
            s_tune(t_stuck);
        } else
            player[duel].pairs++;
        player[duel].time += clock;
        if (g.left && !count_pairs())
            mixed = shuffle();
        if (!g.left || !count_pairs())
            break;
        before = duel;
        duel = 3 - duel;
    }
    for (i = 0; i < g.n; i++)
        g.alive[i] = 0;
    won = 1;
    k = celebrate();
    duel = 0;
    return (k & JC_PAD_3) != 0;
}

static void two_players(int in_game)  /* then back to the title or to the game that was under way */
{
    int was_on = clock_on, was_layout = layout, was_playing = playing, was_picked = picked, was_recorded = recorded;
    uint32_t was_clock = clock, was_cheats = cheats;
    keep_game();
    while (duel_setup() && duel_game())
        ;
    duel = won = stuck = 0;
    give_back_game();
    clock = was_clock;
    recorded = was_recorded;
    cheats = was_cheats;
    if (in_game) {
        layout = was_layout;
        playing = was_playing;
        picked = was_picked;
        save_settings();
        back_to_game(was_on);
    } else {
        hide_all();
        board_shown = clock_on = 0;
    }
}

static int cannot_mix;

static void single_game(void)         /* one game after the other; go_back() leads to the title */
{
    new_game();
    for (;;) {
        uint32_t k;
        int asked = 1, under_way;     /* asked: the player has chosen from a list of what to do */
        if (won)
            k = celebrate();
        else if (stuck) {
            stuck = 0;
            k = ask(stuck_menu, 6, cannot_mix ? "These tiles cannot be mixed" : "No more matches!", -1);
            cannot_mix = 0;
        } else {
            k = next_keys();
            asked = 0;
        }
        if (k & K_EXIT) {
            k = ask(exit_menu, 5, "Leave this game?", 0);
            asked = 1;
        }
        if (!k)
            continue;
        if (k & K_TITLE)
            go_back();
        under_way = !asked && g.left && g.left < g.n;                  /* nothing is thrown away without a question */
        if (under_way && k & JC_PAD_3 && !sure("Give up for a new game?"))
            continue;
        if (under_way && k & JC_PAD_7 && !sure("Start this board again?"))
            continue;
        play(k);
        asides(k);
        if (k & JC_PAD_2 && g.left) {
            clear_marks();
            tune = 0;
            s_rattle();
            if (shuffle())
                cheats += MIX_COST;
            else
                cannot_mix = 1;
            judge();
            draw();
        }
        if (k & JC_PAD_3)
            new_game();
        if (k & JC_PAD_7) {           /* the same deal again: the clock goes on, so that trying out is not free; */
            if (recorded)             /* after a win it starts anew, but the score does not count */
                clock = cheats = 0;
            restart();
            clear_marks();
            s_rattle();
            draw();
            pointer = board_shown = clock_on = 1;
        }
        if (k & JC_PAD_8) {
            int was_on = clock_on, was_layout = layout, was_picked = picked, chosen = choose();
            if (chosen && !under_way)
                new_game();
            else {
                back_to_game(was_on);
                if (chosen && sure("Give up for a new game?"))
                    new_game();
                else {
                    layout = was_layout;
                    picked = was_picked;
                    save_settings();
                }
                won = !g.left;
            }
        }
        if (k & K_TUTOR) {
            tutorial(1);
            won = !g.left;
        }
        if (k & K_TWO) {
            two_players(1);
            won = !g.left;
        }
    }
}

int main(void)
{
    uint32_t k;
    jc_init();
    load_all();
    load_extras();
    for (k = 0; k < 64; k++)          /* not the same boards each time the power comes on */
        rng = rng * 31 + chip_get((int)k);
    if (!rng)
        rng = 1;
    if (!(*(volatile uint16_t *)0xF14002 & 16))
        fps = 50;                     /* PAL */
    if (mark_place()) {               /* the title was chosen, or * and # were pressed, whatever was on */
        if (new_rank) {               /* not answered yet: saving is the default */
            store_score();
            latest = -1;
        }
        walk_img = canvas = 0;
        flying = blink = duel = won = stuck = cannot_mix = board_shown = clock_on = 0;
        lesson = -1;
        tune = 0;
        clear_marks();
        hide_all();
        s_tick();
    }
    for (;;) {                        /* what is chosen on the title leads back to it */
        at_title = 1;
        k = title();
        at_title = reset_wanted = 0;
        if (k & K_TUTOR)
            tutorial(0);
        else if (k & K_TWO)
            two_players(0);
        else if (!(k & JC_PAD_8) || choose())
            single_game();
    }
}
