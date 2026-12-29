/* patch.h - patched games: the original is read from the card and changed in memory, part by part, while it is loaded; nothing is written to the card. The patch is an .IPS file
   on the card, or inside OverDrive (patches.s). IPS: "PATCH", then records in the order of their places: place (3 bytes), length (2), the bytes; length 0: length (2) and one byte
   to repeat; "EOF". */
extern const uint8_t patch_easy[], patch_easy_end[];
struct patched_game { const char *key, *base; uint32_t from, size; };                 /* names as for labels, size of the original, and of the result as far as it is needed */
#define PATCHED 2
static const struct patched_game patched_game[PATCHED] = {
    { "tempest2026", "tempest2000", 0x200000u, 0x400000u },                             /* the 6 MB form has only $FF behind that */
    { "avpeasy", "alienvspredator", 0x400000u, 0x500000u } };                           /* its last byte is at $404C8A: bank 11 stays free for the hotkey */
static struct patch_file { uint32_t size; char alt[13]; uint8_t folder; } patch_file[PATCHED];       /* size 0: there is none; no name: inside OverDrive */
extern int with_patch;                           /* the chosen game is wanted with its patch (also for the tests) */
#define PT_ROOM ((uint8_t *)0x1B0000u)                 /* the manuals' place */
#define PT_PART 0x8000u
static const uint8_t *pt_from;
static uint32_t pt_have, pt_left, pt_at, pt_n;
static int pt_file = -1, pt_fill, pt_on, pt_bad;
static int pt_more(void)               /* is there a byte? */
{
    if (pt_have)
        return 1;
    pt_have = pt_left < PT_PART ? pt_left : PT_PART;
    if (!pt_have || pt_file < 0 || gd_read(pt_file, PT_ROOM, pt_have) < 0) {
        pt_bad = 1;
        pt_have = pt_left = 0;
        return 0;
    }
    pt_left -= pt_have;
    pt_from = PT_ROOM;
    return 1;
}
static uint32_t pt_number(int n)
{
    uint32_t v = 0;
    while (n-- && pt_more()) {
        v = v << 8 | *pt_from++;
        pt_have--;
    }
    return v;
}
static void pt_next(void)
{
    pt_at = pt_number(3);
    if (pt_bad || pt_at == 0x454F46u) {
        pt_on = 0;
        return;
    }
    pt_fill = -1;
    pt_n = pt_number(2);
    if (!pt_n) {
        pt_n = pt_number(2);
        pt_fill = (int)pt_number(1);
    }
    if (pt_bad || !pt_n)
        pt_on = 0, pt_bad = 1;
}
static void pt_begin(int file, const uint8_t *from, uint32_t size)      /* file below 0: it is in memory */
{
    pt_file = file;
    pt_from = from;
    pt_have = file < 0 ? size : 0;
    pt_left = file < 0 ? 0 : size;
    pt_bad = 0;
    pt_on = 1;
    if (pt_number(3) != 0x504154u || pt_number(2) != 0x4348u)
        pt_on = 0, pt_bad = 1;
    else
        pt_next();
}
static void pt_part(uint8_t *room, uint32_t at, uint32_t n)             /* changes this part of the game */
{
    while (pt_on && pt_at < at + n) {
        uint32_t k = at + n - pt_at, i = 0;
        uint8_t *to = room + (pt_at - at);
        if (pt_at < at) {             /* not in order: cannot be done this way */
            pt_on = 0, pt_bad = 1;
            return;
        }
        if (k > pt_n)
            k = pt_n;
        if (pt_fill >= 0) {
            uint32_t v = (uint32_t)pt_fill;
            v |= v << 8;
            v |= v << 16;
            for (; i < k && (uint32_t)(to + i) & 3; i++)
                to[i] = (uint8_t)pt_fill;
            for (; i + 4 <= k; i += 4)
                *(uint32_t *)(to + i) = v;
            for (; i < k; i++)
                to[i] = (uint8_t)pt_fill;
        } else {
            const uint8_t *from;
            if (!pt_more()) {
                pt_on = 0;
                return;
            }
            if (k > pt_have)
                k = pt_have;
            from = pt_from;
            if (!(((uint32_t)to ^ (uint32_t)from) & 1) && k > 16) {
                if ((uint32_t)to & 1)
                    to[i] = from[i], i++;
                copy_longs(to + i, from + i, (k - i) >> 2);
                i += (k - i) & ~3u;
            }
            for (; i < k; i++)
                to[i] = from[i];
            pt_from += k;
            pt_have -= k;
        }
        pt_at += k;
        pt_n -= k;
        if (!pt_n)
            pt_next();
    }
}
