/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Alan Raw */
/* Shorelines: the sea. Waves on the shore under the garden, at the water's own pace, not the tempo's.
 *
 * Each wave is noise through a two-pole low-pass whose cutoff and level follow one shape:
 *   RISE    the swell building, dark and low (five to nine seconds: the low end first, no hiss yet)
 *   BREAK   it tips and crashes: the level and the brightness peak together
 *   WASH    the long retreat: darker and quieter, with the fizz of foam draining through shingle (sparse,
 *           high crackle that thins out as the wave goes)
 * Three waves at once at most, each starting a while after the last (fifteen to twenty-five seconds, sooner
 * and bigger as the arc fills), each somewhere along the beach (its pan) and each its own size. Under them a
 * quiet bed of distant surf, wider (its own noise each side). Surf sets the waves' size and roughness.
 *
 * With Lead, the sea leads the music: sea_break().
 *
 * Included by amb.c, after curlew.h. Float, no libm. */

#define NWAVE 3

typedef struct {
    float t, rise, brk, wash;   /* seconds: where it is, and its three parts */
    float size, pan;
    float l1, l2, r1, r2;       /* the filters: two one-poles a side */
    float k, amp, fizz;         /* the cutoff's coefficient, the level, the foam (per 32 samples) */
    float hl, hr;               /* the foam's high-pass memory */
    int on, broke;              /* broke: it has broken (the music heard it) */
} wave_t;

static wave_t wave[NWAVE];
static float sea_next;          /* seconds to the next wave; sea_vol, sea_surf: amb.c, before apply() */
static float bed_l, bed_r, bed_l2, bed_r2, bed_amp;   /* bed_amp: the bed comes and goes with play */
static uint32_t sea_rng = 0x51A5EAu;

static inline float sea_noise(void)            /* white, -1..1 (xorshift) */
{
    sea_rng ^= sea_rng << 13;
    sea_rng ^= sea_rng >> 17;
    sea_rng ^= sea_rng << 5;
    return (float)(int32_t)sea_rng * (1.0f / 2147483648.0f);
}

static float sea_k(float hz) { return fm_minf(hz * (FM_TWO_PI / EN_SR), 0.95f); }   /* one-pole coefficient */

static void sea_init(void)
{
    int i;
    for (i = 0; i < NWAVE; i++)
        wave[i].on = 0;
    sea_next = 1.5f;
    bed_l = bed_r = bed_l2 = bed_r2 = bed_amp = 0.0f;
}

static void wave_start(void)
{
    int i;
    wave_t *w = 0;
    for (i = 0; i < NWAVE; i++)
        if (!wave[i].on) {
            w = &wave[i];
            break;
        }
    if (!w)
        return;
    {
        float big = fm_clampf(0.35f + 0.65f * sea_surf + 0.25f * arcm + 0.3f * (frand() - 0.5f), 0.15f, 1.2f);
        w->size = big;
        w->rise = 5.5f + 3.5f * frand();        /* a long, low build before it breaks */
        w->brk = 0.5f + 0.5f * big;
        w->wash = 4.0f + 4.0f * big + 2.0f * frand();
        w->pan = frand() * 1.2f - 0.6f;
        w->t = 0.0f;
        w->amp = w->fizz = 0.0f;
        w->k = sea_k(300.0f);
        w->on = 1;
        w->broke = 0;
    }
}

static void sea_control(uint32_t n)            /* once a chunk: the next wave */
{
    if (sea_vol <= 0.0f || shore_x < 0.5f || !en_playing || en_frozen)
        return;
    sea_next -= (float)n * (1.0f / EN_SR);
    if (sea_next <= 0.0f) {
        wave_start();
        sea_next = (15.0f + 10.0f * frand()) * (1.0f - 0.15f * arcm);   /* 15 .. 25 s between waves */
    }
}

/* the sea leads (Lead): a wave breaking swells the pad, and a big one, once the chord has been a while, brings
 * the next chord in (on the next bar, as EDIT does) */
static void sea_break(float size)
{
    if (lead <= 0.0f || !en_playing || en_frozen)
        return;
    surge = fm_maxf(surge, fm_minf(size, 1.0f) * lead);
    if (size > 0.55f && en_drift > 0.45f && !change_pending && frand() < lead)
        change_pending = 1;
}

