/* main.c - JagSwarm on the Jaguar: screen, stars, sounds, pad. The rules are in game.c, the drawing in gfx.jc (Tom). */
#include <stdint.h>
#include "gfx.h"
#include "game.h"
#include "build/tables.h"
#include "sounds.h"
#include "../overdrive/collection.h"
#include "../overdrive/save.h"

struct theme { const uint8_t *sprites, *beam; const uint16_t *icon; const uint8_t *big, *boss; };                               /* the look: more of them can be added here */
extern const uint8_t bugs_sprites[], bugs_beam[], bugs_big[], bugs_boss[], logo_pix[];
static const struct theme theme[] = { { bugs_sprites, bugs_beam, bugs_icon, bugs_big, bugs_boss } };
static const struct theme *look = theme;

#define WHITE 0xFFFFu
#define YELLOW 0xF83Fu
#define CYAN 0x07FFu
#define RED 0xF80Au
#define SCREEN ((volatile uint16_t *)JC_DRAM_scr)

/* ---- text: the font reads whole longwords ---- */
static uint32_t line_room[14];
static char *const line = (char *)line_room;
static int length;
static void str(const char *s) { while (*s && length < 52) line[length++] = *s++; line[length] = 0; }
static void num(int v, int digits)
{
    int i;
    for (i = digits - 1; i >= 0; i--, v /= 10)
        line[length + i] = (char)('0' + v % 10);
    length += digits;
    line[length] = 0;
}
static void put(int x, int y, uint32_t colour)
{
    jc_gpu_call(JC_GPU_print, (uint32_t)line_room, (uint32_t)(x < 0 ? 160 - length * 3 : x), (uint32_t)y, colour);
    length = 0;
}
static void box(int x, int y, int w, int h, uint32_t colour)
{
    int i, k;
    for (k = 0; k < h; k++) {
        volatile uint16_t *p = SCREEN + (y + k) * 320 + x;
        for (i = 0; i < w; i++)
            *p++ = (uint16_t)colour;
    }
}

/* ---- stars: a star is only drawn on black and only taken away where it still is ---- */
#define STARS 56
#define SKY 20
static struct { int16_t x; uint16_t colour, *at; int y, dy; } star[STARS];
static volatile uint16_t *row[TALL];
static void stars(int speed)          /* 256 = normal */
{
    int i, dy;
    for (i = STARS; i > 0; i--) {
        volatile uint16_t *p = star[i - 1].at;
        uint16_t c = star[i - 1].colour;
        int y = star[i - 1].y;
        if (p && *p == c)
            *p = 0;
        dy = star[i - 1].dy;
        y += speed == 256 ? dy : (int16_t)dy * (int16_t)speed >> 8;
        if (y >= TALL * 256) {
            y -= (TALL - SKY) * 256;
            star[i - 1].x = (int16_t)((star[i - 1].x * 5 + 77) % 320);
        }
        star[i - 1].y = y;
        p = row[y >> 8] + star[i - 1].x;
        if (!*p)
            *p = c;
        else
            p = 0;
        star[i - 1].at = (uint16_t *)p;
    }
}
static void new_stars(void)
{
    int i;
    for (i = 0; i < STARS; i++) {
        star[i].x = (int16_t)(i * 97 % 320);
        star[i].y = (SKY + i * 61 % (TALL - SKY)) * 256;
        star[i].dy = 60 + i % 4 * 70;
        star[i].colour = star_colour[i % 5];
        star[i].at = 0;
    }
    for (i = 0; i < TALL; i++)
        row[i] = SCREEN + i * 320;
}

