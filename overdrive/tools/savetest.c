/* tools/savetest.c - save.c on a PC: every kind of accident with the file, also a write that breaks off at any byte.
 * gcc -O2 -I. -Ibuild/host tools/savetest.c -o build/savetest && build/savetest   (build/host/gfx.h is empty) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../save.h"
#include "../gamedrive.h"
static unsigned char file[4096]; static int size = -1, pos, budget = -1, card = 1, opens, writes, writable;
int gd_install(void) { return card >= 0; }
int gd_card(void) { return card > 0; }
int gd_open(const char *n, int m) { (void)n; if (m & GD_NEW) { if (size >= 0) return -8; size = 0; } else if (size < 0) return -4; if (budget == 0 && m & 2) return -1; pos = 0; writable = m & 2; opens++; return 2; }
int gd_read(int h, void *t, uint32_t n) { int k = size - pos; if (h != 2) abort(); if (k > (int)n) k = n; if (k > 0) { memcpy(t, file + pos, k); pos += k; } return 0; }
int gd_write(int h, const void *f, uint32_t n) { if (h != 2 || !writable) abort(); writes++; while (n--) { if (!budget) return -1; if (budget > 0) budget--; file[pos++] = *(const unsigned char *)f; f = (const char *)f + 1; if (pos > size) size = pos; } return 0; }
int gd_seek(int h, uint32_t a) { if (h != 2) abort(); if ((int)a > size) return -19; pos = a; return 0; }
int gd_close(int h) { if (h != 2) abort(); opens--; return 0; }
#include "../save.c"
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s (i %d)\n", __LINE__, #x, i); return 1; } } while (0)
int main(void)
{
    unsigned char a[200] = { 0 }, b[200], c[200]; int i = 0, k, n;
    card = -1; save_begin(1); CHECK(save_place == SAVE_ON_CHIP); save_begin(0); CHECK(save_place == SAVE_NOWHERE && !save_store("x", 1, a, 9) && !save_load("x", 1, a, 9));
    card = 0; save_begin(0); CHECK(save_place == SAVE_NOWHERE);
    card = 1; save_begin(1); CHECK(save_place == SAVE_ON_CARD);
    memset(b, 7, 200); CHECK(!save_load("x", 1, b, 200) && b[0] == 7);
    for (i = 0; i < 40; i++) {
        for (k = 0; k < 200; k++) a[k] = rand();
        CHECK(save_store("x", 1, a, 200) && !save_bad && size == 1024); n = writes; CHECK(save_store("x", 1, a, 200) && writes == n);      /* the same again: not written */
        if (i & 1) { memset(b, 0, 200); CHECK(save_load("x", 1, b, 200) && !memcmp(a, b, 200)); }
    }
    CHECK(!save_load("x", 2, b, 200) && !save_load("x", 1, b, 199) && save_load("x", 1, b, 200));
    for (i = 0; i <= 512; i++) {      /* the power goes off after i bytes: the old or the new one, never anything else */
        for (k = 0; k < 200; k++) c[k] = rand();
        CHECK(save_load("x", 1, a, 200)); budget = i; n = save_store("x", 1, c, 200); budget = -1;
        CHECK(n == (i == 512) && save_bad == !n); CHECK(save_load("x", 1, b, 200)); CHECK(!memcmp(b, a, 200) || !memcmp(b, c, 200)); CHECK(i < 512 || !memcmp(b, c, 200));
    }
    for (i = 0; i <= 1536; i += 3) {  /* the same with the first save of all */
        size = -1; save_load("x", 1, b, 200); budget = i; n = save_store("x", 1, c, 200); budget = -1; memset(b, 9, 200);
        CHECK(save_load("x", 1, b, 200) ? !memcmp(b, c, 200) : b[0] == 9); CHECK(save_store("x", 1, a, 200) && save_load("x", 1, b, 200) && !memcmp(a, b, 200));
    }
    for (i = 0; i < 1024; i++) {      /* one damaged byte */
        save_load("x", 1, a, 200); a[0]++; CHECK(save_store("x", 1, a, 200)); file[i] ^= 1 << (i & 7);
        CHECK(save_load("x", 1, b, 200)); a[0]--; k = !memcmp(a, b, 200); a[0]++; CHECK(k || !memcmp(a, b, 200)); }
    CHECK(opens == 0); puts("saves: all right"); return 0;
}
