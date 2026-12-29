/* cards.h - part of main.c: the cartridges on the card stand in the row of the menu too, behind the built-in games, each with a label.
 * Labels of known games are in the cartridge (tools/labels.py), others get their file's name on a plain one, and a file "NAME.LBL" on the
 * card (tools/cardpic.py) goes before both. The sheets for the number pad: tools/overlays.py, or "NAME.OVL", "NAME-2.OVL" ... on the card. */
#include "card_labels.h"
#include "card_overlays.h"
#define CARTS_MOST 250
#define FOLDERS 48
#define PICS_MOST 250
#define NONE 255
struct cart { uint32_t size; char name[NAME]; char alt[13]; uint8_t folder, label; };
struct pic { char name[NAME]; char alt[13]; uint8_t folder, kind, label; };      /* kind: 1 a label, 2 a sheet, 3 a manual */
#define CARTS ((struct cart *)0x158000u)       /* free memory between what gfx.jc uses and the list of a folder */
#define FOLDER ((char (*)[64])0x15C800u)
#define FOLDER_NAME ((char (*)[NAME])0x15D400u)        /* as they are shown */
#define PICS ((struct pic *)0x184000u)         /* ends below $188000 */
#define OWN_LABELS (LABELS + PLAIN_LABELS)     /* of the built-in games */
#define SLOT_AT(i) (0x160000u + (uint32_t)(i) * 0x2400u)                         /* five labels, the one not used for the longest time makes room */
#define SHEET_AT 0x170000u                     /* up to 8 + 512 + 320 * 200 bytes */
int carts_n;                          /* also for the tests */
static int patch_label[PATCHED][2];    /* of the original and of the patched game, looked up once in scan_card() */
static int pics_n, folders_n, slot_of[5];
static uint32_t slot_used[5], uses;
static int total(void) { return GAMES + carts_n; }

static int ends(const char *s, const char *end)
{
    int n = 0, i;
    while (s[n])
        n++;
    for (i = 0; i < 4 && n > 4; i++)
        if (low(s[n - 4 + i]) != end[i])
            return 0;
    return n > 4;
}
static int starts(const char *name, const char *key)   /* only letters and digits count */
{
    for (; *key; name++) {
        int c = low(*name);
        if (!c)
            return 0;
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            if (c != *key++)
                return 0;
    }
    return 1;
}
static int label_for(const char *name)
{
    int i;
    for (i = 0; label_key[i].key; i++)
        if (starts(name, label_key[i].key))
            return label_key[i].label;
    return NONE;
}
static int same_base(const char *a, const char *b, int more)           /* without what follows the last dot; more: b may go on with -2 to -9 */
{
    int na = 0, nb = 0, i, k;
    for (i = 0; a[i]; i++)
        if (a[i] == '.')
            na = i;
    for (k = 0; b[k]; k++)
        if (b[k] == '.')
            nb = k;
    if (more && nb == na + 2 && b[na] == '-' && b[na + 1] >= '2' && b[na + 1] <= '9')
        nb = na;
    if (na != nb || !na)
        return 0;
    for (i = 0; i < na; i++)
        if (low(a[i]) != low(b[i]))
            return 0;
    return 1;
}
static int name_before(const char *a, const char *b)
{
    while (*a && low(*a) == low(*b)) {
        a++;
        b++;
    }
    return low(*a) < low(*b);
}
static void clear_index(void);
static void reading(void);             /* shows how many were found */
static void scan_card(void)           /* all folders, up to three deep */
{
    static struct gd_entry e;
    int f, i, k;
    clear_index();
    carts_n = pics_n = 0;
    for (i = 0; i < PATCHED; i++)
        patch_file[i].size = 0;
    patch_file[1].size = (uint32_t)(patch_easy_end - patch_easy);
    patch_file[1].alt[0] = 0;
    for (i = 0; i < 5; i++)
        slot_of[i] = 0;
    folders_n = 1;
    FOLDER[0][0] = '/';
    FOLDER[0][1] = 0;
    FOLDER_NAME[0][0] = 0;
    for (f = 0; f < folders_n; f++) {
        int h = dir_open(FOLDER[f]), deep = 0, n;
        if (h < 0)
            continue;
        for (n = 0; FOLDER[f][n]; n++)
            deep += FOLDER[f][n] == '/' && FOLDER[f][n + 1];
        while (dir_next(h, &e)) {
            const char *s = e.name[0] ? e.name : e.short_name;
            idle();
            if (!(dir_count & 7))
                reading();
            if (s[0] == '.' || e.kind & 6)
                continue;
            if (e.kind & 16) {
                if (deep < 3 && folders_n < FOLDERS) {
                    char *to = FOLDER[folders_n];
                    copy_name(FOLDER_NAME[folders_n++], s, NAME);
                    for (i = 0; FOLDER[f][i]; i++)
                        to[i] = FOLDER[f][i];
                    if (i > 1)
                        to[i++] = '/';
                    copy_name(to + i, e.short_name, 13);
                }
            } else if (is_cart(e.short_name) || is_cart(s)) {
                struct cart *c = CARTS;
                char name[NAME];
                copy_name(name, s, NAME);
                if (carts_n == CARTS_MOST || e.size < 0x4000u || e.size > 0x600000u || starts(name, "overdrive"))
                    continue;
                for (k = carts_n++; k && name_before(name, c[k - 1].name); k--)
                    c[k] = c[k - 1];
                c[k].size = e.size;
                copy_name(c[k].name, name, NAME);
                copy_name(c[k].alt, e.short_name, 13);
                c[k].folder = (uint8_t)f;
                c[k].label = (uint8_t)label_for(name);
            } else if (ends(s, ".ips")) {
                for (i = 0; i < PATCHED; i++)
                    if (label_for(s) == patch_label[i][1]) {
                        patch_file[i].size = e.size;
                        patch_file[i].folder = (uint8_t)f;
                        copy_name(patch_file[i].alt, e.short_name, 13);
                    }
            } else {
                int kind = ends(s, ".lbl") ? 1 : ends(s, ".ovl") ? 2 : ends(s, ".man") ? 3 : 0;
                if (!kind || pics_n == PICS_MOST)
                    continue;
                copy_name(PICS[pics_n].name, s, NAME);
                copy_name(PICS[pics_n].alt, e.short_name, 13);
                PICS[pics_n].folder = (uint8_t)f;
                PICS[pics_n].label = (uint8_t)label_for(s);
                PICS[pics_n++].kind = (uint8_t)kind;
            }
        }
        gd_dir_close(h);
    }
}
static uint32_t name_sum(const char *s)
{
    uint32_t v = 7;
    while (*s)
        v = v * 31 + (uint8_t)*s++;
    return v | 0x80000000u;
}
/* What scan_card() found is kept in a file, for a real GameDrive takes half a minute for 250 entries. It holds as long as the root of the card looks the same: names, sizes and
 * dates there, but not of save files. (Linux gives a folder a new date when something in it changes, Windows does not: then Option in the list reads the card again.)
 * After a game nothing can have changed. */
