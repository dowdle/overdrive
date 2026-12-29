/* made by tools in the project from the files themselves: name, more, size, sum of import.s, place of its save chip */
/* packed games: jump = place in the file of the address in the jmp to the unpacked program, to = that address, place = where the unpacked program has the
 * address of its interrupt routine (in move.l #routine,$100), routine = that address */
struct known { const char *name, *more; uint32_t size, sum; int chip; uint32_t jump, to, place, routine; };
static const struct known known[] = {
    { "Tempest 2000", "the original", 2097152u, 0x3F4691D5u, 1 },
    { "Tempest 2026", "6 MB", 6291456u, 0xF3574C75u, 1 },
    { "Tempest 2026", "4 MB", 4194304u, 0x2CCDDD1Fu, 1 },
    { "Tempest 2026", "test, 6 MB", 6291456u, 0x49007D5Cu, 1 },
    { "Tempest 2026", "test, 4 MB", 4194304u, 0x8335312Du, 1 },
    { "Tempest 2000 plus", "", 2097152u, 0x6B46AF32u, 1 },
    { "Alien vs Predator", "the original", 4194304u, 0x532561C4u, 2, 0x20A8u, 0x8000u, 0x918Cu, 0x91B6u },
    { "Defender 2000", "", 4194304u, 0x5DBD43E5u, 0, 0x2174u, 0x98000u, 0xA4CB6u, 0x99C90u },
    { "Alien vs Predator", "the easy version", 6291456u, 0x481DC6B1u, 2 },
    /* as patch.h makes it, 5 MB: the same sum, only $FF is missing. Its own start code comes before the unpacked program */
    { "Alien vs Predator", "the easy version", 5242880u, 0x481DC6B1u, 2, 0x20A8u, 0xBFFD90u, 0x918Cu, 0x91B6u } };

/* the hotkey does not work in these: they set their interrupt routine once more in a way that is not found (tools/hotkeytest.py) */
static const uint32_t no_hotkey[] = {
    0 };
#include "hooks.h"