static void wave_shape(wave_t *w)               /* every 32 samples: its level, brightness and foam now */
{
    /* the level here is the heard level: the filter's loudness is taken out below (low-passed noise is
     * quieter the lower its cutoff, ~0.3 sqrt(k)), so the swell is a swell and the break its climax,
     * not a hiss arriving from nothing */
    float lv, hz, fz = 0.0f, s = w->size;
    if (w->t < w->rise) {                       /* the swell: a low whoosh, growing all the way */
        float u = w->t / w->rise;
        lv = 0.12f + 0.63f * u * fm_sqrtf(u);
        hz = 160.0f + 640.0f * u * u;
    } else if (w->t < w->rise + w->brk) {       /* the break, on top of it */
        float u = (w->t - w->rise) / w->brk;
        if (!w->broke) {
            w->broke = 1;
            sea_break(s);
        }
        lv = 0.75f + 0.25f * sine(0.25f * u);
        hz = 800.0f + (700.0f + 900.0f * s) * u;
        fz = u * 0.5f;
    } else {                                    /* the wash, running back and darkening */
        float u = (w->t - w->rise - w->brk) / w->wash;
        float d = (1.0f - u) * (1.0f - u);
        lv = d;
        hz = 450.0f + (1050.0f + 900.0f * s) * d * d;
        fz = (1.0f - u) * d * (0.4f + 0.3f * sea_surf);
        if (u >= 1.0f) {
            w->on = 0;
            lv = fz = 0.0f;
        }
    }
    w->k = sea_k(hz);
    w->amp = lv * s * 3.3f * fm_rsqrtf(w->k);   /* the filter's loudness out: lv is what is heard */
    w->fizz = fz * s;
}

static float wave_lv_now(const wave_t *w)      /* the heard level, 0..~1.2 (for the screen) */
{
    return w->amp * fm_sqrtf(w->k) * (1.0f / 3.3f);
}

static void render_sea(uint32_t n)
{
    int i;
    uint32_t j;
    const float g = sea_vol * shore_x * 0.24f, bk = sea_k(220.0f), tgt = en_playing ? 1.0f : 0.0f;
    float bg;
    bed_amp += (tgt - bed_amp) * fm_minf((float)n * (1.0f / (3.0f * EN_SR)), 1.0f);   /* in and out over ~3 s */
    if (bed_amp < 1e-4f && !en_playing)
        bed_amp = 0.0f;
    bg = sea_vol * shore_x * 0.42f * (1.0f + 0.3f * arcm) * bed_amp;
    if (bg <= 0.0f && !wave[0].on && !wave[1].on && !wave[2].on)
        return;
    for (j = 0; j < n; j++) {                   /* the bed: distant surf, one noise a side */
        float a = sea_noise(), b = sea_noise();
        bed_l += (a - bed_l) * bk;
        bed_l2 += (bed_l - bed_l2) * bk;
        bed_r += (b - bed_r) * bk;
        bed_r2 += (bed_r - bed_r2) * bk;
        mixl[j] += bed_l2 * bg * 2.5f;
        mixr[j] += bed_r2 * bg * 2.5f;
    }
    for (i = 0; i < NWAVE; i++) {
        wave_t *w = &wave[i];
        float l1 = w->l1, l2 = w->l2, r1 = w->r1, r2 = w->r2, hl = w->hl, hr = w->hr;
        const float gl = g * (0.55f - 0.45f * w->pan), gr = g * (0.55f + 0.45f * w->pan);
        if (!w->on && fm_fabsf(l2) + fm_fabsf(r2) < 1e-5f)
            continue;
        for (j = 0; j < n; j++) {
            float a, b, x, y;
            if ((j & 31u) == 0u) {
                if (w->on)
                    wave_shape(w);
                else
                    w->amp = w->fizz = 0.0f;
                w->t += 32.0f / EN_SR;
            }
            a = sea_noise();
            b = sea_noise();
            l1 += (a - l1) * w->k;
            l2 += (l1 - l2) * w->k;
            r1 += (b - r1) * w->k;
            r2 += (r1 - r2) * w->k;
            x = l2 * w->amp;
            y = r2 * w->amp;
            if (w->fizz > 0.0f) {               /* the foam: a soft fizz, mid not top, in crackles */
                float c = sea_noise(), d = sea_noise(), f;
                f = (fm_fabsf(c) > 0.96f - 0.06f * w->fizz) ? w->fizz * 0.9f : w->fizz * 0.12f;
                hl += (a - hl) * 0.25f;         /* ~2 kHz down, less the lows below the swell's */
                hr += (d - hr) * 0.25f;
                x += (hl - l1) * f;
                y += (hr - r1) * f;
            }
            mixl[j] += x * gl;
            mixr[j] += y * gr;
            rsend[j] += (x + y) * 0.18f * g;
        }
        w->l1 = l1;
        w->l2 = l2;
        w->r1 = r1;
        w->r2 = r2;
        w->hl = hl;
        w->hr = hr;
    }
}
