/* main.c - the menu of the OverDrive collection for the Atari Jaguar: the games as cartridges in the snow, the chosen one large in the middle. Shares code with JagJongg,
 * so it is GPL-2.0-or-later too. games.h (made by build.py) says where the games lie; launch.s loads one and starts it. */
#include <stdint.h>
#include "gfx.h"
#include "mouse.h"
#include "joyport.h"
#include "gamedrive.h"
#include "sounds.h"
#include "games.h"
#include "save.h"
#include "known.h"

extern const uint8_t back_pix[], cards_pix[], light_pix[], pointer_pix[];
extern const uint32_t snd_tick[], snd_pluck[];
void launch(const uint32_t *game);

#define WHITE  0xFFFFu
#define YELLOW 0xF83Fu
#define LIGHT  0xD6B4u
#define CYAN   0x47FFu
#define CW 128
#define CH 100
#define CX 96
#define CY 60
#define SW 76                         /* its neighbours */
#define SH 60
#define SY 74
#define LEFT_X 4
#define RIGHT_X 240
#define DIRS (JC_PAD_UP | JC_PAD_DOWN | JC_PAD_LEFT | JC_PAD_RIGHT)

int chosen, mode, shown;                     /* for the tests: mode 1 = the menu can be used */
uint32_t gamedrive;                   /* version, 0: none */
static int card, plain;                /* plain: a page of text, no snow */
static int reading_n, in_list, back = 1, px = 160, py = 200, moved, clicked, pointer_on, buttons_held, repeat, music_on = 1;
extern int result;
static int key_works;
static uint32_t held, pending, seed = 2026;

static uint32_t buffer(int b) { return JC_DRAM_scr + (uint32_t)b * 153600u; }

/* ---- snow: single pixels in the picture that is shown; what lies under a flake is put back before it moves ---- */
#define FLAKES 70
static struct { int x, y, dy, sway; volatile uint16_t *at; uint16_t under; } flake[FLAKES];
static int snowing;
static int any(int n) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16 & 0x7FFF) % (uint32_t)n); }
static int on_card(int x, int y)
{
    return (y >= CY && y < CY + CH && x >= CX && x < CX + CW) ||
           (y >= SY && y < SY + SH && (x < LEFT_X + SW || x >= RIGHT_X));
}
static void snow_off(void)
{
    int i;
    for (i = FLAKES - 1; i >= 0; i--)
        if (flake[i].at) {
            *flake[i].at = flake[i].under;
            flake[i].at = 0;
        }
    snowing = 0;
}
static void snow(void)
{
    static int wind;
    uint32_t base = buffer(back ^ 1);
    int i;
    if (!snowing)
        return;
    for (i = FLAKES - 1; i >= 0; i--)
        if (flake[i].at)
            *flake[i].at = flake[i].under;
    wind++;
    for (i = 0; i < FLAKES; i++) {
        int x, y, turn = (wind + flake[i].sway) & 127;
        flake[i].y += flake[i].dy;
        flake[i].x += (turn < 64 ? turn - 32 : 96 - turn) >> 2;
        if (flake[i].y >= 238 * 16) {
            flake[i].y = 12 * 16;
            flake[i].x = any(318) * 16;
        }
        x = flake[i].x >> 4;
        y = flake[i].y >> 4;
        flake[i].at = 0;
        if (x < 0 || x > 319 || on_card(x, y) || y >= 184)
            continue;
        flake[i].at = (volatile uint16_t *)(base + (uint32_t)y * 640) + x;
        flake[i].under = *flake[i].at;
        *flake[i].at = flake[i].dy > 9 ? 0xFFFFu : 0xBDEEu;
    }
}

/* ---- pads, mouse ---- */
static int clamp(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }
static int ticked;
static void tick(void)
{
    static uint32_t last;
    uint32_t now, hit, f = jc_fields();
    int dx, dy, b;
    if (f == last)
        return;
    last = f;
    snow();
    mouse_field();
    now = (not_a_pad(0) ? 0 : jc_pad(0)) | (not_a_pad(1) ? 0 : pad2());
    hit = now & ~held;
    if (now & DIRS && now == held) {
        if (++repeat >= 24) {
            hit |= now & DIRS;
            repeat = 12;
        }
    } else
        repeat = 0;
    held = now;
    b = mouse_read(&dx, &dy);
    if (dx || dy) {
        px = clamp(px + dx * 2, 319);
        py = clamp(py + dy * 2, 237);
        moved = pointer_on = 1;
    }
    if (b & ~buttons_held & 1)
        clicked = pointer_on = 1;
    buttons_held = b;
    if (hit & DIRS && pointer_on) {
        pointer_on = 0;
        jc_gpu_call(JC_GPU_hide, 1u);
    }
    if (pointer_on)
        jc_gpu_call(JC_GPU_spr, 1u, (uint32_t)pointer_pix, 20u, 26u, (uint32_t)px, (uint32_t)py);
    pending |= hit;
    ticked = 1;
}
static void idle(void) { mouse_poll(); tick(); }
static uint32_t keys(void)
{
    uint32_t k;
    ticked = 0;
    while (!ticked)
        idle();
    k = pending;
    pending = 0;
    return k;
}

