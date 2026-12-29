/* scores.h - the high scores in the cartridge's save chip */
#ifndef SCORES_H
#define SCORES_H
#include <stdint.h>
#define PLACES 38
#define PER_BOARD 10
#define FREE 127
#define MAX_TIME 4095u                /* seconds; longer games are listed with this time */
#define MAX_CHEATS 63u
struct high_score { uint8_t layout, cheats; uint16_t time; };
extern struct high_score best[PLACES];

uint32_t chip_get(uint32_t w);        /* word 0 to 63 of the chip, in main.c */
void chip_put(uint32_t w, uint32_t v);
void load_scores(void);
int  score_of(int l, uint32_t seconds, uint32_t cheats);
int  worst(int l);                    /* place of the lowest score of a layout, -1 = it has none */
int  rank_of(int l, uint32_t seconds, uint32_t cheats);   /* the rank this would get, 0 = not on the list */
int  add_score(int l, uint32_t seconds, uint32_t cheats); /* returns the place in best[], -1 = not on the list */
void merge_scores(const struct high_score *other);       /* PLACES of them */
int  sorted(int l, uint8_t *place);   /* the places of a layout, best first; returns how many (up to 10) */
#endif
