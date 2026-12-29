/* rules.c - see rules.h */
#include "rules.h"

uint32_t rules_seed = 20261228u;
void (*rules_idle)(void);

int any(int n)
{
    rules_seed ^= rules_seed << 13;
    rules_seed ^= rules_seed >> 17;
    rules_seed ^= rules_seed << 5;
    return (int)((rules_seed >> 8 & 0x7FFF) * (uint32_t)n >> 15);
}

/* ---- the table ---- */
void new_game(struct table *t)
{
    char *p = (char *)t;
    int i;
    for (i = 0; i < (int)sizeof *t; i++)
        p[i] = 0;
    t->round = EAST;
    t->dealer = any(4);
}

int seat_wind(const struct table *t, int seat) { return (seat - t->dealer) & 3; }
int left(const struct table *t) { return t->last - t->next; }

void deal(struct table *t)
{
    int i, k;
    for (i = 0; i < WALL; i++)
        t->wall[i] = (uint8_t)(i >> 2);
    for (i = WALL - 1; i > 0; i--) {
        uint8_t v = t->wall[i];
        k = any(i + 1);
        t->wall[i] = t->wall[k];
        t->wall[k] = v;
    }
    for (i = 0; i < 4; i++) {
        struct player *p = &t->p[i];
        for (k = 0; k < KINDS; k++)
            p->count[k] = 0;
        p->melds = p->thrown = 0;
        p->tiles = 13;
    }
    t->next = 0;
    t->last = WALL;
    for (i = 0; i < 52; i++)
        t->p[(t->dealer + i) & 3].count[t->wall[t->next++]]++;
    t->turn = t->dealer;
    t->phase = TO_DRAW;
    t->drawn = t->thrown = t->winner = NONE;
    t->robbing = 0;
}

void next_deal(struct table *t)
{
    t->hands++;
    if (t->winner == t->dealer || t->winner == NONE)
        return;
    t->dealer = (t->dealer + 1) & 3;
}

static void over(struct table *t, int winner, int face, int from)
{
    t->phase = OVER;
    t->winner = winner;
    t->win_tile = face;
    t->win_from = from;
    if (winner != NONE)
        t->wins[winner]++;
}

static int take(struct table *t, int back)
{
    int f;
    if (t->next >= t->last) {
        over(t, NONE, NONE, NONE);
        return NONE;
    }
    f = back ? t->wall[--t->last] : t->wall[t->next++];
    t->p[t->turn].count[f]++;
    t->p[t->turn].tiles++;
    t->drawn = f;
    t->phase = TO_THROW;
    return f;
}
int draw(struct table *t) { return take(t, 0); }

void throw_tile(struct table *t, int face)
{
    struct player *p = &t->p[t->turn];
    p->count[face]--;
    p->tiles--;
    p->river[p->thrown++] = (uint8_t)face;
    t->thrown = face;
    t->drawn = NONE;
    t->robbing = 0;
    t->phase = TO_CLAIM;
}

int can_win(const struct table *t)
{
    return t->phase == TO_THROW && t->drawn != NONE && complete(t->p[t->turn].count, t->p[t->turn].melds);
}
void do_win(struct table *t) { over(t, t->turn, t->drawn, t->turn); }

int can_kong(const struct table *t, int face)
{
    const struct player *p = &t->p[t->turn];
    int i;
    if (t->phase != TO_THROW || t->drawn == NONE || t->next >= t->last)
        return 0;
    if (p->count[face] == 4)
        return HIDDEN_KONG;
    if (p->count[face])
        for (i = 0; i < p->melds; i++)
            if (p->meld[i].what == PUNG && p->meld[i].face == face)
                return KONG;
    return 0;
}

void do_kong(struct table *t, int face)
{
    struct player *p = &t->p[t->turn];
    int i;
    if (p->count[face] == 4) {
        struct meld *m = &p->meld[p->melds++];
        m->what = HIDDEN_KONG;
        m->face = (uint8_t)face;
        m->from = (uint8_t)t->turn;
        p->count[face] = 0;
        p->tiles -= 4;
        take(t, 1);
        return;
    }
    for (i = 0; i < p->melds; i++)
        if (p->meld[i].what == PUNG && p->meld[i].face == face)
            p->meld[i].what = KONG;
    p->count[face]--;
    p->tiles--;
    t->thrown = face;                 /* the others may win with it */
    t->drawn = NONE;
    t->robbing = 1;
    t->phase = TO_CLAIM;
}

