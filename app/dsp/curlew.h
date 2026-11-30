/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Alan Raw */
/* Shorelines: the shore. Curlews calling over the garden, out of time with it.
 *
 * Each bird is a syrinx after JIANT FM's WHSTL (Juan Jiant): a Hopf oscillator in polar form, its amplitude
 * born as the air-sac pressure crosses a threshold (r -> sqrt(p - p0): an onset without an envelope), the
 * pitch rising a little with it. A call is a short program of syllables, each a pitch path (an exponential
 * approach from below or above, the curlew's hook), a pressure arch and, for the bubbling song, a fast
 * warble in pitch and level.
 *
 *   COURLEE   the contact call, "cour-lee": an arched first syllable, a gap, a long rising second; once, now
 *             and then twice
 *   BUBBLE    the song: slow rising whistles, closer and closer, breaking into the bubbling trill that
 *             climbs, holds and falls away
 *   PIPE      a single falling "whaup", a bird lifting off
 * Calls are not on the grid: each bird waits its own while (seconds to a minute, shorter as the arc fills
 * and as Calls rises), and one calling may set the other answering from across the water. Each call lands
 * on a note of the scale near 2 kHz, so the shore and the garden agree; Wild bends them off it. Each bird is
 * somewhere: near (louder, brighter, drier) or far (quiet, dark, mostly plate).
 *
 * Included by amb.c (its sine, rnd, mtof, the mix buses and the arc). Float, no libm. */

#define NBIRD 2                                 /* two curlews */
#define CUR_SEGMAX 24
#define CUR_CTL 16                              /* the pitch and pressure every 16 samples */

typedef struct {
    float dur;          /* seconds */
    float f0, f1;       /* semitones from the call's note: start, end of the hook */
    float hook;         /* 0 a straight glide .. 1 most of the move at the start */
    float press;        /* the pressure's peak (0.15 the threshold) */
    float trill;        /* warble depth, semitones */
    float trate;        /* warble rate, Hz */
} cur_seg_t;

typedef struct {
    cur_seg_t seg[CUR_SEGMAX];
    int nseg, si;
    float t;            /* seconds into the segment */
    float ph, r, tph;   /* carrier phase (turns), Hopf amplitude, trill phase */
    float note;         /* the call's note (MIDI, fractional) */
    float gl, gr, gain, rev, lp, lpk;
    float wait;         /* seconds to the next call */
    float rt, inc;      /* per control step: the amplitude's target, the phase increment */
    int on, called;     /* called: a call has sounded and not yet been answered */
} curlew_t;

static curlew_t cur[NBIRD];
static float ans_left, ans_note;                /* the bells' answer to a call (Lead): when, from which note */
static int ans_n, ans_loop;   /* cur_vol, cur_wild: amb.c, before apply() */

static int cur_near(int centre)                 /* a scale note near centre (MIDI), from the root */
{
    int root = par[P_ROOT], best = centre, bd = 99, m;
    for (m = centre - 5; m <= centre + 5; m++) {
        int pc = ((m - root) % 12 + 12) % 12, d = m > centre ? m - centre : centre - m;
        if ((pool >> pc & 1u) && d < bd) {
            bd = d;
            best = m;
        }
    }
    return best;
}

static void cur_add(curlew_t *c, float dur, float f0, float f1, float hook, float press, float trill, float trate)
{
    cur_seg_t *s;
    if (c->nseg >= CUR_SEGMAX)
        return;
    s = &c->seg[c->nseg++];
    s->dur = dur;
    s->f0 = f0;
    s->f1 = f1;
    s->hook = hook;
    s->press = press;
    s->trill = trill;
    s->trate = trate;
}
static void cur_gap(curlew_t *c, float dur) { cur_add(c, dur, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f); }

static void cur_place(curlew_t *c, int side)    /* somewhere on the shore: side -1 left, 1 right, 0 anywhere */
{
    float pan = side ? (float)side * (0.35f + 0.5f * frand()) : frand() * 1.6f - 0.8f;
    float near = frand();                       /* 0 far .. 1 near */
    c->gl = 0.5f - 0.5f * pan;
    c->gr = 0.5f + 0.5f * pan;
    c->gain = 0.22f + 0.55f * near * near;
    c->rev = 1.1f - 0.6f * near;                /* far birds are mostly the plate */
    c->lpk = 0.18f + 0.6f * near;               /* one-pole: far is dark */
}

