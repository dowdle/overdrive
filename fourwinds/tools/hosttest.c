/* The rules on the PC: gcc -O2 -Wall -Wextra -I. tools/hosttest.c rules.c lessons.c -o build/hosttest; arguments: seed, hands */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules.h"
#include "lessons.h"
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s (hand %ld)\n", __LINE__, #c, hand); exit(1); } } while (0)
static long hand;

/* an independent and slow test for a complete hand */
static int slow_sets(uint8_t *c, int need)
{
    int i;
    if (!need) return 1;
    for (i = 0; i < KINDS; i++) {
        if (c[i] >= 3) { c[i] -= 3; if (slow_sets(c, need - 1)) { c[i] += 3; return 1; } c[i] += 3; }
        if (i < 27 && i % 9 < 7 && c[i] && c[i + 1] && c[i + 2]) { c[i]--; c[i + 1]--; c[i + 2]--; int r = slow_sets(c, need - 1); c[i]++; c[i + 1]++; c[i + 2]++; if (r) return 1; }
    }
    return 0;
}
static int slow_complete(const uint8_t *count, int melds)
{
    uint8_t c[KINDS]; int i, n = 0, o = 0, twice = 0; memcpy(c, count, KINDS);
    for (i = 0; i < KINDS; i++) { int edge = i >= 27 || i % 9 == 0 || i % 9 == 8; n += c[i]; o += edge && c[i]; twice += edge && c[i] == 2; }
    if (n != 14 - 3 * melds) return 0;
    if (!melds && o == 13 && twice == 1) return 1;
    for (i = 0; i < KINDS; i++) if (c[i] >= 2) { c[i] -= 2; int r = slow_sets(c, 4 - melds); c[i] += 2; if (r) return 1; }
    return 0;
}

/* away() must be right: 0 exactly when a tile completes the hand; n > 0: some exchange leads to n - 1, none to less */
static void check_away(const uint8_t *count, int melds)
{
    uint8_t c[KINDS]; int d = away(count, melds), i, k, low = 99, done = 0; memcpy(c, count, KINDS);
    for (i = 0; i < KINDS; i++) if (c[i] < 4) {
        c[i]++;
        CHECK(complete(c, melds) == slow_complete(c, melds));
        done |= complete(c, melds);
        for (k = 0; k < KINDS; k++) if (c[k] && k != i) { c[k]--; int e = away(c, melds); if (e < low) low = e; c[k]++; }
        c[i]--;
    }
    CHECK((d == 0) == (done != 0));
    if (d > 0) CHECK(low == d - 1);
}

static void check_table(const struct table *t)
{
    int n[KINDS] = { 0 }, i, k, s, all = 0;
    for (i = t->next; i < t->last; i++) n[t->wall[i]]++;
    for (s = 0; s < 4; s++) {
        const struct player *p = &t->p[s]; int have = 0;
        for (i = 0; i < KINDS; i++) { n[i] += p->count[i]; have += p->count[i]; CHECK(p->count[i] <= 4); }
        CHECK(have == p->tiles);
        for (i = 0; i < p->thrown; i++) n[p->river[i]]++;
        CHECK(p->thrown <= 40);
        for (i = 0; i < p->melds; i++) for (k = 0; k < (p->meld[i].what >= KONG ? 4 : 3); k++) n[p->meld[i].face + (p->meld[i].what == CHOW ? k : 0)]++;
        CHECK(p->tiles + 3 * p->melds == 13 + ((t->phase == TO_THROW && t->turn == s) || (t->phase == OVER && t->winner == s)));
    }
    if (t->phase == TO_CLAIM && t->robbing) CHECK(1);
    for (i = 0; i < KINDS; i++) { CHECK(n[i] == 4); all += n[i]; }
    CHECK(all == WALL);
}