int claims(const struct table *t, int seat)
{
    const struct player *p = &t->p[seat];
    uint8_t c[KINDS];
    int f = t->thrown, can = 0, i, r;
    if (t->phase != TO_CLAIM || seat == t->turn)
        return 0;
    for (i = 0; i < KINDS; i++)
        c[i] = p->count[i];
    c[f]++;
    if (complete(c, p->melds))
        can = C_WIN;
    if (t->robbing || t->next >= t->last)         /* the last tile can only be won with */
        return can;
    if (p->count[f] >= 2)
        can |= C_PUNG;
    if (p->count[f] == 3)
        can |= C_KONG;
    if (f < 27 && seat == ((t->turn + 1) & 3)) {
        r = RANK(f);
        if (r <= 6 && p->count[f + 1] && p->count[f + 2]) can |= C_CHOW1;
        if (r >= 1 && r <= 7 && p->count[f - 1] && p->count[f + 1]) can |= C_CHOW2;
        if (r >= 2 && p->count[f - 1] && p->count[f - 2]) can |= C_CHOW3;
    }
    return can;
}

void settle(struct table *t, const int want[4])
{
    int i, s, f = t->thrown;
    for (i = 1; i < 4; i++) {         /* a win goes first, the next in turn before the others */
        s = (t->turn + i) & 3;
        if (want[s] & C_WIN) {
            if (t->robbing) {         /* the pung stays a pung */
                struct player *q = &t->p[t->turn];
                int k;
                for (k = 0; k < q->melds; k++)
                    if (q->meld[k].face == f && q->meld[k].what == KONG)
                        q->meld[k].what = PUNG;
            } else
                t->p[t->turn].thrown--;
            t->p[s].count[f]++;
            t->p[s].tiles++;
            over(t, s, f, t->turn);
            return;
        }
    }
    if (t->robbing) {                 /* nobody: the tile from the back of the wall */
        t->robbing = 0;
        take(t, 1);
        return;
    }
    for (i = 0; i < 2; i++)           /* pung and kong before chow */
        for (s = 0; s < 4; s++) {
            int w = want[s] & (i ? C_CHOW : C_PUNG | C_KONG);
            if (w && s != t->turn) {
                struct player *p = &t->p[s];
                struct meld *m = &p->meld[p->melds++];
                t->p[t->turn].thrown--;
                m->from = (uint8_t)t->turn;
                t->turn = s;
                t->drawn = NONE;
                if (w & (C_PUNG | C_KONG)) {
                    int n = w & C_KONG ? 3 : 2;
                    m->what = w & C_KONG ? KONG : PUNG;
                    m->face = (uint8_t)f;
                    p->count[f] -= (uint8_t)n;
                    p->tiles -= (uint8_t)n;
                    if (w & C_KONG) {
                        take(t, 1);
                        return;
                    }
                } else {
                    int low = w & C_CHOW1 ? f : w & C_CHOW2 ? f - 1 : f - 2, k;
                    m->what = CHOW;
                    m->face = (uint8_t)low;
                    for (k = low; k < low + 3; k++)
                        if (k != f)
                            p->count[k]--;
                    p->tiles -= 2;
                }
                t->phase = TO_THROW;
                return;
            }
        }
    t->turn = (t->turn + 1) & 3;
    t->phase = TO_DRAW;
    if (t->next >= t->last)
        over(t, NONE, NONE, NONE);
}

/* ---- a complete hand ---- */
static int orphans(const uint8_t *c)              /* how many of the thirteen; + 20 with a pair among them */
{
    static const uint8_t which[13] = { 0, 8, 9, 17, 18, 26, 27, 28, 29, 30, 31, 32, 33 };
    int i, n = 0, pair = 0;
    for (i = 0; i < 13; i++) {
        n += c[which[i]] > 0;
        pair |= c[which[i]] > 1;
    }
    return n + pair * 20;
}