static void cur_call(curlew_t *c, int kind)
{
    int n, i;
    float w = cur_wild;
    c->nseg = 0;
    c->si = 0;
    c->t = 0.0f;
    c->note = (float)cur_near(95) + (frand() - 0.5f) * (0.1f + 3.0f * w);   /* near 2 kHz */
    switch (kind) {
    case 0:                                     /* COURLEE: once, now and then twice */
        n = 1 + (frand() < 0.35f);
        for (i = 0; i < n; i++) {
            float lean = 0.85f + 0.3f * frand();
            cur_add(c, 0.17f * lean, -5.0f, -2.0f, 0.7f, 0.62f, 0.0f, 0.0f);   /* "cour": up into it */
            cur_add(c, 0.09f, -2.0f, -3.5f, 0.3f, 0.5f, 0.0f, 0.0f);           /* and over the top */
            cur_gap(c, 0.05f + 0.03f * frand());
            cur_add(c, 0.42f * lean, -6.5f, 0.0f, 0.55f, 0.78f, 0.0f, 0.0f);   /* "lee": the long rise */
            if (i < n - 1)
                cur_gap(c, 0.35f + 0.45f * frand());
        }
        break;
    case 1: {                                   /* BUBBLE */
        float gap = 0.9f;
        n = 2 + irand(2);
        for (i = 0; i < n; i++) {               /* the slow whistles, closing in */
            float k = (float)i / (float)n;
            cur_add(c, 0.55f - 0.2f * k, -7.0f + 3.0f * k, -0.5f + 1.0f * k, 0.5f, 0.6f + 0.25f * k, 0.0f, 0.0f);
            cur_gap(c, gap);
            gap *= 0.62f;
        }
        cur_add(c, 0.5f, -1.0f, 1.5f, 0.4f, 0.85f, 0.6f, 14.0f);               /* the bubbling breaks */
        cur_add(c, 1.4f + 0.8f * frand(), 1.5f, 3.0f, 0.2f, 0.95f, 1.3f, 19.0f + 4.0f * frand());
        cur_add(c, 0.9f, 3.0f, 2.0f, 0.3f, 0.85f, 1.1f, 21.0f);
        cur_add(c, 0.7f, 2.0f, -4.0f, 0.6f, 0.6f, 0.7f, 17.0f);                /* and falls away */
        break;
    }
    default:                                    /* PIPE */
        cur_add(c, 0.32f, 1.0f, -4.5f, 0.75f, 0.68f, 0.0f, 0.0f);
        break;
    }
    c->on = 1;
    c->called = 1;
}

static int scale_below(int m)                  /* the scale's next note below m */
{
    int k;
    for (k = m - 1; k > m - 13; k--)
        if (pool >> (((k - par[P_ROOT]) % 12 + 12) % 12) & 1u)
            return k;
    return m - 2;
}

/* a call answered (Lead): two or three bell notes, from the curlew's pitch two octaves down, falling through
 * the scale, from the loop on the bird's side of the beach */
static void cur_answer_step(float dt)
{
    if (ans_n <= 0)
        return;
    ans_left -= dt;
    if (ans_left > 0.0f)
        return;
    {
        int m = (int)(ans_note + 0.5f);
        bell_voice(ans_loop, m, 0.38f + 0.2f * frand(), 0);
        ans_note = (float)scale_below(m);
        ans_left = 0.5f + 0.7f * frand();
        ans_n--;
    }
}

static float cur_wait(void)                     /* seconds to a bird's next call */
{
    float busy = cur_calls * (1.0f + 0.5f * arcm);  /* Calls and the arc */
    return (10.0f + 50.0f * frand()) / (0.3f + 1.2f * fm_maxf(busy, 0.0f));   /* Calls 30: 15 s .. 1.5 min */
}

static void cur_init(void)
{
    int i;
    ans_n = 0;
    for (i = 0; i < NBIRD; i++) {
        cur[i].on = cur[i].called = 0;
        cur[i].r = cur[i].lp = cur[i].ph = cur[i].tph = cur[i].rt = 0.0f;
        cur[i].inc = 0.01f;
        cur[i].wait = 3.0f + 9.0f * (float)i + 6.0f * frand();
        cur_place(&cur[i], i ? 1 : -1);
    }
}

