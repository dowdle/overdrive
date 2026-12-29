/* game.c - see game.h */
#include "game.h"
#define TABLES
#include "build/tables.h"

struct game g;
uint32_t seed = 20261228u;

static int any(int n)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (int)((seed >> 8 & 0x7FFF) * (uint32_t)n >> 15);
}
static int size(int v) { return v < 0 ? -v : v; }

static int angle_to(int dx, int dy)   /* in pixels */
{
    int a = size(dx), b = size(dy), r;
    if (!a && !b)
        return 128;
    r = a <= b ? arc[(uint16_t)(a << 5) / (uint16_t)b] : 64 - arc[(uint16_t)(b << 5) / (uint16_t)a];         /* from the vertical */
    if (dy > 0)
        r = 128 - r;
    return (dx < 0 ? -r : r) & 255;
}

int beam_half(int down) { return 2 + (down >> 2); }
int beam_open(const struct bug *b)
{
    int n = b->t < BEAM_TIME / 2 ? b->t * 3 : (BEAM_TIME - b->t) * 3;
    return n > BEAM_TALL ? BEAM_TALL : n;
}

/* The ways in: fields and turn per field (1/256 of an angle), then home to the own place. They stay above line 116: the ship gets up to 128, nobody
 * who only arrives may touch it (hosttest.c checks). */
struct part { int16_t fields, turn; };
struct way { int16_t x, y, turn; struct part part[3]; };
static const struct way way[3] = {
    { 130, -12, 128, { { 28, 0 }, { 40, 700 }, { 14, 0 } } },                  /* from the top, a wide bow */
    { -12, 86, 64, { { 34, -120 }, { 78, -840 }, { 1, 0 } } },                /* from the side, a loop */
    { 60, -12, 128, { { 26, -256 }, { 46, 900 }, { 24, -700 } } } };           /* a snake */

/* The bonus stages: flights across the screen, straight on after the last part until they are gone. */
struct flight { int16_t x, y, turn; struct part part[5]; };
static const struct flight flight[5] = {
    { 100, -12, 128, { { 40, 0 }, { 85, 771 }, { 41, -400 } } },               /* down, a loop, out at the side */
    { -12, 50, 64, { { 44, 0 }, { 128, 512 } } },                              /* across with a big loop */
    { 60, -12, 128, { { 20, -600 }, { 40, 600 }, { 40, -600 }, { 40, 600 } } },                      /* a snake */
    { -12, 100, 40, { { 24, 0 }, { 120, 230 } } },                             /* a bow from the side */
    { 146, -12, 128, { { 30, 0 }, { 85, 771 }, { 85, -771 } } } };             /* an eight */
enum { ONE, OTHER, BOTH };                                                     /* from which side */
static const uint8_t programme[3][5][2] = {
    { { 4, BOTH }, { 0, ONE }, { 0, OTHER }, { 1, ONE }, { 1, OTHER } },
    { { 3, BOTH }, { 2, ONE }, { 2, OTHER }, { 4, BOTH }, { 1, BOTH } },
    { { 1, BOTH }, { 3, ONE }, { 3, OTHER }, { 0, BOTH }, { 2, BOTH } } };

static void bonus_wave(void)
{
    int i, group, k, show = (g.wave >> 2) % 3;
    struct bug *b = g.bug;
    for (i = 0; i < BUGS; i++, b++) {
        group = i >> 3;
        k = i & 7;
        b->type = k == 0 || (k == 1 && programme[show][group][1] == BOTH) ? QUEEN : group & 1 ? WASP : BEETLE;
        b->hp = 1;
        b->path = programme[show][group][0];
        b->mirror = (uint8_t)(programme[show][group][1] == BOTH ? k & 1 : programme[show][group][1]);
        if (programme[show][group][1] == BOTH)
            k >>= 1;                                                           /* two by two */
        b->state = WAIT;
        b->px = b->py = -100;
        b->t = -(150 + group * 225 + k * 12);
    }
}

static int col_x[10];                 /* the places in the swarm: worked out once for each field */
static const int row_y[5] = { 36 * 256, 52 * 256, 69 * 256, 86 * 256, 103 * 256 };
static void places(void)
{
    int wide = 11 * 256 + (sine[g.clock & 255] + 256), i;                      /* it breathes */
    int x = 160 * 256 + (int16_t)sine[g.clock >> 1 & 255] * (int16_t)18 - (int16_t)9 * (int16_t)wide;           /* and sways */
    wide <<= 1;
    for (i = 0; i < 10; i++, x += wide)
        col_x[i] = x;
}