static int only_sets(uint8_t *c, uint8_t *out, int n)                  /* takes sets off from the left: there is only one way */
{
    int i, k;
    for (i = 0; i < KINDS; i++) {
        while (c[i] >= 3) {
            /* three equal ones or three runs: the same for what follows, the pung is worth more */
            out[n++] = (uint8_t)(PUNG << 6 | i);
            c[i] -= 3;
        }
        while (c[i]) {
            if (i >= 27 || RANK(i) > 6 || !c[i + 1] || !c[i + 2])
                return -1;
            for (k = 0; k < 3; k++)
                c[i + k]--;
            out[n++] = (uint8_t)(CHOW << 6 | i);
        }
    }
    return n;
}

int sets_of(const uint8_t count[KINDS], uint8_t out[5])
{
    uint8_t c[KINDS];
    int i, k, n, have;
    for (i = 0; i < KINDS; i++) {
        have = count[i];              /* not in the condition: jagc bug 7 */
        if (have >= 2) {
            for (k = 0; k < KINDS; k++)
                c[k] = count[k];
            c[i] -= 2;
            if ((n = only_sets(c, out, 0)) >= 0) {
                out[n] = (uint8_t)(3 << 6 | i);
                return n + 1;
            }
        }
    }
    return 0;
}

int complete(const uint8_t count[KINDS], int melds)
{
    uint8_t out[8];
    int i, n = 0, odd = 0, sum;
    for (i = 0; i < 27; i += 9) {     /* quick: only one suit has the pair, the others whole sets */
        const uint8_t *c = count + i;
        sum = c[0] + c[1] + c[2] + c[3] + c[4] + c[5] + c[6] + c[7] + c[8];
        n += sum;
        sum = (int)((uint16_t)sum % 3u);
        if (sum == 1)
            return !melds && orphans(count) == 33;
        odd += sum == 2;
    }
    for (i = 27; i < KINDS; i++) {
        n += count[i];
        if (count[i] == 1 || count[i] == 4)
            return !melds && orphans(count) == 33;
        odd += count[i] == 2;
    }
    if (odd != 1 || n != 14 - 3 * melds)
        return !melds && n == 14 && orphans(count) == 33;
    return sets_of(count, out) > 0;
}

/* ---- how far away: for each suit the most half sets (two tiles of a set) with a given number of sets, with and without the
 * pair; then the best mixture of the suits. Results are kept, the same suit comes again and again. ---- */
struct suit { uint32_t key; int8_t half[2][5]; };
#define KEPT 1024
static struct suit kept[KEPT];

static void with(struct suit *to, const struct suit *from, int sets, int half, int pair)        /* the better of both; from after a step */
{
    int p, i, v;
    for (p = pair; p < 2; p++)
        for (i = sets; i < 5; i++) {
            v = from->half[p - pair][i - sets];
            if (v >= 0 && v + half > to->half[p][i])
                to->half[p][i] = (int8_t)(v + half);
        }
}

/* key: how many of the lowest number, of the next one ..., 3 bits each. Every step takes something away from the lowest one. */
static void look_up(uint32_t key, struct suit *out)
{
    struct suit x, *s;
    uint32_t a, b, c;
    int i, k;
    while (key && !(key & 7))
        key >>= 3;
    s = &kept[(key ^ key >> 7 ^ key >> 15) & (KEPT - 1)];
    if (key && s->key == key) {
        *out = *s;
        return;
    }
    for (i = 0; i < 2; i++)
        for (k = 0; k < 5; k++)
            out->half[i][k] = -1;
    out->key = key;
    out->half[0][0] = 0;
    if (!key)
        return;
    a = key & 7;
    b = key >> 3 & 7;
    c = key >> 6 & 7;
    look_up(key & ~7u, &x);           /* all that is left of this kind is of no use */
    with(out, &x, 0, 0, 0);
    if (a >= 3) {
        look_up(key - 3, &x);
        with(out, &x, 1, 0, 0);
    }
    if (b && c) {
        look_up(key - 0111, &x);
        with(out, &x, 1, 0, 0);
    }
    if (a >= 2) {
        look_up(key - 2, &x);
        with(out, &x, 0, 1, 0);
        with(out, &x, 0, 0, 1);
    }
    if (b) {
        look_up(key - 011, &x);
        with(out, &x, 0, 1, 0);
    }
    if (c) {
        look_up(key - 0101, &x);
        with(out, &x, 0, 1, 0);
    }
    *s = *out;                        /* the steps may have used the same place: written last */
    if (rules_idle)
        rules_idle();
}