static void cur_control(uint32_t n)             /* once a chunk: who calls next */
{
    int i;
    const float dt = (float)n * (1.0f / EN_SR);
    if (cur_vol * shore_x <= 0.0f || !en_playing || en_frozen)
        return;
    cur_answer_step(dt);
    for (i = 0; i < NBIRD; i++) {
        curlew_t *c = &cur[i];
        if (c->on)
            continue;
        if (c->called) {                        /* the call is over: the bells may answer it */
            c->called = 0;
            if (ans_n <= 0 && frand() < lead) {
                ans_n = 2 + irand(2);
                ans_note = (float)cur_near((int)(c->note + 0.5f) - 24);
                ans_left = 0.7f + 0.9f * frand();
                ans_loop = c->gr > c->gl ? 2 : 3;   /* the loops panned right and left */
            }
        }
        c->wait -= dt;
        if (c->wait > 0.0f)
            continue;
        if (frand() < 0.35f)
            cur_place(c, 0);                    /* moved along the shore */
        c->wait = cur_wait();
        {
            float r = frand(), song = 0.12f + 0.25f * fm_maxf(arcm, 0.0f);
            cur_call(c, r < song ? 1 : r < song + 0.18f ? 2 : 0);
            if (frand() < cur_answer) {         /* the other curlew answers, from across the water */
                curlew_t *o = &cur[i ^ 1];
                if (!o->on && o->wait > 4.0f)
                    o->wait = 1.2f + 2.5f * frand();
            }
        }
    }
}

static void bird_step(curlew_t *c)    /* every CUR_CTL samples: where the call is */
{
    const float dt = (float)CUR_CTL / EN_SR;
    float press = 0.0f, st = 0.0f, mu;
    if (c->on) {
        const cur_seg_t *s = &c->seg[c->si];
        float u = fm_minf(c->t / s->dur, 1.0f), h;
        h = u + s->hook * u * (1.0f - u);       /* the hook: fast, then settling */
        st = s->f0 + (s->f1 - s->f0) * h;
        press = s->press * sine(0.5f * u);      /* the arch (half a sine) */
        if (s->trill > 0.0f) {
            float wob = sine(c->tph);
            c->tph += s->trate * dt;
            if (c->tph >= 1.0f)
                c->tph -= 1.0f;
            st += s->trill * wob;
            press *= 0.8f + 0.2f * wob;
        }
        c->t += dt;
        if (c->t >= s->dur) {
            c->t = 0.0f;
            if (++c->si >= c->nseg)
                c->on = 0;
        }
    }
    mu = press - 0.15f;                         /* past the threshold, a tone is born */
    c->rt = mu > 0.0f ? fm_sqrtf(mu) : 0.0f;
    c->inc = mtof(c->note + st + 0.7f * c->r) * (1.0f / EN_SR);   /* the pitch rises with the amplitude */
}

static void render_curlews(uint32_t n)
{
    int i;
    for (i = 0; i < NBIRD; i++) {
        curlew_t *c = &cur[i];
        float ph = c->ph, r = c->r, lp = c->lp;
        const float g = cur_vol * shore_x * c->gain * 0.28f, k = c->lpk;
        uint32_t j;
        if (!c->on && r < 1e-4f) {
            c->r = 0.0f;
            continue;
        }
        for (j = 0; j < n; j++) {
            float x, rt;
            if ((j % CUR_CTL) == 0u) {
                c->r = r;
                bird_step(c);
            }
            rt = c->rt;
            r += (rt - r) * (rt > r ? 0.006f : 0.0025f);     /* r' = mu r - r^3, near its fixed point */
            x = sine(ph) + 0.1f * sine(ph * 2.0f) + 0.03f * sine(ph * 3.0f);
            ph += c->inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            x *= r * g;
            lp += (x - lp) * k;
            mixl[j] += lp * c->gl;
            mixr[j] += lp * c->gr;
            rsend[j] += lp * c->rev;
            esend[j] += lp * 0.25f;
        }
        c->ph = ph;
        c->r = r;
        c->lp = lp;
    }
}
