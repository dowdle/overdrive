/* Checks of game.c on the PC:  gcc -O2 -Wall -Wextra -I. tools/hosttest.c game.c layouts.c lessons.c -o build/hosttest
 * build/hosttest [PART PARTS] - several parts can run side by side */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "lessons.h"
#define CHECK(c) do { if (!(c)) { printf("FAILED %s, layout %s\n", #c, layouts[l].name); exit(1); } } while (0)

static int slow_free(int t)            /* the rule written the long way */
{
    int i, a = 0, le = 0, r = 0;
    for (i = 0; i < g.n; i++) if (g.alive[i] && i != t) {
        int dx = g.x[i] - g.x[t], dy = abs(g.y[i] - g.y[t]);
        if (dy > 1) continue;
        if (g.z[i] == g.z[t] + 1 && abs(dx) < 2) a = 1;
        if (g.z[i] == g.z[t] && dx == -2) le = 1;
        if (g.z[i] == g.z[t] && dx == 2) r = 1;
    }
    return g.alive[t] && !a && !(le && r);
}

/* the solution deal() and shuffle() promise must clear the board */
static int replay(void)
{
    int p, left = g.left;
    for (p = 0; p < left / 2; p++) if (!take(solution[p * 2], solution[p * 2 + 1])) return 0;
    return g.left == 0;
}

#define LCHECK(c) do { if (!(c)) { printf("FAILED %s, lesson %d\n", #c, n + 1); exit(1); } } while (0)
static void start(const struct lesson *l)
{
    uint8_t t[LESSON_TILES][3];
    int i;
    for (i = 0; i < l->n; i++) memcpy(t[i], l->t[i], 3);
    load_tiles((const uint8_t (*)[3])t, l->n);
    for (i = 0; i < l->n; i++) { g.alive[i] = 1; g.face[i] = l->t[i][3]; solution[i] = l->solution[i]; }
    g.left = solution_n = l->n; g.undo_n = 0;
}
static int ways, stuck;
static void all_games(void)            /* every order of moves: how many end stuck */
{
    int i, k, a, b, moved = 0;
    if (!g.left) { ways++; return; }
    for (i = 0; i < g.n; i++) for (k = i + 1; k < g.n; k++) if (take(i, k)) { moved = 1; all_games(); undo(&a, &b); }
    if (!moved) stuck++;
}
static void test_lessons(void)
{
    int n, i, a, b;
    for (n = 0; n < lesson_count; n++) {
        const struct lesson *l = &lessons[n];
        start(l);
        for (i = 0; i < 4; i++) LCHECK(strlen(l->text[i]) <= 50);
        for (i = 1; i < l->n; i++) LCHECK(g.z[i] > g.z[i - 1] || (g.z[i] == g.z[i - 1] && g.x[i] + g.y[i] >= g.x[i - 1] + g.y[i - 1]));
        ways = stuck = 0; all_games();
        printf("lesson %d %-20s %d ways to win, %d to get stuck\n", n + 1, l->title, ways, stuck);
        LCHECK(ways > 0 && (stuck > 0) == (n == 5));
        while (g.left) { LCHECK(winnable()); LCHECK(find_hint(0, &a, &b)); LCHECK(take(a, b)); }
    }
}

static int slow_tile_at(int px, int py)  /* by the drawing order: the last tile drawn is on top */
{
    int i;
    for (i = g.n - 1; i >= 0; i--)
        if (g.alive[i]) {
            int dx = px - g.x[i] * 9 - g.z[i] * lift_x, dy = py - g.y[i] * 12 - g.z[i] * lift_y;
            if (dx >= 0 && dx < 18 && dy >= 0 && dy < 24)
                return i;
        }
    return NONE;
}

int main(int argc, char **argv)
{
    int l, i, k, from = argc > 2 ? atoi(argv[1]) : 0, of = argc > 2 ? atoi(argv[2]) : 1, solved = 0, shuffled = 0, hinted = 0, worst = 0, seen = 432, where = 0, boards = 0;
    long total = 0;
    if (!from) test_lessons();
    rng += (uint32_t)from * 7919;
    for (l = from; l < layout_count; l += of) {
        load_layout(l);
        for (k = 0; k < 20; k++) {
            uint8_t face0[256];
            int cnt[36] = {0}, t = deal(), a, b;
            CHECK(t > 0);
            lift_x = (k + 1) & 2 ? LIFT : -LIFT; lift_y = k & 2 ? LIFT : -LIFT;      /* all four views */
            memcpy(face0, g.face, sizeof face0);
            boards++; total += t; if (t > worst) worst = t;
            for (i = 0; i < g.n; i++) { CHECK(is_free(i) == slow_free(i)); CHECK(g.face[i] < 42); cnt[group(g.face[i])]++; }
            for (i = 0; i < 36; i++) CHECK(cnt[i] % 2 == 0);
            CHECK(count_pairs() > 0);
            for (i = 0; i < g.n; i++) if (is_free(i)) {      /* how much of it can be clicked? */
                int px, py, c = 0;
                for (py = 0; py < 24; py++) for (px = 0; px < 18; px++)
                    c += tile_at(g.x[i] * 9 + g.z[i] * lift_x + px, g.y[i] * 12 + g.z[i] * lift_y + py) == i;
                if (c < seen) { seen = c; where = l; }
            }
            /* random play with undo and shuffle keeps everything consistent */
            for (i = 0; i < 30 && find_hint(rnd(50), &a, &b); i++) { CHECK(take(a, b)); if (rnd(4) == 0) CHECK(undo(&a, &b)); }
            { int left = g.left, c = 0, ok = shuffle(); for (i = 0; i < g.n; i++) { c += g.alive[i]; CHECK(is_free(i) == slow_free(i)); } CHECK(c == left && left == g.left); if (ok) { CHECK(replay()); shuffled++; } }
            while (g.undo_n && !winnable()) undo(&a, &b);      /* back to where it can be won, then only hints */
            if (winnable()) { while (g.left) { CHECK(find_hint((int)rnd(9), &a, &b)); CHECK(take(a, b)); if (rnd(8) == 0) undo(&a, &b); CHECK(winnable()); } hinted++; }
            while (undo(&a, &b)) ;
            CHECK(g.left == g.n);
            if (k < 4) {              /* every pixel of the screen, all tiles and half of them */
                int x, y, i, half;
                for (half = 0; half < 2; half++) {
                    for (i = 0; half && i < g.n; i++) g.alive[i] = rand() & 1;
                    for (y = -40; y < 250; y++)
                        for (x = -20; x < 325; x++) CHECK(tile_at(x, y) == slow_tile_at(x, y));
                }
                for (i = 0; i < g.n; i++) g.alive[i] = 1;
            }
            restart(); CHECK(!memcmp(face0, g.face, (size_t)g.n) && g.left == g.n && winnable()); CHECK(replay());
            restart(); CHECK(replay());
            CHECK(deal() > 0); CHECK(replay()); solved++;
        }
    }
    printf("part %d: %d boards dealt, %.2f tries on average, worst %d\n", from, boards, (double)total / boards, worst);
    printf("least visible free tile: %d %% of its face, layout %s\n", seen * 100 / 432, layouts[where].name);
    printf("%d deals and %d shuffles replayed to an empty board, %d boards won with hints alone\n", solved, shuffled, hinted);
    return 0;
}
