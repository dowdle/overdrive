/* manual.h - part of cards.h: reads a game's manual from the card, NAME.MAN, made on a PC by tools/manual.py. Each page is there in two sizes; only the page
 * that is shown is in memory, packed, and Tom unpacks what is on the screen for every picture (man4, man8 in gfx.jc). */
struct man_level { uint32_t at, size; uint16_t w, h, bits, none; };
#define MAN_TABLE ((struct man_level *)0x180000u)      /* two for each page, up to 250 pages */
#define MAN_PAGE 0x1B0000u                     /* up to $3F000 bytes */
#define MAN_MARGIN 14                          /* lines above and below a page: a television hides some */
int man_page, man_pages, man_large, man_x, man_y;       /* also for the tests */
uint32_t man_fields;                  /* what loading the page took */

static int manual_of(const char *name, int label)      /* the same name goes before a game that is only known to be the same */
{
    int i;
    for (i = 0; i < pics_n && with_patch; i++)              /* the patched game's own */
        if (PICS[i].kind == 3 && PICS[i].label != NONE && PICS[i].label == label_nr(chosen - GAMES) && PICS[i].label != label)
            return i;
    for (i = 0; i < pics_n; i++)
        if (PICS[i].kind == 3 && same_base(name, PICS[i].name, 0))
            return i;
    for (i = 0; i < pics_n && label != NONE; i++)
        if (PICS[i].kind == 3 && PICS[i].label == label)
            return i;
    return -1;
}
static const struct man_level *man_now(void) { return MAN_TABLE + man_page * 2 + man_large; }
static int man_seen, man_seen_x, man_seen_y, man_signed;               /* what the screen shows now: it can be moved instead of drawn anew */
static void man_rect(int x, int y, int w, int h)       /* a part of the screen: the dark ground, then the page on it */
{
    static uint32_t room_[9], ground_[240 * 2 + 2];
    uint32_t *ground = (uint32_t *)(((uint32_t)ground_ + 7) & ~7u);        /* the blitter reads whole phrases */
    uint32_t *t = (uint32_t *)(((uint32_t)room_ + 3) & ~3u);
    const struct man_level *l = man_now();
    uint32_t colours = l->bits == 4 ? 32u : 512u;
    int off = l->w <= 320 ? -((320 - l->w) / 2) : man_x, from, to, first, last;
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (y + h > 240)
        h = 240 - y;
    if (h <= 0 || w <= 0)
        return;
    w = (x + w + 3) & ~3;             /* the ground goes by four pixels */
    x &= ~3;
    w -= x;
    if (!ground[0])
        for (from = 0; from < 480; from++)
            ground[from] = 0x00810081u;
    jc_gpu_call(JC_GPU_pattern, buffer(back) + (uint32_t)(y * 320 + x) * 2u, (uint32_t)ground, (uint32_t)h, (uint32_t)w >> 2);
    from = x + off < 0 ? 0 : x + off;
    to = x + w + off > l->w ? l->w : x + w + off;
    first = y + man_y < 0 ? 0 : y + man_y;
    last = y + h + man_y > l->h ? l->h : y + h + man_y;
    if (from >= to || first >= last)
        return;
    t[0] = buffer(back) + (uint32_t)((first - man_y) * 320 + from - off) * 2u;
    t[1] = MAN_PAGE + colours + (uint32_t)first * 4u;
    t[2] = t[3] = MAN_PAGE;
    t[4] = (uint32_t)(last - first);
    t[5] = (uint32_t)from;
    t[6] = (uint32_t)(to - from);
    jc_gpu_call(l->bits == 4 ? JC_GPU_man4 : JC_GPU_man8, (uint32_t)t);
}
static void man_draw(int sign)
{
    int dx = man_x - man_seen_x, dy = man_y - man_seen_y, rows = 240 - (dy < 0 ? -dy : dy), i;
    if (man_seen && !(dx & 3) && dx > -100 && dx < 100 && rows > 60) {
        int at = dy < 0 ? -dy : 0;    /* the first line that stays */
        for (i = 0; i < rows; i += 60) {
            int n = rows - i < 60 ? rows - i : 60;
            jc_gpu_call(JC_GPU_copy, buffer(back) + (uint32_t)(at + i) * 640u, buffer(back ^ 1) + (uint32_t)((at + i + dy) * 640 + dx * 2), (uint32_t)n * 160u);
            mouse_poll();
        }
        if (dy > 0)
            man_rect(0, 240 - dy, 320, dy);
        else if (dy < 0)
            man_rect(0, 0, 320, -dy);
        if (dx > 0)
            man_rect(320 - dx, 0, dx, 240);
        else if (dx < 0)
            man_rect(0, 0, -dx, 240);
        if (man_signed)
            man_rect(100, 212 - dy, 120, 13);
    } else
        for (i = 0; i < 240; i += 60) {
            man_rect(0, i, 320, 60);
            idle();
        }
    if (sign) {                       /* which page, for a moment, on a dark ground */
        int y;
        length = 0;
        add_n((uint32_t)man_page + 1);
        add(" / ");
        add_n((uint32_t)man_pages);
        for (y = 212; y < 225; y++) {
            volatile uint16_t *p = (volatile uint16_t *)(buffer(back) + (uint32_t)(y * 320 + 156 - length * 3) * 2u);
            for (i = 0; i < length * 6 + 8; i++)
                p[i] = 0x0001;
        }
        put(-1, 215, YELLOW);
    }
    man_seen = 1;
    man_seen_x = man_x;
    man_seen_y = man_y;
    man_signed = sign;
}
static int man_low(void) { return man_now()->h + MAN_MARGIN > 240 - MAN_MARGIN ? man_now()->h + MAN_MARGIN - 240 : -MAN_MARGIN; }    /* the last man_y */
static int man_right(void) { return man_now()->w <= 320 ? 0 : (man_now()->w + 8 - 320) & ~3; }
static int man_load(int h)            /* 1: there; 0: could not be read; 2: stopped, a button was pressed */
{
    const struct man_level *l = man_now();
    uint32_t at, start = jc_fields();
    man_seen = 0;                     /* another page: all of it is drawn */
    if (l->size > 0x3F000u || l->size < 64u || gd_seek(h, l->at) < 0)
        return 0;
    for (at = 0; at < l->size; at += 8192u) {
        if (gd_read(h, (void *)(MAN_PAGE + at), l->size - at < 8192u ? l->size - at : 8192u) < 0)
            return 0;
        idle();
        if (pending & (JC_PAD_A | JC_PAD_C | JC_PAD_LEFT | JC_PAD_RIGHT) && !man_large)
            return 2;
    }
    man_fields = jc_fields() - start;
    return 1;
}
static void manual(int n)
{
    int h = n < 0 ? -1 : open_pic(PICS + n), was = mode, state = 0, sign = 0, fresh = 1, speed = 0, side = 0, i, ok = 0;
    if (n < 0)
        return;
    man_page = man_large = man_x = man_pages = 0;
    man_y = -MAN_MARGIN;
    page("Manual");
    print("Reading the card ...", -1, 100, WHITE);
    show();
    if (h >= 0 && gd_read(h, (void *)MAN_TABLE, 8u) >= 0 && *(uint32_t *)MAN_TABLE == 0x4F444D31u) {
        man_pages = ((uint16_t *)MAN_TABLE)[2];
        ok = man_pages > 0 && man_pages <= 250 && gd_read(h, MAN_TABLE, (uint32_t)man_pages * 32u) >= 0;
        for (i = 0; ok && i < man_pages * 2; i++)
            ok = MAN_TABLE[i].w >= 16 && MAN_TABLE[i].w <= 1024 && MAN_TABLE[i].h && MAN_TABLE[i].h <= 2000 && (MAN_TABLE[i].bits == 4 || MAN_TABLE[i].bits == 8);
    }
    pending = 0;
    while (ok) {
        uint32_t k;
        int page_ = man_page, y = man_y, x = man_x, turn = 0;
        if (fresh) {
            mode = 9;                 /* loading */
            state = man_load(h);
            if (!state)
                break;
            fresh = 0;
            sign = 90;
            if (state == 1)
                y = man_y = man_y > man_low() ? man_low() : man_y;
        } else
            sign = speed ? 0 : sign ? sign - 1 : 0;
        if (state == 1 && (sign == 90 || sign == 1 || man_x != man_seen_x || man_y != man_seen_y || (speed && man_signed))) {
            man_draw(sign > 1);
            show();
        }
        mode = 8;
        k = keys();
        moved = clicked = 0;
        if (k & JC_PAD_A)
            break;
        if (k & JC_PAD_B && state == 1) {              /* the other size: the middle of the screen stays where it is */
            int old = man_now()->h, middle = man_y + 120;
            man_large ^= 1;
            man_y = middle * man_now()->h / old - 120;
            if (man_y < -MAN_MARGIN)
                man_y = -MAN_MARGIN;
            man_x = man_large ? -8 : 0;
            page("");
            print("Reading the card ...", -1, 100, WHITE);
            show();
            fresh = 1;
            speed = 0;
            continue;
        }
        if (k & JC_PAD_C || (!man_large && k & JC_PAD_RIGHT))
            turn = 1;
        else if (k & JC_PAD_OPTION || (!man_large && k & JC_PAD_LEFT))
            turn = -1;
        else if (held & (DIRS)) {
            speed = speed < 14 ? speed + 2 : 14;
            side = (speed + 3) & ~3;  /* the blitter moves four pixels at once */
            if (held & JC_PAD_DOWN) {
                if (k & JC_PAD_DOWN && speed == 2 && man_y >= man_low())
                    turn = 1;         /* pressed anew at the end of the page */
                else
                    y = man_y + speed > man_low() ? man_low() : man_y + speed;
            }
            if (held & JC_PAD_UP) {
                if (k & JC_PAD_UP && speed == 2 && man_y <= -MAN_MARGIN)
                    turn = -2;        /* and at its top: to the end of the one before */
                else
                    y = man_y - speed < -MAN_MARGIN ? -MAN_MARGIN : man_y - speed;
            }
            if (man_large && held & JC_PAD_RIGHT)
                x = man_x + side > man_right() ? man_right() : man_x + side;
            if (man_large && held & JC_PAD_LEFT)
                x = man_x - side < -8 ? -8 : man_x - side;
        } else
            speed = 0;
        if (turn) {
            page_ = man_page + (turn < 0 ? -1 : 1);
            speed = 0;
            if (page_ >= 0 && page_ < man_pages) {
                man_page = page_;
                man_y = turn == -2 ? man_low() : -MAN_MARGIN;
                fresh = 1;
                if (state == 1)
                    sfx(snd_tick, LEN_TICK, 0x10000u, 60);
            }
        } else {
            man_x = x;
            man_y = y;
        }
    }
    if (h >= 0)
        gd_close(h);
    if (!ok || !state) {
        page("Manual");
        print("This file on the card could not be read.", -1, 100, RED);
        print("A: back", -1, 216, LIGHT);
        show();
        mode = 10;
        do
            i = keys() & (JC_PAD_A | JC_PAD_B) ? 1 : 0;
        while (!i);
    }
    pending = 0;
    mode = was;
}
