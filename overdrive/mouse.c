/* mouse.c - see mouse.h
 * The mouse holds two square waves per axis on the lines of the D-pad: X on up/down, Y on left/right. Which of the two
 * leads gives the direction. Left button = A, right button = pause. A D-pad cannot press two opposite directions, so
 * a port that goes through "one, both, the other" twice holds a mouse.
 *
 * Port 2 is wired the other way round: its rows 0 to 3 are selected by bits 7 to 4 of JOYSTICK, those of port 1 by bits
 * 0 to 3 (Tempest 2000 writes $81FE.. and $817F.., MiSTer's core has joy2_col_reversed). The pad code of jaguar-tools
 * 20261224-0930 selects both with $81EE, $81DD ..., so jc_pad(1) has the rows upside down: a mouse there looks like
 * the keys 3 6 9 #. That is why port 2 is read here.
 */
#include "joyport.h"
#include "mouse.h"

#define NEEDED 2
#define ROW0 0x817E                   /* row 0 of both ports; bit 8 keeps the sound on */

int mouse_port = -1;
static uint8_t last[2], from[2][2], passes[2], quiet[2];
static int mx, my;
static uint16_t buttons, latched;

/* index old << 2 | new; 0 -> 2 -> 3 -> 1 -> 0 counts up */
static const int8_t quad[16] = { 0, -1, 1, 0,  1, 0, 0, -1,  -1, 0, 0, 1,  0, 1, -1, 0 };

static void look(int p, int axis, int was, int now)    /* does this pair of lines behave like a mouse? */
{
    if (now == 3 && was != 3)
        from[p][axis] = (uint8_t)was;
    else if (was == 3 && now != 3 && now && from[p][axis] && now != from[p][axis] && passes[p] < NEEDED &&
             ++passes[p] == NEEDED)
        mouse_port = p;
}

void mouse_poll(void)
{
    uint32_t field = jc_fields();
    uint16_t joy, but;
    int p;
    joy_select(ROW0);
    joy = joy_lines();
    but = joy_buttons();
    if (jc_fields() != field)         /* the field interrupt has read the pads in between: other row selected */
        return;
    for (p = 0; p < 2; p++) {
        int now = joy >> (p ? 12 : 8) & 15, old = last[p];
        if (now == old)
            continue;
        last[p] = (uint8_t)now;
        quiet[p] = 0;
        if (mouse_port < 0) {
            look(p, 0, old & 3, now & 3);
            look(p, 1, old >> 2, now >> 2);
        }
        if (p == mouse_port) {
            mx += quad[(old & 3) << 2 | (now & 3)];
            my += quad[(old >> 2 & 1) << 2 | (old >> 3 & 1) << 3 | (now >> 2 & 1) | (now >> 3 & 1) << 1];
        }
    }
    if (mouse_port >= 0) {
        but = (uint16_t)(but >> (mouse_port * 2));
        buttons = (uint16_t)((but >> 1 & 1) | (but & 1) << 1);
        latched |= buttons;           /* a short click during a redraw is not lost */
    }
}

int mouse_read(int *dx, int *dy)
{
    int b = latched | buttons;
    *dx = mx;
    *dy = my;
    mx = my = 0;
    latched = 0;
    return b;
}

int not_a_pad(int p)
{
    return p == mouse_port || passes[p] || (last[p] & 3) == 3 || (last[p] & 12) == 12;
}

void mouse_field(void)                /* one odd movement of a pad is forgotten after a second */
{
    int p;
    for (p = 0; p < 2; p++)
        if (mouse_port < 0 && passes[p] && ++quiet[p] > 60)
            passes[p] = quiet[p] = 0;
}

uint32_t pad2(void)
{
    static const uint16_t sel[4] = { 0x817F, 0x81BF, 0x81DF, 0x81EF };
    uint32_t v = 0;
    int r;
    for (r = 0; r < 4; r++) {
        uint16_t joy, but;
        joy_select(sel[r]);
        joy = joy_lines();
        but = joy_buttons();
        v |= (uint32_t)(joy >> 12) << (4 * r);
        if (but & 8)
            v |= 0x10000u << r;       /* A B C option */
        if (!r && but & 4)
            v |= JC_PAD_PAUSE;
    }
    joy_select(ROW0);
    return v;
}
