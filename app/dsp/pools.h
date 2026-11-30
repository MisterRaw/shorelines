/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Alan Raw */
/* Shorelines: the pools. Rock pools and wet stone: water dripping, a trickle running.
 *
 *   DRIPS    four drippers, each its own slow period (unequal, as the bell loops: they drift against each other
 *            and never line up), each holding a note of the scale and now and then changing it. A drip is the
 *            sound of a drop's bubble ringing: a sine that chirps upward as the bubble shrinks (Minnaert), dying
 *            in tens of milliseconds, deep in the plate and the echo. A dripper misses sometimes, sometimes
 *            doubles, and the periods wander as the water does.
 *   STREAM   a trickle: a soft band of moving water and tiny bubbles, many, untuned, quick and quiet.
 *
 * With Lead the drippers find the chord: when it changes, their notes move to its tones, so the drips carry the
 * melody. The drops share one set of voices. Included by amb.c, after wind.h. Float, no libm. */

#define NDROP 14
#define NDRIP 4

typedef struct {
    float ph, inc, rise, inc_max, amp, dec, gl, gr, rev, ech;
    int on;
    uint8_t note;               /* a dripper's drop: its MIDI note (channel 4), 0 for the rest */
} drop_t;

typedef struct {
    float period, left, note;   /* seconds; to the next drip; MIDI */
    float pan;
} dripper_t;

static drop_t drop[NDROP];
static dripper_t drip[NDRIP];
static const float DRIP_PERIOD[NDRIP] = {3.3f, 4.5f, 6.1f, 9.4f};
static const float DRIP_PAN[NDRIP] = {-0.6f, 0.25f, 0.65f, -0.2f};
static float stream_left;
static float st_lo, st_bp, st_mod, st_mod_t, st_on;   /* st_on: the trickle comes and goes with play */

static drop_t *drop_fire(float note, float level, float pan, float len, float chirp, float rev)
{
    int i, best = 0;
    float least = 9.0f;
    drop_t *d;
    for (i = 0; i < NDROP; i++) {               /* a free voice, or the quietest */
        if (!drop[i].on) {
            best = i;
            break;
        }
        if (drop[i].amp < least) {
            least = drop[i].amp;
            best = i;
        }
    }
    d = &drop[best];
    d->ph = 0.0f;
    d->inc = mtof(note) * (1.0f / EN_SR);
    d->inc_max = d->inc * chirp;                /* the bubble's chirp: up by this much, then held */
    d->rise = fm_expf(fm_logf(chirp) / (len * 0.7f * EN_SR));
    d->amp = level;
    d->dec = fm_expf(-6.9f / (len * EN_SR));
    d->gl = 0.5f - 0.45f * pan;
    d->gr = 0.5f + 0.45f * pan;
    d->rev = rev;
    d->ech = rev * 0.8f;
    if (d->on && d->note)
        midi(0x83, d->note, 0);                 /* a voice taken while sounding: its note ends */
    d->note = 0;
    d->on = 1;
    return d;
}

static int pool_note(int lo, int hi)            /* a scale note in lo..hi */
{
    int tries;
    for (tries = 0; tries < 24; tries++) {
        int m = lo + irand(hi - lo + 1), pc = ((m - par[P_ROOT]) % 12 + 12) % 12;
        if (pool >> pc & 1u)
            return m;
    }
    return lo;
}

static int drip_note(void)                      /* Lead: a note of the chord, mostly; else of the scale */
{
    if (frand() < lead && chord_nt > 0) {
        int pc = chord_pcs[irand(chord_nt)], m = 79 + ((pc - 79) % 12 + 12) % 12 + 12 * irand(2);
        return m > 96 ? m - 12 : m;
    }
    return pool_note(79, 96);
}

static int in_chord(int m)
{
    int k;
    for (k = 0; k < chord_nt; k++)
        if (((m - chord_pcs[k]) % 12 + 12) % 12 == 0)
            return 1;
    return 0;
}

static void pools_init(void)
{
    int i;
    for (i = 0; i < NDROP; i++)
        drop[i].on = 0;
    for (i = 0; i < NDRIP; i++) {
        drip[i].period = DRIP_PERIOD[i];
        drip[i].left = 0.5f + DRIP_PERIOD[i] * frand();
        drip[i].note = (float)pool_note(79, 96);
        drip[i].pan = DRIP_PAN[i];
    }
    stream_left = 0.0f;
    st_lo = st_bp = st_on = 0.0f;
    st_mod = st_mod_t = 0.5f;
}

