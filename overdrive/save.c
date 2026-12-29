/* save.c - see save.h. The file has two halves of 512 bytes, written in turn: when the power goes off while one is written, the
 * other one still holds the save before. Each: "ODSV", a number that grows, id << 16 | size, a check sum, the data. */
#include "gfx.h"
#include "save.h"
#include "gamedrive.h"
#define HALF 512u
#define MARK 0x4F445356u
int save_place, save_bad;
static uint32_t half[HALF / 4], number;
static uint32_t kept[SAVE_MOST / 4];   /* what the file holds, when newest >= 0 */
static int newest = -1;                    /* the half that holds it, -1: there is no good one */

void save_begin(int with_chip)
{
    save_place = gd_install() && gd_card() ? SAVE_ON_CARD : with_chip ? SAVE_ON_CHIP : SAVE_NOWHERE;
}

static uint32_t sum(const uint8_t *p, uint32_t n, uint32_t s)
{
    s ^= 0x5A5A1234u;
    while (n--)
        s = (s << 5 | s >> 27) + *p++ + 1;
    return s;
}
static int good(uint32_t id, uint32_t size)
{
    return half[0] == MARK && half[2] == (id << 16 | size) && half[3] == sum((const uint8_t *)(half + 4), size, half[1] ^ half[2]);
}
static void copy(void *to, const void *from, uint32_t n)
{
    uint8_t *a = to;
    const uint8_t *b = from;
    while (n--)
        *a++ = *b++;
}

/* ---- the chip: words of 16 bits; word 0 the id, word 1 a check sum ---- */
#ifdef JC_GPU_ee_get
static uint32_t chip(uint32_t w) { return jc_gpu_call(JC_GPU_ee_get, w) & 0xFFFFu; }
static int chip_load(uint32_t id, uint8_t *data, uint32_t size)
{
    uint8_t *b = (uint8_t *)half;
    uint32_t i, s;
    if (size > 124 || chip(0) != id)
        return 0;
    for (i = 0; i < size; i++)
        b[i] = (uint8_t)(chip(2 + (i >> 1)) >> (i & 1 ? 0 : 8));
    s = sum(b, size, id);
    if (chip(1) != ((s ^ s >> 16) & 0xFFFFu))
        return 0;
    copy(data, b, size);
    return 1;
}
static void chip_word(uint32_t w, uint32_t v)
{
    if (chip(w) != v)
        jc_gpu_call(JC_GPU_ee_put, w, v);
}
static int chip_store(uint32_t id, const uint8_t *data, uint32_t size)
{
    uint32_t i, s = sum(data, size, id);
    if (size > 124)
        return 0;
    for (i = 0; i < size; i += 2)
        chip_word(2 + (i >> 1), (uint32_t)data[i] << 8 | (i + 1 < size ? data[i + 1] : 0));
    chip_word(1, (s ^ s >> 16) & 0xFFFFu);
    chip_word(0, id);
    return 1;                         /* jc_eep_serve() in every field brings the words to the chip */
}
#else
static int chip_load(uint32_t id, uint8_t *data, uint32_t size) { (void)id; (void)data; (void)size; return 0; }
static int chip_store(uint32_t id, const uint8_t *data, uint32_t size) { (void)id; (void)data; (void)size; return 0; }
#endif

int save_load(const char *file, uint32_t id, void *data, uint32_t size)
{
    int h, i;
    if (save_place == SAVE_ON_CHIP)
        return chip_load(id, data, size);
    newest = -1;
    number = 0;
    if (save_place != SAVE_ON_CARD || (h = gd_open(file, GD_READ)) < 0)
        return 0;
    for (i = 0; i < 2; i++) {
        half[0] = 0;                  /* a file that is too short leaves the buffer as it is */
        if (!gd_seek(h, (uint32_t)i * HALF) && !gd_read(h, half, HALF) && good(id, size) && (newest < 0 || half[1] > number)) {
            newest = i;
            number = half[1];
            copy(data, half + 4, size);
            copy(kept, half + 4, size);
        }
    }
    gd_close(h);
    return newest >= 0;
}

static int store(const char *file, uint32_t id, const void *data, uint32_t size)
{
    int h, fresh = 0, right, to = newest == 0;
    uint32_t i, check;
    h = gd_open(file, GD_READ | GD_WRITE);
    if (h < 0) {
        h = gd_open(file, GD_READ | GD_WRITE | GD_NEW);                /* never empties a file that exists */
        fresh = 1;
        to = 0;
    }
    if (h < 0)
        return 0;
    for (i = 0; i < HALF / 4; i++)
        half[i] = 0;
    if (fresh) {                      /* the second half has to exist before it can be written alone */
        gd_write(h, half, HALF);
        gd_write(h, half, HALF);
    }
    half[0] = MARK;
    half[1] = number + 1;
    half[2] = id << 16 | size;
    copy(half + 4, data, size);
    half[3] = check = sum((const uint8_t *)(half + 4), size, half[1] ^ half[2]);
    right = !gd_seek(h, (uint32_t)to * HALF) && !gd_write(h, half, HALF);
    if (gd_close(h) < 0)
        right = 0;
    if (!right || (h = gd_open(file, GD_READ)) < 0)
        return 0;
    for (i = 0; i < HALF / 4; i++)
        half[i] = 0;
    right = !gd_seek(h, (uint32_t)to * HALF) && !gd_read(h, half, HALF) && good(id, size) && half[3] == check;
    gd_close(h);
    if (right) {
        newest = to;
        number++;
        copy(kept, data, size);
    }
    return right;
}
int save_store(const char *file, uint32_t id, const void *data, uint32_t size)
{
    const uint8_t *a = data, *b = (const uint8_t *)kept;
    uint32_t i = 0;
    if (save_place == SAVE_ON_CHIP)
        return chip_store(id, data, size);
    if (save_place != SAVE_ON_CARD || size > SAVE_MOST)
        return 0;
    if (newest >= 0)                  /* nothing new: the card is left alone */
        while (i < size && a[i] == b[i])
            i++;
    save_bad = i < size && !store(file, id, data, size);
    return !save_bad;
}