/* The next group sets out when all of the last one have settled in the swarm or are gone. Bug i belongs to group i % 5. */
#define HOLD -30000
static void next_group(void)
{
    int i;
    if (g.bonus || g.boss.hp || g.groups > GROUPS)
        return;
    if (g.groups)
        for (i = g.groups - 1; i < BUGS; i += GROUPS)
            if (g.bug[i].state >= WAIT && g.bug[i].state <= HOME)
                return;
    if (g.groups == GROUPS) {                     /* the swarm is complete: now they may attack */
        g.groups++;
        g.next_dive = g.clock + 30;
        return;
    }
    if (--g.gap > 0)
        return;
    for (i = g.groups; i < BUGS; i += GROUPS)
        g.bug[i].t = -1 - i / GROUPS * APART;
    g.groups++;
    g.gap = GROUP_GAP;
}

static void boss_wave(void)
{
    int i;
    char *p = (char *)&g.boss;
    for (i = 0; i < (int)sizeof g.boss; i++)
        p[i] = 0;
    for (i = 0; i < BUGS; i++)
        g.bug[i].state = NONE;
    g.left = 0;                                   /* her escorts count here */
    g.boss.full = g.wave > 16 ? 60 : 9 + g.wave * 3;                           /* 24, 36, 48 ... */
    g.boss.hp = g.boss.full;
    g.boss.x = 160 * 256;
    g.boss.y = -30 * 256;
    g.boss.t = -110;                              /* the warning first */
    g.boss.fire_at = 130;
    g.boss.send_at = 260;
}

static void new_wave(void)
{
    static const uint8_t first[5] = { 3, 1, 1, 0, 0 }, count[5] = { 4, 8, 8, 10, 10 };
    int i = 0, row, k, group;
    g.wave++;
    g.clock = 0;
    g.next_dive = 0;
    g.rest = 0;
    g.left = BUGS;
    g.events |= E_WAVE;
    g.bonus = IS_BONUS(g.wave);
    g.hits = 0;
    g.groups = 0;
    g.gap = 110;
    g.given = g.offers = 0;
    if (IS_BOSS(g.wave)) {
        boss_wave();
        return;
    }
    if (g.bonus) {
        bonus_wave();
        return;
    }
    for (row = 0; row < 5; row++)
        for (k = 0; k < count[row]; k++, i++) {
            struct bug *b = &g.bug[i];
            b->type = row == 0 ? QUEEN : row < 3 ? WASP : BEETLE;
            b->hp = row == 0 ? 2 : 1;
            b->row = (uint8_t)row;
            b->col = (uint8_t)(first[row] + k);
            group = i % 5;
            b->path = (uint8_t)((group + g.wave) % 3);
            b->mirror = (uint8_t)((group + (group ? 0 : i / 5)) & 1);          /* the first group comes from both sides */
            b->state = WAIT;
            b->px = b->py = -100;
            b->t = HOLD;
        }
}

static void new_ship(void)
{
    g.x = 160 * 256;
    g.y = 194 * 256;
    g.dead = g.gone = 0;
    g.safe = 120;
}

void game_start(void)
{
    int high = g.high, i;
    char *p = (char *)&g;
    for (i = 0; i < (int)sizeof g; i++)
        p[i] = 0;
    g.high = high;
    g.lives = 3;
    g.extra = 10000;
    new_ship();
    new_wave();
}

static void points(int n)
{
    g.score += n;
    if (g.score > g.high)
        g.high = g.score;
    if (g.score >= g.extra) {
        g.extra += g.extra < 40000 ? 30000 : 50000;
        g.lives++;
        g.events |= E_LIFE;
    }
}

static void capsule(int what, int x, int y)
{
    if (what == P_SHIP && any(3))                 /* a ship is rare */
        what = P_SHIELD;
    if (what > P_SHIP)
        what = P_SHIP;
    g.capsule = what;
    g.capx = x < 14 * 256 ? 14 * 256 : x > 306 * 256 ? 306 * 256 : x;
    g.capy = y;
    g.given++;
}