/* ---- drawing ---- */
static uint32_t room[18];             /* words for Tom must begin at a multiple of 4 */
static void print(const char *s, int x, int y, uint32_t colour)        /* x < 0: around 160 */
{
    char *to = (char *)(((uint32_t)room + 3) & ~3u);
    int i;
    for (i = 0; s[i] && i < 60; i++)
        to[i] = s[i];
    to[i] = 0;
    if (x < 0)
        x = 160 - i * 3;
    jc_gpu_call(JC_GPU_print, buffer(back), (uint32_t)to, (uint32_t)x + 1, (uint32_t)y + 1, colour);
}
static void drive_line(void)
{
    static const char digit[] = "0123456789ABCDEF";
    char s[52] = "GameDrive ";
    const char *more = card ? ", card found: all games save" : ", no card: only JagJongg saves";
    int n = 10;
    if (!gamedrive)
        return;
    if (gamedrive >> 28)
        s[n++] = digit[gamedrive >> 28];
    s[n++] = digit[gamedrive >> 24 & 15];
    s[n++] = '.';
    s[n++] = digit[gamedrive >> 20 & 15];
    s[n++] = digit[gamedrive >> 16 & 15];
    while (*more)
        s[n++] = *more++;
    s[n] = 0;
    print(s, -1, 222, CYAN);
}
static int total(void);
static void card_small(int c, int x);
static void card_big(int c, int w, int h, int x, int y, int rows);
static void title_line(void);
static void reading_line(void);
static int before(int g) { return g ? g - 1 : total() - 1; }             /* the games stand in a circle */
static int after(int g) { return g < total() - 1 ? g + 1 : 0; }
/* The chosen cartridge goes back over the console, smaller and smaller, then down into the slot: what is below SLOT_Y is not drawn. */
#define SLOT_Y 160
#define PATCH_Y (CY + 83)
#define ZOOMS 5
static int power;                     /* the light on the console */
int with_patch;                       /* the chosen game is wanted with its patch (also for the tests) */
static int step_;                     /* 0: it stands in front; 1 to ZOOMS: smaller; then 4 pixels deeper each time */
#define STEPS (ZOOMS + 5)
static void big_card(void)
{
    static const uint8_t w[ZOOMS] = { 120, 112, 104, 100, 96 }, h[ZOOMS] = { 94, 88, 81, 78, 75 }, bottom[ZOOMS] = { 158, 156, 154, 154, 156 };
    int k = step_ > ZOOMS ? ZOOMS - 1 : step_ - 1, y;
    if (!step_) {
        card_big(chosen, CW, CH, CX, CY, CH);
        return;
    }
    y = bottom[k] - h[k] + (step_ > ZOOMS ? (step_ - ZOOMS) * 4 : 0);
    card_big(chosen, w[k], h[k], 160 - w[k] / 2, y, SLOT_Y - y < h[k] ? SLOT_Y - y : h[k]);
}
static void ready_lines(void);
static void version_lines(void);
static int patch_of(int c);
/* what: 0 the row, 1 a cartridge on its way, 2 the card is being read, 3 a game from the card is in the console, 4 with the patch or without? */
static void patch_sign(int what)       /* on the lower part of the cartridge, while it stands in front */
{
    int x, y;
    if (step_ || what == 2 || with_patch || patch_of(chosen - GAMES) < 0)
        return;
    for (y = 0; y < 13; y++) {
        volatile uint16_t *p = (volatile uint16_t *)(buffer(back) + (uint32_t)((PATCH_Y + y) * 320 + 108) * 2u);
        for (x = 0; x < 104; x++)
            p[x] = !y || y == 12 || !x || x == 103 ? 0xF83Fu : 0x0081u;
    }
    print("Patch Available", -1, PATCH_Y + 3, YELLOW);
}
static void draw(int what)
{
    uint32_t i, to = buffer(back);
    for (i = 0; i < 153600; i += 25600) {
        jc_gpu_call(JC_GPU_copy, to + i, (uint32_t)back_pix + i, 6400u);
        idle();
    }
    big_card();
    patch_sign(what);
    idle();
    card_small(before(chosen), LEFT_X);
    card_small(after(chosen), RIGHT_X);
    if (power)
        jc_gpu_call(JC_GPU_pic, buffer(back), (uint32_t)light_pix, 24u, 14u, 148u, 176u);
    print("Winter 2026 - " VERSION, -1, 50, LIGHT);
    if (what == 4) {
        version_lines();
        return;
    }
    if (what == 3) {
        ready_lines();
        if (result == 1 && key_works)
            return;                   /* its third line is used */
    } else if (what == 2)
        reading_line();
    else {
        title_line();
        if (!what)
            print(card ? "Left, right   B: play   Option: list   C: help" : "Left, right: choose   B: play   C: help", -1, 213, LIGHT);
    }
    drive_line();
}
static void show(void)
{
    snow_off();
    JC_CTL[0] = (uint32_t)back;
    while (JC_CTL[2] != (uint32_t)back)
        mouse_poll();
    back ^= 1;
    shown = chosen;
    snowing = !plain;
}
static void sfx(const uint32_t *s, uint32_t len, uint32_t step, uint32_t vol) { jc_gpu_call(JC_GPU_sfx, 4u, (uint32_t)s, len, step, vol * 9u >> 4); }          /* a little over half: a real one was too loud for a television */
static void music(void) { jc_gpu_call(JC_GPU_music, music_on ? JC_DRAM_song : 0u, 46u); }