/* ---- sounds ---- */
extern const uint32_t snd_shot[], snd_hit[], snd_kill[], snd_boom[], snd_beam[], snd_taken[], snd_free[], snd_double[], snd_dive[], snd_wave[], snd_life[], snd_over[], snd_prize[], snd_perfect[], snd_power[], snd_shield[], snd_alarm[];
static void sfx(int voice, const uint32_t *s, uint32_t length_, uint32_t vol)
{
    jc_gpu_call(JC_GPU_sfx, (uint32_t)voice, (uint32_t)s, length_, 0x10000u, vol * 9u >> 4);          /* a little over half: too loud for a television before */
}
/* The tunes are square waves and sound far louder than their number says: they stay near the music. */
static void sounds(int e)
{
    static int beam_at, kill_voice;
    if (e & E_SHOT) sfx(0, snd_shot, LEN_SHOT, 60);
    if (e & E_KILL) sfx(1 + (kill_voice ^= 1), snd_kill, LEN_KILL, 85);
    else if (e & E_HIT) sfx(1, snd_hit, LEN_HIT, 70);
    if (e & E_DIVE) sfx(3, snd_dive, LEN_DIVE, 45);
    if (e & E_BEAM) {
        if (beam_at-- <= 0) {
            sfx(4, snd_beam, LEN_BEAM, 55);
            beam_at = LEN_BEAM * 60 / 22050 - 1;
        }
    } else
        beam_at = 0;
    if (e & E_TAKEN) sfx(5, snd_taken, LEN_TAKEN, 65);
    if (e & E_FREE) sfx(5, snd_free, LEN_FREE, 65);
    if (e & E_DOUBLE) sfx(5, snd_double, LEN_DOUBLE, 65);
    if (e & (E_DEAD | E_LOST)) sfx(5, snd_boom, LEN_BOOM, 105);
    if (e & E_POWER) sfx(4, snd_power, LEN_POWER, 65);
    if (e & E_SHIELD) sfx(4, snd_shield, LEN_SHIELD, 75);
    if (e & E_BOOM) sfx(3, snd_boom, LEN_BOOM, 80);
    if (e & E_BOSS) sfx(4, snd_perfect, LEN_PERFECT, 62);
    if (e & E_WAVE && IS_BOSS(g.wave)) sfx(5, snd_alarm, LEN_ALARM, 60);
    else if (e & E_WAVE) sfx(5, snd_wave, LEN_WAVE, 52);
    if (e & E_PRIZE) sfx(4, snd_prize, LEN_PRIZE, 60);
    if (e & E_PERFECT) sfx(4, snd_perfect, LEN_PERFECT, 62);
    if (e & E_LIFE) sfx(5, snd_life, LEN_LIFE, 65);
    if (e & E_OVER) sfx(5, snd_over, LEN_OVER, 62);
}

#define MUSIC_VOL 45                  /* 256 = as written: it stays behind the effects */
static int music_on = 1;
#define SAVE_FILE "/JAGSWARM.SAV"
#define SAVE_ID 0x5301u               /* another number when the meaning changes */
struct save { int32_t high; uint32_t music_on, spare[4]; };
static void remember(void)            /* written only when something is new */
{
    struct save s = { 0 };
    s.high = g.high;
    s.music_on = (uint32_t)music_on;
    save_store(SAVE_FILE, SAVE_ID, &s, sizeof s);
}
static void recall(void)
{
    struct save s;
    save_begin(!in_collection());
    if (save_load(SAVE_FILE, SAVE_ID, &s, sizeof s)) {
        g.high = s.high;
        music_on = s.music_on != 0;
    }
}
static void music(int on) { jc_gpu_call(JC_GPU_music, on ? JC_DRAM_song : 0u, (uint32_t)(music_on ? MUSIC_VOL : 0)); }
static void loudness(int vol) { jc_gpu_call(JC_GPU_loudness, (uint32_t)(music_on ? vol : 0)); }

/* ---- sprites ---- */
static uint32_t list[60 * 3 + 1];
static uint32_t *entry;
static void add(int picture, int x, int y)        /* the middle of it, 1/256 pixel */
{
    entry[0] = (uint32_t)picture << 9;
    entry[1] = (uint32_t)((x >> 8) - 8);
    entry[2] = (uint32_t)((y >> 8) - 8);
    entry += 3;
}
static void none(void) { entry[0] = 1; entry += 3; }