#define INDEX_FILE "/OVRDRIVE.LST"
#define INDEX_ID 0x4F4C0002u           /* another number when a structure or the list of labels changes */
static struct { uint32_t id, sum, root; int32_t carts, folders, pics; struct patch_file patch[PATCHED]; } index_ __attribute__((aligned(4)));
int index_used;                       /* also for the tests: 1 the file was right, 2 the card was read */
static const struct { uint32_t at, size; } index_part[4] = { { 0x158000u, CARTS_MOST * sizeof(struct cart) }, { 0x15C800u, FOLDERS * 64u }, { 0x15D400u, FOLDERS * NAME }, { 0x184000u, PICS_MOST * sizeof(struct pic) } };
static void clear_index(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        uint32_t *p = (uint32_t *)index_part[i].at, n = index_part[i].size >> 2;
        while (n--)
            *p++ = 0;
    }
}
static uint32_t index_sum(void)
{
    uint32_t v = name_sum(VERSION) + index_.root + (uint32_t)(index_.carts * 65536 + index_.folders * 256 + index_.pics);
    int i;
    for (i = 0; i < 4; i++)
        v = sum_longs((const void *)index_part[i].at, index_part[i].size >> 2, v);
    return v;
}
static uint32_t root_sum(void)
{
    static struct gd_entry e;
    uint32_t v = 0;
    int h = dir_open("/");
    if (h < 0)
        return 0;
    while (dir_next(h, &e)) {
        const char *s = e.name[0] ? e.name : e.short_name;
        idle();
        if (s[0] == '.' || e.kind & 6 || ends(s, ".sav") || ends(s, ".lst") || ends(s, ".log") || ends(s, ".e2p"))
            continue;
        v += name_sum(s) ^ e.size ^ ((uint32_t)e.date << 16 | e.time);         /* a sum: in any order */
    }
    gd_dir_close(h);
    return v;
}
static int index_load(int sure)       /* sure: straight from a game */
{
    int h = gd_open(INDEX_FILE, GD_READ), i, ok;
    if (h < 0)
        return 0;
    ok = gd_read(h, &index_, sizeof index_) >= 0 && index_.id == INDEX_ID;
    for (i = 0; ok && i < 4; i++)
        ok = gd_read(h, (void *)index_part[i].at, index_part[i].size) >= 0;
    gd_close(h);
    if (!ok || index_.carts < 0 || index_.carts > CARTS_MOST || index_.folders < 1 || index_.folders > FOLDERS || index_.pics < 0 || index_.pics > PICS_MOST ||
        index_.sum != index_sum() || (!sure && index_.root != root_sum()))
        return 0;
    carts_n = index_.carts;
    folders_n = index_.folders;
    pics_n = index_.pics;
    for (i = 0; i < PATCHED; i++)
        patch_file[i] = index_.patch[i];
    for (i = 0; i < 5; i++)
        slot_of[i] = 0;
    return 1;
}
static void index_save(void)
{
    int h, i;
    index_.id = INDEX_ID;
    index_.root = root_sum();
    index_.carts = carts_n;
    index_.folders = folders_n;
    index_.pics = pics_n;
    for (i = 0; i < PATCHED; i++)
        index_.patch[i] = patch_file[i];
    index_.sum = index_sum();
    h = gd_open(INDEX_FILE, GD_READ | GD_WRITE);
    if (h < 0)
        h = gd_open(INDEX_FILE, GD_READ | GD_WRITE | GD_NEW);
    if (h < 0)
        return;                       /* then it is read each time */
    gd_write(h, &index_, sizeof index_);
    for (i = 0; i < 4; i++)
        gd_write(h, (const void *)index_part[i].at, index_part[i].size);
    gd_close(h);
}
static void know_card(int sure, int anew)
{
    int i;
    for (i = 0; i < PATCHED; i++) {
        patch_label[i][0] = label_for(patched_game[i].base);
        patch_label[i][1] = label_for(patched_game[i].key);
    }
    index_used = 1;
    if (!anew && index_load(sure))
        return;
    index_used = 2;
    scan_card();
    index_save();
}
static int known_folder(void)         /* the list of the folder `path` from what was found; 0: it lies too deep */
{
    static struct line l;
    int f, i, n, deep = 0;
    for (f = 0; f < folders_n; f++) {
        for (i = 0; path[i] && path[i] == FOLDER[f][i]; i++) { }
        if (path[i] == FOLDER[f][i])
            break;
    }
    for (i = 0; path[i]; i++)
        deep += path[i] == '/' && path[i + 1];
    if (f == folders_n || deep > 2)
        return 0;
    shown_path[0] = '/';
    copy_name(shown_path + 1, FOLDER_NAME[f], 47);
    n = i > 1 ? i + 1 : 1;             /* its folders: path, /, a name */
    for (f = 1; f < folders_n; f++) {
        for (i = 0; i < n && FOLDER[f][i] == (path[i] ? path[i] : '/'); i++) { }
        if (i < n)
            continue;
        while (FOLDER[f][i] && FOLDER[f][i] != '/')
            i++;
        if (FOLDER[f][i])
            continue;
        l.folder = 1;
        l.size = 0;
        copy_name(l.name, FOLDER_NAME[f], NAME);
        copy_name(l.alt, FOLDER[f] + n, 13);
        add_line(&l);
    }
    for (f = 0; f < folders_n; f++) {
        for (i = 0; path[i] && path[i] == FOLDER[f][i]; i++) { }
        if (path[i] == FOLDER[f][i])
            break;
    }
    for (i = 0; i < carts_n; i++)
        if (CARTS[i].folder == f) {
            l.folder = 0;
            l.size = CARTS[i].size;
            copy_name(l.name, CARTS[i].name, NAME);
            copy_name(l.alt, CARTS[i].alt, 13);
            add_line(&l);
        }
    return 1;
}
static int open_pic(const struct pic *p)
{
    char full[80];
    int n, i = 0;
    for (n = 0; FOLDER[p->folder][n]; n++)
        full[n] = FOLDER[p->folder][n];
    if (n > 1)
        full[n++] = '/';
    while (p->alt[i])
        full[n++] = p->alt[i++];
    full[n] = 0;
    return file_open(full, GD_READ);
}
static int read_pic(const struct pic *p, uint32_t mark, void *to, uint32_t most)       /* its first 4 bytes are the mark; returns 1: read */
{
    uint32_t at = 0, size;
    int h = open_pic(p), ok = 0;
    if (h < 0)
        return 0;
    if (gd_read(h, to, 8) >= 0 && *(uint32_t *)to == mark) {
        uint32_t wide = ((uint16_t *)to)[2], high = ((uint16_t *)to)[3];
        size = mark == 0x4F444C31u ? LABEL_SIZE : 512u + wide * high;
        ok = size <= most && (mark == 0x4F444C31u || (wide && wide <= 320u && high && high <= 200u));
        for (at = 0; ok && at < size; at += 4096u) {
            ok = gd_read(h, (uint8_t *)to + 8 + at, size - at < 4096u ? size - at : 4096u) >= 0;
            idle();
        }
    }
    gd_close(h);
    return ok;
}

