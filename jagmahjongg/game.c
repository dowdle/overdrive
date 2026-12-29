/* game.c - the rules of mahjongg solitaire, see game.h */
#include "game.h"

struct board g;
int lift_x = -LIFT, lift_y = -LIFT;
static uint8_t start_face[256], start_solution[256];
int solution_n;
uint8_t solution[256];                /* pairs in the order that clears the board, from the last deal or shuffle */
uint32_t rng = 0x2026C0DE;
static uint8_t grid[5][18][34];       /* tile + 1 in each half cell, only while a layout is loaded */

uint32_t rnd(uint32_t below)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return ((rng >> 16) * below) >> 16;
}

int group(int face)
{
    return face < 34 ? face : face < 38 ? 34 : 35;     /* any flower matches any flower, any season any season */
}

static uint8_t at(int x, int y, int z)
{
    if (x < 0 || y < 0 || z > 4)
        return NONE;
    return (uint8_t)(grid[z][y][x] - 1);               /* 0 -> 255 = NONE */
}

static void clear_grid(void)
{
    int x, y, z;
    for (z = 0; z < 5; z++)
        for (y = 0; y < 18; y++)
            for (x = 0; x < 34; x++)
                grid[z][y][x] = 0;
}

void load_tiles(const uint8_t (*from)[3], int n)
{
    int i, x, y, z;
    clear_grid();
    g.n = n;
    for (i = 0; i < 256; i++)
        g.alive[i] = 0;
    for (i = 0; i < g.n; i++) {
        const uint8_t *t = from[i];
        x = g.x[i] = t[0];
        y = g.y[i] = t[1];
        z = g.z[i] = t[2];
        grid[z][y][x] = grid[z][y][x + 1] = grid[z][y + 1][x] = grid[z][y + 1][x + 1] = (uint8_t)(i + 1);
    }
    for (i = 0; i < g.n; i++) {
        x = g.x[i];
        y = g.y[i];
        z = g.z[i];
        g.above[i][0] = at(x, y, z + 1);
        g.above[i][1] = at(x + 1, y, z + 1);
        g.above[i][2] = at(x, y + 1, z + 1);
        g.above[i][3] = at(x + 1, y + 1, z + 1);
        g.lft[i][0] = at(x - 1, y, z);
        g.lft[i][1] = at(x - 1, y + 1, z);
        g.rgt[i][0] = at(x + 2, y, z);
        g.rgt[i][1] = at(x + 2, y + 1, z);
    }
}

void load_layout(int which) { load_tiles(layout_tiles + layouts[which].first, layouts[which].count); }

int is_free(int t)
{
    const uint8_t *a = g.above[t];
    if (!g.alive[t] || g.alive[a[0]] || g.alive[a[1]] || g.alive[a[2]] || g.alive[a[3]])
        return 0;
    return !(g.alive[g.lft[t][0]] || g.alive[g.lft[t][1]]) || !(g.alive[g.rgt[t][0]] || g.alive[g.rgt[t][1]]);
}

/* Give the living tiles the faces of pairs[] so that the board can be cleared: play it backwards, taking two free
 * tiles at a time and making them a pair. Leaves alive[] as it was. Returns the number of tries, 0 = gave up. */
static int assign(uint8_t pairs[][2], int count, int max_tries)
{
    static uint8_t keep[256], list[256];
    int i, n, p, try;
    for (i = 0; i < 256; i++)
        keep[i] = g.alive[i];
    for (try = 1; try <= max_tries; try++) {
        for (p = 0; p < count; p++) {
            int a, b, k;
            n = 0;
            for (i = 0; i < g.n; i++)
                if (is_free(i))
                    list[n++] = (uint8_t)i;
            if (n < 2)
                break;
            a = (int)rnd((uint32_t)n);
            k = (int)rnd((uint32_t)n);                 /* of two choices the higher one: stacks go down in time */
            if (g.z[list[k]] > g.z[list[a]])
                a = k;
            b = (int)rnd((uint32_t)(n - 1));
            if (b >= a)
                b++;
            a = list[a];
            b = list[b];
            solution[p * 2] = (uint8_t)a;
            solution[p * 2 + 1] = (uint8_t)b;
            g.face[a] = pairs[p][0];
            g.face[b] = pairs[p][1];
            g.alive[a] = g.alive[b] = 0;
        }
        for (i = 0; i < 256; i++)
            g.alive[i] = keep[i];
        if (p == count) {
            solution_n = count * 2;
            return try;
        }
    }
    solution_n = 0;
    return 0;
}

static void mix(uint8_t pairs[][2], int n)
{
    int i;
    for (i = n - 1; i > 0; i--) {
        int k = (int)rnd((uint32_t)(i + 1));
        uint8_t a = pairs[i][0], b = pairs[i][1];
        pairs[i][0] = pairs[k][0];
        pairs[i][1] = pairs[k][1];
        pairs[k][0] = a;
        pairs[k][1] = b;
    }
}

int deal(void)
{
    static uint8_t pairs[144][2];                      /* two full sets, the larger layouts need more than one */
    int s, i, n, tries;
    for (s = 0; s < 2; s++) {
        n = s * 72;
        for (i = 0; i < 68; i++, n++)
            pairs[n][0] = pairs[n][1] = (uint8_t)(i >> 1);
        for (i = 0; i < 4; i++, n++) {
            pairs[n][0] = (uint8_t)(34 + i * 2);
            pairs[n][1] = (uint8_t)(35 + i * 2);
        }
        mix(pairs + s * 72, 72);
    }
    for (i = 0; i < g.n; i++)
        g.alive[i] = 1;
    g.left = g.n;
    g.undo_n = 0;
    tries = assign(pairs, g.n / 2, 200);
    for (i = 0; i < 256; i++) {
        start_face[i] = g.face[i];
        start_solution[i] = solution[i];
    }
    return tries;
}

