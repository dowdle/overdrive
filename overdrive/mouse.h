/* mouse.h - Atari ST mouse (or adapter, or MiSTer's "Port n: Mouse") in either controller port, and the pad in port 2 */
#ifndef MOUSE_H
#define MOUSE_H
#include <stdint.h>
extern int mouse_port;                /* 0, 1, or -1 while no mouse has been seen */
void mouse_poll(void);                /* call as often as possible: MiSTer sends up to 406 steps per second */
int  mouse_read(int *dx, int *dy);    /* steps since the last call; returns buttons: 1 left, 2 right */
int  not_a_pad(int port);             /* 1: a mouse, or something that begins to look like one */
void mouse_field(void);               /* once per field */
uint32_t pad2(void);                  /* the pad in port 2, bits as jc_pad(0) */
#endif