/* ---- drawing ---- */
static void scaled(uint32_t what, uint32_t from, uint32_t colours, int fw, int fh, int w, int h, int x, int y, int rows)
{
    static uint32_t room_[11];
    uint32_t *t = (uint32_t *)(((uint32_t)room_ + 3) & ~3u);
    if (rows <= 0)
        return;
    t[0] = buffer(back) + (uint32_t)(y * 320 + x) * 2u;
    t[1] = from;
    t[2] = colours;
    t[3] = (uint32_t)fw;
    t[4] = (uint32_t)w;
    t[5] = (uint32_t)rows;
    t[6] = ((uint32_t)fw << 16) / (uint32_t)w;
    t[7] = ((uint32_t)fh << 16) / (uint32_t)h;
    jc_gpu_call(what, (uint32_t)t);
}
static int patch_of(int c)             /* which one of patched_game can be made from this cartridge, -1: none */
{
    int i;
    for (i = 0; i < PATCHED && c >= 0; i++)
        if (patch_file[i].size && CARTS[c].size == patched_game[i].from && CARTS[c].label != NONE && CARTS[c].label == patch_label[i][0])
            return i;
    return -1;
}
static int label_nr(int c)             /* its label; that of the patched game when this was chosen */
{
    int k = with_patch && GAMES + c == chosen ? patch_of(c) : -1;
    return k >= 0 ? patch_label[k][1] : CARTS[c].label;
}
static uint32_t game_id(int g)         /* for LAST[1] */
{
    return g < GAMES ? (uint32_t)g : name_sum(CARTS[g - GAMES].name) ^ (with_patch ? 0x40000000u : 0);
}
static void title_of(int c, char *to, int most)        /* the known name, or the file's without ending and brackets */
{
    int nr = label_nr(c), i, dot = 0;
    const char *s = nr != NONE ? label_name[nr] : CARTS[c].name;
    for (i = 0; i < most - 1 && s[i] && (nr != NONE || s[i] != '(' || i < 2); i++)
        if ((to[i] = s[i]) == '.')
            dot = i;
    if (nr == NONE && dot && s[i] != '(')
        i = dot;
    while (i > 1 && to[i - 1] == ' ')
        i--;
    to[i] = 0;
}
static int wide(const char *s, int n) { int i, w = 0; for (i = 0; i < n; i++) w += font_wide[s[i] - 32]; return w; }
static void letters(uint8_t *to, const char *s, int n, int x, int y)   /* white (255) with a dark edge (254), all in one go: x, y at least 1 */
{
    int i, r;
    for (i = 0; i < n; i++) {
        const uint16_t *g = font_bits[s[i] - 32];
        uint8_t *line = to + (y - 1) * LABEL_W + x - 1;
        for (r = -1; r <= FONT_HIGH; r++, line += LABEL_W) {
            uint32_t in = r >= 0 && r < FONT_HIGH ? g[r] : 0, all = in, bit;
            uint8_t *p = line;
            if (r > 0)
                all |= g[r - 1];
            if (r < FONT_HIGH - 1)
                all |= g[r + 1];
            all = all << 1 | all | all >> 1;
            for (bit = 0x10000u; all; bit >>= 1, p++) {
                if (in & bit)
                    *p = 255;
                else if (all & bit && *p != 255)
                    *p = 254;
                all &= ~bit;
            }
        }
        x += font_wide[s[i] - 32];
    }
}
static void plain_label(int c, uint8_t *to)            /* the name in up to three lines on one of the plain labels, then the small one from it */
{
    char s[NAME];
    int from[3], len[3], lines = 0, i = 0, y, x, k;
    static uint8_t column[LABEL_SW];
    uint32_t sum = 0;
    uint8_t *big = to + 1024, *small = big + LABEL_W * LABEL_H;
    title_of(c, s, NAME);
    for (k = 0; s[k]; k++) {
        sum = sum * 31 + (uint32_t)low(s[k]);
        if (s[k] == '_')
            s[k] = ' ';
    }
    copy_longs(to, (const void *)(LABELS_AT + (LABELS + sum % PLAIN_LABELS) * LABEL_SIZE), LABEL_SIZE >> 2);
    while (s[i] && lines < 3) {
        int n = 0, fit = 0;
        while (s[i] == ' ')
            i++;
        for (n = 0; s[i + n] && wide(s + i, n + 1) <= LABEL_W - 10; n++)
            if (s[i + n] == ' ')
                fit = n;
        if (s[i + n] && s[i + n] != ' ' && fit)
            n = fit;
        if (!n)
            break;
        from[lines] = i;
        len[lines++] = n;
        i += n;
    }
    y = (LABEL_H - lines * (FONT_HIGH + 1)) / 2;
    for (k = 0; k < lines; k++, y += FONT_HIGH + 1) {
        x = (LABEL_W - wide(s + from[k], len[k])) / 2;
        letters(big, s + from[k], len[k], x, y);
        idle();
    }
    if (!column[1])
        for (x = 0; x < LABEL_SW; x++)
            column[x] = (uint8_t)(x * LABEL_W / LABEL_SW);
    for (y = 2; y < LABEL_SH - 2; y++) {
        const uint8_t *in = big + y * LABEL_H / LABEL_SH * LABEL_W;
        uint8_t *out = small + y * LABEL_SW;
        for (x = 2; x < LABEL_SW - 2; x++)
            out[x] = in[column[x]];
    }
}
static uint32_t label_at(int g)       /* the label of a game of the row, in memory */
{
    int s = 0, i, c = g - GAMES, own = c < 0 || label_nr(c) == CARTS[c].label, key = own ? g + 1 : g + 1001;
    uint32_t to;
    uses++;
    for (i = 0; i < 5; i++) {
        if (slot_of[i] == key) {
            slot_used[i] = uses;
            return SLOT_AT(i) + 8;
        }
        if (slot_used[i] < slot_used[s])
            s = i;
    }
    slot_of[s] = key;                 /* 0: nothing there */
    slot_used[s] = uses;
    to = SLOT_AT(s);
    if (c < 0) {
        copy_longs((void *)(to + 8), (const void *)(LABELS_AT + (uint32_t)(OWN_LABELS + g) * LABEL_SIZE), LABEL_SIZE >> 2);
        return to + 8;
    }
    for (i = 0; i < pics_n; i++)
        if (own && PICS[i].kind == 1 && same_base(CARTS[c].name, PICS[i].name, 0) && read_pic(PICS + i, 0x4F444C31u, (void *)to, LABEL_SIZE))
            return to + 8;
    if (label_nr(c) != NONE)
        copy_longs((void *)(to + 8), (const void *)(LABELS_AT + (uint32_t)label_nr(c) * LABEL_SIZE), LABEL_SIZE >> 2);
    else
        plain_label(c, (uint8_t *)(to + 8));
    return to + 8;
}
#define BLANK ((uint32_t)cards_pix)            /* a cartridge without a label, large, then small */
static void card_small(int g, int x)
{
    uint32_t l = label_at(g);
    jc_gpu_call(JC_GPU_pic, buffer(back), BLANK + CW * CH * 2, SW, SH, (uint32_t)x, SY);
    scaled(JC_GPU_pic8, l + 1024 + LABEL_W * LABEL_H, l + 512, LABEL_SW, LABEL_SH, LABEL_SW, LABEL_SH, x + 6, SY + 16, LABEL_SH);
    idle();
}
static void card_big(int g, int w, int h, int x, int y, int rows)
{
    uint32_t l = label_at(g);
    int lw = LABEL_W * w / CW, lh = LABEL_H * h / CH, ly = 27 * h / CH;
    if (w == CW)
        jc_gpu_call(JC_GPU_pic, buffer(back), BLANK, CW, CH, (uint32_t)x, (uint32_t)y);
    else
        scaled(JC_GPU_pic16, BLANK, 0, CW, CH, w, h, x, y, rows);
    scaled(JC_GPU_pic8, l + 1024, l, LABEL_W, LABEL_H, lw, lh, x + (w - lw) / 2, y + ly, lh < rows - ly ? lh : rows - ly);
}