static const int8_t (*suit_of(const uint8_t *count))[5]                /* valid until the next call */
{
    static struct suit found;
    uint32_t key = 0;
    int i;
    for (i = 8; i >= 0; i--)
        key = key << 3 | count[i];
    look_up(key, &found);
    return (const int8_t (*)[5])found.half;
}

static void join(int8_t to[2][5], const int8_t a[2][5], const int8_t b[2][5])
{
    int pa, pb, i, k;
    for (pa = 0; pa < 2; pa++)
        for (i = 0; i < 5; i++)
            to[pa][i] = -1;
    for (pa = 0; pa < 2; pa++)
        for (i = 0; i < 5; i++)
            if (a[pa][i] >= 0)
                for (pb = 0; pb + pa < 2; pb++)
                    for (k = 0; k + i < 5; k++)
                        if (b[pb][k] >= 0 && a[pa][i] + b[pb][k] > to[pa + pb][i + k])
                            to[pa + pb][i + k] = (int8_t)(a[pa][i] + b[pb][k]);
}

static void honours(const uint8_t *count, int8_t out[2][5])
{
    int i, sets = 0, pairs = 0;
    for (i = 0; i < 5; i++)
        out[0][i] = out[1][i] = -1;
    for (i = 27; i < KINDS; i++) {
        sets += count[i] >= 3;
        pairs += count[i] == 2;
    }
    if (sets > 4)
        sets = 4;
    out[0][sets] = (int8_t)pairs;
    if (pairs)
        out[1][sets] = (int8_t)(pairs - 1);
    if (sets)                         /* a pung as the pair, if that is all there is */
        out[1][sets - 1] = (int8_t)pairs;
}

static int distance(const int8_t s[2][5], int melds)
{
    int need = 4 - melds, pair, i, low = 9, v, h;
    for (pair = 0; pair < 2; pair++)
        for (i = 0; i <= need; i++)
            if (s[pair][i] >= 0) {
                h = s[pair][i] > need - i ? need - i : s[pair][i];
                v = 2 * (need - i) - h - pair;
                if (v < low)
                    low = v;
            }
    return low;
}

static int distance2(const int8_t a[2][5], const int8_t b[2][5], int melds)        /* the same as distance(join(a, b)) */
{
    int need = 4 - melds, pa, pb, i, k, low = 9;
    for (pa = 0; pa < 2; pa++)
        for (i = 0; i <= need; i++) {
            int x = a[pa][i];
            if (x < 0)
                continue;
            for (pb = 0; pb + pa < 2; pb++)
                for (k = 0; k + i <= need; k++) {
                    int y = b[pb][k], open = need - i - k, v;
                    if (y < 0)
                        continue;
                    y += x;
                    v = open + open - (y > open ? open : y) - pa - pb;
                    if (v < low)
                        low = v;
                }
        }
    return low;
}

/* The four parts of a hand, and for each of them the join of the other three: one changed tile is then quick to judge. */
struct parts { int8_t part[4][2][5], rest[4][2][5]; };
static void take_apart(const uint8_t *c, struct parts *p)
{
    int8_t x[2][5], y[2][5];
    int g, i, k;
    for (g = 0; g < 3; g++) {
        const int8_t (*s)[5] = suit_of(c + g * 9);
        for (i = 0; i < 2; i++)
            for (k = 0; k < 5; k++)
                p->part[g][i][k] = s[i][k];
    }
    honours(c, p->part[3]);
    join(x, p->part[0], p->part[1]);
    join(y, p->part[2], p->part[3]);
    join(p->rest[0], y, p->part[1]);
    join(p->rest[1], y, p->part[0]);
    join(p->rest[2], x, p->part[3]);
    join(p->rest[3], x, p->part[2]);
}
static int with_orphans(const uint8_t *count, int melds, int d)
{
    int o;
    if (melds)
        return d;
    o = orphans(count);
    o = o > 20 ? 12 - (o - 20) : 13 - o;
    return o < d ? o : d;
}

