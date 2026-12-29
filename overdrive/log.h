/* log.h - part of main.c, only in test versions (LOG in build.py): what the GameDrive answers, written to /OVRDRIVE.LOG on the card. After loading a game: what went wrong, and a test of the banks if the memory did not take it. */
#define LOG_SIZE 49152u
#define LOG_AT ((char *)0x1B0000u)
static uint32_t log_n;
int log_done;                         /* 1 written, below 0: what went wrong */
static void log_c(int c) { if (log_n < LOG_SIZE - 2) LOG_AT[log_n++] = (char)c; }
static void log_s(const char *s) { while (*s) log_c(*s++); }
static void log_h(uint32_t v, int digits) { while (digits--) log_c("0123456789ABCDEF"[v >> (digits * 4) & 15]); }
static void log_d(int v)
{
    char d[12];
    int n = 0;
    uint32_t u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0)
        log_c('-');
    do d[n++] = (char)('0' + u % 10); while (u /= 10);
    while (n)
        log_c(d[--n]);
}
static void log_v(const char *s, int v) { log_s(s); log_d(v); }
int gd_call(int function, const void *a0, uint32_t d0, uint32_t d1);
static void log_save(void)
{
    uint32_t n;
    int h, i;
    for (n = log_n; n < LOG_SIZE; n++)
        LOG_AT[n] = '\n';
    h = gd_open("/OVRDRIVE.LOG", GD_READ | GD_WRITE);
    if (h < 0)
        h = gd_open("/OVRDRIVE.LOG", GD_READ | GD_WRITE | GD_NEW);
    if (h < 0) {
        log_done = h;
        return;
    }
    i = gd_write(h, LOG_AT, LOG_SIZE);
    h = gd_close(h);
    log_done = i < 0 ? i : h < 0 ? h : 1;
}
static void log_bad(const struct bad *d)
{
    log_s("  at ");
    log_h(d->at, 6);
    log_v(" try ", d->how);
    log_v(" wrong longs ", (int)d->longs);
    if (d->longs) {
        log_s(" first ");
        log_h(d->first, 5);
        log_s(" want ");
        log_h(d->want, 8);
        log_s(" got ");
        log_h(d->got, 8);
        log_s(" again ");
        log_h(d->again, 8);
    }
    log_c('\n');
}
static void log_bank(int bank, int write)
{
    int k;
    log_v(write ? "bank " : "later: bank ", bank);
    log_v(" page ", gd_call(5, 0, (uint32_t)WIN << 16 | (uint32_t)bank, 0));
    log_c('\n');
    for (k = 1; k < 16; k += 7) {
        uint32_t *p = (uint32_t *)ROOM_, v = (uint32_t)(bank * 64 + k) * 0x01234567u, i;
        struct bad d;
        for (i = 0; i < 0x4000u; i++)
            p[i] = v += 0x9E3779B9u;
        d.at = (uint32_t)bank << 20 | (uint32_t)k << 16;
        d.how = 0;
        if (write)
            copy_longs((void *)(WIN_AT + ((uint32_t)k << 16)), p, 0x4000u);
        if (differ((const volatile uint32_t *)(WIN_AT + ((uint32_t)k << 16)), p, 0x4000u, &d))
            log_bad(&d);
        idle();
    }
}
static void log_rom(void)             /* are the banks of OverDrive itself as before? */
{
    int i;
    log_s("sums of the windows 0 to 5: ");
    for (i = 0; i < 6; i++) {
        log_h(sum_longs((const void *)(0x800000u + (uint32_t)i * 0x100000u), 0x40000u, 0), 8);
        log_c(' ');
    }
    log_c('\n');
}
static void log_load(const char *name)
{
    int i;
    log_n = 0;
    log_s("OverDrive " VERSION "\nGameDrive ");
    log_h(gd_version(), 8);
    log_s(" MEMCON ");
    log_h(*(volatile uint16_t *)0xF00000u, 4);
    log_c(' ');
    log_h(*(volatile uint16_t *)0xF00002u, 4);
    {                                 /* the picture: half lines in a field, is there a bit for the field? */
        uint32_t end = jc_fields() + 8, most = 0, all = 0, none = 0xFFFFu;
        while (jc_fields() < end) {
            uint32_t v = *(volatile uint16_t *)0xF00006u;
            all |= v;
            none &= v;
            if ((v & 0x7FFu) > most)
                most = v & 0x7FFu;
        }
        log_v("\nvideo: last half line ", (int)most);
        log_s(" bits ");
        log_h(all, 4);
        log_c(' ');
        log_h(none, 4);
        log_s(" joybuts ");
        log_h(*(volatile uint16_t *)0xF14002u, 4);
    }
    log_s("\ngame ");
    log_s(name);
    log_v("\nresult ", result);
    log_v(" fields ", (int)load_time);
    log_v(" list ", index_used);
    log_v(" failed copies ", bads);
    log_v(" slow copies ", slow_copies);
    log_v(" hotkey ", key_works);
    log_c('\n');
    for (i = 0; i < bads && i < BADS; i++)
        log_bad(bad + i);
    log_save();
    if (result != 3)
        return;
    log_rom();
    log_save();
    log_v("write on ", gd_call(4, 0, 1, 0));
    log_c('\n');
    for (i = 6; i < 16; i++) {        /* 12 to 15 are not used by OverDrive: free, or the GameDrive's own? */
        log_bank(i, 1);
        if (i > 10)
            log_save();
    }
    for (i = 6; i < 16; i++)
        log_bank(i, 0);
    log_v("write off ", gd_call(4, 0, 0, 0));
    gd_page(WIN, WIN);
    log_c('\n');
    log_rom();
    log_s("end\n");
    log_save();
}