#include "manual.h"
#ifdef LOG
#include "log.h"
#endif

/* ---- the sheets for the number pad ---- */
static int sheets(const char *name, int label, int n)  /* n < 0: how many there are; else the n-th: below 1000 one of ours, else 1000 + the file */
{
    int i, k = 0;
    for (i = 0; i < pics_n; i++)
        if (PICS[i].kind == 2 && same_base(name, PICS[i].name, 1) && k++ == n)
            return 1000 + i;
    if (!k)
        for (i = 0; i < OVERLAYS; i++)
            if (overlay_label[i] == label && k++ == n)
                return i;
    return k;
}
int sheet_at;                         /* for the tests */
static void show_sheets(const char *name)
{
    int label = label_for(name), all = sheets(name, label, -1), was = mode, book = manual_of(name, label);
    if (!all) {
        manual(book);
        return;
    }
    sheet_at = 0;
    for (;;) {
        int s = sheets(name, label, sheet_at), w = OVL_W, h = OVL_H, ok = 1;
        uint32_t k, at = SHEET_AT + 8;
        page("");
        if (s < 1000)
            copy_longs((void *)at, (const void *)(OVERLAYS_AT + (uint32_t)s * OVL_SIZE), OVL_SIZE >> 2);
        else if ((ok = read_pic(PICS + s - 1000, 0x4F444F31u, (void *)SHEET_AT, 512u + 320u * 200u)) != 0) {
            w = ((uint16_t *)SHEET_AT)[2];
            h = ((uint16_t *)SHEET_AT)[3];
        }
        if (ok)
            scaled(JC_GPU_pic8, at + 512, at, w, h, w, h, 160 - w / 2, s < 1000 ? 8 : 108 - h / 2, h);
        else
            print("This picture on the card could not be read.", -1, 100, RED);
        if (s < 1000) {
            print(overlay_text[s][0], -1, 185, WHITE);
            print(overlay_text[s][1], -1, 196, WHITE);
        }
        add(all > 1 ? "Left, right: the next one   " : "");
        add(book >= 0 ? "B: manual   A: back" : "A: back");
        put(-1, 213, LIGHT);
        show();
        mode = 7;
        for (;;) {
            k = keys();
            moved = clicked = 0;
            if (k & JC_PAD_B && book >= 0) {
                manual(book);
                break;
            }
            if (k & (JC_PAD_A | JC_PAD_B)) {
                mode = was;
                return;
            }
            if (all > 1 && k & (JC_PAD_LEFT | JC_PAD_RIGHT)) {
                sheet_at = (sheet_at + (k & JC_PAD_RIGHT ? 1 : all - 1)) % all;
                sfx(snd_tick, LEN_TICK, 0x10000u, 90);
                break;
            }
        }
    }
}