static void burst(struct bug *b)
{
    static const uint16_t worth[3] = { 50, 80, 150 };
    if (b->state == DIVE && !g.capsule && g.given < 2 && !g.boss.hp && !any(4))
        capsule(1 + any(20) * 3 / 19, b->x, b->y);
    points(b->state == FORM ? worth[b->type] : worth[b->type] * 2);
    b->state = BLAST;
    b->t = 0;
    g.left--;
    g.hits++;
    g.events |= E_KILL;
    if (g.captive == C_HELD && b == &g.bug[g.holder]) {
        g.captive = C_FREE;
        points(500);
        g.events |= E_FREE;
    }
}

static void bomb(int x, int y, int a, int v)
{
    int i;
    for (i = 0; i < ENEMY_SHOTS; i++)
        if (!g.bomb[i].on) {
            g.bomb[i].on = 1;
            g.bomb[i].x = x;
            g.bomb[i].y = y;
            g.bomb[i].dx = (int16_t)sine[a & 255] * (int16_t)v >> 8;
            g.bomb[i].dy = -((int16_t)sine[(a + 64) & 255] * (int16_t)v >> 8);
            return;
        }
}
static int bomb_speed(void) { return 320 + (g.wave > 8 ? 8 : g.wave) * 26; }
static void drop(const struct bug *b)             /* a bomb towards the ship */
{
    int a = angle_to((g.x - b->x) >> 8, (g.y - b->y) >> 8);
    if (a >= 88 && a <= 168)                      /* only downwards */
        bomb(b->x, b->y, a, bomb_speed());
}

static void fly(struct bug *b, int speed)
{
    int a = b->turn >> 8 & 255;
    b->x += (int16_t)sine[a] * (int16_t)speed >> 8;
    b->y -= (int16_t)sine[(a + 64) & 255] * (int16_t)speed >> 8;
}
static void steer(struct bug *b, int a, int most)
{
    int d = (int16_t)(uint16_t)((a << 8) - b->turn);
    b->turn += d > most ? most : d < -most ? -most : d;
}

/* On its way in a bug may shoot; in the swarm it waits. */
static void shoot_coming(const struct bug *b)
{
    int rare = 1700 - g.wave * 150;
    if (!g.bonus && g.groups <= GROUPS && !g.dead && b->y > 12 * 256 && b->y < 140 * 256 && !any(rare < 250 ? 250 : rare))
        drop(b);
}

