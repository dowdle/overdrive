/* rules.h - four-player mahjong, Hong Kong rules without scoring yet; no Jaguar code. tools/hosttest.c plays it on the PC.
 * Faces: 0-8 characters 1-9, 9-17 bamboos, 18-26 dots, 27-30 winds N S E W (order of the pictures), 31-33 dragons white, green, red
 * Seats: 0 is the person; 1 sits to the right and plays next, 2 opposite, 3 to the left. */
#ifndef RULES_H
#define RULES_H
#include <stdint.h>
#define KINDS 34
#define WALL 136
#define NONE 255
#define SUIT(f) ((f) < 27 ? (uint8_t)(f) / 9u : 3)
#define RANK(f) ((uint8_t)(f) % 9u)               /* 0 to 8, suits only */
enum { CHOW, PUNG, KONG, HIDDEN_KONG };
enum { EAST, SOUTH, WEST, NORTH };
struct meld { uint8_t what, face, from; };        /* face: the lowest; from: the seat that threw the claimed tile */
struct player {
    uint8_t count[KINDS];             /* the concealed tiles */
    uint8_t tiles;                    /* how many; 13 or 14 with three for each meld */
    uint8_t melds;
    struct meld meld[4];
    uint8_t river[40], thrown;        /* what was thrown and not claimed */
};
enum { TO_DRAW, TO_THROW, TO_CLAIM, OVER };       /* what comes next */
enum { C_CHOW1 = 1, C_CHOW2 = 2, C_CHOW3 = 4, C_CHOW = 7, C_PUNG = 8, C_KONG = 16, C_WIN = 32 };
                                                  /* CHOW1: the tile is the lowest of the run, 2: the middle, 3: the highest */
struct table {
    struct player p[4];
    uint8_t wall[WALL];
    int next, last;                   /* the wall: next tile from the front, last from the back (after a kong) */
    int dealer, round, turn, phase;   /* round: the wind of the round */
    int drawn;                        /* the tile just drawn, NONE after a claim */
    int thrown;                       /* the tile on offer in TO_CLAIM */
    int robbing;                      /* it was added to a pung: only a win can take it */
    int winner, win_tile, win_from;   /* OVER: NONE = nobody; win_from = winner: drawn */
    int wins[4], hands;
};
extern uint32_t rules_seed;
int  any(int n);
void new_game(struct table *t);
void deal(struct table *t);
void next_deal(struct table *t);      /* who deals next: a dealer who wins stays */
int  seat_wind(const struct table *t, int seat);
int  left(const struct table *t);     /* tiles in the wall */
int  draw(struct table *t);           /* TO_DRAW -> TO_THROW, or OVER; returns the face */
void throw_tile(struct table *t, int face);       /* TO_THROW -> TO_CLAIM */
int  can_win(const struct table *t);              /* the one whose turn it is, with the tile just drawn */
int  can_kong(const struct table *t, int face);   /* 0, or how: HIDDEN_KONG, KONG (adding to a pung) */
void do_kong(struct table *t, int face);
void do_win(struct table *t);
int  claims(const struct table *t, int seat);     /* C_ what this seat could do with the thrown tile */
void settle(struct table *t, const int want[4]);  /* one C_ bit or 0 for each seat; -> next phase */
/* the hand */
int  complete(const uint8_t count[KINDS], int melds);                  /* four sets and a pair, or thirteen orphans */
int  sets_of(const uint8_t count[KINDS], uint8_t out[5]);              /* a complete hand: sets as what << 6 | face, the pair last */
int  away(const uint8_t count[KINDS], int melds);                      /* -1 complete, 0 one tile short (ready), 1, 2 ... */
/* the computer players and the coach */
enum { WHY_WIN, WHY_READY, WHY_HONOUR, WHY_GONE, WHY_ALONE, WHY_EDGE, WHY_SAFE, WHY_MOST };
struct advice { int face, away, kinds, tiles, why; };                  /* kinds, tiles: what would help next, still unseen */
void unseen(const struct table *t, int seat, uint8_t out[KINDS]);      /* how many this seat has not seen yet */
int  helpful(const uint8_t count[KINDS], int melds, const uint8_t unseen_[KINDS], uint8_t out[KINDS]);   /* tiles that bring the hand closer */
void advise(const struct table *t, int seat, int skill, struct advice *a);        /* 14 tiles: what to throw */
struct claim_advice { int take, now, then; };     /* take: C_ or 0; away before and after */
void advise_claim(const struct table *t, int seat, int can, int skill, struct claim_advice *a);
int  computer_kong(const struct table *t);        /* a face, or NONE */
extern void (*rules_idle)(void);      /* called now and then while thinking */
#endif
