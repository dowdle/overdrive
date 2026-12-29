/* joyport.h - the controller ports; tools/mousetest.c puts a model of MiSTer's ports here */
#ifndef JOYPORT_H
#define JOYPORT_H
#include <stdint.h>
#ifdef HOSTTEST
uint32_t jc_fields_(void);
void joy_select(uint16_t v);
uint16_t joy_lines(void), joy_buttons(void);
#define jc_fields() jc_fields_()
#define JC_PAD_PAUSE 0x100000u
#else
#include <jaguar.h>
#include "gfx.h"
#define joy_select(v) (JOYSTICK = (v))
#define joy_lines() ((uint16_t)~JOYSTICK)
#define joy_buttons() ((uint16_t)~JOYBUTS)
#endif
#endif
