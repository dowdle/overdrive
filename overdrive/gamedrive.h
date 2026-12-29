/* gamedrive.h - files on the card of a GameDrive (or of MiSTer's "GameDrive SD" image) */
#ifndef GAMEDRIVE_H
#define GAMEDRIVE_H
#include <stdint.h>
#define GD_ROOM 0x2000u               /* the GameDrive puts its 4 KB of code here: below every program, unused by the games */
enum { GD_READ = 1, GD_WRITE = 2, GD_NEW = 4 };                        /* open: GD_NEW only if there is no such file */
/* MiSTer's core gives its code only ONCE after a reset of the console, whatever is asked: so it stays in memory, and whoever starts
 * another program says with gd_keep() that it is still there. Without that word a fresh one is fetched, old memory is not trusted. */
#define GD_NOTE 0x3FE0u               /* a mark, the version, the word of gd_keep(); $3FF0 belongs to the menu */
#define GD_MARK 0x47444F4Bu
#define GD_KEPT 0x4B454550u
#ifndef GD_TEST
#define gd_note ((volatile uint32_t *)GD_NOTE)
#endif
#define gd_keep() (gd_note[2] = GD_KEPT)
int gd_install(void);                 /* once in a program: 1 = the calls below can be used */
uint32_t gd_version(void);            /* after gd_install: firmware and ASIC as $0113xxxx, 0: no GameDrive */
int gd_card(void);                    /* 1: a card is in */
int gd_open(const char *name, int mode);                               /* a handle, or below 0 */
int gd_read(int handle, void *to, uint32_t size);                      /* these: 0 or below 0 */
int gd_write(int handle, const void *from, uint32_t size);
int gd_seek(int handle, uint32_t at);
int gd_close(int handle);
struct gd_entry { uint32_t size; uint16_t date, time; uint8_t kind; char short_name[13], name[256]; };           /* kind: 16 = a folder */
int gd_dir(const char *name);                                          /* a handle, or below 0 */
int gd_next(int handle, struct gd_entry *e);                           /* below 0: no more */
int gd_dir_close(int handle);
void gd_write_cart(int on);           /* may the console write to the cartridge's memory? */
void gd_page(int window, int bank);   /* window 0 to 5: $800000, $900000 ...; bank 0 to 15, each 1 MB */
#endif
