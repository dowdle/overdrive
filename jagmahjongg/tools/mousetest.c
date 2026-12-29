/* mouse.c against a model of the controller ports of MiSTer's Jaguar core (rtl/jaguar.v, jag_controller_mux.v,
 * ps2_mouse.v):  gcc -O1 -Wall -Wextra -DHOSTTEST -I. tools/mousetest.c mouse.c -o build/mousetest */
#include <stdio.h>
#include <stdlib.h>
#include "joyport.h"
#include "mouse.h"
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s (port %d)\n", __LINE__, #c, port); exit(1); } } while (0)

static uint32_t field;
static uint16_t reg = 0xFFFF;
static uint32_t pad[2];               /* bits as jc_pad(): four rows of four, then A B C option, pause */
static int xo, yo, bl, br, is_mouse[2];
uint32_t jc_fields_(void) { return field; }
void joy_select(uint16_t v) { reg = v; }

static int mux(int p)                 /* row_n[5:0], here 1 = pressed */
{
    int col = p ? (reg >> 7 & 1) | (reg >> 6 & 1) << 1 | (reg >> 5 & 1) << 2 | (reg >> 4 & 1) << 3 : reg & 15, r;
    for (r = 3; r >= 0; r--)          /* the highest selected column wins */
        if (!(col >> r & 1)) {
            uint32_t v = pad[p];
            if (is_mouse[p] && r == 0)   /* up down left right = X0 X1 Y1 Y0; a = left, pause = right button */
                return (xo & 1) << 5 | (xo >> 1) << 4 | (yo >> 1) << 3 | (yo & 1) << 2 | bl << 1 | br;
            v >>= 4 * r;
            return (v & 1) << 5 | (v >> 1 & 1) << 4 | (v >> 2 & 1) << 3 | (v >> 3 & 1) << 2 |
                   (pad[p] >> (16 + r) & 1) << 1 | (r ? 0 : pad[p] >> 20 & 1);
        }
    return 0;
}
uint16_t joy_lines(void)
{
    int p, v = 0, m;
    for (p = 0; p < 2; p++) { m = mux(p); v |= ((m >> 5 & 1) | (m >> 4 & 1) << 1 | (m >> 3 & 1) << 2 | (m >> 2 & 1) << 3) << (p ? 12 : 8); }
    return (uint16_t)v;
}
uint16_t joy_buttons(void) { return (uint16_t)((mux(0) & 3) | (mux(1) & 3) << 2); }

static void move(int dx, int dy)      /* PS/2 sense: x right, y up; the case tables of ps2_mouse.v */
{
    static const int plus[4] = { 2, 0, 3, 1 }, minus[4] = { 1, 3, 0, 2 };
    while (dx || dy) {
        if (dx) { xo = (dx > 0 ? plus : minus)[xo]; dx -= dx > 0 ? 1 : -1; mouse_poll(); }
        if (dy) { yo = (dy > 0 ? plus : minus)[yo]; dy -= dy > 0 ? 1 : -1; mouse_poll(); }
    }
}

int main(int argc, char **argv)       /* argument: port of the mouse */
{
    int port = argc > 1 ? atoi(argv[1]) : 1, dx, dy, i;
    for (i = 0; i < 21; i++) {        /* every key of a pad in port 2 arrives as itself */
        pad[1] = 1u << i;
        CHECK(pad2() == pad[1]);
    }
    pad[1] = 0;
    for (i = 0; i < 400; i++) {       /* a pad is no mouse, however wild */
        static const int d[9] = { 0, 1, 2, 4, 8, 5, 9, 6, 10 };
        pad[0] = d[rand() % 9]; pad[1] = d[rand() % 9];
        mouse_poll(); mouse_field(); field++;
        CHECK(mouse_port == -1 && !not_a_pad(0) && !not_a_pad(1));
    }
    pad[0] = pad[1] = 0; mouse_poll();
    is_mouse[port] = 1;
    move(12, 0);
    CHECK(mouse_port == port && not_a_pad(port) && !not_a_pad(!port));
    mouse_read(&dx, &dy);
    move(100, 0);  CHECK(mouse_read(&dx, &dy) == 0 && dx == 100 && dy == 0);
    move(-30, 0);  mouse_read(&dx, &dy); CHECK(dx == -30 && dy == 0);
    move(0, 50);   mouse_read(&dx, &dy); CHECK(dx == 0 && dy == -50);      /* up on the desk = up on the screen */
    move(7, -21);  mouse_read(&dx, &dy); CHECK(dx == 7 && dy == 21);
    bl = 1; mouse_poll(); bl = 0; mouse_poll(); CHECK(mouse_read(&dx, &dy) == 1 && mouse_read(&dx, &dy) == 0);
    br = 1; mouse_poll(); br = 0; mouse_poll(); CHECK(mouse_read(&dx, &dy) == 2);
    pad[!port] = 0x20000; if (!port) CHECK(pad2() == 0x20000);
    printf("mouse in port %d: found, all directions and buttons right; pad in port 2: all 21 keys right\n", port + 1);
    return 0;
}