void restart(void)
{
    int i;
    for (i = 0; i < 256; i++) {
        g.alive[i] = i < g.n;
        g.face[i] = start_face[i];
        solution[i] = start_solution[i];
    }
    g.left = solution_n = g.n;
    g.undo_n = 0;
}

int shuffle(void)
{
    static uint8_t pairs[MAX_TILES / 2][2], old[256];
    int i, k, n = 0, grp, r;
    for (i = 0; i < g.n; i++)
        old[i] = g.face[i];
    for (grp = 0; grp < 36; grp++) {
        k = 0;
        for (i = 0; i < g.n; i++)
            if (g.alive[i] && group(g.face[i]) == grp) {
                pairs[n][k] = g.face[i];
                n += k;
                k ^= 1;
            }
    }
    mix(pairs, n);
    r = assign(pairs, n, 30);
    if (!r)
        for (i = 0; i < g.n; i++)
            g.face[i] = old[i];
    return r;
}

static int free_list(uint8_t *list)
{
    int i, n = 0;
    for (i = 0; i < g.n; i++)
        if (is_free(i))
            list[n++] = (uint8_t)i;
    return n;
}

static int scan(int nth, int *a, int *b)               /* counts the pairs, or stops at number nth */
{
    static uint8_t list[256], grp[256];
    int i, k, c = 0, n = free_list(list);
    for (i = 0; i < n; i++)
        grp[i] = (uint8_t)group(g.face[list[i]]);
    for (i = 0; i < n; i++)
        for (k = i + 1; k < n; k++)
            if (grp[i] == grp[k] && c++ == nth) {
                *a = list[i];
                *b = list[k];
                return c;
            }
    return c;
}

int count_pairs(void)
{
    int a, b;
    return scan(-1, &a, &b);
}

int winnable(void)
{
    int i, alive = 0;
    for (i = 0; i < solution_n; i += 2) {
        if (g.alive[solution[i]] != g.alive[solution[i + 1]])
            return 0;
        alive += 2 * g.alive[solution[i]];
    }
    return solution_n && alive == g.left;
}

/* While the solution still works the hint is one of its pairs: taking a pair of the solution early never does harm,
 * because it only sets other tiles free. Afterwards any pair. */
int find_hint(int nth, int *a, int *b)
{
    int i, c = 0, round;
    if (winnable())
        for (round = 0; round < 2; round++) {          /* first count, then take number nth */
            int k = c ? nth % c : -1;
            for (c = 0, i = 0; i < solution_n; i += 2)
                if (is_free(solution[i]) && is_free(solution[i + 1]) && c++ == k) {
                    *a = solution[i];
                    *b = solution[i + 1];
                    return 1;
                }
            if (!c)
                return 0;
        }
    c = count_pairs();
    if (!c)
        return 0;
    scan(nth % c, a, b);
    return 1;
}

int take(int a, int b)
{
    if (a == b || !is_free(a) || !is_free(b) || group(g.face[a]) != group(g.face[b]))
        return 0;
    g.alive[a] = g.alive[b] = 0;
    g.undo[g.undo_n++] = (uint8_t)a;
    g.undo[g.undo_n++] = (uint8_t)b;
    g.left -= 2;
    return 1;
}

int undo(int *a, int *b)
{
    if (!g.undo_n)
        return 0;
    *b = g.undo[--g.undo_n];
    *a = g.undo[--g.undo_n];
    g.alive[*a] = g.alive[*b] = 1;
    g.left += 2;
    return 1;
}

int cycle(int from, int dir)
{
    int i = from, k;
    for (k = 0; k < g.n; k++) {
        i += dir;
        if (i >= g.n)
            i = 0;
        if (i < 0)
            i = g.n - 1;
        if (is_free(i))
            return i;
    }
    return from;
}

int tile_at(int px, int py)             /* called every field: quick, or the mouse is not read often enough */
{
    int z;
    for (z = 4; z >= 0; z--) {
        int x = px - (lift_x < 0 ? -LIFT * z : LIFT * z), y = py - (lift_y < 0 ? -LIFT * z : LIFT * z), t;
        if (x < 0 || y < 0 || x >= 34 * 9 || y >= 18 * 12)
            continue;
        t = grid[z][(uint16_t)y / 12][(uint16_t)x / 9];
        if (t && g.alive[t - 1])
            return t - 1;
    }
    return NONE;
}

/* another game (a lesson, one for two players) in between */
static struct { struct board g; uint8_t solution[256], start_face[256], start_solution[256]; int solution_n; } kept;

void keep_game(void)
{
    int i;
    kept.g = g;
    kept.solution_n = solution_n;
    for (i = 0; i < 256; i++) {
        kept.solution[i] = solution[i];
        kept.start_face[i] = start_face[i];
        kept.start_solution[i] = start_solution[i];
    }
}

void give_back_game(void)
{
    int i;
    g = kept.g;
    solution_n = kept.solution_n;
    for (i = 0; i < 256; i++) {
        solution[i] = kept.solution[i];
        start_face[i] = kept.start_face[i];
        start_solution[i] = kept.start_solution[i];
    }
    clear_grid();                     /* tile_at() looks there */
    for (i = 0; i < g.n; i++) {
        uint8_t *p = &grid[g.z[i]][g.y[i]][g.x[i]];
        p[0] = p[1] = p[34] = p[35] = (uint8_t)(i + 1);
    }
}