static void show(int playing)
{
    int i, wing = g.clock >> 3 & 1, tall = 0, bx = 0, by = 0;
    uint32_t beam = 0;
    entry = list;
    if (playing) {
        static const uint8_t first[4] = { 0, 2, 4, 6 };
        const struct bug *b = g.bug;
        uint32_t *e = entry;
        int rest = g.clock >> 4 & 1, k;
        for (i = BUGS; i > 0; i--, b++, e += 3) {
            if (b->state <= WAIT) {
                e[0] = 1;
                continue;
            }
            if (b->state == BLAST)
                k = F_BLAST + (b->t >> 2);
            else
                k = F_BUG + ((first[b->type == QUEEN && b->hp == 1 && !g.bonus ? 3 : b->type] + (b->state == FORM ? rest : wing)) << 4) +
                    ((b->turn + 2048) >> 12 & 15);
            e[0] = (uint32_t)k << 9;
            e[1] = (uint32_t)(b->px - 8);
            e[2] = (uint32_t)(b->py - 8);
        }
        entry = e;
    } else
        for (i = 0; i < BUGS; i++)
            none();
    for (i = 0; i < SHOTS; i++)
        if (playing && g.shot[i].on) add(F_SHOT + ((g.shot[i].on - 1) & 15), g.shot[i].x, g.shot[i].y); else none();
    for (i = 0; i < ENEMY_SHOTS; i++)
        if (playing && g.bomb[i].on) add(F_ENEMY_SHOT, g.bomb[i].x, g.bomb[i].y); else none();
    if (playing && g.capsule)
        add(F_CAPSULE + (g.capsule - 1) * 2 + (g.clock >> 3 & 1), g.capx, g.capy);
    else
        none();
    if (playing && g.captive >= C_HELD)
        add(F_CAPTIVE + ((g.cturn + 2048) >> 12 & 15), g.cx, g.cy);
    else
        none();
    if (playing && g.lost)
        add(F_BLAST + ((BLAST_TIME - g.lost) >> 2), g.lost_x, g.lost_y);
    else if (playing && g.twin && !g.over && !g.dead && !(g.safe & 4))
        add(F_SHIP + (g.clock >> 2 & 1), g.x + 16 * 256, g.y);
    else
        none();
    if (playing && g.captive == C_RISE)
        add(F_SPIN + ((g.cturn + 2048) >> 12 & 15), g.x, g.y);
    else if (playing && !g.over && !g.dead && !(g.safe & 4))
        add(F_SHIP + (g.clock >> 2 & 1), g.x, g.y);
    else if (playing && !g.gone && g.dead > 52)   /* twice as slow as a bug bursts */
        add(F_BLAST + ((100 - g.dead) >> 3), g.x, g.y);
    else
        none();
    if (playing && g.shield && !g.dead && !g.over) {
        entry[0] = F_SHIELD_AT + (uint32_t)(g.twin * 2 + (g.clock >> 2 & 1)) * 3072u;
        entry[1] = (uint32_t)((g.x >> 8) - 24 + g.twin * 8);
        entry[2] = (uint32_t)((g.y >> 8) - 16);
        entry[3] = 48u << 16 | 32u;
    } else
        entry[0] = 1;
    if (playing && IS_BOSS(g.wave) && (g.boss.hp || g.boss.dying) && g.boss.t > 0 && !(g.boss.dying && g.boss.dying < 50 && g.boss.dying & 2)) {
        beam = (uint32_t)look->boss + (uint32_t)((g.boss.flash ? 2 : 0) + wing) * 7168u;
        tall = 56;
        bx = (g.boss.x >> 8) - 32;
        by = (g.boss.y >> 8) - 28;
    } else if (playing)
        for (i = 0; i < 4; i++)
            if (g.bug[i].state == BEAM && (tall = beam_open(&g.bug[i])) > 0) {
                beam = (uint32_t)look->beam + (uint32_t)((uint16_t)(g.clock >> 2) % 3u) * 12288u;
                bx = g.bug[i].px - 32;
                by = g.bug[i].py + 8;
                break;
            }
    jc_gpu_call(JC_GPU_show, (uint32_t)look->sprites, (uint32_t)list, beam, 64u << 16 | (uint32_t)tall, (uint32_t)bx, (uint32_t)by);
}

