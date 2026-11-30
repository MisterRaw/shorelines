/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 on fm1-base: the app's unity build (compiled into fm1-base's, after the platform) and the glue between
 * fm1-base's contract (app.h) and AMB-1's parts: the project (project.c), the UI (ui.c) and the engine (dsp/amb.c,
 * its own -O2 unit). */
#include "project.c"
#include "ui.c"

/* the engine's MIDI out (clock, notes when MIDI out is on): to USB */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24); }

/* ---- the contract */
void app_init(void)
{
    en_init();
    project_load();                      /* defaults when nothing (or another format) is saved */
    project_apply();
}
/* the render; Shorelines: with a computer recording the 10-channel USB input, the stems go out on channels 3..10 */
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
#if PLAT_USB_CH >= EN_NSTEM
    uint32_t off = 0, run, f, c;
    int16_t *p;
    en_stems_on = plat_usb_audio_rec();
    en_render(lr, n, gain_q12);
    if (!en_stems_on)
        return;
    if (n > EN_STEM_MAX)
        n = EN_STEM_MAX;
    while (off < n && (p = plat_usb_ch(off, &run)) != 0 && run) {
        for (f = 0; f < run && off + f < n; f++)
            for (c = 0; c < EN_NSTEM; c++)
                p[f * PLAT_USB_CH_STRIDE + c] = en_stem[off + f][c];
        off += f;
    }
#else
    en_render(lr, n, gain_q12);
#endif
}
void app_panic(void)
{
    en_play(0);
    en_panic();
}
void app_ui_init(void) { ui_init(); }
void app_frame(void) { ui_frame(); }
void app_input_only(void) { ui_input_only(); }
void app_say(const char *a, const char *b) { ui_say(a, b); }

#ifdef PLAT_HOST
#include "host.c"                        /* the host simulator's part: checks and commands */
#endif
