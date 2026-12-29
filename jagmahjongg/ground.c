/* ground.c - the background of the board: painted once into a picture of its own, from there copied by Tom */
#include "ground.h"
#include "mouse.h"
#include "gfx.h"
#include "coat.h"

/* rgb16 of the Jaguar: 5 bits red, 5 blue, 6 green */
#define RGB(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((b) >> 3) << 6 | (g) >> 2))
#define BAR 0x0086u                   /* the menu at the top is part of the picture */
#define BAR_EDGE 0x2917u

const char *const ground_name[GROUNDS] = {
    "Green felt", "Jaguar coat", "Ember", "Twilight", "Night sky",
    "Felt green", "Forest", "Teal", "Sea blue", "Royal blue", "Midnight", "Violet", "Plum",
    "Wine", "Jaguar red", "Rust", "Chocolate", "Olive", "Slate", "Charcoal", "Black" };
static const uint16_t plain[16] = {
    RGB(0, 92, 40), RGB(16, 56, 28), RGB(0, 92, 92), RGB(0, 72, 120), RGB(24, 48, 136), RGB(12, 16, 60), RGB(72, 36, 128),
    RGB(84, 20, 84), RGB(104, 12, 36), RGB(152, 12, 12), RGB(136, 56, 16), RGB(68, 40, 20), RGB(84, 84, 24), RGB(64, 76, 88),
    RGB(36, 36, 40), RGB(0, 0, 0) };
static const uint8_t fade[4][3][3] = {                                 /* top, middle, bottom */
    { { 112, 8, 8 }, { 88, 4, 4 }, { 64, 0, 0 } }, { { 0, 0, 0 }, { 48, 0, 0 }, { 160, 16, 8 } },
    { { 16, 32, 112 }, { 48, 24, 112 }, { 96, 24, 112 } }, { { 4, 6, 32 }, { 28, 16, 80 }, { 72, 28, 104 } } };

static void line(int kind, int y, int row, uint32_t c[2])              /* four pixels of line y (0 to 239), repeated */
{
    static const uint8_t dots[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } };
    uint16_t p[4];
    int i, k;
    if (kind >= PLAIN)
        p[0] = p[1] = p[2] = p[3] = plain[kind - PLAIN];
    else if (!kind) {                 /* as felt() in gfx.jc */
        int d = y > 119 ? 239 - y : y;
        p[0] = p[1] = p[2] = p[3] = (uint16_t)(0x8C + (d >> 5 << 6) + (d >> 3));
    } else {
        const uint8_t *a = fade[kind - 1][y >= 120], *b = a + 3;
        int v[3], t = y % 120;
        for (k = 0; k < 3; k++)
            v[k] = a[k] + (int16_t)((int16_t)(b[k] - a[k]) * (int16_t)t) / (int16_t)120;
        for (i = 0; i < 4; i++) {     /* between two colours by a pattern of dots: no stripes */
            int o = dots[row & 3][i];
            p[i] = RGB(v[0] + o, v[1] + (o >> 1), v[2] + o);
        }
    }
    c[0] = (uint32_t)p[0] << 16 | p[1];
    c[1] = (uint32_t)p[2] << 16 | p[3];
}

static uint32_t seed;
static int any(int n)
{
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16 & 0x7FFF) % (uint32_t)n);
}

/* The lines are prepared here, Tom paints them; in parts, so that the mouse goes on. */
static uint32_t lines_room[240 * 2 + 1];
#define lines ((uint32_t *)(((uint32_t)lines_room + 3) & ~3u))

static void paint(uint32_t at, int w, int h)
{
    int y, n;
    for (y = 0; y < h; y += n) {
        n = h - y < 16 ? h - y : 16;
        jc_gpu_call(JC_GPU_pattern, at + (uint32_t)y * 640, (uint32_t)(lines + y * 2), (uint32_t)n, (uint32_t)w >> 2);
        mouse_poll();
    }
}

void plain_box(uint32_t picture, int x, int y, int w, int h, uint32_t colour)        /* x: a multiple of 2, w: of 4 */
{
    int i;
    for (i = 0; i < h * 2; i++)
        lines[i] = colour << 16 | colour;
    paint(picture + (uint32_t)y * 640 + (uint32_t)x * 2, w, h);
}

static void rosette(uint32_t picture, int x0, int y0, int w, int h, int px, int py, int s, int flip)
{
    int a, b, k;
    for (b = 0; b < 24; b++) {
        const uint32_t *bits = coat[s][flip & 1 ? 23 - b : b];
        volatile uint16_t *q;
        uint16_t inside;
        int step = flip & 2 ? -1 : 1, x = flip & 2 ? px + 23 : px;
        if (!(b & 3))
            mouse_poll();
        if (py + b < 0 || py + b >= h)
            continue;
        q = (volatile uint16_t *)(picture + (uint32_t)(y0 + py + b) * 640) + x0 + x;
        inside = RGB(72 - (py + b) / 8, 14, 2);
        for (k = 0; k < 2; k++) {
            uint32_t v = bits[k];
            if (px >= 0 && px + 24 <= w) {                             /* nearly all of them: no edge to look at */
                volatile uint16_t *r = q;
                for (; v; v <<= 2, r += step)
                    if ((int32_t)v < 0)
                        *r = inside;
                    else if (v & 0x40000000u)
                        *r = RGB(8, 0, 0);
                q += step * 12;
                continue;
            }
            for (a = 0; a < 12; a++, v <<= 2, q += step, x += step)
                if (v & 0xC0000000u && x >= 0 && x < w)
                    *q = v & 0x80000000u ? inside : RGB(8, 0, 0);
        }
    }
}

/* Part of a picture 320 wide: x a multiple of 2, w of 4. The whole one is 0, 0, 320, 240, a sample is smaller. */
void paint_ground(uint32_t picture, int kind, int x0, int y0, int w, int h)
{
    int x, y, i, k;
    for (y = 0; y < h; y++) {
        if (!(y & 7))
            mouse_poll();
        line(kind, h == 240 ? y : y * 240 / h, y, lines + y * 2);
    }
    paint(picture + (uint32_t)y0 * 640 + (uint32_t)x0 * 2, w, h);
    seed = 5;
    if (kind == COAT)
        for (k = -1; k * 21 < h; k++)
            for (i = -1; i * 25 < w; i++) {
                int s = any(9), flip = any(4), dx = any(7), dy = any(7);
                rosette(picture, x0, y0, w, h, i * 25 + (k & 1) * 12 + dx - 3, k * 21 + dy - 3, s == 8 ? 2 : s, flip);
            }
    if (kind == NIGHT)
        for (i = w * h / 700; i > 0; i--) {
            int v = 90 + any(110);
            x = any(w);
            y = any(h);
            ((volatile uint16_t *)(picture + (uint32_t)(y0 + y) * 640))[x0 + x] = RGB(v, v, v + 40);
        }
}

void make_ground(int kind)
{
    paint_ground(GROUND, kind, 0, 0, 320, 240);
    plain_box(GROUND, 0, 0, 320, 20, BAR);
    plain_box(GROUND, 0, 20, 320, 1, BAR_EDGE);
}