static void check_quick(void)                     /* helpful() against away() with each tile, random hands of every size */
{
    int n, i, k, m;
    for (n = 0; n < 60000; n++) {
        uint8_t c[KINDS] = { 0 }, see[KINDS], help[KINDS]; int span = n % 3 == 0 ? 34 : n % 3 == 1 ? 12 : 27, now; m = n % 5;
        for (i = 13 - m * 3; i > 0;) { int f = any(span); if (n % 11 == 0 && !m) { static const uint8_t o[13] = { 0, 8, 9, 17, 18, 26, 27, 28, 29, 30, 31, 32, 33 }; f = o[any(13)]; } if (c[f] < 4) { c[f]++; i--; } }
        for (i = 0; i < KINDS; i++) see[i] = 4 - c[i];
        now = away(c, m); helpful(c, m, see, help);
        for (k = 0; k < KINDS; k++) if (c[k] < 4) { c[k]++; CHECK((away(c, m) < now) == help[k]); c[k]--; }
    }
    printf("quick math: 60000 hands agree\n");
}

static void check_lessons(void)
{
    int l, k, i, r, asked = 0;
    for (l = 0; l < LESSONS; l++) for (k = 0; k < lessons[l].steps; k++) {
        const struct step *s = &lessons[l].step[k]; struct shown a, b; uint8_t c[KINDS] = { 0 }; int oks = 0, bad = 0, ends = 0; hand = l * 100 + k;
        for (i = 0; i < LINES; i++) { if (!s->text[i]) ends = 1; else { CHECK(!ends); if (strlen(s->text[i]) > 50) { printf("too long: %s\n", s->text[i]); bad = 1; } } } CHECK(!bad);
        read_tiles(s->row, &a); read_tiles(s->row2, &b);
        for (r = 0; r < 2; r++) { struct shown *q = r ? &b : &a; int w = q->n * 18; for (i = 0; i < q->n; i++) { w += q->gap[i] * 8; if (!r || !a.n) c[q->face[i]]++; } CHECK(w <= 304); }
        for (i = 0; i < b.n; i++) oks += b.ok[i];
        CHECK((s->kind == ASK) == (oks > 0)); CHECK((s->kind == ASK) == (s->right != 0 && s->wrong != 0));
        if (s->right) CHECK(strlen(s->right) <= 50 && strlen(s->wrong) <= 50);
        for (i = 0; i < KINDS; i++) CHECK(c[i] <= 4);
        if (s->check == IS_HAND) CHECK(slow_complete(c, 0));
        if (s->check == IS_WAIT) for (i = 0; i < b.n; i++) { c[b.face[i]]++; CHECK(slow_complete(c, 0) == b.ok[i]); c[b.face[i]]--; }
        if (s->check == IS_PUNG) { int n = 0; for (i = 0; i < KINDS; i++) n += c[i]; CHECK(n == 13); for (i = 0; i < b.n; i++) CHECK((c[b.face[i]] >= 2) == b.ok[i]); }
        if (s->check == IS_THROW) {                /* the right ones, and only they, leave the hand as close as possible with the most help */
            int d[SHOWN], h[SHOWN], low = 99, most = 0; uint8_t see[KINDS], help[KINDS]; CHECK(b.n == 14);
            for (i = 0; i < b.n; i++) { c[b.face[i]]--; for (r = 0; r < KINDS; r++) see[r] = 4 - c[r]; d[i] = away(c, 0); h[i] = helpful(c, 0, see, help); if (d[i] < low) low = d[i]; c[b.face[i]]++; }
            for (i = 0; i < b.n; i++) if (d[i] == low && h[i] > most) most = h[i];
            for (i = 0; i < b.n; i++) if ((d[i] == low && h[i] == most) != b.ok[i]) { printf("lesson %d step %d tile %d (face %d): away %d help %d, best %d %d, marked %d\n", l + 1, k + 1, i, b.face[i], d[i], h[i], low, most, b.ok[i]); bad = 1; }
            CHECK(!bad);
        }
        asked += s->kind == ASK;
    }
    printf("%d lessons, %d questions: all right\n", LESSONS, asked);
}

