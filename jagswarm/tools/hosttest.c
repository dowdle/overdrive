/* The rules played by a simple robot on the PC: gcc -O2 -Wall -Wextra -I. tools/hosttest.c game.c -o build/hosttest */
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s (game %d, field %ld, wave %d)\n", __LINE__, #c, n, f, g.wave); exit(1); } } while (0)

static int robot(int kind)
{
    int i, pad = P_FIRE, best = -1, danger = 0, x = g.x >> 8, y = g.y >> 8;
    if (kind == 0) return rand() & 31;
    if (kind == 1) return P_FIRE;
    if (kind == 3 && g.captive == C_RISE) return 0;
    for (i = 0; i < ENEMY_SHOTS; i++)
        if (g.bomb[i].on && abs((g.bomb[i].x >> 8) - x) < 16 && (g.bomb[i].y >> 8) > y - 60 && (g.bomb[i].y >> 8) < y + 8) danger = (g.bomb[i].x >> 8) < x ? P_RIGHT : P_LEFT;
    for (i = 0; i < BUGS; i++) {
        struct bug *b = &g.bug[i]; int dx = (b->x >> 8) - x, dy = y - (b->y >> 8);
        if (b->state != FLYBY && (b->state < ENTER || b->state > BEAM)) continue;
        if (kind == 3 && b->state == BEAM && !g.captive && g.lives > 1) return (dx > 1 ? P_RIGHT : dx < -1 ? P_LEFT : 0) | (y > 170 ? P_UP : 0);
        if (kind == 3 && g.captive == C_HELD && i == g.holder && b->state == FORM && !danger) return (dx > 3 ? P_RIGHT : dx < -3 ? P_LEFT : g.clock % 40 < 3 ? P_FIRE : 0);
        if (abs(dx) < 20 && dy < 50 && dy > -14) danger = dx < 0 ? P_RIGHT : P_LEFT;
        if (kind == 3 && b->type == QUEEN && !g.captive && !g.twin && g.lives > 1 && g.left > 5) continue;      /* spared */
        if (dy > 20 && (best < 0 || abs(dx) < abs((g.bug[best].x >> 8) - x))) best = i;
    }
    if (danger) return pad | danger;
    if (g.capsule && g.capy > 60 * 256) { int dx = (g.capx >> 8) - x; return pad | (dx > 3 ? P_RIGHT : dx < -3 ? P_LEFT : 0); }
    if (g.boss.hp && g.boss.t > 0 && (best < 0 || abs((g.bug[best].x >> 8) - x) > 30)) { int dx = (g.boss.x >> 8) - x; return pad | (dx > 8 ? P_RIGHT : dx < -8 ? P_LEFT : 0); }
    if (best >= 0) { int dx = (g.bug[best].x >> 8) - x; if (dx > 3) pad |= P_RIGHT; if (dx < -3) pad |= P_LEFT; }
    return pad;
}

/* like a person: decides only every so many fields, aims beside it, fires in bursts (HUMAN=fields, 14 for example) */
static int person(int kind)
{
    static int human = -1, kept, wait; char *e = getenv("HUMAN");
    if (human < 0) human = e ? atoi(e) : 0;
    if (!human || kind < 2) return robot(kind);
    if (wait-- <= 0) { int old = g.x; g.x += (rand() % 41 - 20) * 256; kept = robot(kind); g.x = old; wait = human / 2 + rand() % human; if (rand() % 3 == 0) kept &= ~P_FIRE; }
    return kept;
}

