/* import.h - part of main.c: the files on the card; a cartridge file is loaded into the GameDrive's memory behind this collection
 * (banks 6 to 11 of 1 MB) and started from there. */
uint32_t sum_longs(const void *from, uint32_t longs, uint32_t sum);    /* import.s */
void copy_longs(void *to, const void *from, uint32_t longs);
void start_cart(uint32_t entry, uint32_t banks);

/* ---- the save chip: 128 bytes that all cartridges would share. Each keeps its own copy in a file; chip 0 is the collection's. ---- */
#define CHIPS 3
#define CHIP_FILE "/OVRDRIVE.SAV"
#define CHIP_ID 0x4F01u
static struct { uint16_t word[CHIPS][64]; uint32_t used, owner; } chips;             /* used: a bit for each; owner: whose words are in the chip */
static void chip_read(int n)
{
    uint32_t w;
    for (w = 0; w < 64; w++)
        chips.word[n][w] = (uint16_t)jc_gpu_call(JC_GPU_ee_get, w);
    chips.used |= 1u << n;
}
static void chip_write(int n)
{
    uint32_t w, v;
    for (w = 0; w < 64; w++) {
        v = chips.used >> n & 1 ? chips.word[n][w] : 0xFFFFu;          /* never used: like a new chip */
        if ((jc_gpu_call(JC_GPU_ee_get, w) & 0xFFFFu) != v)
            jc_gpu_call(JC_GPU_ee_put, w, v);
    }
    jc_eep_flush();
}
/* any other cartridge: a file of its own, named after the sum of the cartridge; owner is that sum then */
#define ONE_ID 0x4F02u
static uint16_t one[64];
static const char *chip_file(uint32_t sum)
{
    static char name[14] = "/00000000.SAV";
    int i;
    for (i = 0; i < 8; i++)
        name[8 - i] = "0123456789ABCDEF"[sum >> i * 4 & 15];
    return name;
}
static int chips_store(void)          /* save_store() follows the file that was read last */
{
    static uint8_t old[sizeof chips];
    save_load(CHIP_FILE, CHIP_ID, old, sizeof old);
    return save_store(CHIP_FILE, CHIP_ID, &chips, sizeof chips);
}
static void chips_home(void)          /* at the start: was another cartridge here before? Its words are kept, ours come back */
{
    if (!card || !save_load(CHIP_FILE, CHIP_ID, &chips, sizeof chips) || !chips.owner)
        return;                       /* below: better the wrong words in the chip than lost ones */
    if (chips.owner < CHIPS) {
        chip_read((int)chips.owner);
        if (!chips_store())
            return;
    } else {
        static uint16_t old[64];
        uint32_t w;
        const char *f = chip_file(chips.owner);
        save_load(f, ONE_ID, old, sizeof old);
        for (w = 0; w < 64; w++)
            one[w] = (uint16_t)jc_gpu_call(JC_GPU_ee_get, w);
        if (!save_store(f, ONE_ID, one, sizeof one))
            return;
    }
    chip_write(0);
    chips.owner = 0;
    chips_store();
}
static int chips_give(int n, uint32_t sum)             /* n 1 or 2: its place in the file of the collection; 0: the file of its own */
{
    uint32_t w;
    if (!n) {
        for (w = 0; w < 64; w++)
            one[w] = 0xFFFFu;         /* like a new chip */
        save_load(chip_file(sum), ONE_ID, one, sizeof one);
    }
    chip_read(0);
    chips.owner = n ? (uint32_t)n : sum;
    if (!chips_store()) {
        chips.owner = 0;
        return 0;
    }
    if (n)
        chip_write(n);
    else {
        for (w = 0; w < 64; w++)
            if ((jc_gpu_call(JC_GPU_ee_get, w) & 0xFFFFu) != one[w])
                jc_gpu_call(JC_GPU_ee_put, w, one[w]);
        jc_eep_flush();
    }
    return 1;
}

