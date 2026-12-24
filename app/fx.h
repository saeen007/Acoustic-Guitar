/* SPDX-License-Identifier: MPL-2.0 */
/* The effects after the guitar: EQ, chorus, echo, hall. One at 0 (the EQ: 50) costs nothing once its sound has gone. */
#pragma once
#include <stdint.h>
enum { FX_CHORUS, FX_ECHO, FX_HALL, FX_EQ, NFX };
void fx_reset(void);
/* GT_TICK frames in place; amt: NFX values 0..100; bpm sets the echo's time */
void fx_tick(float *l, float *r, const volatile uint8_t *amt, uint32_t bpm);
