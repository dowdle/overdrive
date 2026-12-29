/* gamedrive.c - see gamedrive.h. Written from the maker's published interface (github.com/RetroHQ/JagGD): the registers at $F16002
 * fetch the GameDrive's own code, that code reads and writes files. Every wait ends after a while: without a GameDrive nobody answers.
 * tools/gdtest.c includes this file on a PC, with a model of the registers. */
#include "gamedrive.h"
#ifndef GD_TEST
#define get_status() (*(volatile uint16_t *)0xF16002u)
#define put_status(v) (*(volatile uint16_t *)0xF16002u = (uint16_t)(v))
#define put_data(v) (*(volatile uint16_t *)0xF16004u = (uint16_t)(v))
#define get_data() (*(volatile uint8_t *)0xF16005u)
#define ROOM ((volatile uint8_t *)GD_ROOM)
#endif
#define START 0x10
#define SELECT 1
#define HAVE 8
#define LATCH 0x20
#define BUSY 0x8000
int gd_call(int function, const void *a0, uint32_t d0, uint32_t d1);   /* gdcall.s */
enum { INIT = 1, CARD_IN = 9, OPEN = 10, CLOSE = 11, SEEK = 12, READ = 13, WRITE = 14, DIR = 21, NEXT = 22, DIR_CLOSE = 23,
       WRITE_CART = 4, PAGE = 5 };
static int lost;

static void until(uint16_t mask, uint16_t want)
{
    uint16_t n = 60000;
    while (!lost && (get_status() & mask) != want)
        if (!--n)
            lost = 1;
}
static void ready(void)
{
    until(HAVE, 0);
    put_status(START | SELECT);
    until(HAVE, HAVE);
}
static uint32_t byte(uint32_t v)
{
    put_data(v);
    until(BUSY, 0);
    return get_data();
}
static uint32_t word(uint32_t v)      /* out: the low byte first; in: the high one */
{
    uint32_t a = byte(v & 255) << 8;
    return a | byte(v >> 8 & 255);
}
static void command(uint32_t c)
{
    put_status(START);
    ready();
    word(c);
    word(0);
    put_status(START);
    ready();
}
static void end(void)
{
    volatile int i;
    put_status(0);
    for (i = 0; i < 500; i++) { }
}

uint32_t gd_version(void) { return gd_note[1]; }

static uint32_t ask_version(void)
{
    uint32_t v = 0;
    lost = 0;
    command(12);
    if (!lost) {
        v = word(0) << 16;
        v |= word(0);
    }
    end();
    return lost || v >> 16 == 0xFFFF ? 0 : v;
}

int gd_install(void)
{
    uint32_t n, i, kept = gd_note[2] == GD_KEPT;
    gd_note[2] = 0;
    if (kept)
        return gd_note[0] == GD_MARK;
    gd_note[0] = 0;
    gd_note[1] = ask_version();
    if (gd_note[1] >> 16 < 0x111)     /* older firmware has no files for programs */
        return 0;
    for (i = 0; i < 64 && (get_status() & LATCH); i++)
        get_data();
    command(0x80);
    n = word(0);
    put_status(START);
    if (lost || n < 60 || n > 4096) {
        end();
        return 0;
    }
    for (i = 0; i < n && !lost; i++) {
        if (!(i & 511))
            ready();                  /* blocks of 512 */
        ROOM[i] = (uint8_t)byte(0);
        if ((i & 511) == 511 || i == n - 1)
            put_status(START);
    }
    end();
    if (lost || ROOM[0] < 1 || ROOM[0] > 9 || ROOM[2] || ROOM[3] < WRITE)          /* its version, its highest function */
        return 0;
    gd_call(INIT, 0, 0, 0);
    gd_note[0] = GD_MARK;
    return 1;
}
int gd_card(void) { return gd_call(CARD_IN, 0, 0, 0) > 0; }
int gd_open(const char *name, int mode) { return gd_call(OPEN, name, (uint32_t)mode, 0); }
int gd_read(int h, void *to, uint32_t size) { return gd_call(READ, to, (uint32_t)h, size); }           /* upper word of d0: 0, by the 68000 */
int gd_write(int h, const void *from, uint32_t size) { return gd_call(WRITE, from, (uint32_t)h, size); }
int gd_seek(int h, uint32_t at) { return gd_call(SEEK, 0, (uint32_t)h, at); }                          /* upper word 0: from the start */
int gd_close(int h) { return gd_call(CLOSE, 0, (uint32_t)h, 0); }
int gd_dir(const char *name) { return gd_call(DIR, name, 0, 0); }
int gd_next(int h, struct gd_entry *e) { return gd_call(NEXT, e, 0x10000u | (uint32_t)h, 0); }         /* 1: with the long name */
int gd_dir_close(int h) { return gd_call(DIR_CLOSE, 0, (uint32_t)h, 0); }
void gd_write_cart(int on) { gd_call(WRITE_CART, 0, (uint32_t)on, 0); }
void gd_page(int window, int bank) { gd_call(PAGE, 0, (uint32_t)window << 16 | (uint32_t)bank, 0); }