static const char *extras(const char *name)            /* what button A has for this game */
{
    int label = label_for(name), s = sheets(name, label, -1), m = manual_of(name, label) >= 0;
    return s && m ? "  A: overlay, manual" : s ? "  A: overlay" : m ? "  A: manual" : "";
}

/* ---- in the menu ---- */
/* The label of the game that starts is put behind it in bank 11, below the hotkey: so it can be seen in the console at once on the way back,
 * before the card has been read. Its sum tells whether it is still there. */
#define LABEL_KEPT 0xDF8000u
static uint32_t label_keep(const char *name)
{
    uint32_t from;
    int c;
    for (c = 0; c < carts_n && name_sum(CARTS[c].name) != name_sum(name); c++) { }
    if (c == carts_n)
        return 0;
    from = label_at(GAMES + c);
    gd_write_cart(1);
    gd_page(5, 11);
    copy_longs((void *)LABEL_KEPT, (const void *)from, LABEL_SIZE >> 2);
    gd_write_cart(0);
    gd_page(5, 5);
    return sum_longs((const void *)from, LABEL_SIZE >> 2, 0);
}
static int label_back(uint32_t sum)   /* into the place that is not used before the row is drawn: 1 = there */
{
    if (!sum)
        return 0;
    gd_page(5, 11);
    copy_longs((void *)(SLOT_AT(0) + 8), (const void *)LABEL_KEPT, LABEL_SIZE >> 2);
    gd_page(5, 5);
    return sum_longs((const void *)(SLOT_AT(0) + 8), LABEL_SIZE >> 2, 0) == sum;
}