/* The game chosen last, in memory below the programs: still there when a game comes back (for one from the card a sum of
 * its name); anything else there counts as none.
 * [2]: the sum of its label, which lies behind the game then; [3]: it was started, so its cartridge is still in the console. */
#define PLAYED 0x504C4159u
#define LAST ((volatile uint32_t *)0x3FF0u)
static void power_on(void);
#include "import.h"
#include "cards.h"
#include "help.h"

static void title_line(void)
{
    static char s[NAME];
    int c = chosen - GAMES;
    if (c < 0) {
        print(game_text[chosen], -1, 204, WHITE);
        return;
    }
    length = 0;
    title_of(c, s, extras(CARTS[c].name)[0] ? 28 : 36);
    add(s);
    add("  ");
    add_n((uint32_t)c + 1);
    add("/");
    add_n((uint32_t)carts_n);
    add(extras(CARTS[c].name));
    put(-1, 204, WHITE);
}


static void wait(int n) { while (n--) keys(); }
static void reading_line(void)
{
    length = 0;
    add("Reading the card ... ");
    if (reading_n)
        add_n((uint32_t)reading_n);
    put(-1, 204, YELLOW);
}
static void reading(void)
{
    if (plain != 1 || in_list) {      /* not while the label of a game that comes back is shown */
        int n = carts_n, was = chosen;
        reading_n = n;
        carts_n = 0;                  /* only the built-in games are drawn */
        if (in_list) {
            page("Reading the card again");
            add_n((uint32_t)n);
            add(" games");
            put(-1, 100, WHITE);
        } else {
            chosen = chosen < GAMES ? chosen : 0;
            draw(2);
        }
        show();
        chosen = was;
        carts_n = n;
    }
}
static void read_again(void)
{
    in_list = 1;
    chosen = 0;
    know_card(0, 1);
    in_list = 0;
}
static void power_show(void);
static void power_on(void)            /* the light, then the label fills the screen: the game starts from there */
{
    draw(1);
    jc_gpu_call(JC_GPU_music, 0u, 0u);
    show();
    wait(12);
    power = 1;
    sfx(snd_tick, LEN_TICK, 0x18000u, 110);
    draw(1);
    show();
    wait(24);
    grow();
    wait(25);
    power_show();
}
#include "power.h"
static void put_in(void)
{
    sfx(snd_tick, LEN_TICK, 0x8000u, 90);
    for (step_ = 1; step_ <= STEPS; step_++) {
        draw(1);
        show();
        wait(2);
    }
    step_ = STEPS;
    sfx(snd_pluck, LEN_PLUCK, 0x182C4u, 150);         /* it is in */
    wait(20);
}
static void take_out(void)            /* out of the console and back to its place in the row */
{
    sfx(snd_pluck, LEN_PLUCK, 0x10000u, 150);
    for (step_ = STEPS - 1; step_ >= 0; step_--) {
        if (!step_)
            with_patch = 0;              /* in the row it is the original again */
        draw(step_ ? 1 : 0);
        show();
        wait(step_ ? 2 : 0);
    }
    step_ = 0;
    sfx(snd_tick, LEN_TICK, 0x10000u, 90);
}