/* ---- the title: three chases, there and back again; one after the other ---- */
#define BIG_W 96
#define BIG_H 54
#define LANE 93                       /* the middle of the way */
#define AWAY 260                      /* the second half begins */
#define SCENE 530                     /* fields of a scene */
static void add_seen(int picture, int x, int y)
{
    if (x > -8 && x < 328)
        add(picture, x * 256, y * 256);
}
static int bob(int t, int i) { return LANE + (sine[(t * 6 + i * 80) & 255] * 12 >> 8); }
/* something in front of the nose, to the right (way 1) or left (-1); it is shot in the field `hit` */
static void target(int t, int hit, int picture, int nose, int way, int gap, int i)
{
    int k = t - hit + 12;
    if (t < hit)
        add_seen(picture, nose + way * gap, bob(t, i));
    else if (t < hit + BLAST_TIME)
        add_seen(F_BLAST + ((t - hit) >> 2), nose + way * (gap - ((t - hit) * 5 >> 1)), bob(hit, i));
    if (k >= 0 && k < 12)
        add_seen(F_BOLT, nose + way * ((int16_t)(gap * k) / 12), LANE + (int16_t)((bob(hit, i) - LANE) * k) / 12);
}
static void flypast(int scene, int t)
{
    static const uint8_t kind[3] = { 0, 2, 4 };                                /* beetle, wasp, queen */
    int i, k, x, go, y = LANE - BIG_H / 2 + (sine[t * 3 & 255] * 2 >> 8), wing = t >> 3 & 1, back = t >= AWAY;
    int mother = 0, flash = 0;        /* the Hive Mother: her left edge */
    uint32_t big;
    entry = list;
    if (back)
        t -= AWAY;
    go = t * 5 >> 1;
    x = back ? 400 - go : go - BIG_W;
    if (scene == 0) {                 /* bugs behind it, then before it */
        for (i = 0; i < 3; i++)
            if (!back)
                add_seen(F_BUG + ((kind[i] + wing) << 4) + 4, x - 20 - i * 24, bob(t, i));
            else
                target(t, 66 + i * 28, F_BUG + ((kind[i] + wing) << 4) + 12, x, -1, 20 + i * 24, i);
    } else if (scene == 1) {          /* the Hive Mother */
        if (!back) {
            mother = x - 82;
            for (i = 0; i < 5; i++) {
                k = t - 45 - i * 24;
                if (k >= 0 && k < 60)
                    add_seen(F_ENEMY_SHOT, mother + 50 + k * 3, LANE + ((i & 1 ? k : -k) * 5 >> 3));
            }
        } else {
            x += 32;
            mother = x - 112;
            for (i = 0; i < 6; i++) {
                k = t - 50 - i * 17;
                if (k >= 0 && k < 9)
                    add_seen(F_BOLT, x - k * 7, LANE + (i & 1 ? 5 : -5));
                else if (k >= 9 && k < 14)
                    flash = 2;
            }
        }
    } else if (!back) {               /* a queen has taken a ship */
        x -= 90;
        k = x + BIG_W;
        for (i = 0; i < 2; i++)
            target(t, 62 + i * 22, F_BUG + ((2 + wing) << 4) + 4, k, 1, 18 + i * 22, i);
        target(t, 112, F_BUG + ((4 + wing) << 4) + 4, k, 1, 86, 2);
        add_seen((t < 112 ? F_CAPTIVE + 4 : F_SPIN + (t < 144 ? (4 + (t >> 1)) & 15 : 4)), k + 70, t < 112 ? bob(t, 2) : bob(112, 2));
    } else                            /* home, the two of them */
        add_seen(F_SPIN + 12, x + BIG_W + 14, bob(t >> 1, 0));
    while (entry < list + 59 * 3)
        none();
    if (mother > -64 && mother < 320 && scene == 1) {
        entry[0] = (uint32_t)look->boss + (uint32_t)(flash + wing) * 7168u - (uint32_t)look->sprites;
        entry[1] = (uint32_t)mother;
        entry[2] = (uint32_t)(LANE - 28 + (sine[t * 5 & 255] * 4 >> 8));
        entry[3] = 64u << 16 | 56u;
    } else
        entry[0] = 1;
    big = x > -BIG_W && x < 320 ? (uint32_t)look->big + (uint32_t)(back * 2 + (t >> 2 & 1)) * (BIG_W * BIG_H * 2u) : 0;
    jc_gpu_call(JC_GPU_show, (uint32_t)look->sprites, (uint32_t)list, big, (uint32_t)BIG_W << 16 | BIG_H, (uint32_t)x, (uint32_t)y);
}

/* ---- the ships in reserve, bottom left ---- */
#define ICONS 12
static void icon(int n, int on)
{
    const uint16_t *s = look->icon;
    int x, y;
    for (y = 0; y < 10; y++) {
        volatile uint16_t *p = row[208 + y] + 8 + n * 13;
        for (x = 0; x < 10; x++, s++)
            *p++ = on ? *s : 0;
    }
}
static int reserve(void)              /* without the one that flies */
{
    int n = g.lives - (g.dead || g.over ? 0 : 1);
    return n < 0 ? 0 : n > ICONS ? ICONS : n;
}