/* ---- pages of text ---- */
#define HELP_CARD 4                   /* the topic "Games from the card" in help.txt */
#define GREY 0x9CE7u
#define GREEN 0x47F0u
#define RED 0xF80Au
static void page(const char *title)
{
    static uint32_t lines[240 * 2];
    uint32_t i;
    if (!lines[0])
        for (i = 0; i < 240; i++) {
            uint32_t v = (3 + i / 34) << 6 | (i / 30 + 1), w = v | v << 16;
            lines[i * 2] = lines[i * 2 + 1] = w;
        }
    jc_gpu_call(JC_GPU_pattern, buffer(back), (uint32_t)lines, 240u, 80u);
    idle();
    print(title, -1, 14, YELLOW);
}
static char text[64];
static int length;
static void add(const char *s) { while (*s && length < 60) text[length++] = *s++; text[length] = 0; }
static void add_n(uint32_t v)
{
    char d[11];
    int n = 0;
    do
        d[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        text[length++] = d[--n];
    text[length] = 0;
}
static void put(int x, int y, uint32_t colour) { print(text, x, y, colour); length = 0; text[0] = 0; }

static void copy_name(char *to, const char *from, int most)
{
    int i;
    for (i = 0; i < most - 1 && from[i]; i++)
        to[i] = from[i] >= 32 && from[i] < 127 ? from[i] : '_';
    to[i] = 0;
}
#include "files.h"

/* ---- the list ---- */
#define MOST 200
#define ROWS 14
#define NAME 42
struct line { uint32_t size; uint8_t folder; char alt[13], name[NAME]; };
#define LINES ((struct line *)0x190000u)       /* free memory above the screens and below the stack */
#define CHUNK 0x10000u
#define ROOM_ ((uint8_t *)0x1A0000u)
static char path[128] = "/", shown_path[48];
int lines_n, line_at;                 /* also for the tests */
static int low(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int before_(const struct line *a, const struct line *b)
{
    int i;
    if (a->folder != b->folder)
        return a->folder;
    for (i = 0; a->name[i] && low(a->name[i]) == low(b->name[i]); i++) { }
    return low(a->name[i]) < low(b->name[i]);
}
static int is_cart(const char *s)     /* .j64 .jag .rom .bin */
{
    static const char *const end[4] = { ".j64", ".jag", ".rom", ".bin" };
    int n = 0, i, k;
    while (s[n])
        n++;
    for (i = 0; i < 4 && n > 4; i++) {
        for (k = 0; k < 4 && low(s[n - 4 + k]) == end[i][k]; k++) { }
        if (k == 4)
            return 1;
    }
    return 0;
}
static int known_folder(void);
static void read_again(void);
static void add_line(struct line *l)  /* folders first, then by name */
{
    int k;
    if (lines_n == MOST)
        return;
    for (k = lines_n++; k && before_(l, LINES + k - 1); k--)
        LINES[k] = LINES[k - 1];
    LINES[k] = *l;
}
static int read_folder(void)
{
    static struct gd_entry e;
    int h, i;
    lines_n = line_at = 0;
    if (known_folder())
        return 1;
    h = dir_open(path);
    copy_name(shown_path, full_path(path) ? full_name : path, 48);
    if (h < 0)
        return 0;
    while (lines_n < MOST && dir_next(h, &e)) {
        struct line l;
        const char *s = e.name[0] ? e.name : e.short_name;
        l.folder = (e.kind & 16) != 0;
        if (s[0] == '.' || e.kind & 6 || (!l.folder && !is_cart(e.short_name) && !is_cart(s)))         /* also no hidden files */
            continue;
        l.size = e.size;
        for (i = 0; i < 13; i++)
            l.alt[i] = e.short_name[i];
        l.alt[12] = 0;
        for (i = 0; i < NAME - 1 && s[i]; i++)
            l.name[i] = s[i] >= 32 && s[i] < 127 ? s[i] : '_';
        l.name[i] = 0;
        add_line(&l);
    }
    gd_dir_close(h);
    return 1;
}
static int path_add(const char *s)    /* returns the old length */
{
    int n = 0, i;
    while (path[n])
        n++;
    i = n;
    if (n > 110)
        return -1;
    if (i > 1)
        path[i++] = '/';
    while (*s)
        path[i++] = *s++;
    path[i] = 0;
    return n;
}
static void add_s(int v) { if (v < 0) { add("-"); v = -v; } add_n((uint32_t)v); }
static void draw_list(void)
{
    int i, top = line_at < ROWS / 2 || lines_n <= ROWS ? 0 : line_at > lines_n - ROWS / 2 ? lines_n - ROWS : line_at - ROWS / 2;
    page("Cartridges on the card");
    add(shown_path);
    put(16, 28, CYAN);
    for (i = top; i < lines_n && i < top + ROWS; i++) {
        const struct line *l = LINES + i;
        int y = 44 + (i - top) * 11;
        uint32_t c = i == line_at ? YELLOW : l->folder ? CYAN : WHITE;
        if (i == line_at)
            print(">", 8, y, YELLOW);
        print(l->name, 16, y, c);
        if (l->folder)
            print("folder", 276, y, c);
        else {
            add_n((l->size + 1023) >> 10);
            add(" KB");
            put(312 - length * 6, y, c);
        }
    }
    if (!lines_n)
        print("No folders and no .j64, .jag, .rom or .bin files here", -1, 100, LIGHT);
    print("B: open   A: back   C: help   Option: read card again", -1, 216, LIGHT);
}

/* ---- one file ---- */
int no_check;                         /* only for the emulator, where nothing can be written behind the cartridge */
int result;                           /* 1 known, 2 unknown, 3 the memory does not take it, 4 not readable, 5 too large, 6 card not written, 7 not the original for the patch, 8 the patch cannot be read */
uint32_t load_time;                   /* fields */
static const struct known *found;
static uint32_t entry;
static void bar(uint32_t done, uint32_t all);          /* cards.h: on the label of the cartridge */
/* The hotkey (hotkey.s): a game's move.l #routine,$100 gets the address of an entry in a table behind the game instead, the entry goes to the hotkey's
 * code first and then to the routine. Not every game can be changed this way: some have their program packed. */
/* What is loaded goes through window 4, not 5: on a real GameDrive the last 64 bytes of window 5 ($DFFFC0) are not memory, whatever bank is there (registers of the CD
 * drive). Only JagSwarm and the menu's copy lie in window 4, nothing that is read meanwhile. */
#define WIN 4
#define WIN_AT 0xC00000u
#define HOT 0xDFC000u                 /* in bank 11: only with games up to 5 MB */
#define HOOKS 8
extern const uint8_t hotkey_code[], hotkey_end[], hooks_code[], hooks_end[];
uint16_t *find_vector(uint16_t *from, uint32_t words);
static uint32_t hook[HOOKS], memcon;
static int no_key;                     /* C on the page: start without the hotkey, to find out whether it is the reason when a game does not run */
static int key_works;                 /* is there a hotkey in this game? */
static int hooks;
static const uint32_t *changed;       /* the line of this game in hooks.h, 0: none */
static void hook_chunk(uint32_t bytes, uint32_t size)
{
    uint16_t *first = (uint16_t *)ROOM_, *p = first, *end = (uint16_t *)(ROOM_ + bytes);
    while (hooks < HOOKS && p < end && (p = find_vector(p, (uint32_t)(end - p))) != 0) {
        uint16_t *at = 0;
        uint32_t to;
        if (p - first >= 4 && p[-4] == 0x21FC)
            at = p - 3;
        else if (p - first >= 5 && p[-5] == 0x23FC && !p[-2])
            at = p - 4;
        if (!at)
            continue;
        to = (uint32_t)at[0] << 16 | at[1];
        if (to & 1 || !((to >= 0x400u && to < 0x200000u) || (to >= 0x802000u && to < 0x800000u + size)))
            continue;
        hook[hooks] = to;
        to = HOT + (uint32_t)hooks++ * 12u;
        at[0] = (uint16_t)(to >> 16);
        at[1] = (uint16_t)to;
    }
}
static void hotkey_ready(void)        /* the last thing before the start: the GameDrive's code is kept as it is now */
{
    uint32_t stop[3] = { 0, 4, changed && !no_key ? HOT + 0x1000u : 0 };          /* an empty picture list for start_cart(), where no game writes over it; what is at $100 */
    uint32_t table[HOOKS * 3 + 7], back = 0x802000u;
    const uint32_t *change = no_key ? 0 : changed;
    int i;
    if (found->size > 0x500000u)      /* bank 11 is the game's own */
        return;
    if (found->jump && !no_key && hooks < HOOKS) {
        const struct known *k = found;
        uint32_t *t = table + HOOKS * 3;
        *t++ = 0x0CB90000u | k->routine >> 16;         /* cmpi.l #routine,place   bne.s to the jmp */
        *t++ = k->routine << 16 | k->place >> 16;
        *t++ = k->place << 16 | 0x660Au;
        *t++ = 0x23FC0000u | HOT >> 16;                /* move.l #entry,place   jmp to */
        *t++ = (HOT + (uint32_t)hooks * 12u) << 16 | k->place >> 16;
        *t++ = k->place << 16 | 0x4EF9u;
        *t = k->to;
        hook[hooks++] = k->routine;
    } else
        for (i = 0; i < 7; i++)
            table[HOOKS * 3 + i] = 0;
    for (i = 0; i < HOOKS; i++) {
        uint32_t to = hook[i < hooks ? i : 0];
        table[i * 3] = 0x2F3C0000u | to >> 16;         /* move.l #to,-(sp)   jmp HOT + $100 */
        table[i * 3 + 1] = to << 16 | 0x4EF9u;
        table[i * 3 + 2] = HOT + 0x100u;
        if (change || no_key)         /* hooks.s goes to the hotkey, here only to the routine: rts */
            table[i * 3 + 1] = to << 16 | 0x4E75u;
    }
    gd_keep();
    gd_write_cart(1);
    if (found->jump && !no_key) {
        uint32_t to = HOT + HOOKS * 12u;
        gd_page(WIN, 6 + (int)(found->jump >> 20));
        copy_longs((void *)(WIN_AT + (found->jump & 0xFFFFFu)), &to, 1u);
    }
    if (change)
        for (i = 0; i < (int)change[2]; i++) {
            uint32_t at = patch[change[1] + i][0], v = patch[change[1] + i][1], *p = (uint32_t *)(WIN_AT + (at & 0xFFFFCu));
            gd_page(WIN, 6 + (int)(at >> 20));
            v = at & 2 ? (*p & 0xFFFF0000u) | v : (*p & 0xFFFFu) | v << 16;
            copy_longs(p, &v, 1u);
        }
    gd_page(WIN, WIN);
    gd_page(5, 11);
    copy_longs((void *)HOT, table, HOOKS * 3 + 7);
    copy_longs((void *)(HOT + 0x100u), hotkey_code, (uint32_t)(hotkey_end - hotkey_code) >> 2);
    copy_longs((void *)(HOT + 0x1000u), hooks_code, (uint32_t)(hooks_end - hooks_code) >> 2);
    copy_longs((void *)(HOT + 0x2000u), (void *)GD_ROOM, 0x400u);
    copy_longs((void *)(HOT + 0x3000u), (void *)GD_NOTE, 8u);
    copy_longs((void *)(HOT + 0x3020u), &back, 1u);
    copy_longs((void *)(HOT + 0x3040u), stop, 3u);
    gd_write_cart(0);
    gd_page(5, 5);
}
/* 64 KB into the bank in the window, compared with what was wanted; if it differs again, at last long by long. */
#define TRIES 6
#define BADS 24
static struct bad { uint32_t at, longs, first, want, got, again; int how; } bad[BADS];          /* for the log of test versions */
int bads, slow_copies;
static uint32_t differ(const volatile uint32_t *a, const uint32_t *b, uint32_t longs, struct bad *d)
{
    uint32_t i;
    d->longs = 0;
    for (i = 0; i < longs; i++) {
        uint32_t v = a[i];
        if (v == b[i])
            continue;
        if (!d->longs++) {
            d->first = i * 4;
            d->want = b[i];
            d->got = v;
            d->again = a[i];
        }
    }
    return d->longs;
}
static int to_bank(uint32_t at, uint32_t longs)
{
    volatile uint32_t *to = (volatile uint32_t *)(WIN_AT + (at & 0xFFFFFu));
    const uint32_t *from = (const uint32_t *)ROOM_;
    uint32_t i, k;
    int t;
    struct bad d;
    for (t = 0; t <= TRIES; t++) {
        if (t < TRIES)
            copy_longs((void *)to, from, longs);
        else {
            slow_copies++;
            for (i = 0; i < longs; i++)
                for (k = 0; k < 9 && to[i] != from[i]; k++)
                    to[i] = from[i];
        }
        if (no_check || sum_longs((const void *)to, longs, 0) == sum_longs(from, longs, 0))
            return 1;
        differ(to, from, longs, &d);  /* 0: only the first look was wrong */
        d.at = at;
        d.how = t;
        if (bads < BADS)
            bad[bads] = d;
        bads++;
        if (!d.longs)
            return 1;
        if (t == 2) {                 /* has the bank or the permission been lost? */
            gd_page(WIN, 6 + (int)(at >> 20));
            gd_write_cart(1);
        }
    }
    return 0;
}
#include "patch.h"
static void load_file(const struct line *l, uint32_t size)            /* size: of the game when it is patched (pt_begin() was called), else 0 */
{
    uint32_t at, n, sum = 0, first = 0, start = jc_fields(), i;
    int h, bank = -1, old = path_add(l->alt), change = size != 0;
    result = 4;
    found = 0;
    hooks = bads = slow_copies = 0;
    if (old < 0)
        return;
    h = file_open(path, GD_READ);
    path[old] = 0;
    if (h < 0)
        return;
    if (!change)
        size = l->size;
    result = size > 0x600000u || size < 0x4000u || l->size & 3 ? 5 : 2;
    gd_write_cart(1);
    for (at = 0; at < size && result == 2; at += n) {
        uint32_t here = at < l->size ? l->size - at : 0;
        n = size - at < CHUNK ? size - at : CHUNK;
        if (here > n)
            here = n;
        if (here && gd_read(h, ROOM_, here) < 0) {
            result = 4;
            break;
        }
        if (change) {
            for (i = here; i < n; i += 4)
                *(uint32_t *)(ROOM_ + i) = 0;
            if (here) {
                first = sum_longs(ROOM_, here >> 2, first);
                if (at + here == l->size) {            /* all of the original was seen: is it the one the patch is for? */
                    for (i = 0; i < sizeof known / sizeof *known && (known[i].size != l->size || known[i].sum != first); i++) { }
                    if (i == sizeof known / sizeof *known) {
                        result = 7;
                        break;
                    }
                }
            }
            pt_part(ROOM_, at, n);
            if (pt_bad) {
                result = 8;
                break;
            }
        }
        if (!at)
            entry = *(uint32_t *)(ROOM_ + 0x404), memcon = *(uint32_t *)(ROOM_ + 0x400);
        sum = sum_longs(ROOM_, n >> 2, sum);
        if (size <= 0x500000u)
            hook_chunk(n, size);
        if (bank != (int)(at >> 20)) {
            bank = (int)(at >> 20);
            gd_page(WIN, 6 + bank);
        }
        if (!to_bank(at, n >> 2))
            result = 3;
        bar(at + n, size);
        idle();
    }
    gd_write_cart(0);
    gd_page(WIN, WIN);
    gd_close(h);
    load_time = jc_fields() - start;
    if (result != 2)
        return;
    for (i = 0; i < sizeof known / sizeof *known; i++)
        if (known[i].size == size && known[i].sum == sum)
            found = known + i;
    if (!found && memcon == 0x04040404u && !(entry & 1) && entry >= 0x800000u && entry < 0x800000u + size) {
        static char name[NAME];       /* any other cartridge: its name is the file's, without what follows a ( or the last dot */
        static struct known other;
        int k, dot = 0;
        for (k = 0; k < NAME - 1 && l->name[k] && (l->name[k] != '(' || k < 2); k++)
            if ((name[k] = l->name[k]) == '.')
                dot = k;
        name[l->name[k] != '(' && dot ? dot : k] = 0;
        other.name = name;
        other.more = "";
        other.size = size;
        other.sum = sum < CHIPS ? CHIPS : sum;
        found = &other;
    }
    if (found)
        result = 1;
    changed = 0;
    for (i = 0; patched[i][0]; i++)
        if (patched[i][0] == sum)
            changed = patched[i];
    key_works = hooks || changed || (found && found->jump);
    for (i = 0; no_hotkey[i]; i++)
        if (no_hotkey[i] == sum)
            key_works = 0;
}
struct line;
static int cart_of(const struct line *l);
static int from_list;                 /* the cartridge chosen in the list, -1: none */
static void help(int topic);
static void files(void)
{
    int fresh = 1;
    from_list = -1;
    for (;;) {
        uint32_t k;
        int was = line_at;
        if (fresh) {
            if (fresh == 1 && !read_folder())
                lines_n = 0;
            draw_list();
            show();
            fresh = 0;
        }
        mode = 2;
        k = keys();
        moved = clicked = 0;
        was = line_at;
        if (k & JC_PAD_UP && line_at)
            line_at--;
        if (k & JC_PAD_DOWN && line_at < lines_n - 1)
            line_at++;
        if (k & JC_PAD_A) {           /* a folder up, from the first one to the menu */
            int n = 0, i;
            if (!path[1])
                return;
            for (i = 0; path[i]; i++)
                if (path[i] == '/')
                    n = i;
            path[n ? n : 1] = 0;
            fresh = 1;
        } else if (k & JC_PAD_OPTION) {
            read_again();
            path[1] = 0;
            fresh = 1;
        } else if (k & JC_PAD_C) {
            help(HELP_CARD);
            fresh = 2;
        } else if (k & JC_PAD_B && lines_n) {
            sfx(snd_tick, LEN_TICK, 0x10000u, 90);
            if (LINES[line_at].folder) {
                path_add(LINES[line_at].alt);
                fresh = 1;
            } else if ((from_list = cart_of(LINES + line_at)) >= 0)
                return;               /* main() puts it in */
        } else if (was != line_at) {
            sfx(snd_tick, LEN_TICK, 0x10000u, 90);
            fresh = 2;
        }
    }
}