int main(void)
{
    int i, came;
    if (LAST[0] == 0x57323036u && LAST[1] < GAMES)
        chosen = (int)LAST[1];
    jc_init();
    save_begin(0);
    card = save_place == SAVE_ON_CARD;
    gamedrive = gd_version();
    chips_home();
    for (i = 0; i < FLAKES; i++) {
        flake[i].x = any(318) * 16;
        flake[i].y = (12 + any(226)) * 16;
        flake[i].dy = 5 + any(9);
        flake[i].sway = any(128);
    }
    came = LAST[0] == 0x57323036u && LAST[3] == PLAYED;
    if (came && LAST[1] >= GAMES)     /* a game from the card: its label was kept, so it can be shown before the card has been read */
        came = card && label_back(LAST[2]);
    LAST[3] = 0;                      /* after a reset in the menu nothing is in the console */
    if (came) {
        plain = 1;
        label_full(LAST[1] >= GAMES ? SLOT_AT(0) + 8 : label_at(chosen));
    } else
        draw(card ? 2 : 0);
    show();
    if (!came)
        music();
    if (card) {
        int seen = chosen < GAMES && LAST[1] < GAMES;
        know_card(came, 0);
        for (i = 0; i < carts_n; i++)
            if (LAST[0] == 0x57323036u && (LAST[1] & ~0x40000000u) == (name_sum(CARTS[i].name) & ~0x40000000u)) {
                chosen = GAMES + i;
                seen = 1;
                with_patch = came && LAST[1] != name_sum(CARTS[i].name) && patch_of(i) >= 0;
            }
        if (came && !seen) {          /* not on the card any more */
            came = plain = 0;
            music();
        }
        if (!came) {
            draw(0);
            show();
        }
    } else if (came)
        wait(40);
    if (came) {                       /* the way of power_on() and put_in(), backwards */
        power = 1;
        step_ = STEPS;
        shrink();
        wait(20);
        power = 0;
        sfx(snd_tick, LEN_TICK, 0xC000u, 110);
        draw(1);
        show();
        music();
        wait(24);
        take_out();
    }
    pending = 0;
    held = ~0u;                       /* what is held from the game before does not count */
    for (;;) {
        uint32_t k;
        int was = chosen, go;
        mode = 1;
        k = keys();
        go = (k & JC_PAD_B) != 0;
        if (k & JC_PAD_LEFT)
            chosen = before(chosen);
        if (k & JC_PAD_RIGHT)
            chosen = after(chosen);
        if (k & (JC_PAD_UP | JC_PAD_DOWN) && carts_n)
            chosen = other_letter(chosen, k & JC_PAD_DOWN ? 1 : -1);
        if (clicked && on_card(px, py)) {     /* a click on a neighbour brings it to the middle, there it starts */
            if (px < CX)
                chosen = before(chosen);
            else if (px >= RIGHT_X)
                chosen = after(chosen);
            else
                go = 1;
        }
        moved = clicked = 0;
        if (k & JC_PAD_6) {
            music_on ^= 1;
            music();
        }
        if (k & JC_PAD_A && chosen >= GAMES && chosen == was && *extras(CARTS[chosen - GAMES].name)) {
            snow_off();
            plain = 1;
            show_sheets(CARTS[chosen - GAMES].name);
            plain = 0;
            draw(0);
            show();
        }
        if (k & JC_PAD_C || (k & JC_PAD_OPTION && card)) {
            snow_off();
            plain = 1;
            if (k & JC_PAD_C)
                help(-1);
            else
                files();
            plain = 0;
            if (!(k & JC_PAD_C) && from_list >= 0) {
                chosen = GAMES + from_list;
                go = 1;
            }
            draw(0);
            show();
            was = chosen;
        }
        if (chosen != was) {
            sfx(snd_tick, LEN_TICK, 0x10000u, 90);
            draw(0);
            show();
        }
        if (go && patch_of(chosen - GAMES) >= 0 && !which_version(chosen - GAMES)) {
            draw(0);
            show();
            pending = 0;
            continue;
        }
        if (go) {
            put_in();
            LAST[0] = 0x57323036u;
            LAST[1] = game_id(chosen);
            if (chosen >= GAMES) {
                play_card(chosen - GAMES);
                path[1] = 0;          /* the list begins at the top again */
                take_out();
                pending = 0;
                continue;
            }
            LAST[3] = PLAYED;
            power_on();
            gd_keep();
            launch(game_at[chosen]);
        }
    }
}
