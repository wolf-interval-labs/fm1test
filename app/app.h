/* SPDX-License-Identifier: MPL-2.0
 * Started from fm1-base's template, Copyright (C) 2026 Charles Vestal */
/* The app's settings, and the functions fm1-base calls in app.c. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "SAW"
#define APP_SPLASH_RGB RGB(242, 120, 72)
#define APP_BLOCK 256u                   /* frames per audio block: 256 / 44100 = 5.8 ms */

/* What is kept in flash, and where. OBJ_PANEL is the platform's own (the panel's calibration). */
enum { OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u}

void app_init(void);                     /* once, at power-on */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* the sound: fill n stereo frames */
void app_panic(void);                    /* silence, now */
void app_ui_init(void);                  /* once, after the splash screen */
void app_frame(void);                    /* keys and screen, about 60 times a second */
void app_input_only(void);               /* keys only, between frames */
void app_say(const char *a, const char *b);   /* a short message from the platform */

#define APP_HOST_EXPECT                  /* lets tests/saw.txt check "expect note 60" */
int app_expect(const char *what, int *got);