/* ---- the label grows from the cartridge in the console over the whole screen, and back ---- */
#define PANEL_X 120                    /* where the label of the cartridge in the console is: card_big() with the last size */
#define PANEL_Y 121
#define PANEL_W 80
#define PANEL_H 37
#define GROW 9
static void label_full(uint32_t l)     /* soft; above and below it its first and its last line go on */
{
    static uint32_t room_[7];
    uint32_t *t = (uint32_t *)(((uint32_t)room_ + 3) & ~3u);
    uint8_t *flat = (uint8_t *)(SHEET_AT + 320u * LABEL_H * 4u);
    int x, y;
    copy_longs(flat, (const void *)(l + 1024), (LABEL_W * LABEL_H + 3) >> 2);
    for (y = 0; y < 3; y++)           /* the round corners */
        for (x = 0; x < LABEL_W; x++)
            if (!flat[y * LABEL_W + x])
                flat[y * LABEL_W + x] = flat[3 * LABEL_W + x];
    t[0] = SHEET_AT;
    t[1] = (uint32_t)flat;
    t[2] = l;
    t[3] = LABEL_H;
    jc_gpu_call(JC_GPU_soft1, (uint32_t)t);
    for (y = 0; y < 3; y++) {
        t[0] = buffer(back) + (y == 0 ? 0u : y == 1 ? 45u : 195u) * 640u;
        t[1] = SHEET_AT;
        t[2] = y == 1 ? 150u : 45u;
        t[3] = y == 2 ? (LABEL_H - 1) * 65536u : 0u;
        t[4] = y == 1 ? 21500u : 0u;  /* 49 / 149.4 */
        jc_gpu_call(JC_GPU_soft2, (uint32_t)t);
        idle();
    }
}
static void label_size(uint32_t l, int k)              /* k 0: as in the console, GROW: all */
{
    int w = PANEL_W + (320 - PANEL_W) * k / GROW, all = PANEL_H + (240 - PANEL_H) * k / GROW, x = 160 - w / 2, y = PANEL_Y - PANEL_Y * k / GROW;
    int h = w * LABEL_H / LABEL_W, top = (all - h) / 2, low_ = all - h - top;
    scaled(JC_GPU_pic8, l + 1024 + 3 * LABEL_W, l, LABEL_W, 1, w, top + h / 8, x, y, k ? top + h / 8 : 0);
    scaled(JC_GPU_pic8, l + 1024 + (LABEL_H - 1) * LABEL_W, l, LABEL_W, 1, w, low_ ? low_ : 1, x, y + top + h, low_);
    scaled(JC_GPU_pic8, l + 1024, l, LABEL_W, LABEL_H, w, h, x, y + top, h);
}
static void grow(void)
{
    uint32_t l = label_at(chosen);
    int k;
    snow_off();
    plain = 1;
    for (k = 1; k <= GROW; k++) {
        if (k < GROW)
            label_size(l, k);
        else
            label_full(l);
        show();
        keys();
    }
}
static void shrink(void)
{
    uint32_t l = label_at(chosen);
    int k;
    plain = 1;
    for (k = GROW - 1; k > 0; k--) {
        draw(1);
        label_size(l, k);
        show();
    }
    plain = 0;
    draw(1);
    show();
}