int main(void)
{
    static long pairs, askew, bonus_lost[4], full, fulls, coming_shots, all_waves, waves[4], score[4], length[4], caught[4], doubles[4], lost[4], beams_[4], worst[12], stages[4], hit[4], perfect[4], longest, settled, settlings, slowest, rising_shots, broke_free, fights[4], won[4], fight_time[4], caps[5], guns[4], saved; int n, i; long f, late = 0;
    for (n = 0; n < 400; n++) {
        int kind = n & 3;
        seed = 1000u + (unsigned)n * 7919u; srand((unsigned)n);
        game_start();
        for (f = 0; f < 60 * 60 * 20 && !g.over; f++) {
            int left = 0, held = g.captive == C_HELD;
            int in_bonus = g.bonus, groups = g.groups, had_cap = g.capsule, had_gun = g.gun, rising = g.captive == C_RISE; int coming[GROUPS] = { 0 };
            game_tick(person(kind));
            if (g.events & E_WAVE && IS_BOSS(g.wave)) fights[kind]++;
            if (g.events & E_BOSS) { won[kind]++; fight_time[kind] += g.clock; CHECK(!g.left && !g.boss.hp); }
            if (g.boss.hp) CHECK(IS_BOSS(g.wave) && g.boss.x > 50 * 256 && g.boss.x < 270 * 256 && g.boss.y < 150 * 256 && g.clock < 60 * 240);
            if (g.boss.hp) CHECK(g.captive == C_NONE || g.captive == C_FREE);
            guns[kind] += !!(g.events & E_POWER); saved += !!(g.events & E_SHIELD); CHECK(g.capsule >= 0 && g.capsule <= P_SHIP); caps[g.capsule] += g.capsule != had_cap;
            CHECK(!g.gun == !g.gun_time);
            { int own[2] = { 0, 0 }; for (i = 0; i < SHOTS; i++) if (g.shot[i].on) own[(g.shot[i].on - 1) >> 4]++; static int since; since = g.gun || had_gun ? 0 : since + 1; if (since > 60 && g.events & E_SHOT) CHECK(own[0] <= 1 && own[1] <= 1);
              if (g.events & E_SHOT && g.twin && g.gun != P_SPREAD && since > 60 && !(g.events & (E_KILL | E_HIT | E_LOST | E_DOUBLE))) { struct thing *p = 0, *q = 0; for (i = 0; i < SHOTS; i++) if (g.shot[i].on) { if (g.shot[i].on > 16) q = &g.shot[i]; else p = &g.shot[i]; } CHECK(p && q && p->y == q->y && q->x - p->x == 16 * 256); pairs++; }
              for (i = 0; i < SHOTS; i++) if (g.shot[i].on && g.shot[i].dy > 0) askew++; }
            for (i = 0; i < BUGS; i++) if (g.bug[i].state == ENTER || (g.bug[i].state == HOME && g.groups <= GROUPS)) CHECK(g.bug[i].py <= 116);
            { static int bombs; int c = 0; for (i = 0; i < ENEMY_SHOTS; i++) c += g.bomb[i].on; if (c > bombs && !g.bonus && !IS_BOSS(g.wave) && g.groups <= GROUPS) coming_shots++; bombs = c; }
            if (!IS_BOSS(g.wave)) for (i = 0; i < BUGS; i++) if (g.bug[i].state >= DIVE && g.bug[i].state <= BEAM) { int k; CHECK(g.groups == GROUPS + 1); for (k = 0; k < BUGS; k++) CHECK(g.bug[k].state != WAIT && g.bug[k].state != ENTER); break; }
            rising_shots += rising && g.events & E_SHOT; broke_free += rising && g.captive == C_NONE && !g.dead;
            for (i = 0; i < BUGS; i++) coming[i % GROUPS] += g.bug[i].state == ENTER;
            { int c = 0; for (i = 0; i < GROUPS; i++) c += coming[i] > 0; CHECK(c <= 1); }
            if (g.groups > groups && g.groups > 1) for (i = groups - 1; i < BUGS; i += GROUPS) CHECK(g.bug[i].state != WAIT && g.bug[i].state != ENTER);   /* HOME: only back from a dive */
            if (!g.bonus && !IS_BOSS(g.wave) && g.groups == GROUPS && groups < GROUPS) { settled += g.clock; settlings++; if (g.clock > slowest) slowest = g.clock; }
            if (kind > 1 && groups == GROUPS && g.groups > GROUPS) { full += g.left; fulls++; }
            if (in_bonus) { CHECK(!(g.events & E_TAKEN)); bonus_lost[kind] += !!(g.events & (E_DEAD | E_LOST)); }
            if (g.events & (E_PRIZE | E_PERFECT)) { stages[kind]++; hit[kind] += g.hits; perfect[kind] += g.hits == BUGS; if (g.clock > longest) longest = g.clock; CHECK(g.hits <= BUGS && !g.left); }
            caught[kind] += !!(g.events & E_TAKEN); doubles[kind] += !!(g.events & E_DOUBLE); lost[kind] += held && g.captive == C_NONE;
            for (i = 0; i < 4; i++) beams_[kind] += g.bug[i].state == BEAM && g.bug[i].t == 1;
            for (i = 0; i < BUGS; i++) {
                struct bug *b = &g.bug[i];
                CHECK(b->state <= FLYBY && (b->state != FLYBY || g.bonus));
                if ((b->state >= WAIT && b->state <= BEAM) || b->state == FLYBY) left++;
                if (b->state == FLYBY) CHECK(b->t < 500 && b->x > -20 * 256 && b->x < 340 * 256 && b->y > -20 * 256 && b->y < 245 * 256);
                if (b->state >= ENTER && b->state <= BEAM && !(b->x > -80 * 256 && b->x < 400 * 256 && b->y > -80 * 256 && b->y < 290 * 256)) printf("state %d t %d at %d,%d turn %d path %d\n", b->state, b->t, b->x >> 8, b->y >> 8, b->turn >> 8 & 255, b->path);
                if (b->state >= ENTER && b->state <= BEAM) CHECK(b->x > -80 * 256 && b->x < 400 * 256 && b->y > -80 * 256 && b->y < 290 * 256);
                if (b->state && b->state != WAIT && b->t > worst[b->state]) worst[b->state] = b->t;
                if (b->state == HOME) CHECK(b->t < 600);
            }
            CHECK(left == g.left && g.lives >= 0 && !(g.twin && g.captive));
            if (g.captive == C_HELD) CHECK(g.bug[g.holder].type == QUEEN && g.bug[g.holder].state >= HOME && g.bug[g.holder].state <= BEAM);
            if (g.captive == C_RISE) CHECK(g.bug[g.holder].state == BEAM || g.bug[g.holder].state == BLAST);
            else if (!g.dead) CHECK(g.x >= 8 * 256 && g.x <= 312 * 256 && g.y >= 122 * 256 && g.y <= LOWEST * 256);
            if (g.clock > 60 * 150) late++;
            if (getenv("SHOW") && g.clock > 9000 && g.clock % 700 == 0) { printf("game %d wave %d clock %d left %d ship %d,%d:", n, g.wave, g.clock, g.left, g.x >> 8, g.y >> 8); for (i = 0; i < BUGS; i++) if (g.bug[i].state) printf(" s%d t%d %d,%d hp%d", g.bug[i].state, g.bug[i].t, g.bug[i].x >> 8, g.bug[i].y >> 8, g.bug[i].hp); puts(""); }
        }
        waves[kind] += g.wave; all_waves += g.wave; score[kind] += g.score; length[kind] += f;
        for (i = 0; i < 300; i++) game_tick(0);
    }
    for (i = 0; i < 4; i++)
        printf("robot %d (%s): wave %.1f, score %ld, %ld s, %.2f beams, captured %.2f, doubled %.2f, shot by mistake %.2f a game\n", i, (const char *[]) { "random", "stands still", "aims", "rides the beam" }[i],
               waves[i] / 100., score[i] / 100, length[i] / 6000, beams_[i] / 100., caught[i] / 100., doubles[i] / 100., lost[i] / 100.);
    printf("longest: enter %ld, home %ld, dive %ld, lure %ld fields; fields in waves over 150 s: %ld\n", worst[ENTER], worst[HOME], worst[DIVE], worst[LURE], late);
    for (i = 0; i < 4; i++) if (stages[i]) printf("robot %d: %ld bonus stages, %.1f hits in each, %ld perfect\n", i, stages[i], hit[i] / (double)stages[i], perfect[i]);
    for (i = 0; i < 4; i++) if (fights[i]) printf("robot %d: %ld fights with the boss, %ld won, %.0f s each; %.1f powers a game\n", i, fights[i], won[i], won[i] ? fight_time[i] / 60. / won[i] : 0, guns[i] / 100.);
    printf("bugs left when the swarm is complete: %.1f\n", fulls ? full / (double)fulls : 0);
    printf("shots by arriving bugs %.1f a wave\n", coming_shots / (double)all_waves);
    printf("capsules: rapid %ld, spread %ld, shield %ld, ship %ld; %ld hits stopped by a shield\n", caps[1], caps[2], caps[3], caps[4], saved);
    printf("the last group sets out after %.0f fields, at most %ld; shots in the beam %ld, broke free %ld\n", settled / (double)settlings, slowest, rising_shots, broke_free);
    printf("longest bonus stage %ld fields\n", longest);
    printf("pairs side by side %ld, fields with a shot downwards %ld, ships lost per bonus stage %.2f %.2f %.2f %.2f\n", pairs, askew, bonus_lost[0] / (double)stages[0], bonus_lost[1] / (double)stages[1], bonus_lost[2] / (double)stages[2], bonus_lost[3] / (double)stages[3]);
    return 0;
}
