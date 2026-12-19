/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SHRUTHI-4: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c, host/rfm1.c). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "shr.h"

#define APP_NAME "SHRUTHI-4"
#define APP_SPLASH_RGB RGB(250, 196, 40)
#define APP_TAGLINE "SHRUTHI XT, 4 VOICES"
#define APP_PALETTE 1u                   /* amber, the Shruthi's LCD */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */

/* the store: the settings, the panel calibration (the platform's) and two banks of 16 user patches */
enum { OBJ_SET, OBJ_PANEL, OBJ_BANK0, OBJ_BANK1, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xD8000u, 0xDA000u}

#define NUSER 32                         /* user slots U01..U32, before the 356 programs */
#define BANK_N 16

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
