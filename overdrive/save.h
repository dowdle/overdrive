/* save.h - what a game remembers: a file on the GameDrive's card, else the save chip of the game's own cartridge.
 * In a collection the chip (128 bytes) belongs to JagJongg, so the other games need the card there. */
#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>
#define SAVE_MOST 496u                /* bytes in a file */
enum { SAVE_NOWHERE, SAVE_ON_CHIP, SAVE_ON_CARD };
extern int save_place, save_bad;       /* save_bad: the last write to the card failed */
void save_begin(int with_chip);       /* once, after jc_init */
int save_load(const char *file, uint32_t id, void *data, uint32_t size);     /* 1: found and undamaged; otherwise data stays as it was */
int save_store(const char *file, uint32_t id, const void *data, uint32_t size);        /* 1: written and read again */
#endif