static void bug_tick(struct bug *b)
{
    int x, dx, dy, n, pace = (b->state == ENTER ? 530 : b->state == HOME ? 680 : 600) + (g.wave > 10 ? 10 : g.wave) * 16;
    b->t++;
    switch (b->state) {
    case WAIT:
        if (b->t >= 0 && g.bonus) {
            const struct flight *w = &flight[b->path];
            b->x = (b->mirror ? 320 - w->x : w->x) << 8;
            b->y = w->y << 8;
            b->turn = (b->mirror ? 256 - w->turn : w->turn) << 8;
            b->state = FLYBY;
            b->t = 0;
        } else if (b->t >= 0) {
            const struct way *w = &way[b->path];
            b->x = (b->mirror ? 320 - w->x : w->x) << 8;
            b->y = w->y << 8;
            b->turn = (b->mirror ? 256 - w->turn : w->turn) << 8;
            b->state = ENTER;
            b->t = 0;
        }
        break;
    case ENTER:
        n = b->t;
        for (x = 0; x < 3 && n > way[b->path].part[x].fields; x++)
            n -= way[b->path].part[x].fields;
        if (x == 3) {
            b->state = HOME;
            b->t = 0;
        } else
            b->turn += b->mirror ? -way[b->path].part[x].turn : way[b->path].part[x].turn;
        fly(b, pace);
        shoot_coming(b);
        break;
    case FLYBY:
        n = b->t;
        for (x = 0; x < 5 && n > flight[b->path].part[x].fields; x++)
            n -= flight[b->path].part[x].fields;
        if (x < 5)
            b->turn += b->mirror ? -flight[b->path].part[x].turn : flight[b->path].part[x].turn;
        fly(b, 620);
        if (b->t > 30 && (b->x < -14 * 256 || b->x > 334 * 256 || b->y < -14 * 256 || b->y > (TALL + 14) * 256)) {
            b->state = NONE;          /* got away */
            g.left--;
        }
        break;
    case HOME:
        dx = (col_x[b->col] - b->x) >> 8;
        dy = (row_y[b->row] - b->y) >> 8;
        if (size(dx) < 5 && size(dy) < 5) {
            b->state = FORM;
            b->t = 0;
            break;
        }
        steer(b, angle_to(dx, dy), 1000 + b->t * 24);                          /* tighter and tighter: nobody circles for ever */
        fly(b, size(dx) + size(dy) < 24 ? pace >> 1 : pace);
        shoot_coming(b);
        break;
    case DIVE:
        if (b->t < 26)
            b->turn += b->mirror ? -1500 : 1500;                               /* a loop to take off */
        else if (b->y < g.y - 24 * 256 && !g.dead)
            steer(b, angle_to((g.x - b->x) >> 8, (g.y - b->y) >> 8), b->t < 62 ? 1200 : 200 + (g.wave > 14 ? 14 : g.wave) * 25);
        else
            steer(b, 128, b->t < 62 ? 1200 : 300);
        fly(b, 440 + (g.wave > 13 ? 13 : g.wave) * 26);
        if (b->bombs && b->t > 40 && b->y < 140 * 256 && !any(24)) {
            b->bombs--;
            drop(b);
        }
        if (b->y > (TALL + 12) * 256 && IS_BOSS(g.wave)) {
            b->state = NONE;          /* an escort of the boss comes only once */
            g.left--;
        } else if (b->y > (TALL + 12) * 256) {                                                /* back in from above */
            b->y = -12 * 256;
            b->x = (40 + any(240)) << 8;
            b->turn = 128 << 8;
            b->state = HOME;
            b->t = 0;
        }
        if (b->x < -20 * 256)
            b->x = -20 * 256;
        if (b->x > 340 * 256)
            b->x = 340 * 256;
        break;
    case LURE:                        /* down to a place above the ship */
        if (b->t < 26)
            b->turn += b->mirror ? -1500 : 1500;
        else {
            dx = (g.x - b->x) >> 8;
            dy = 112 - (b->y >> 8);
            steer(b, angle_to(dx, dy), 1400);
            if (size(dy) < 4 && (size(dx) < 30 || b->t > 150)) {
                b->state = BEAM;
                b->t = 0;
                break;
            }
            if (size(dy) < 14) {      /* low enough: sideways */
                b->x += dx > 1 ? 384 : dx < -1 ? -384 : 0;
                b->y += dy > 0 ? 200 : -200;
                steer(b, 128, 2500);
                break;
            }
        }
        fly(b, 520);
        break;
    case BEAM:
        steer(b, 128, 2500);
        if (g.captive == C_RISE)
            b->t = BEAM_TIME / 2;     /* open until the ship is up */
        g.events |= E_BEAM;
        if (b->t >= BEAM_TIME) {
            b->state = DIVE;          /* nobody came: on through the bottom */
            b->t = 62;
            b->bombs = 0;
        }
        break;
    case BLAST:
        if (b->t >= BLAST_TIME)
            b->state = NONE;
        break;
    }
}

static int alive(const struct bug *b) { return (b->state >= ENTER && b->state <= BEAM) || b->state == FLYBY; }

/* A queen takes off: does she open her beam? Not while the screen is crowded, and then only now and again. */
static int beam_wanted(void)
{
    int i;
    if (g.left > BEAM_LEFT || g.captive || g.twin || (g.offers ? any(4) : !any(5)))                 /* once a wave most likely, seldom again */
        return 0;
    for (i = 0; i < 4; i++)
        if (g.bug[i].state == LURE || g.bug[i].state == BEAM)
            return 0;
    return 1;
}

static void start_dives(void)
{
    int i, n = 0, diving = 0, most = 1 + (g.wave + 1) / 2;
    struct bug *b;
    if (g.bonus || IS_BOSS(g.wave) || g.dead || g.captive == C_RISE || g.clock < g.next_dive || g.groups <= GROUPS)          /* first all of them come in */
        return;
    for (i = 0; i < BUGS; i++)
        diving += g.bug[i].state >= DIVE && g.bug[i].state <= BEAM;
    if (g.left < 6)
        most += 2;
    if (diving >= (most > 9 ? 9 : most))
        return;
    i = g.left <= BEAM_LEFT && (g.offers ? !any(4) : any(2)) ? any(4) : any(BUGS);                   /* the queens are the first four */
    for (n = 0; n < BUGS; n++, i = i == BUGS - 1 ? 0 : i + 1)
        if (g.bug[i].state == FORM) {
            b = &g.bug[i];
            b->state = b->type == QUEEN && beam_wanted() ? LURE : DIVE;
            g.offers += b->state == LURE;
            b->t = 0;
            b->mirror = b->x < g.x;
            b->bombs = (uint8_t)(1 + (g.wave > 3) + (b->type == QUEEN));
            g.events |= E_DIVE;
            break;
        }
    n = 170 - g.wave * 14;
    g.next_dive = g.clock + (n < 20 ? 20 : n) + any(40);
}