static void pools_control(uint32_t n)           /* once a chunk: the drippers, the trickle */
{
    int i;
    const float dt = (float)n * (1.0f / EN_SR), on = pools_x;
    st_on += ((en_playing ? 1.0f : 0.0f) - st_on) * fm_minf(dt * 0.4f, 1.0f);   /* the trickle fades with stop (~3 s) */
    if (!en_playing && st_on < 1e-4f)
        st_on = 0.0f;
    if (!en_playing || en_frozen || on <= 0.01f)
        return;
    if (drips_vol > 0.0f)
        for (i = 0; i < NDRIP; i++) {
            dripper_t *d = &drip[i];
            d->left -= dt;
            if (d->left > 0.0f)
                continue;
            if (frand() > 0.2f) {               /* now and then it misses */
                float near = 0.4f + 0.6f * frand();
                drop_t *dp = drop_fire(d->note + (frand() - 0.5f) * 0.08f, drips_vol * on * 0.85f * near, d->pan,
                                       0.035f + 0.04f * frand(), 1.35f + 0.25f * frand(), 0.9f);
                dp->note = (uint8_t)d->note;    /* MIDI out: the drips on channel 4 */
                midi(0x93, dp->note, (uint32_t)(40.0f + 80.0f * near));
                en_drip_glow[i] = 0.4f + 0.6f * near;   /* for the screen */
            }
            d->left = d->period * (0.93f + 0.14f * frand());
            if (frand() < 0.08f)
                d->left *= 0.18f;               /* a double drip */
            /* the water moves: the period wanders, the note changes now and then (Evolve) */
            d->period = fm_clampf(d->period * (0.97f + 0.06f * frand()), DRIP_PERIOD[i] * 0.6f, DRIP_PERIOD[i] * 1.6f);
            if (frand() < 0.04f + 0.2f * evolve || (lead > 0.0f && !in_chord((int)d->note) && frand() < 0.5f * lead))
                d->note = (float)drip_note();   /* the water finds the chord (Lead) */
        }
    /* the trickle: tiny bubbles, quick and many, untuned */
    if (stream_vol > 0.0f) {
        stream_left -= dt;
        while (stream_left <= 0.0f) {
            drop_fire(84.0f + 14.0f * frand(), stream_vol * on * 0.3f * frand(), frand() * 0.8f - 0.4f,
                      0.012f + 0.018f * frand(), 1.2f + 0.4f * frand(), 0.25f);
            stream_left += (0.02f + 0.12f * frand()) / (0.4f + stream_vol);
        }
        if (frand() < dt * 0.5f)
            st_mod_t = 0.25f + 0.75f * frand();
        st_mod += (st_mod_t - st_mod) * fm_minf(dt * 0.4f, 1.0f);
    }
}

static void render_pools(uint32_t n)
{
    int i;
    uint32_t j;
    const float on = pools_x;
    for (i = 0; i < NDROP; i++) {               /* the drops */
        drop_t *d = &drop[i];
        float ph = d->ph, inc = d->inc, amp = d->amp;
        if (!d->on)
            continue;
        for (j = 0; j < n; j++) {
            float x = sine(ph) * amp;
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            if (inc < d->inc_max)
                inc *= d->rise;
            amp *= d->dec;
            mixl[j] += x * d->gl;
            mixr[j] += x * d->gr;
            rsend[j] += x * d->rev;
            esend[j] += x * d->ech;
        }
        d->ph = ph;
        d->inc = inc;
        d->amp = amp;
        d->on = amp > 0.0003f;
        if (!d->on && d->note) {
            midi(0x83, d->note, 0);
            d->note = 0;
        }
    }
    if (on <= 0.001f)
        return;
    if (stream_vol > 0.0f && st_on > 0.0f) {
        const float sg = stream_vol * on * 0.7f * st_mod * st_on;
        for (j = 0; j < n; j++) {
            float b = sea_noise(), hp;
            /* the trickle's band: moving water, ~500 Hz .. 1.2 kHz */
            st_lo += 0.12f * st_bp;
            hp = b - st_lo - 0.9f * st_bp;
            st_bp += 0.12f * hp;
            mixl[j] += st_bp * sg * 0.6f;
            mixr[j] += st_bp * sg * 0.5f;
            rsend[j] += st_bp * sg * 0.2f;
        }
    }
}
