/* files.h - part of main.c: folders and files of the card by names that can always be opened again.
 * A folder is opened with a / at the end: without it a real GameDrive (firmware 1.15) lists the folder itself, one entry, not what is in it. MiSTer's core takes both.
 * An entry needs about 8 fields there, so what was found is kept in a file (index_... in cards.h).
 * Should a short name be empty (exFAT has none): the entry gets its long one if that has room there, else "?00012.X", the 12th entry of its folder; full_path() looks up the long name then. */
#define ENTRIES 5000
static int dir_count;                 /* entries read since dir_open() */
int no_short;                         /* only for the emulator: 1 no short name if the long one is 8.3, 2 never one */
static struct gd_entry seek_entry;
static char full_name[400];
static int open_folder(char *s)       /* has room for the / */
{
    int n = 0, h;
    while (s[n])
        n++;
    if (n < 2)
        return gd_dir("/");
    s[n] = '/';
    s[n + 1] = 0;
    h = gd_dir(s);
    s[n] = 0;
    return h;
}
static const char *full_path(const char *s)            /* with the long names instead of "?..." */
{
    int n = 0, i, k;
    while (*s && n < 380) {
        if (*s != '?') {
            full_name[n++] = *s++;
            continue;
        }
        for (i = 0, s++; *s >= '0' && *s <= '9'; s++)
            i = i * 10 + *s - '0';
        while (*s && *s != '/')
            s++;
        full_name[n > 1 ? n - 1 : n] = 0;              /* the folder without the last / */
        k = open_folder(full_name);
        if (k < 0)
            return 0;
        seek_entry.name[0] = 0;
        while (i-- > 0)
            if (gd_next(k, &seek_entry) < 0)
                break;
        gd_dir_close(k);
        if (i >= 0 || !seek_entry.name[0])
            return 0;
        if (n > 1)
            full_name[n - 1] = '/';
        for (i = 0; seek_entry.name[i] && n < 380; i++)
            full_name[n++] = seek_entry.name[i];
    }
    full_name[n] = 0;
    return full_name;
}
static int file_open(const char *s, int how) { s = full_path(s); return s ? gd_open(s, how) : -1; }
static int dir_open(const char *s)
{
    s = full_path(s);
    dir_count = 0;
    return s ? open_folder(full_name) : -1;
}
static int dir_next(int h, struct gd_entry *e)         /* 0: no more */
{
    int i, k;
    e->name[0] = e->short_name[0] = 0;
    if (dir_count >= ENTRIES || gd_next(h, e) < 0)
        return 0;
    if (no_short) {
        for (i = 0; e->short_name[i] && e->short_name[i] == e->name[i]; i++) { }
        if (no_short == 2 || e->short_name[i] == e->name[i]) {
            if (!e->name[0])
                copy_name(e->name, e->short_name, 13);
            e->short_name[0] = 0;
        }
    }
    if (!e->name[0] && !e->short_name[0])
        return 0;
    dir_count++;
    if (e->short_name[0])
        return 1;
    for (i = 0; e->name[i]; i++) { }
    if (i < 13)
        copy_name(e->short_name, e->name, 13);
    else {
        e->short_name[0] = '?';
        for (i = 5, k = dir_count; i; i--, k /= 10)
            e->short_name[i] = (char)('0' + k % 10);
        copy_name(e->short_name + 6, ".X", 3);
    }
    return 1;
}