static void fire(int x, int y, int a, int half)            /* from the nose of a ship at x, y that points to a (its shot may leave a little askew: a picture is for 16 of 256) */
{
    int i;
    for (i = 0; i < SHOTS; i++)
        if (!g.shot[i].on) {
            int s = (int16_t)sine[a & 255], c = (int16_t)sine[(a + 64) & 255];
            g.shot[i].on = 1 + ((a + 8) >> 4 & 15) + half * 16;
            g.shot[i].x = x + s * 10;
            g.shot[i].y = y - c * 10;
            g.shot[i].dx = (int16_t)s * (int16_t)SHOT_SPEED >> 8;
            g.shot[i].dy = -((int16_t)c * (int16_t)SHOT_SPEED >> 8);
            g.events |= E_SHOT;
            return;
        }
}

/* The ship flies into an open beam, is drawn up, and is taken along. */
static void beams(void)
{
    int i;
    struct bug *b;
    if (g.captive == C_NONE && !g.dead && !g.safe) {
        for (i = 0, b = g.bug; i < 4; i++, b++)
            if (b->state == BEAM) {
                int down = (g.y - b->y) >> 8;
                if (down > 8 && down < beam_open(b) + 12 && size(g.x - b->x) >> 8 < beam_half(down)) {
                    g.captive = C_RISE;
                    g.holder = i;
                    g.cturn = 0;
                    break;
                }
            }
        return;
    }
    if (g.captive != C_RISE)
        return;
    b = &g.bug[g.holder];
    if (b->state != BEAM) {                       /* she was shot: free again */
        g.captive = C_NONE;
        g.safe = 60;
        return;
    }
    g.cturn += 1800;
    g.x += (b->x - g.x) >> 3;
    g.y -= 230;
    if (g.y < b->y + 17 * 256) {
        g.captive = C_HELD;
        g.lives--;
        g.dead = 130;
        g.gun = g.gun_time = g.shield = 0;
        g.gone = 1;
        b->state = HOME;
        b->t = 0;
        g.events |= E_TAKEN;
    }
}

static void captive_tick(void)
{
    int dx, dy;
    if (g.captive == C_HELD) {                    /* behind its queen */
        const struct bug *b = &g.bug[g.holder];
        int a = b->turn >> 8 & 255;
        g.cx = b->x - (int16_t)sine[a] * 15;
        g.cy = b->y + (int16_t)sine[(a + 64) & 255] * 15;
        g.cturn = b->turn;
    } else if (g.captive == C_FREE) {             /* down to the side of the ship; if there is none it waits */
        dx = g.x + 16 * 256 - g.cx;
        dy = g.dead ? 150 * 256 - g.cy : g.y - g.cy;
        if (g.dead)
            dx = 0;
        if (dy > 48 * 256 || g.dead)
            g.cturn += 1500;                      /* it spins, then points up again */
        else
            g.cturn += (int16_t)(uint16_t)-g.cturn >> 2;
        g.cx += dx > 700 ? 700 : dx < -700 ? -700 : dx;
        g.cy += dy > 330 ? 330 : dy < -700 ? -700 : dy;
        if (!g.dead && size(dx) < 512 && size(dy) < 512) {
            g.captive = C_NONE;
            g.twin = 1;
            g.events |= E_DOUBLE;
        }
    }
}

/* One shot at a time: the next one when it has hit something or has left the screen. Ship and double always shoot together, side by side: both wait
 * until both may. In the beam the shots go where the turning ship points. */