int away(const uint8_t count[KINDS], int melds)
{
    int8_t a[2][5], b[2][5], h[2][5];
    honours(count, h);
    join(a, h, suit_of(count));
    join(b, a, suit_of(count + 9));
    join(a, b, suit_of(count + 18));
    return with_orphans(count, melds, distance(a, melds));
}

/* ---- the computer players and the coach ---- */
void unseen(const struct table *t, int seat, uint8_t out[KINDS])
{
    int i, k, s;
    for (i = 0; i < KINDS; i++)
        out[i] = (uint8_t)(4 - t->p[seat].count[i]);
    for (s = 0; s < 4; s++) {
        const struct player *p = &t->p[s];
        for (i = 0; i < p->thrown; i++)
            out[p->river[i]]--;
        for (i = 0; i < p->melds; i++) {
            const struct meld *m = &p->meld[i];
            if (m->what == CHOW)
                for (k = 0; k < 3; k++)
                    out[m->face + k]--;
            else
                out[m->face] -= m->what == PUNG ? 3 : 4;
        }
    }
}

static int away_of(const uint8_t *c, int melds, const struct parts *p, int i)      /* c differs from the parts only in the suit of i */
{
    int8_t h[2][5];
    if (i < 27)
        return with_orphans(c, melds, distance2(p->rest[SUIT(i)], suit_of(c + SUIT(i) * 9), melds));
    honours(c, h);
    return with_orphans(c, melds, distance2(p->rest[3], h, melds));
}

int helpful(const uint8_t count[KINDS], int melds, const uint8_t unseen_[KINDS], uint8_t out[KINDS])
{
    uint8_t c[KINDS];
    struct parts p;
    int i, now, n = 0, rare;
    for (i = 0; i < KINDS; i++) {
        c[i] = count[i];
        out[i] = 0;
    }
    take_apart(c, &p);
    now = with_orphans(c, melds, distance2(p.rest[3], p.part[3], melds));
    rare = !melds && with_orphans(c, 0, 99) == now;                    /* on the way to the thirteen orphans */
    for (i = 0; i < KINDS; i++) {
        int r = i < 27 ? RANK(i) : 0;
        if (c[i] == 4)
            continue;
        if (!c[i] && !rare && (i >= 27 || !((r > 0 && c[i - 1]) || (r > 1 && c[i - 2]) || (r < 8 && c[i + 1]) || (r < 7 && c[i + 2]))))
            continue;                 /* nothing near it: it cannot help */
        c[i]++;
        if (away_of(c, melds, &p, i) < now) {
            out[i] = 1;
            n += unseen_[i];
        }
        c[i]--;
    }
    return n;
}

static int neighbours(const uint8_t *c, int f)    /* tiles that could make a set with it, itself not counted */
{
    int r, n = c[f] - 1;
    if (f >= 27)
        return n;
    r = RANK(f);
    if (r > 0) n += c[f - 1];
    if (r > 1) n += c[f - 2];
    if (r < 8) n += c[f + 1];
    if (r < 7) n += c[f + 2];
    return n;
}

static int danger(const struct table *t, int seat)                     /* somebody may be nearly done */
{
    int s, d = 0;
    for (s = 0; s < 4; s++)
        if (s != seat && t->p[s].melds >= 3)
            d = 1;
    return d || left(t) < 24;
}

