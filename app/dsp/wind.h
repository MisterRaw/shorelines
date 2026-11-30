/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Alan Raw */
/* Shorelines: the wind. Air moving over the place, in gusts: never a tone, never on the beat.
 *
 * Noise, a side each (so it is wide), through a broad band-pass (a state-variable filter) whose centre and
 * level ride one slow gust: a target that moves every few seconds, sometimes a real gust (a quick rise, a
 * slow fall), followed smoothly. The harder it blows, the higher and brighter the band, and a little of a
 * narrow resonance comes through: the faint whistle of wind over grass and rocks. Under it all, the arc:
 * a fuller garden, a windier day. Wind sets how much.
 *
 * Included by amb.c, after sea.h (its noise). Float, no libm. */

static float gust, gust_tgt, gust_left;         /* 0..1, its target, seconds to the next */
static float wl_lo, wl_bp, wr_lo, wr_bp;        /* the broad band-pass, a side each */
static float ws_lo, ws_bp;                      /* the whistle: one narrow band, in the middle */
static float wf, wq, wsf, wamp, wsamp;          /* per 32 samples: coefficients and levels */
static float whistle_hz = 1400.0f;
static float wind_on;                           /* the wind comes and goes with play, over a few seconds */

static void wind_init(void)
{
    gust = gust_tgt = 0.3f;
    wind_on = 0.0f;
    gust_left = 2.0f;
    wl_lo = wl_bp = wr_lo = wr_bp = ws_lo = ws_bp = 0.0f;
    wamp = wsamp = 0.0f;
}

static void wind_control(uint32_t n)            /* once a chunk: the gusts */
{
    const float dt = (float)n * (1.0f / EN_SR);
    wind_on += ((en_playing ? 1.0f : 0.0f) - wind_on) * fm_minf(dt * 0.33f, 1.0f);
    if (!en_playing && wind_on < 1e-4f)
        wind_on = 0.0f;
    gust_left -= dt;
    if (gust_left <= 0.0f) {
        float base = 0.25f + 0.2f * arcm;
        if (frand() < 0.25f) {                  /* a real gust */
            gust_tgt = fm_clampf(base + 0.45f + 0.3f * frand(), 0.0f, 1.0f);
            gust_left = 1.5f + 2.0f * frand();
        } else {
            gust_tgt = fm_clampf(base + 0.3f * (frand() - 0.3f), 0.05f, 1.0f);
            gust_left = 3.0f + 5.0f * frand();
        }
        if (frand() < 0.2f)
            whistle_hz = 1100.0f + 900.0f * frand();
    }
    /* up quicker than down: a gust arrives, then dies away */
    gust += (gust_tgt - gust) * fm_minf(dt * (gust_tgt > gust ? 0.9f : 0.3f), 1.0f);
}

static void wind_shape(void)                    /* every 32 samples */
{
    float hz = 260.0f + 700.0f * gust * gust;
    wf = 2.0f * fm_sin_pi(fm_minf(hz / EN_SR, 0.2f) * FM_PI);
    wq = 1.2f;                                  /* broad */
    wsf = 2.0f * fm_sin_pi((whistle_hz * (0.9f + 0.2f * gust)) / EN_SR * FM_PI);
    /* level: filtered noise is quieter low, so lift the low end a little */
    wamp = wind_vol * wind_on * (0.15f + 0.85f * gust) * (1.6f - 0.6f * gust);
    wsamp = wind_vol * wind_on * fm_maxf(gust - 0.55f, 0.0f) * 0.25f;
}

static void render_wind(uint32_t n)
{
    uint32_t j;
    if (wind_vol <= 0.0f || wind_on <= 0.0f)
        return;
    for (j = 0; j < n; j++) {
        float a, b, hp;
        if ((j & 31u) == 0u)
            wind_shape();
        a = sea_noise();
        b = sea_noise();
        /* Chamberlin state-variable filters: low += f bp; bp += f (x - low - q bp) */
        wl_lo += wf * wl_bp;
        hp = a - wl_lo - wq * wl_bp;
        wl_bp += wf * hp;
        wr_lo += wf * wr_bp;
        hp = b - wr_lo - wq * wr_bp;
        wr_bp += wf * hp;
        ws_lo += wsf * ws_bp;
        hp = (a + b) * 0.5f - ws_lo - 0.06f * ws_bp;   /* narrow: the whistle */
        ws_bp += wsf * hp;
        mixl[j] += (wl_bp * wamp + ws_bp * wsamp * 0.05f) * 0.5f;
        mixr[j] += (wr_bp * wamp + ws_bp * wsamp * 0.05f) * 0.5f;
        rsend[j] += (wl_bp + wr_bp) * wamp * 0.05f;
    }
}