static void trigger(int pad)
{
    int i, half, own[2] = { 0, 0 }, most = g.gun == P_RAPID ? 3 : 1, a = g.captive == C_RISE ? g.cturn >> 8 & 255 : 0;
    if (g.gun_time && --g.gun_time == 0)
        g.gun = 0;
    if (g.cool) {
        g.cool--;
        return;
    }
    if (!(pad & P_FIRE))
        return;
    for (i = 0; i < SHOTS; i++)
        if (g.shot[i].on)
            own[(g.shot[i].on - 1) >> 4]++;
    if (g.gun == P_SPREAD) {
        if (own[0] + own[1])
            return;                               /* one fan at a time */
        fire(g.x, g.y, a - 10, 0);
        fire(g.x + (g.twin ? 16 * 256 : 0), g.y, a + 10, g.twin);
    }
    if (own[0] >= most || own[1] >= most)
        return;
    for (half = 0; half <= g.twin; half++)
        fire(g.x + half * 16 * 256, g.y, a, half);
    g.cool = 8;
}

static void capsule_tick(void)
{
    if (!g.capsule)
        return;
    g.capy += 290;
    if (g.capy > (TALL + 10) * 256) {
        g.capsule = 0;
        return;
    }
    if (g.dead || g.captive == C_RISE || size(g.capy - g.y) > 14 * 256 || g.capx < g.x - 14 * 256 || g.capx > g.x + (g.twin ? 30 : 14) * 256)
        return;
    if (g.capsule == P_SHIP) {
        g.lives++;
        g.events |= E_LIFE;
    } else if (g.capsule == P_SHIELD)
        g.shield = 1;
    else {
        g.gun = g.capsule;
        g.gun_time = POWER_TIME;
    }
    if (g.capsule != P_SHIP)
        g.events |= E_POWER;
    points(200);
    g.capsule = 0;
}

static void ship_tick(int pad)
{
    if (g.lost)
        g.lost--;
    if (g.dead) {
        if (--g.dead == 0) {
            if (!g.lives && g.captive == C_FREE && g.cy < 140 * 256)
                g.dead = 1;                       /* it is still on its way down */
            else if (g.lives)
                new_ship();
            else if (g.captive == C_FREE) {       /* the ship set free is the last one */
                g.lives = 1;
                new_ship();
                g.x = g.cx;
                g.y = g.cy;
                g.captive = C_NONE;
            } else {
                g.over = 1;
                g.events |= E_OVER;
            }
        }
    } else if (g.captive != C_RISE) {
        int v = 576, right = g.twin ? 292 * 256 : 308 * 256;
        if (pad & (P_LEFT | P_RIGHT) && pad & (P_UP | P_DOWN))
            v = 420;                                                           /* the same speed askew */
        g.x += pad & P_LEFT ? -v : pad & P_RIGHT ? v : 0;
        g.y += pad & P_UP ? -v : pad & P_DOWN ? v : 0;
        if (g.x < 12 * 256) g.x = 12 * 256;
        if (g.x > right) g.x = right;
        if (g.y < 128 * 256) g.y = 128 * 256;
        if (g.y > LOWEST * 256) g.y = LOWEST * 256;
        if (g.safe)
            g.safe--;
        trigger(pad);
    } else
        trigger(pad);                 /* in the beam it can still shoot, until it is up */
    beams();
    captive_tick();
    capsule_tick();
}

/* Something dangerous at x, y: does it hit the ship or its double? */
static int harm(int x, int y, int reach)
{
    int half;
    if (g.dead || g.safe || g.captive == C_RISE || size(g.y - y) >= reach)
        return 0;
    for (half = 0; half <= g.twin; half++)
        if (size(g.x + half * 16 * 256 - x) < reach - 256) {
            if (g.shield) {
                g.shield = 0;
                g.safe = 50;
                g.events |= E_SHIELD;
            } else if (g.twin) {                  /* one of the two is lost, the other flies on */
                g.lost = BLAST_TIME;
                g.lost_x = g.x + half * 16 * 256;
                g.lost_y = g.y;
                if (!half)
                    g.x += 16 * 256;
                g.twin = 0;
                g.safe = 40;
                g.events |= E_LOST;
            } else {
                g.dead = 100;
                g.gun = g.gun_time = 0;
                g.lives--;
                g.events |= E_DEAD;
            }
            return 1;
        }
    return 0;
}

