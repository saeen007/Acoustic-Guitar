/* SPDX-License-Identifier: MPL-2.0 */
/* A small kit to jam with, all of it modelled: kick, snare, side stick, hats, shaker. */
#pragma once
#include <stdint.h>
enum { DR_KICK, DR_SNARE, DR_STICK, DR_HAT, DR_OPEN, DR_SHAKER, NDR };
void dr_reset(void);
void dr_hit(int voice, int vel);         /* 1..127 */
void dr_tick(float *l, float *r, float gain);    /* GT_TICK frames, added; nothing sounding costs nothing */
