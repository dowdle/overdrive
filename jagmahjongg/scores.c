/* scores.c - see scores.h; tools/scoretest.c tests it on a PC */
#include "game.h"
#include "scores.h"

/* ---- up to 10 for each layout, 38 in all: more does not fit into the chip (64 words of 16 bits).
 * Words 3 to 62: 38 times 25 bits, 7 for the layout (127 = free place), 12 for the seconds, 6 for hints and mixes.
 * Word 63 is written last (the words go to the chip in order) and says that the others are valid. ---- */
#define FIRST 3u
#define MARK_WORD 63u
#define MARK 0x4A56u
#define BITS 25u
struct high_score best[PLACES];

void load_scores(void)                /* a new or foreign chip: no scores yet */
{
    uint32_t w, i, bit;
    if (chip_get(MARK_WORD) != MARK) {
        for (w = FIRST; w < MARK_WORD; w++)
            chip_put(w, 0xFFFFu);
        chip_put(MARK_WORD, MARK);
    }
    for (i = 0; i < PLACES; i++) {
        uint32_t v = 0;
        for (bit = i * BITS; bit < i * BITS + BITS; bit++)
            v = v << 1 | (chip_get(FIRST + (bit >> 4)) >> (15 - (bit & 15)) & 1);
        best[i].layout = (uint8_t)(v >> 18);
        best[i].time = (uint16_t)(v >> 6 & MAX_TIME);
        best[i].cheats = (uint8_t)(v & MAX_CHEATS);
        if (best[i].layout >= layout_count)
            best[i].layout = FREE;
    }
}

/* As KMahjongg: 20 points for each tile, one for each second under 20 minutes, 20 less for each "cheat": a hint is one,
 * a mix 15. */
int score_of(int l, uint32_t seconds, uint32_t cheats)
{
    int s = layouts[l].count * 20 - (int)(cheats > MAX_CHEATS ? MAX_CHEATS : cheats) * 20;
    if (seconds < 1200)
        s += 1200 - (int)seconds;
    return s < 0 ? 0 : s;
}

static uint32_t value(int l, uint32_t seconds, uint32_t cheats)        /* to compare: the score, then the time */
{
    if (seconds > MAX_TIME)
        seconds = MAX_TIME;
    return (uint32_t)score_of(l, seconds, cheats) << 12 | (MAX_TIME - seconds);
}

static uint32_t value_at(int i) { return value(best[i].layout, best[i].time, best[i].cheats); }

int worst(int l)
{
    int i, s = -1;
    uint32_t v = 0;
    for (i = 0; i < PLACES; i++)
        if (best[i].layout == l && (s < 0 || value_at(i) < v)) {
            s = i;
            v = value_at(i);
        }
    return s;
}

/* Where a new score would go. When all places are taken, the lowest score of the layout with the most entries goes: the
 * best one of each layout stays as long as possible. */
static int find(int l, uint32_t seconds, uint32_t cheats, int *rank)
{
    static uint8_t count[128];
    uint32_t v = value(l, seconds, cheats);
    int i, place = -1, most = l;
    *rank = 1;
    for (i = 0; i < 128; i++)
        count[i] = 0;
    for (i = PLACES - 1; i >= 0; i--) {
        count[best[i].layout]++;
        if (best[i].layout == FREE)
            place = i;
        else if (best[i].layout == l && value_at(i) >= v)
            ++*rank;
    }
    if (*rank > PER_BOARD)
        return -1;
    if (count[l] == PER_BOARD)
        return worst(l);
    if (place >= 0)
        return place;
    for (i = 0; i < layout_count; i++)
        if (count[i] > count[most] || (!count[l] && count[i] == count[most] && count[i] == 1 &&
                                       value_at(worst(i)) < value_at(worst(most))))
            most = i;
    if (most == l && *rank > count[l])
        return -1;                    /* it would be the one that goes */
    return worst(most);
}

int rank_of(int l, uint32_t seconds, uint32_t cheats)
{
    int rank;
    return find(l, seconds, cheats, &rank) < 0 ? 0 : rank;
}

int add_score(int l, uint32_t seconds, uint32_t cheats)
{
    int rank, place = find(l, seconds, cheats, &rank);
    uint32_t v, bit, i;
    if (place < 0)
        return -1;
    if (seconds > MAX_TIME)
        seconds = MAX_TIME;
    if (cheats > MAX_CHEATS)
        cheats = MAX_CHEATS;
    best[place].layout = (uint8_t)l;
    best[place].time = (uint16_t)seconds;
    best[place].cheats = (uint8_t)cheats;
    v = (uint32_t)l << 18 | seconds << 6 | cheats;
    for (i = 0, bit = (uint32_t)place * BITS; i < BITS; i++, bit++) {
        uint32_t w = FIRST + (bit >> 4), m = 0x8000u >> (bit & 15);
        chip_put(w, (chip_get(w) & ~m) | (v >> (BITS - 1 - i) & 1 ? m : 0));
    }
    return place;
}

void merge_scores(const struct high_score *other)      /* those of the chip into those of the card: none is lost, none is there twice */
{
    int i, k;
    for (i = 0; i < PLACES; i++) {
        if (other[i].layout == FREE)
            continue;
        for (k = 0; k < PLACES; k++)
            if (best[k].layout == other[i].layout && best[k].time == other[i].time && best[k].cheats == other[i].cheats)
                break;
        if (k == PLACES)
            add_score(other[i].layout, other[i].time, other[i].cheats);
    }
}

int sorted(int l, uint8_t *place)
{
    int i, k, n = 0;
    for (i = 0; i < PLACES; i++)
        if (best[i].layout == l && n < PER_BOARD) {
            for (k = n++; k > 0 && value_at(place[k - 1]) < value_at(i); k--)
                place[k] = place[k - 1];
            place[k] = (uint8_t)i;
        }
    return n;
}
