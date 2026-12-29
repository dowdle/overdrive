/* game.h - the rules of mahjongg solitaire, without anything of the Jaguar (tools/hosttest.c runs them on a PC) */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>

#define MAX_TILES 228
#define LIFT 3                        /* pixels a level is shifted */
#define NONE 255                      /* no tile; alive[NONE] is always 0 */

struct layout { char name[21]; uint16_t first; uint16_t count; struct { int16_t oy, lens_x, lens_y; } view[4]; };
extern const struct layout layouts[];
extern const int layout_count;
extern const uint8_t layout_tiles[][3];

struct board {
    int n, left;                      /* tiles of the layout, tiles still on the board */
    int undo_n;
    uint8_t x[256], y[256], z[256];   /* half tiles, level */
    uint8_t face[256];                /* 0..41 */
    uint8_t alive[256];
    uint8_t above[256][4], lft[256][2], rgt[256][2];
    uint8_t undo[MAX_TILES];
};
extern struct board g;
extern int lift_x, lift_y;           /* -LIFT or LIFT: the direction, by the view */
extern uint32_t rng;
extern uint8_t solution[256];
extern int solution_n;                /* tiles in it, 0 = none known */

uint32_t rnd(uint32_t below);         /* below <= 65536 */
int  group(int face);                 /* tiles match when their groups are equal */
void load_tiles(const uint8_t (*t)[3], int n);   /* x, y, level in drawing order; faces come later */
void load_layout(int which);
int  is_free(int t);
int  deal(void);                      /* new solvable board; number of tries */
void restart(void);                   /* the board of the last deal() again */
void keep_game(void);                 /* puts the whole game aside; one place only */
void give_back_game(void);
int  shuffle(void);                   /* new faces for what is left, solvable; 0 = cannot be done */
int  count_pairs(void);
int  winnable(void);                  /* 1: only pairs of the solution have been taken, so it still works */
int  find_hint(int nth, int *a, int *b);   /* a pair to take, nth choice (wraps around); 0 = none */
int  take(int a, int b);              /* remove a matching pair of free tiles */
int  undo(int *a, int *b);
int  cycle(int from, int dir);        /* next / previous free tile in drawing order */
int  tile_at(int px, int py);         /* topmost tile at a pixel, measured from half tile 0,0 on level 0; or NONE */
#endif
