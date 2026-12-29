/* ground.h - the background of the board */
#ifndef GROUND_H
#define GROUND_H
#include <stdint.h>
#define GROUND 0x180000u              /* 153,600 bytes for the picture: free memory above the data of gfx.jc */
#define ABOVE_GROUND 0x1A6000u        /* the turned tiles of main.c, 13,000 bytes; the stack comes down from $200000 */
enum { FELT, COAT, EMBER, TWILIGHT, NIGHT, PLAIN, GROUNDS = PLAIN + 16 };
extern const char *const ground_name[GROUNDS];
void make_ground(int kind);
void paint_ground(uint32_t picture, int kind, int x0, int y0, int w, int h);
void plain_box(uint32_t picture, int x, int y, int w, int h, uint32_t colour);
#endif
