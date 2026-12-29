/* tools/gdtest.c - gamedrive.c on a PC with a model of the GameDrive's registers: the packets as in the maker's description.
 * gcc -O2 -I. tools/gdtest.c -o build/gdtest && build/gdtest */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define GD_TEST
#include "../gamedrive.h"
static uint32_t gd_note[4];
static unsigned char room[8192], blob[4096];
#define ROOM room
static int there, version, size, have, in[8], nin, out_n, out_at, phase, polls, sent_blocks, calls;
static const unsigned char *out; static unsigned char ver[4], len[2], latch;
/* phase 0 idle, 1 packet begun, 2 command comes in, 3 answer ready */
static int mister, m_idx, m_active, m_phase, m_down, m_ptr, m_sync; static unsigned m_word;      /* rtl/gamedrive.v: a fixed row of answers, only a reset starts it again */
static void m_reset(void) { m_idx = m_active = m_phase = m_down = m_ptr = m_sync = 0; }
static unsigned get_status(void)
{
    polls++;
    if (mister) return m_sync ? 8 : 0;
    if (!there) return there < 0 ? 0xFFFF : 0;
    return (unsigned)(have ? 8 : 0);
}
static void put_status(int v)
{
    if (mister) { m_sync = v == 0x11; return; }
    if (!there) return;
    if (v == 0x11) { have = 1; if (phase == 1) { phase = 2; nin = 0; } return; }
    if (v == 0x10) {
        have = 0;
        if (phase == 0) phase = 1;
        else if (phase == 2) {
            int c = in[0] | in[1] << 8;
            if (nin != 4 || in[2] || in[3]) { printf("bad command, %d bytes\n", nin); exit(1); }
            if (c == 12) { ver[0] = version >> 8; ver[1] = version; ver[2] = 1; ver[3] = 7; out = ver; out_n = 4; }
            else if (c == 0x80) { len[0] = size >> 8; len[1] = size; out = len; out_n = 2; }
            else { printf("unknown command %x\n", c); exit(1); }
            out_at = 0; phase = 3;
        } else if (phase == 3 && out == len) { if (out_at != 2) { printf("length not read\n"); exit(1); } out = blob; out_at = 0; out_n = size; }
        else if (phase == 3 && out == blob) { sent_blocks++; if (out_at != out_n && out_at % 512) { printf("block of odd size %d\n", out_at); exit(1); } }
        return;
    }
    if (v == 0) { phase = have = 0; }
}
static void put_data(unsigned v)
{
    if (mister) { if (!m_down && !m_active) { m_word = m_idx == 2 ? 0x113 : m_idx == 6 ? (unsigned)size : 0; m_active = 1; m_phase = 0; } return; }
    if (!there) return;
    if (!have) { printf("byte without a ready sign\n"); exit(1); }
    if (phase == 2) in[nin++ & 7] = v & 255;
    else if (phase == 3) latch = out_at < out_n ? out[out_at++] : 0xEE;
}
static unsigned get_data(void) {
    if (mister) {
        if (m_down) return m_ptr < size ? blob[m_ptr++] : 0;
        if (!m_active) return 0;
        if (!m_phase) { m_phase = 1; return m_word >> 8; }
        m_active = m_phase = 0; if (m_idx++ == 6) { m_down = 1; m_ptr = 0; }
        return m_word & 255;
    }
    return there ? latch : 255; }
int gd_call(int f, const void *a, unsigned d0, unsigned d1) { (void)a; (void)d0; (void)d1; calls = f; return 0; }
#include "../gamedrive.c"
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(void)
{
    static const int sizes[] = { 4096, 4078, 512, 513, 1, 1024 };
    int i;
    CHECK(!gd_install() && !gd_version() && polls < 200000);
    for (i = 0; i < 4096; i++) blob[i] = (unsigned char)(i * 7 + i / 256);
    blob[0] = 1; blob[1] = 0; blob[2] = 0; blob[3] = 26;
    there = 1; version = 0x0110; CHECK(!gd_install() && gd_version() == 0x01100107u && calls == 0);
    version = 0x0113;
    for (i = 0; i < 6; i++) {
        size = sizes[i]; memset(room, 0, sizeof room); room[size] = 0x55; sent_blocks = calls = 0;
        if (size > 1) { CHECK(gd_install()); CHECK(!memcmp(room, blob, size) && room[size] == 0x55 && sent_blocks == (size + 511) / 512 && calls == 1); }
        CHECK(phase == 0);
    }
    size = 5000; CHECK(!gd_install());
    mister = 1; size = 4078; m_reset(); memset(room, 0, sizeof room); calls = 0;
    CHECK(gd_install() && !memcmp(room, blob, size) && calls == 1 && gd_version() >> 16 == 0x113);
    for (i = 0; i < 5; i++) { gd_keep(); CHECK(gd_install() && m_ptr == size && !memcmp(room, blob, size)); }      /* from program to program */
    calls = 0; CHECK(!gd_install() && calls == 0);    /* forgot gd_keep: no card, but nothing is run either */
    gd_keep(); CHECK(!gd_install()); m_reset(); CHECK(gd_install());       /* a reset of the console */
    mister = there = 0; CHECK(!gd_install() && !gd_version());             /* old memory, no GameDrive any more */
    puts("GameDrive handshake: all right, also with MiSTer's"); return 0;
}