/* ---- the line at the top: one part per field, when it has changed ---- */
static int shown[6];
static void head_new(void)
{
    int i;
    jc_gpu_call(JC_GPU_clear, 0u, (uint32_t)SKY);
    for (i = 0; i < 4; i++)
        shown[i] = -1;
    shown[4] = shown[5] = 0;          /* length of the bar of the boss, power */
    shown[3] = 0;                     /* icons on the screen, which has just been cleared */
}
static void head(void)
{
    if (shown[0] != g.score) {
        shown[0] = g.score;
        box(8, 5, 48, 9, 0);
        num(g.score, 7); put(8, 5, WHITE);
    } else if (shown[1] != g.high) {
        shown[1] = g.high;
        box(124, 5, 72, 9, 0);
        str("HIGH "); num(g.high, 7); put(124, 5, YELLOW);
    } else if (shown[2] != g.wave) {
        shown[2] = g.wave;
        box(270, 5, 42, 9, 0);
        str("WAVE "); num(g.wave, 2); put(270, 5, CYAN);
    } else if (shown[3] < reserve()) {
        icon(shown[3]++, 1);
    } else if (shown[3] > reserve()) {
        icon(--shown[3], 0);
    } else if (shown[4] != g.boss.hp) {
        if (shown[4] < g.boss.hp)
            box(160 - g.boss.full * 2, 16, g.boss.hp * 4, 3, RED);
        else
            box(160 - g.boss.full * 2 + g.boss.hp * 4, 16, (shown[4] - g.boss.hp) * 4, 3, 0);
        shown[4] = g.boss.hp;
    } else if (shown[5] != g.gun) {
        shown[5] = g.gun;
        box(270, 209, 42, 9, 0);
        if (g.gun) {
            str(g.gun == P_RAPID ? " RAPID" : "SPREAD"); put(276, 209, CYAN);
        }
    }
}

static int message_on;                /* fields it stays, -1 = until it is taken away */
static int message_y, message_rows;
static void number(int n) { num(n, n > 9999 ? 5 : n > 999 ? 4 : n > 99 ? 3 : n > 9 ? 2 : 1); }
static void message_off(void)
{
    if (message_on)
        jc_gpu_call(JC_GPU_clear, (uint32_t)message_y, (uint32_t)message_rows);
    message_on = 0;
}
static void message_line(int fields)  /* what is in line, | begins a new one; each in the middle */
{
    char all[56];
    int i, k, y, rows = 1;
    message_off();
    for (i = 0; (all[i] = line[i]) != 0; i++)
        rows += line[i] == '|';
    y = message_y = 118 - (rows - 1) * 6;
    message_rows = rows * 12;
    for (i = 0; ; i++, y += 12) {
        for (k = 0; all[i] && all[i] != '|'; i++)
            line[k++] = all[i];
        line[k] = 0;
        length = k;
        put(-1, y, YELLOW);
        if (!all[i])
            break;
    }
    message_on = fields;
}
static void message(const char *s, int n, int fields)
{
    str(s);
    if (n)
        number(n);
    message_line(fields);
}

int late;                             /* fields missed: the tests read it */
int mode;                             /* 0 title, 1 game */

static uint32_t next_field(uint32_t *was)
{
    uint32_t now;
    while ((now = jc_fields()) == *was) ;
    if (now - *was > 1)
        late += (int)(now - *was) - 1;
    *was = now;
    now = jc_pad(0);
    jc_eep_serve();                   /* a word for the save chip */
    if (collection_tick(COLLECTION_HELD(now), mode == 0))
        now |= JC_PAD_STAR | JC_PAD_HASH;  /* the press leads to the title, there the score is saved */
    return now;
}

static int pad_bits(uint32_t p)
{
    return (p & JC_PAD_UP ? P_UP : 0) | (p & JC_PAD_DOWN ? P_DOWN : 0) | (p & JC_PAD_LEFT ? P_LEFT : 0) | (p & JC_PAD_RIGHT ? P_RIGHT : 0) |
           (p & (JC_PAD_A | JC_PAD_B | JC_PAD_C) ? P_FIRE : 0);
}