/* ---- the Hive Mother: 64 x 56 pixels, sways from side to side, shoots fans, sends escorts, comes down now and then ---- */
static void send_escorts(int n)
{
    int i, side = 1;
    for (i = 4; i < BUGS && n; i++)
        if (g.bug[i].state == NONE) {
            struct bug *b = &g.bug[i];
            b->x = g.boss.x + side * 26 * 256;
            b->y = g.boss.y + 8 * 256;
            b->turn = 128 << 8;
            b->t = 0;
            b->state = DIVE;
            b->type = n & 1 ? WASP : BEETLE;
            b->hp = 1;
            b->mirror = side < 0;
            b->bombs = 1;
            g.left++;
            n--;
            side = -side;
        }
    g.events |= E_DIVE;
}

static void explode(int spread_x, int spread_y)   /* one of many bursts, where a bug slot is free */
{
    int i;
    for (i = 0; i < BUGS; i++)
        if (g.bug[i].state == NONE) {
            struct bug *b = &g.bug[i];
            b->x = g.boss.x + (any(2 * spread_x) - spread_x) * 256;
            b->y = g.boss.y + (any(2 * spread_y) - spread_y) * 256;
            b->px = (int16_t)(b->x >> 8);
            b->py = (int16_t)(b->y >> 8);
            b->state = BLAST;
            b->t = 0;
            return;
        }
}

static void boss_tick(void)
{
    struct boss *q = &g.boss;
    int i, a, fan, angry = q->hp * 2 < q->full, calm = g.wave > 13 ? 0 : (17 - g.wave) * 3;                  /* the first is the kindest */
    if (q->flash)
        q->flash--;
    if (q->dying) {
        if (!(q->dying & 7)) {
            explode(30, 24);
            g.events |= E_BOOM;
        }
        q->dying--;
        return;
    }
    if (!q->hp)
        return;
    q->t++;
    if (q->t < 0)
        return;
    if (q->t == 60 && !g.capsule)                 /* help from above */
        capsule(P_RAPID + any(3), (60 + any(200)) * 256, 20 * 256);
    if (q->t < 92) {                              /* in from above */
        q->y += 256;
        return;
    }
    q->phase += angry ? 210 : 140;
    a = q->phase >> 8;
    q->x = 160 * 256 + (int16_t)sine[a & 255] * (int16_t)104;
    q->y = 62 * 256 + (int16_t)sine[(a << 1) & 255] * (int16_t)8;
    if (q->dip) {                                 /* down and up again */
        q->y += (int16_t)sine[q->dip >> 1] * (int16_t)76;
        q->dip = q->dip >= 254 ? 0 : q->dip + 2;
    } else if (q->t > 500 && !any(angry ? 300 : 500)) {
        q->dip = 2;
        g.events |= E_DIVE;
    }
    if (g.dead)
        return;
    if (q->t >= q->fire_at) {
        a = angle_to((g.x - q->x) >> 8, (g.y - q->y) >> 8);
        a = a < 88 ? 88 : a > 168 ? 168 : a;
        fan = angry && g.wave > 5 ? 2 : 1;
        for (i = -fan; i <= fan; i++)
            bomb(q->x, q->y + 20 * 256, a + i * 15, bomb_speed() - calm);
        q->fire_at = q->t + (angry ? 75 : 100) + calm;
    }
    if (q->t >= q->send_at) {
        if (g.left < 5)
            send_escorts(angry ? 3 : 2);
        q->send_at = q->t + (angry ? 220 : 280) + calm * 3;
    }
}

static void boss_hit(void)
{
    struct boss *q = &g.boss;
    struct bug *b;
    int i;
    q->flash = 4;
    g.events |= E_HIT;
    points(20);
    if (--q->hp)
        return;
    q->dying = BOSS_DYING;
    g.prize = 5000 + (g.wave > 25 ? 25 : g.wave) * 200;
    points(g.prize);
    capsule(P_RAPID + any(3), q->x, q->y);
    for (i = BUGS, b = g.bug; i > 0; i--, b++)
        if (alive(b))
            burst(b);
    for (i = 0; i < ENEMY_SHOTS; i++)
        g.bomb[i].on = 0;
    g.events |= E_BOOM;
}

