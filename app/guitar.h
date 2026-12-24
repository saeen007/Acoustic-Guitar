/* SPDX-License-Identifier: MPL-2.0 */
/* Acoustic Guitar's sound: six modelled strings on a modelled body. Nothing is sampled.
 * Everything here runs in the audio interrupt (or, on a computer, in the tests). */
#pragma once
#include <stdint.h>

#define GT_FS 44100.0f
#define GT_TICK 32u                      /* frames a tick: the engine's time step, 0.73 ms */
#define GT_STRINGS 6
enum { GT_JUMBO, GT_PARLOR, GT_NYLON, GT_NTYPES };

typedef struct {                         /* every value 0..100 */
    uint8_t type;                        /* GT_* */
    uint8_t pluck;                       /* where the string is plucked: 0 at the bridge, 100 at the neck */
    uint8_t tone;                        /* what plucks it: 0 soft thumb, 100 hard pick */
    uint8_t sustain;                     /* 0 palm-muted, 70 natural, 100 longer than real */
    uint8_t room;
} gt_params_t;
extern gt_params_t gt_p;                 /* written whole bytes at a time by the UI, read each tick */

extern const uint8_t GT_OPEN[GT_STRINGS];     /* MIDI notes of the open strings, low E first */

void gt_reset(void);
/* string s at MIDI pitch note, vel 1..127, after `wait` ticks; mute: a dead, percussive stroke */
void gt_pluck(int s, int note, int vel, uint32_t wait, int mute);
/* over: 1 for a note picked on its own: never quieter than the ringing it stops */
void gt_vol(int s, float gain, int over);           /* how loud the next plucks of string s are: 1 as modelled; the tone stays */
void gt_damp(int s, float t60);          /* let string s die in about t60 seconds */
void gt_bend(int s, float cents);
float gt_level(int s);                   /* how much string s moves now, about 0..1 */
void gt_tick(float *l, float *r);        /* GT_TICK frames, about -1..1 */