/* ---- a game of the card in the console: loading, then it can be started ---- */
static void panel(uint32_t colour)     /* on the screen itself: a dark field instead of the label */
{
    int x, y;
    for (y = 0; y < PANEL_H; y++) {
        volatile uint16_t *p = (volatile uint16_t *)(buffer(back) + (uint32_t)((PANEL_Y + y) * 320 + PANEL_X) * 2u);
        for (x = 0; x < PANEL_W; x++)
            p[x] = !y || y == PANEL_H - 1 || !x || x == PANEL_W - 1 ? (uint16_t)colour : 0x0081u;
    }
}
static void bar(uint32_t done, uint32_t all)           /* straight onto the picture that is shown */
{
    uint32_t w = done / (all / 66 + 1), x, y, here = done / (all / 100 + 1);
    volatile uint16_t *p;
    for (y = 0; y < 6; y++) {
        p = (volatile uint16_t *)(buffer(back ^ 1) + (uint32_t)((PANEL_Y + 16 + y) * 320 + PANEL_X + 7) * 2u);
        for (x = 0; x < 66; x++)
            p[x] = x < w ? 0xF83Fu : 0x2108u;
    }
    for (y = 0; y < 10; y++) {
        p = (volatile uint16_t *)(buffer(back ^ 1) + (uint32_t)((PANEL_Y + 25 + y) * 320 + 145) * 2u);
        for (x = 0; x < 32; x++)
            p[x] = 0x0081u;
    }
    length = 0;
    add_n(done >= all ? 100 : here);
    add("%");
    back ^= 1;
    put(-1, PANEL_Y + 25, WHITE);
    back ^= 1;
}
static void ready_lines(void)          /* what stands below while the cartridge is in the console */
{
    static char s[NAME];
    static const char *const why[7] = { "It does not begin like a Jaguar cartridge", "The GameDrive's memory did not take it", "The file could not be read",
                                        "This size is not possible for a cartridge", "Card not written: scores would be lost",
                                        "Not the original this patch is made for", "The patch file could not be read" };
    const char *name = CARTS[chosen - GAMES].name, *more = extras(name);
    title_of(chosen - GAMES, s, 36);
    if (!result) {
        print(s, -1, 204, WHITE);
        return;
    }
    if (result > 1) {
        print(why[result - 2], -1, 204, RED);
        print("A: take it out", -1, 213, LIGHT);
        return;
    }
    print(key_works ? "Ready. Way back: hold Pause and Option" : "Ready. Way back: Reset, or power off and on", -1, 204, WHITE);
    add("B: play   A: take it out");
    if (*more) {
        add("   Option:");
        add(more + 4);
    }
    put(-1, 213, LIGHT);
    if (key_works)
        print("C: play without Pause + Option", -1, 222, GREY);
}
static int cart_of(const struct line *l)               /* the cartridge of a file of the list; one that was not found before gets a place at the end */
{
    int c, f, i;
    for (f = 0; f < folders_n; f++) {
        for (i = 0; path[i] && path[i] == FOLDER[f][i]; i++) { }
        if (path[i] == FOLDER[f][i])
            break;
    }
    for (c = 0; c < carts_n; c++)
        if (CARTS[c].folder == f && same_base(CARTS[c].alt, l->alt, 0) && !name_before(CARTS[c].alt, l->alt) && !name_before(l->alt, CARTS[c].alt))
            return c;
    if (f == folders_n) {
        for (i = 0; path[i]; i++) { }
        if (i > 63)
            return -1;
        if (f == FOLDERS)
            f--;
        else
            folders_n++;
        for (i = 0; (FOLDER[f][i] = path[i]) != 0; i++) { }
    }
    if (carts_n == CARTS_MOST)
        carts_n--;
    c = carts_n++;
    for (i = 0; i < 5; i++)
        slot_of[i] = 0;
    CARTS[c].size = l->size;
    CARTS[c].folder = (uint8_t)f;
    CARTS[c].label = (uint8_t)label_for(l->name);
    copy_name(CARTS[c].name, l->name, NAME);
    copy_name(CARTS[c].alt, l->alt, 13);
    return c;
}
static int letter(int g) { return g < GAMES ? 0 : low(CARTS[g - GAMES].name[0]); }
static int other_letter(int g, int way)                /* down: the first game with the next letter; up: with this letter, or the one before */
{
    int n = total(), l = letter(g), k;
    if (way > 0) {
        for (k = 0; k < n && letter(g) == l; k++)
            g = g < n - 1 ? g + 1 : 0;
        return g;
    }
    if (!g || letter(g - 1) != l)
        g = g ? g - 1 : n - 1;
    while (g && letter(g - 1) == letter(g))
        g--;
    return g;
}
static int which_version(int c)        /* a game with a patch: as it is, or with the patch? 0: back to the menu */
{
    int was = -1;
    uint32_t k;
    mode = 11;
    with_patch = 0;
    for (;;) {
        if (was != with_patch) {
            was = with_patch;
            draw(4);
            show();
        }
        k = keys();
        if (clicked)
            k |= JC_PAD_B;
        moved = clicked = 0;
        if (k & JC_PAD_A) {
            with_patch = 0;
            mode = 1;
            return 0;
        }
        if (k & JC_PAD_B) {
            mode = 1;
            return 1;
        }
        if (k & (JC_PAD_UP | JC_PAD_DOWN | JC_PAD_LEFT | JC_PAD_RIGHT)) {
            with_patch = !with_patch;
            sfx(snd_tick, LEN_TICK, 0x10000u, 90);
        }
    }
}
static void version_lines(void)
{
    int c = chosen - GAMES;
    add(with_patch ? "  " : "> ");
    add("Regular: ");
    add(label_name[CARTS[c].label]);
    put(70, 204, with_patch ? LIGHT : YELLOW);
    add(with_patch ? "> " : "  ");
    add("Patched: ");
    add(label_name[patch_label[patch_of(c)][1]]);
    put(70, 214, with_patch ? YELLOW : LIGHT);
    print("Up, down: choose   B: load it   A: back", -1, 222, WHITE);
}
static void play_card(int c)          /* its cartridge is in the console: loads it, comes back when it is taken out */
{
    static struct line l;
    uint32_t k;
    int i, f = -1;
    l.size = CARTS[c].size;
    l.folder = 0;
    copy_name(l.name, CARTS[c].name, NAME);
    copy_name(l.alt, CARTS[c].alt, 13);
    for (i = 0; (path[i] = FOLDER[CARTS[c].folder][i]) != 0; i++) { }
    if (with_patch) {
        const struct patch_file *q = patch_file + patch_of(c);
        int from = q->folder;
        if (q->alt[0]) {              /* a file on the card, else it is in OverDrive */
            for (i = 0; (path[i] = FOLDER[from][i]) != 0; i++) { }
            i = path_add(q->alt);
            f = i < 0 ? -1 : file_open(path, GD_READ);
            pt_begin(f, 0, f < 0 ? 0 : q->size);
            for (i = 0; (path[i] = FOLDER[CARTS[c].folder][i]) != 0; i++) { }
        } else
            pt_begin(-1, patch_easy, q->size);
    }
    result = 0;
    mode = 6;                         /* loading */
    draw(3);
    panel(GREY);
    print("Loading", -1, PANEL_Y + 5, YELLOW);
    show();
    load_file(&l, with_patch ? patched_game[patch_of(c)].size : 0);
    if (f >= 0)
        gd_close(f);
#ifdef LOG
    draw(1);
    print(result == 3 ? "Test version: testing the memory, please wait ..." : "Test version: writing the log ...", -1, 213, YELLOW);
    show();
    log_load(l.name);
#endif
    if (result != 1)
        sfx(snd_tick, LEN_TICK, 0x6000u, 120);
    pending = 0;
    for (;;) {
        draw(3);
        if (result != 1) {
            panel(RED);
            print("Error", -1, PANEL_Y + 14, RED);
        }
        show();
        mode = 3;
        do {
            k = keys();
            moved = clicked = 0;
            if (k & JC_PAD_A)
                return;
        } while (result != 1 || !(k & (JC_PAD_B | (key_works ? JC_PAD_C : 0) | (*extras(l.name) ? JC_PAD_OPTION : 0))));
        if (k & JC_PAD_OPTION) {
            snow_off();
            plain = 1;
            show_sheets(l.name);
            plain = 0;
            continue;
        }
        no_key = !(k & JC_PAD_B);
        draw(1);                      /* the first time a save file is made: on a full card that is a search of some seconds */
        print("Looking for its save file ...", -1, 213, YELLOW);
        show();
        if (!chips_give(found->chip, found->sum)) {
            result = 6;
            continue;
        }
        mode = 4;
        LAST[0] = 0x57323036u;        /* hotkey_ready() keeps it for the way back */
        LAST[1] = game_id(GAMES + c);
        LAST[2] = found->size > 0x500000u ? 0 : label_keep(l.name);
        LAST[3] = PLAYED;
        power_on();
        hotkey_ready();
        /* a cartridge of 1 or 2 MB is there again behind itself, as on a real board: Flip Out! compares with $A02000 */
        start_cart(entry, found->size <= 0x100000u ? 0xB66666u : found->size <= 0x200000u ? 0xB67676u : found->size <= 0x400000u ? 0xB69876u : 0xBA9876u);
    }
}