static void hits(void)
{
    int i, k;
    struct bug *b;
    struct thing *s;
    for (i = SHOTS, s = g.shot; i > 0; i--, s++)
        if (s->on && g.captive == C_HELD && size(s->x - g.cx) < 7 * 256 && size(s->y - g.cy) < 8 * 256) {
            s->on = 0;                /* the own ship */
            g.captive = C_NONE;
            g.lost = BLAST_TIME;
            g.lost_x = g.cx;
            g.lost_y = g.cy;
            g.events |= E_LOST;
        } else if (s->on) {
            int16_t x = (int16_t)(s->x >> 8), y = (int16_t)(s->y >> 8), top = y - 10, low = y + 10;
            for (k = BUGS, b = g.bug; k > 0; k--, b++)
                if (b->py > top && b->py < low && b->px > x - 9 && b->px < x + 9 && alive(b)) {
                    s->on = 0;
                    if (--b->hp == 0)
                        burst(b);
                    else
                        g.events |= E_HIT;
                    break;
                }
        }
    if (g.boss.hp && g.boss.t > 0) {
        for (i = SHOTS, s = g.shot; i > 0 && g.boss.hp; i--, s++)
            if (s->on && size(s->x - g.boss.x) < 25 * 256 && size(s->y - g.boss.y) < 20 * 256) {
                s->on = 0;
                boss_hit();
            }
        if (g.boss.hp)
            harm(g.boss.x, g.boss.y, 26 * 256);
    }
    for (k = BUGS, b = g.bug; k > 0; k--, b++)
        if (b->py > 116 && alive(b) && harm(b->x, b->y, 11 * 256)) {
            burst(b);
            if (g.bonus)
                g.hits--;             /* only what is shot counts there */
        }
    for (i = 0; i < ENEMY_SHOTS; i++)
        if (g.bomb[i].on && harm(g.bomb[i].x, g.bomb[i].y, 7 * 256))
            g.bomb[i].on = 0;
}

void game_tick(int pad)
{
    int i;
    struct bug *b;
    g.events = 0;
    g.clock++;
    if (g.over)
        g.over++;
    else
        ship_tick(pad);
    for (i = 0; i < SHOTS; i++)
        if (g.shot[i].on) {
            g.shot[i].x += g.shot[i].dx;
            g.shot[i].y += g.shot[i].dy;
            if (g.shot[i].y < 18 * 256 || g.shot[i].y > (TALL + 8) * 256 || g.shot[i].x < 0 || g.shot[i].x > 320 * 256)
                g.shot[i].on = 0;
        }
    for (i = 0; i < ENEMY_SHOTS; i++)
        if (g.bomb[i].on) {
            g.bomb[i].x += g.bomb[i].dx;
            g.bomb[i].y += g.bomb[i].dy;
            if (g.bomb[i].y > (TALL + 8) * 256 || g.bomb[i].x < -8 * 256 || g.bomb[i].x > 328 * 256)
                g.bomb[i].on = 0;
        }
    places();
    next_group();
    for (i = BUGS, b = g.bug; i > 0; i--, b++) {
        if (b->state == FORM) {       /* most of them, most of the time */
            b->x = col_x[b->col];
            b->y = row_y[b->row];
            if (b->turn != 128 << 8)
                steer(b, 128, 1200);
        } else if (b->state == WAIT && b->t < -1) {
            if (b->t != HOLD)
                b->t++;
            continue;
        } else if (b->state)
            bug_tick(b);
        else
            continue;
        b->px = (int16_t)(b->x >> 8);
        b->py = (int16_t)(b->y >> 8);
    }
    if (!g.over) {
        if (IS_BOSS(g.wave))
            boss_tick();
        hits();
        start_dives();
        if (!g.left && !g.dead && !g.boss.hp && !g.boss.dying) {
            int k;
            for (i = 0; i < BUGS && !g.bug[i].state; i++) ;
            for (k = 0; k < ENEMY_SHOTS && !g.bomb[k].on; k++) ;
            if (i == BUGS && k == ENEMY_SHOTS) {  /* the last blast is over, no bomb is left */
                if (!g.rest) {
                    g.rest = REST;
                    if (IS_BOSS(g.wave)) {
                        g.rest = BONUS_REST;
                        g.events |= E_BOSS;
                    }
                    if (g.bonus) {
                        g.rest = BONUS_REST;
                        g.prize = g.hits == BUGS ? 10000 : g.hits * 100;
                        points(g.prize);
                        g.events |= g.hits == BUGS ? E_PERFECT : E_PRIZE;
                    }
                } else if (--g.rest == 0)
                    new_wave();
            }
        }
    }
}