int main(int argc, char **argv)
{
    static struct table t; long hands = argc > 2 ? atol(argv[2]) : 1000, draws = 0, own = 0, chows = 0, pungs = 0, kongs = 0, robbed = 0, turns = 0, checked = 0, why[8] = { 0 }; int s, i;
    int mix = argc > 3; long orphan = 0, ready_turn[4] = { 0 }; int skill[4] = { 1, 1, 1, 1 };
    if (mix) { skill[0] = 2; skill[1] = 0; skill[2] = 1; skill[3] = 0; }
    check_lessons(); hand = 0; check_quick();
    rules_seed = 77u + (argc > 1 ? (uint32_t)atoi(argv[1]) * 7919u : 0);
    new_game(&t);
    for (hand = 0; hand < hands; hand++) {
        int before = t.wins[0] + t.wins[1] + t.wins[2] + t.wins[3], steps = 0;
        deal(&t);
        while (t.phase != OVER) {
            CHECK(++steps < 1000);
            check_table(&t);
            if (t.phase == TO_DRAW) { draw(&t); turns++; }
            else if (t.phase == TO_THROW) {
                struct advice a; int f;
                CHECK(can_win(&t) == (t.drawn != NONE && slow_complete(t.p[t.turn].count, t.p[t.turn].melds)));
                if (can_win(&t)) { do_win(&t); own++; continue; }
                if ((f = computer_kong(&t)) != NONE) { do_kong(&t, f); kongs++; continue; }
                advise(&t, t.turn, skill[t.turn], &a); CHECK(a.face < KINDS && t.p[t.turn].count[a.face] && a.away >= 0);
                why[a.why]++;
                throw_tile(&t, a.face);
                CHECK(a.away == away(t.p[t.turn].count, t.p[t.turn].melds));
                if (hand % 40 == 0) { check_away(t.p[t.turn].count, t.p[t.turn].melds); checked++;
                    uint8_t see[KINDS], help[KINDS], c[KINDS]; int n = 0; unseen(&t, t.turn, see); helpful(t.p[t.turn].count, t.p[t.turn].melds, see, help); memcpy(c, t.p[t.turn].count, KINDS);
                    for (i = 0; i < KINDS; i++) if (c[i] < 4) { c[i]++; CHECK((away(c, t.p[t.turn].melds) < a.away) == help[i]); c[i]--; n += help[i] * see[i]; CHECK(see[i] <= 4); }
                    CHECK(n == a.tiles); }
            } else {
                int want[4] = { 0 }; struct claim_advice c;
                for (s = 0; s < 4; s++) if (s != t.turn) { int can = claims(&t, s); if (can) { advise_claim(&t, s, can, skill[s], &c); want[s] = c.take; CHECK((c.take & can) == c.take); if (c.take & C_WIN && t.robbing) robbed++; } }
                i = t.p[0].melds + t.p[1].melds + t.p[2].melds + t.p[3].melds;
                settle(&t, want);
                if (t.p[0].melds + t.p[1].melds + t.p[2].melds + t.p[3].melds > i) { const struct player *p = &t.p[t.turn]; int w = p->meld[p->melds - 1].what; if (w == CHOW) chows++; else if (w == PUNG) pungs++; else kongs++; }
            }
        }
        check_table(&t);
        if (t.winner == NONE) draws++;
        else {
            uint8_t sets[8]; const struct player *p = &t.p[t.winner]; int n = sets_of(p->count, sets);
            CHECK(slow_complete(p->count, p->melds)); if (!n) orphan++; else CHECK(n == 5 - p->melds);
        }
        CHECK(t.wins[0] + t.wins[1] + t.wins[2] + t.wins[3] == before + (t.winner != NONE));
        next_deal(&t);
    }
    (void)ready_turn;
    printf("%ld hands: won by seat %d %d %d %d, nobody %ld; own draw %ld, robbed kong %ld, orphans %ld; %.1f draws a hand; chows %.2f pungs %.2f kongs %.2f a hand; %ld positions checked\n", hands, t.wins[0], t.wins[1], t.wins[2], t.wins[3], draws, own, robbed, orphan, turns / (double)hands, chows / (double)hands, pungs / (double)hands, kongs / (double)hands, checked);
    printf("why:"); for (i = 0; i < 8; i++) printf(" %ld", why[i]); puts("");
    return 0;
}