/* skill 0: a beginner, who overlooks things; 1 plays well; 2 also takes care what the others could want */
void advise(const struct table *t, int seat, int skill, struct advice *a)
{
    const struct player *p = &t->p[seat];
    uint8_t c[KINDS], see[KINDS], help[KINDS];
    int8_t dist[KINDS];
    int i, k, low = 9, top = -32000, careful = skill == 2 && danger(t, seat);
    struct parts parts;
    unseen(t, seat, see);
    for (i = 0; i < KINDS; i++) {
        c[i] = p->count[i];
        dist[i] = 9;
    }
    take_apart(c, &parts);
    for (i = 0; i < KINDS; i++)
        if (c[i]) {
            c[i]--;
            dist[i] = (int8_t)away_of(c, p->melds, &parts, i);
            c[i]++;
            if (dist[i] < low)
                low = dist[i];
        }
    a->face = NONE;
    for (i = 0; i < KINDS; i++)
        if (c[i] && dist[i] == low) {
            int v, n, kinds = 0, r = i < 27 ? RANK(i) : 0;
            c[i]--;
            n = helpful(c, p->melds, see, help);
            c[i]++;
            for (k = 0; k < KINDS; k++)
                kinds += help[k] && see[k];
            v = n * 8 - neighbours(c, i) * 3;
            v += i >= 27 ? 6 : r == 0 || r == 8 ? 4 : r == 1 || r == 7 ? 2 : 0;    /* what is least useful goes first */
            if (careful && low > 0) {
                int s, safe = 0;
                for (s = 0; s < 4; s++)
                    for (k = 0; s != seat && k < t->p[s].thrown; k++)
                        safe += t->p[s].river[k] == i;
                v += (safe > 2 ? 2 : safe) * 14 * low;
            }
            if (skill == 0)
                v += any(60);
            if (v > top) {
                top = v;
                a->face = i;
                a->tiles = n;
                a->kinds = kinds;
            }
        }
    a->away = low;
    i = a->face;
    k = neighbours(c, i);
    a->why = low == 0 ? WHY_READY : i >= 27 && c[i] == 1 ? (see[i] <= 1 ? WHY_GONE : WHY_HONOUR) : k == 0 ? WHY_ALONE :
             c[i] == 1 && i < 27 && (RANK(i) == 0 || RANK(i) == 8) ? WHY_EDGE : WHY_MOST;
    if (low < 0)
        a->why = WHY_WIN;
}

static int best_after(const struct player *p, int face, int what, int *melds)      /* away after this claim and the best throw */
{
    uint8_t c[KINDS];
    struct parts parts;
    int i, low = 9, d;
    for (i = 0; i < KINDS; i++)
        c[i] = p->count[i];
    *melds = p->melds + 1;
    if (what == C_PUNG)
        c[face] -= 2;
    else if (what == C_KONG) {
        c[face] -= 3;
        return away(c, *melds);
    } else {
        int from = what == C_CHOW1 ? face : what == C_CHOW2 ? face - 1 : face - 2;
        for (i = from; i < from + 3; i++)
            if (i != face)
                c[i]--;
    }
    take_apart(c, &parts);
    for (i = 0; i < KINDS; i++)
        if (c[i]) {
            c[i]--;
            d = away_of(c, *melds, &parts, i);
            c[i]++;
            if (d < low)
                low = d;
        }
    return low;
}

void advise_claim(const struct table *t, int seat, int can, int skill, struct claim_advice *a)
{
    const struct player *p = &t->p[seat];
    int bit, d, m;
    a->take = 0;
    a->now = a->then = away(p->count, p->melds);
    if (can & C_WIN) {
        a->take = C_WIN;
        a->then = -1;
        return;
    }
    for (bit = C_KONG; bit; bit >>= 1)
        if (can & bit) {
            d = best_after(p, t->thrown, bit, &m);
            if (d < a->then || (bit == C_KONG && d == a->then)) {
                a->then = d;
                a->take = bit;
            }
        }
    if (skill == 0 && a->take && any(3) == 0)
        a->take = 0;
}

int computer_kong(const struct table *t)
{
    const struct player *p = &t->p[t->turn];
    uint8_t c[KINDS];
    int f, i, was, d, low = 9;
    for (f = 0; f < KINDS; f++)
        if (can_kong(t, f)) {
            for (i = 0; i < KINDS; i++)
                c[i] = p->count[i];
            for (i = 0; i < KINDS; i++)
                if (c[i]) {
                    c[i]--;
                    d = away(c, p->melds);
                    c[i]++;
                    if (d < low)
                        low = d;
                }
            was = low;
            i = c[f] == 4;
            c[f] = 0;
            if (away(c, p->melds + i) <= was)
                return f;
        }
    return NONE;
}
