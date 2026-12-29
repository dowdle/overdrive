/* tools/fakecard.c - only for tests in the emulator, in the place of gamedrive.c (FAKE_CARD=1 python3 build.py): a card with four
 * files of 1 KB in memory at $1F0000, which no game uses; it is still there after going from game to game. */
#include "../gamedrive.h"
struct file { char name[20]; uint32_t size; uint8_t data[1024]; };
#define CARD ((struct file *)0x1F0010u)
#define SIGN (*(volatile uint32_t *)0x1F0000u)
static uint32_t at[4], way[4];
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
uint32_t gd_version(void) { return 0x01130000u; }
int gd_install(void)
{
    int i;
    if (SIGN != 0x46414B45u) {
        for (i = 0; i < 4; i++) { CARD[i].name[0] = 0; CARD[i].size = 0; }
        SIGN = 0x46414B45u;
    }
    return 1;
}
int gd_card(void) { return 1; }
int gd_open(const char *name, int mode)
{
    int i, k;
    for (i = 0; i < 4; i++)
        if (CARD[i].name[0] && same(CARD[i].name, name)) {
            if (mode & GD_NEW) return -8;
            at[i] = 0; way[i] = (uint32_t)mode;
            return i;
        }
    if (!(mode & GD_NEW)) return -4;
    for (i = 0; i < 4; i++)
        if (!CARD[i].name[0]) {
            for (k = 0; k < 19 && name[k]; k++) CARD[i].name[k] = name[k];
            CARD[i].name[k] = 0; CARD[i].size = 0; at[i] = 0; way[i] = (uint32_t)mode;
            return i;
        }
    return -7;
}
int gd_read(int h, void *to, uint32_t n)
{
    uint8_t *t = to;
    while (n--) { if (at[h] < CARD[h].size) *t = CARD[h].data[at[h]++]; t++; }
    return 0;
}
int gd_write(int h, const void *from, uint32_t n)
{
    const uint8_t *f = from;
    if (!(way[h] & GD_WRITE) || at[h] + n > 1024) return -7;
    while (n--) CARD[h].data[at[h]++] = *f++;
    if (at[h] > CARD[h].size) CARD[h].size = at[h];
    return 0;
}
int gd_seek(int h, uint32_t to) { if (to > CARD[h].size) return -19; at[h] = to; return 0; }
int gd_close(int h) { way[h] = 0; return 0; }
int gd_dir(const char *n) { (void)n; return -1; }
int gd_next(int h, struct gd_entry *e) { (void)h; (void)e; return -1; }
int gd_dir_close(int h) { (void)h; return 0; }
void gd_write_cart(int on) { (void)on; }
void gd_page(int w, int b) { (void)w; (void)b; }
