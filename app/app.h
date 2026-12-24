/* SPDX-License-Identifier: MPL-2.0 */
/* Acoustic Guitar's half of the contract with fm1-base (device/unity.c, host/plat_host.c) */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "ACOUSTIC GUITAR"
#define APP_SPLASH_RGB RGB(214, 140, 66)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms */
#define APP_SPLASH                       /* the camp fire (scene.h) from the first moment */
#define APP_TOUCH                        /* velocity and pressure from the keys */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_LISTS, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

void app_splash(void);
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
