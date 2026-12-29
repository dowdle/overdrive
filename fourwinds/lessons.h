/* lessons.h - the tutorial as data; tools/hosttest.c checks every answer with the rules.
 * Tiles as text: c b d = characters, bamboos, dots, then digits; w = winds E S W N; z = dragons R G W (white); a blank is a gap;
 * ! before a tile: a right answer. */
#ifndef LESSONS_H
#define LESSONS_H
#include "rules.h"
enum { SHOW, ASK, PLAY };                         /* ASK: choose a tile of the last row; PLAY: a hand with the coach */
enum { NO_CHECK, IS_HAND, IS_WAIT, IS_THROW, IS_PUNG };                        /* what the test proves, see hosttest.c */
#define LINES 6
struct step { uint8_t kind, check; const char *text[LINES]; const char *row, *row2; const char *right, *wrong; };
struct lesson { const char *title; uint8_t steps; const struct step *step; };
#define LESSONS 10
extern const struct lesson lessons[LESSONS];
#define SHOWN 16
struct shown { uint8_t face[SHOWN], ok[SHOWN], gap[SHOWN]; int n; };           /* gap: before this tile */
void read_tiles(const char *s, struct shown *out);
#endif