static void title(void)
{
    uint32_t field, pad, old = ~0u, t = 0;
    int way = 0;
    static int scene;                 /* the next one each time the title comes */
    mode = 0;
    remember();
    show(0);
    jc_gpu_call(JC_GPU_clear, 0u, (uint32_t)TALL);
    new_stars();
    head_new();
    if (g.high) { str("HIGH "); num(g.high, 7); put(-1, 5, YELLOW); }
    jc_gpu_call(JC_GPU_pic, (uint32_t)logo_pix, 56u, 32u, 10u);
    str("A, B or C    fire"); put(74, 124, WHITE);
    str("D-pad        fly"); put(74, 134, WHITE);
    str("Pause        break"); put(74, 144, WHITE);
    str("6            music on or off"); put(74, 154, WHITE);
    str("Let a queen capture your ship, then win it back:"); put(-1, 168, CYAN);
    str("shoot her, not the ship, and fly two at once!"); put(-1, 178, CYAN);
    if (in_collection()) { str("Hold Pause and Option: all games"); put(-1, 210, WHITE); }
    if (save_bad) { str("The card did not take the high score!"); put(-1, 222, RED); }
    field = jc_fields();
    for (;;) {
        pad = next_field(&field);
        flypast(scene, way);
        if (++way == SCENE) {
            way = 0;
            scene = scene == 2 ? 0 : scene + 1;
        }
        stars(256);
        if (!(t++ & 31)) {
            if (t & 32) { str("PRESS B TO START"); put(-1, 196, YELLOW); }
            else jc_gpu_call(JC_GPU_clear, 196u, 9u);
        }
        if (pad & ~old & JC_PAD_B) {
            scene = scene == 2 ? 0 : scene + 1;
            break;
        }
        old = pad;
        seed += t;
    }
    if (!seed)
        seed = 1;
}

static void play(void)
{
    uint32_t field, pad, old = ~0u;
    int pause = 0;
    jc_gpu_call(JC_GPU_clear, 0u, (uint32_t)TALL);
    new_stars();
    head_new();
    message_on = 0;
    game_start();
    g.events |= E_WAVE;
    field = jc_fields();
    mode = 1;
    late = 0;
    sounds(E_WAVE);
    message("WAVE ", 1, 100);
    music(1);
    for (;;) {
        pad = next_field(&field);
        if (pad & ~old & JC_PAD_PAUSE && !g.over) {
            pause ^= 1;
            loudness(pause ? 0 : MUSIC_VOL);
            message_off();
            if (pause)
                message("BREAK|Pause goes on|* and # leave", 0, -1);
        }
        if (pad & ~old & JC_PAD_6) {
            music_on ^= 1;
            loudness(pause ? 0 : MUSIC_VOL);
        }
        if ((pad & (JC_PAD_STAR | JC_PAD_HASH)) == (JC_PAD_STAR | JC_PAD_HASH))
            break;
        if (g.over > 60 && pad & ~old & JC_PAD_B)
            break;
        old = pad;
        if (pause)
            continue;
        show(1);                      /* first of all, so that it is ready for this field's list */
        game_tick(pad_bits(pad));
        sounds(g.events);
        if (g.events & E_WAVE)
            message(g.bonus ? "BONUS STAGE|hit all 40!" : IS_BOSS(g.wave) ? "WARNING!|HIVE MOTHER" : "WAVE ", g.bonus || IS_BOSS(g.wave) ? 0 : g.wave, g.bonus ? 140 : 100);
        if (g.events & E_BOSS) {
            str("HIVE MOTHER|DESTROYED|BONUS "); number(g.prize);
            message_line(BONUS_REST - 20);
        }
        if (g.events & (E_PRIZE | E_PERFECT)) {
            str(g.events & E_PERFECT ? "PERFECT!|" : ""); str("HITS "); number(g.hits); str(" OF 40|BONUS "); number(g.prize);
            message_line(BONUS_REST - 20);
        }
        if (g.events & E_TAKEN)
            message("SHIP CAPTURED", 0, 120);
        if (g.events & E_DOUBLE)
            message("DOUBLE SHIP!", 0, 80);
        if (g.over == 4)
            message("GAME OVER|press B", 0, -1);
        if (message_on > 0 && --message_on == 0) {
            message_on = 1;
            message_off();
        }
        if (g.over == 1)
            music(0);
        if (g.over == 30)             /* now, not when B is pressed: the power may go off before */
            remember();
        if (g.over > 60 * 20)
            break;
        stars(g.rest && g.rest <= REST ? 256 + (REST - g.rest) * 11 : g.clock < 100 && g.wave > 1 ? 1100 - g.clock * 8 : 256);         /* on to the next swarm */
        head();
    }
    music(0);
}

int main(void)
{
    jc_init();
    recall();
    for (;;) {
        title();
        play();
    }
}
