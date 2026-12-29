/* scene.c - the landscape behind the lessons (tools/mkscene.py): the same picture in ten lights, with the sun on its way */
#include <stdint.h>
#include "gfx.h"
#include "ground.h"
#include "mouse.h"
extern const uint8_t scene_pix[];
extern const uint32_t hours_pix[];

void make_scene(int hour)             /* 0 dawn to 9 night, into the picture of the background */
{
    static const int16_t sun_x[10] = { 62, 84, 112, 140, 166, 192, 214, 236, 92, 66 }, sun_y[10] = { 150, 124, 112, 106, 104, 108, 120, 150, 128, 112 };
    static const uint8_t wide[19] = { 18, 18, 18, 18, 18, 17, 17, 17, 16, 16, 15, 14, 13, 12, 11, 10, 8, 6, 0 };
    const uint32_t *pal = hours_pix + hour * 128;
    int y, x, i;
    for (y = 0; y < 240; y += 24) {
        jc_gpu_call(JC_GPU_colour, GROUND + (uint32_t)y * 640, (uint32_t)(scene_pix + y * 320), (uint32_t)pal, 24u * 80);
        mouse_poll();
    }
    for (y = -18; y <= 18; y++) {     /* a disc with a soft rim, behind the hills */
        const uint8_t *from = scene_pix + (sun_y[hour] + y) * 320 + sun_x[hour];
        volatile uint16_t *to = (volatile uint16_t *)(GROUND + (uint32_t)(sun_y[hour] + y) * 640) + sun_x[hour];
        i = wide[y < 0 ? -y : y];
        for (x = -i; x <= i; x++)
            if (from[x] < 48)
                to[x] = (uint16_t)pal[i - (x < 0 ? -x : x) < 2 || i < 9 ? 91 : 90];
        mouse_poll();
    }
    if (hour >= 8) {                  /* stars, all above the hills */
        uint32_t r = 77;
        for (i = 0; i < 70; i++) {
            r = r * 1103515245u + 12345u;
            x = (int)(r >> 16 & 0x7FFF) % 320;
            r = r * 1103515245u + 12345u;
            y = 24 + (int)(r >> 16 & 0x7FFF) % 120;
            if (scene_pix[y * 320 + x] < 48)
                ((volatile uint16_t *)(GROUND + (uint32_t)y * 640))[x] = i & 3 ? 0x6B1Bu : 0xB5ADu;
        }
    }
}
