/* power.h - after the label and before the game: our own small version of what the console shows when it is switched on. A red word comes nearer with a roar, silver
   letters tumble in from all sides, the word goes up and a cube turns between them, then all of it goes away. By the clock, so it takes the same time however long a picture
   needs. A, B or C ends it. The pictures and sounds are made by tools/mkpower.py. */
#include "power_art.h"
extern const uint32_t snd_roar[], snd_chime[];
#define PW_WORD 45                     /* in fields: the word is there */
#define PW_FALL 34                     /* the first letter comes */
#define PW_NEXT 7
#define PW_LONG 46                     /* a letter's way */
#define PW_UP 108
#define PW_IN 122                      /* the cube */
#define PW_OUT 262
#define PW_END 280
int power_t, power_shown;              /* for the tests */
static void pw_rows(const uint8_t *art, int fw, int fh, int from, int rows, int nr, int w, int h, int x, int y);
static void pw_draw(const uint8_t *art, int fw, int fh, int nr, int w, int h, int x, int y) { pw_rows(art, fw, fh, 0, fh, nr, w, h, x, y); }
/* a picture of fw x fh, of which only the lines from `from` on are there, `rows` of them: the same steps as for a whole one, so it fits on that. Cut at the edges of the screen */
static void pw_rows(const uint8_t *art, int fw, int fh, int from, int rows, int nr, int w, int h, int x, int y)
{
    static uint32_t room_[11];
    uint32_t *t = (uint32_t *)(((uint32_t)room_ + 3) & ~3u);
    uint32_t sx, sy;
    int left = x < 0 ? -x : 0, top = y < 0 ? -y : 0, right = x + w > 320 ? 320 - x : w, low_ = y + h > 240 ? 240 - y : h;
    if (w < 2 || h < 2 || left >= right || top >= low_)
        return;
    sx = ((uint32_t)fw << 16) / (uint32_t)w;
    sy = ((uint32_t)fh << 16) / (uint32_t)h;
    while (top < low_ && (int)((uint32_t)top * sy >> 16) < from)
        top++;
    while (low_ > top && (int)((uint32_t)(low_ - 1) * sy >> 16) >= from + rows)
        low_--;
    if (top >= low_)
        return;
    t[0] = buffer(back) + (uint32_t)((y + top) * 320 + x + left) * 2u;
    t[1] = (uint32_t)art + 512u + (uint32_t)(nr * fw * rows) + ((((uint32_t)top * sy) >> 16) - (uint32_t)from) * (uint32_t)fw + (((uint32_t)left * sx) >> 16);
    t[2] = (uint32_t)art;
    t[3] = (uint32_t)fw;
    t[4] = (uint32_t)(right - left);
    t[5] = (uint32_t)(low_ - top);
    t[6] = sx;
    t[7] = sy;
    jc_gpu_call(JC_GPU_pic8, (uint32_t)t);
}
static void pw_black(int x, int y, int w, int h)       /* x and w by four */
{
    static uint32_t room_[240 * 2 + 2];
    uint32_t *black = (uint32_t *)(((uint32_t)room_ + 7) & ~7u);          /* the blitter reads whole phrases */
    int i;
    if (!black[0])
        for (i = 0; i < 480; i++)
            black[i] = 0x00010001u;
    jc_gpu_call(JC_GPU_pattern, buffer(back) + (uint32_t)(y * 320 + x) * 2u, (uint32_t)black, (uint32_t)h, (uint32_t)w >> 2);
}
static int ease(int t, int all)        /* 0 to 256, slower towards the end */
{
    t = t < 0 ? all : t > all ? 0 : all - t;
    return 256 - t * t * 256 / (all * all);
}
static void power_show(void)
{
    static const uint8_t which[5] = { 0, 1, 0, 2, 3 };                    /* A T A R I in pw_let */
    static const int from_x[5] = { -60, 80, 340, -50, 330 }, from_y[5] = { -30, -60, 20, 250, 250 };
    uint32_t start;
    int i, t, s, far, chimed = 0, still = 0;
    snow_off();
    plain = 1;
    for (i = 0; i < 2; i++) {
        pw_black(0, 0, 320, 240);
        show();
    }
    power_shown = 0;
    pending = 0;
    jc_gpu_call(JC_GPU_sfx, 5u, (uint32_t)snd_roar, LEN_ROAR, 0x8000u, 36u);
    start = jc_fields();
    for (;;) {
        idle();
        t = power_t = (int)(jc_fields() - start);
        if (t >= PW_END || pending & (JC_PAD_A | JC_PAD_B | JC_PAD_C))
            break;
        far = t < PW_OUT ? 256 : 256 - ease(t - PW_OUT, PW_END - PW_OUT);          /* at the end everything goes away from us */
        if (t >= PW_IN && !chimed) {
            chimed = 1;
            jc_gpu_call(JC_GPU_sfx, 6u, (uint32_t)snd_chime, LEN_CHIME, 0x8000u, 42u);
        }
        still = t > PW_UP + 24 && t < PW_OUT ? still + 1 : 0;             /* only the cube moves: both pictures have the rest */
        if (still > 2)
            pw_black(96, 68, 128, 108);
        else {
            pw_black(0, 0, 320, 240);
            s = (24 + (ease(t, PW_WORD) * 232 >> 8)) * far >> 8;
            i = 104 - (66 * ease(t - PW_UP, 24) >> 8);
            pw_draw(pw_word, PW_WW, PW_WH, 0, PW_WW * s >> 8, PW_WH * s >> 8, 160 - (PW_WW * s >> 9), 120 + ((i - 120) * far >> 8) - (PW_WH * s >> 9));
            idle();
            for (i = 0; i < 5; i++) {
                int u = t - PW_FALL - i * PW_NEXT, e = ease(u, PW_LONG), x = 76 + i * 45 - (i == 4 ? 6 : 0), y = 200;
                if (u < 0)
                    continue;
                x = from_x[i] + ((x - from_x[i]) * e >> 8);
                y = from_y[i] + ((y - from_y[i]) * e >> 8);
                s = PW_LET * far >> 8;
                u = u < PW_LONG ? (2 * PW_SPINS * (256 - e) >> 8) % PW_SPINS : 0;
                pw_draw(pw_let, PW_LET, PW_LET, which[i] * PW_SPINS + u, s, s, 160 + ((x - 160) * far >> 8) - s / 2, 120 + ((y - 120) * far >> 8) - s / 2);
            }
            idle();
        }
        if (t >= PW_IN) {
            s = (108 * ease(t - PW_IN, 26) >> 8) * far >> 8;
            pw_draw(pw_cube, PW_CUBE, PW_CUBE, (t / 4) % PW_TURNS, s, s, 160 - s / 2, 122 - s / 2);
            pw_rows((const uint8_t *)PW_TOP_AT, PW_CUBE, PW_CUBE, PW_TOP_Y, PW_TOP_H, (t / 4) % (PW_TURNS * 4), s, s, 160 - s / 2, 122 - s / 2);        /* its upper side turns with it */
        }
        show();
        power_shown++;
    }
    pw_black(0, 0, 320, 240);
    show();
    pending = 0;
}
