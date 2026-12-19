/* SPDX-License-Identifier: MPL-2.0
 * Started from fm1-base's template, Copyright (C) 2026 Charles Vestal */
/* One saw wave, played from the keys.
 *
 * Two things run at once on the FM-1:
 *   app_render  the audio interrupt. Called every 5.8 ms, and it must finish in time or the sound breaks up.
 *   app_frame   the main loop. Reads the keys and draws the screen, about 60 times a second.
 * They talk through one variable, voice_note. */
#include "fastmath.h"

#define SAMPLE_RATE 44100.0f
#define FULL_SCALE 8300000.0f            /* the output is 24-bit: the most it can hold is 8388607 */
#define LOUDNESS 0.25f                   /* leaves room for more voices later */

/* ------------------------------------------------------------------ sound --- */
static volatile int32_t voice_note = -1; /* MIDI note now playing (60 = middle C), -1 = none */

static float phase;                      /* where we are in the wave's cycle, 0 .. 1 */
static float step;                       /* how far phase moves each sample: frequency / sample rate */
static float level;                      /* fades in and out, so a note does not click */
static float volume;                     /* follows the MASTER knob, smoothed */

static float note_hz(int32_t note)       /* A4 is note 69 = 440 Hz; 12 notes up doubles it */
{
    return 440.0f * fm_exp2f((float)(note - 69) / 12.0f);
}

/* THE OSCILLATOR. p goes 0 .. 1 over one cycle; return the wave there, -1 .. +1.
 * The screen draws this same function, so change it and you see the change as well as hear it. */
static float osc(float p)
{
    return 2.0f * p - 1.0f;              /* a saw: a straight ramp up, then a jump back down */
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    int32_t note = voice_note;
    float level_to = note >= 0 ? LOUDNESS : 0.0f;
    float volume_to = (float)master_q12 / 4096.0f;
    uint32_t i;

    if (note >= 0)                       /* after a release, keep the old pitch while it fades */
        step = note_hz(note) / SAMPLE_RATE;

    for (i = 0; i < n; i++) {
        int32_t out;
        level += (level_to - level) * 0.002f;       /* about 10 ms */
        volume += (volume_to - volume) * 0.004f;    /* about 5 ms */

        out = (int32_t)(osc(phase) * level * volume * FULL_SCALE);
        lr[2 * i] = out;                 /* left */
        lr[2 * i + 1] = out;             /* right */

        phase += step;
        if (phase >= 1.0f)
            phase -= 1.0f;
    }
}

void app_panic(void)
{
    voice_note = -1;
    level = 0.0f;
}

/* ------------------------------------------------------------------- keys --- */
#define FIRST_NOTE 53                    /* the leftmost key is F3 */

static uint32_t keys_before;             /* the keys held last time: bit k = key k */
static uint8_t redraw = 1;

static void input(void)
{
    uint32_t keys = plat_keys(), k;
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        int32_t note = FIRST_NOTE + (int32_t)k;
        if ((keys & bit) && !(keys_before & bit))           /* just pressed: the newest key wins */
            voice_note = note;
        else if (!(keys & bit) && (keys_before & bit) && voice_note == note)   /* just released */
            voice_note = -1;
    }
    if (keys != keys_before)
        redraw = 1;
    keys_before = keys;
    plat_leds(0, keys);                  /* light the keys that are held */
}

/* ----------------------------------------------------------------- screen --- */
/* Draw into an off-screen canvas (cv_begin, cv_text, cv_line), then cv_blit puts it on the 240 x 240 screen. */
static void note_text(int32_t note, char *t)         /* 60 -> "C4" */
{
    static const char NAME[] = "C C#D D#E F F#G G#A A#B ";
    *t++ = NAME[note % 12 * 2];
    if (NAME[note % 12 * 2 + 1] == '#')
        *t++ = '#';
    *t++ = (char)('0' + note / 12 - 1);
    *t = 0;
}

static void draw(void)
{
    int32_t note = voice_note, x, y, y_before = 0;
    uint16_t color = note >= 0 ? C_HI : C_DIM;
    char t[8] = "--";

    cv_begin(240, 40, C_BLACK);                      /* the top: the name, and the note */
    cv_text(10, 8, &FONT_B, APP_NAME, C_WHITE);
    if (note >= 0)
        note_text(note, t);
    cv_text(230 - text_w(&FONT_B, t), 8, &FONT_B, t, color);
    cv_blit(0, 0);

    cv_begin(240, 120, C_BLACK);                     /* the middle: two cycles of osc() */
    cv_line(10, 60, 229, 60, C_LINE);
    for (x = 0; x < 220; x++) {
        float p = (float)x / 110.0f;
        p -= (float)(int32_t)p;
        y = 60 - (int32_t)(osc(p) * 50.0f);
        if (x)
            cv_line(9 + x, y_before, 10 + x, y, color);
        y_before = y;
    }
    cv_blit(0, 60);
}

void app_init(void) {}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    redraw = 1;
}

void app_input_only(void) { input(); }

void app_frame(void)
{
    input();
    if (redraw) {
        redraw = 0;
        draw();
    }
}

void app_say(const char *a, const char *b)           /* the platform's messages: at the bottom of the screen */
{
    cv_begin(240, 30, C_BLACK);
    cv_text(cv_text(10, 4, &FONT_B, a ? a : "", C_WHITE) + 8, 4, &FONT_B, b ? b : "", C_HI);
    cv_blit(0, 200);
}

/* ------------------------------------------------------------------ tests --- */
#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (strcmp(what, "note"))
        return 0;
    *got = voice_note;
    return 1;
}
#endif
