/* SPDX-License-Identifier: GPL-3.0-only */
/* Twelve cards: the organ engine. Integers only, no hardware: the firmware (dinghy.c) and the tests share it.
 *
 * Twelve note cards run all the time, each a master oscillator with octave dividers below it: 84 tones. A key starts nothing, it
 * closes seven contacts (16', 8', 4' and the four ranks of IV) on tones that are already running, each a few ms apart.
 * After the tones: preamp, amp (off / amp / blown), tremolo, output stage, rotary speaker. Everything works in steps of 32 samples. */
#include "cards_tab.h"
#include "cards_song.h"

#define NT 84u                                  /* tones: card + 12 x octave, from C1 */
#define NK 61u                                  /* keys C2..C7 */
#define NOTE0 36u
#define NBAR 6u
#define SB 32u
#define NREG 16u

static volatile struct {                        /* written by the main loop (and by the song), read by the audio */
    uint8_t bar[NBAR];                          /* 16' 8' 4' IV ~ M, 0..8 */
    uint8_t vib, vr, vd;                        /* vibrato on, rate in 0.1 Hz, depth in cents */
    uint8_t tr, td;                             /* tremolo rate in 0.1 Hz, depth in % */
    uint8_t amp, rot;                           /* 0 off 1 amp 2 blown; 0 off 1 slow 2 fast */
    uint8_t vol, reg;                           /* CC 7 / 11; the registration last chosen, 255 = changed by hand */
    int16_t bend;                               /* cents */
} P = {{8, 8, 4, 8, 5, 8}, 1, 68, 22, 55, 0, 2, 0, 127, 3, 0};

static const uint8_t REGS[NREG][NBAR] = {
    {8, 8, 8, 8, 8, 8}, {8, 8, 8, 8, 0, 8}, {8, 8, 8, 8, 8, 0}, {8, 8, 4, 8, 5, 8}, {8, 8, 0, 0, 4, 8}, {8, 0, 8, 0, 6, 8},
    {0, 8, 0, 0, 8, 5}, {0, 0, 0, 8, 4, 8}, {8, 0, 0, 8, 8, 8}, {0, 8, 0, 8, 4, 8}, {8, 8, 4, 0, 8, 0}, {6, 8, 6, 5, 8, 6},
    {0, 8, 8, 6, 3, 8}, {8, 4, 0, 0, 8, 3}, {8, 6, 8, 8, 8, 2}, {4, 8, 0, 4, 2, 8}};
static const char *const REGN[NREG] = {"FULL", "REED", "FLUTE", "GARAGE", "16+8", "HOLLOW", "8 FOOT", "WHISTLE",
                                       "16+IV", "8+IV", "SOFT", "COMBO", "STAB", "BASS", "CHAPEL", "WHEEZE"};
static void reg_set(uint32_t r)
{
    uint32_t i;
    if (r >= NREG) return;
    for (i = 0; i < NBAR; i++) P.bar[i] = REGS[r][i];
    P.reg = (uint8_t)r;
}

/* keys down, bit k = C2 + k: the panel, MIDI, held (HOLD or a sustain pedal), the song */
static volatile uint32_t kp[2], km[2], kh[2];
static uint32_t ks[2];

/* ---- the waves: ~ and M mixed for the drawbars now. The main loop fills the spare copy and swaps. */
static int16_t mixw[2][7u * 1025u] ORGAN_POOL;
static volatile uint32_t mix_now;
static uint32_t mix_fl = 99, mix_rd = 99;
static void mix_update(void)                    /* main loop */
{
    uint32_t i, a = P.bar[4], b = P.bar[5], spare = mix_now ^ 1u;
    int32_t f, r;
    if (a == mix_fl && b == mix_rd) return;
    mix_fl = a; mix_rd = b;
    f = BAR_Q12[a > 8u ? 8u : a]; r = BAR_Q12[b > 8u ? 8u : b];
    for (i = 0; i < 7u * 1025u; i++) mixw[spare][i] = (int16_t)((W_FLUTE[i] * f + W_REED[i] * r) >> 12);
    mix_now = spare;
}

static uint32_t rnd_s = 2463534242u;
static uint32_t rnd(void) { rnd_s ^= rnd_s << 13; rnd_s ^= rnd_s >> 17; rnd_s ^= rnd_s << 5; return rnd_s; }
static int32_t sinq(uint32_t ph)                /* Q15 */
{
    uint32_t i = ph >> 24;
    int32_t a = SIN_Q15[i], b = SIN_Q15[i + 1u];
    return a + (((b - a) * (int32_t)((ph >> 8) & 0xFFFFu)) >> 16);
}
static int32_t tanhq(int32_t x)                 /* Q16 in and out */
{
    uint32_t a = (uint32_t)(x < 0 ? -x : x), i = a >> 9, y;
    if (i >= 1024u) return x < 0 ? -65535 : 65535;
    y = 2u * TANH_Q15[i] + ((((uint32_t)TANH_Q15[i + 1u] - TANH_Q15[i]) * (a & 511u)) >> 8);
    return x < 0 ? -(int32_t)y : (int32_t)y;
}

/* ---- the tone generator */
static const uint8_t RANK_UP[7] = {0, 12, 24, 31, 36, 40, 48}, RANK_BAR[7] = {0, 1, 2, 3, 3, 3, 3};
static const uint16_t RANK_LV[7] = {4096, 4096, 4096, 2253, 2048, 1843, 1638};
static uint32_t card_ph[12], card_wob[12], vib_ph;
static int32_t vib_a;                           /* Q12 */
static uint32_t kprev[2], kpend[2];             /* keys the contacts know about; keys with contacts still open */
static uint8_t kclosed[NK], kwait[NK][7];
static int32_t tgt[NT], cur[NT];                /* Q16 */
static volatile uint8_t lit[NT];                /* for the screen: 0..15 */
static int32_t sum[SB];
static uint32_t bars_seen = ~0u;
static volatile uint32_t tones_on, load_us, load_gen, load_fx;

static void contacts(void)                      /* every 32 samples */
{
    uint32_t w, k, i, dirty = 0, sig = 0;
    for (i = 0; i < 4u; i++) sig = sig * 9u + P.bar[i];
    if (sig != bars_seen) { bars_seen = sig; dirty = 1; }
    for (w = 0; w < 2u; w++) {
        uint32_t now = kp[w] | km[w] | kh[w] | ks[w], ch = now ^ kprev[w], b;
        if (!ch) continue;
        kprev[w] = now;
        for (b = 0; b < 32u; b++) {
            if (!(ch >> b & 1u)) continue;
            k = w * 32u + b;
            if (k >= NK) break;
            kclosed[k] = 0;
            if (now >> b & 1u) {
                uint32_t r = rnd();
                for (i = 0; i < 7u; i++, r >>= 4) kwait[k][i] = (uint8_t)(((r & 15u) * 9u) >> 4);   /* 0 .. 6 ms */
                kpend[w] |= 1u << b;
            } else { kpend[w] &= ~(1u << b); dirty = 1; }
        }
    }
    for (w = 0; w < 2u; w++) {
        uint32_t p = kpend[w], b;
        for (b = 0; p; b++, p >>= 1) {
            if (!(p & 1u)) continue;
            k = w * 32u + b;
            for (i = 0; i < 7u; i++)
                if (!(kclosed[k] >> i & 1u)) { if (kwait[k][i]) kwait[k][i]--; else { kclosed[k] |= (uint8_t)(1u << i); dirty = 1; } }
            if (kclosed[k] == 127u) kpend[w] &= ~(1u << b);
        }
    }
    if (!dirty) return;
    for (i = 0; i < NT; i++) tgt[i] = 0;
    for (k = 0; k < NK; k++) {
        uint32_t c = kclosed[k];
        if (!c) continue;
        for (i = 0; i < 7u; i++) {
            uint32_t t = k + RANK_UP[i];
            if (!(c >> i & 1u)) continue;
            while (t >= NT) t -= 12u;           /* past the top divider it folds back an octave */
            tgt[t] += (RANK_LV[i] * BAR_Q12[P.bar[RANK_BAR[i]] & 15u]) >> 12;
        }
    }
    for (i = 0; i < NT; i++) {
        int32_t t = tgt[i], j;
        if (!t) { lit[i] = 0; continue; }
        if (t > 65535) t = 65535;
        j = t >> 8;
        tgt[i] = (LOAD_Q12[j] + (((LOAD_Q12[j + 1] - LOAD_Q12[j]) * (t & 255)) >> 8)) << 4;
        lit[i] = (uint8_t)(t >= 4096 ? 15 : 4 + (t * 11 >> 12));
    }
}
static void tones(void)                         /* 32 samples into sum[], Q13 */
{
    const int16_t *mx = mixw[mix_now];
    uint32_t c, o, i, n = 0, inc[12];
    int32_t cents;
    for (i = 0; i < SB; i++) sum[i] = 0;
    vib_a += ((P.vib ? 4096 : 0) - vib_a) / 32;
    vib_ph += (uint32_t)P.vr * 9739u * SB;      /* 0.1 Hz = 2^32 / 441000 */
    cents = (int32_t)(((int64_t)sinq(vib_ph) * vib_a * P.vd) >> 19) + P.bend * 256;    /* Q8 */
    for (c = 0; c < 12u; c++) {
        int32_t q;
        card_wob[c] += (4870u + 682u * c) * SB; /* a slow wander of half a cent */
        q = cents + (sinq(card_wob[c]) >> 8);
        inc[c] = CARD_INC[c] + (uint32_t)(int32_t)(((int64_t)CARD_INC[c] * q * 2423) >> 30);    /* ln 2 / 1200 in Q30 / 256 */
        if (P.bend) inc[c] += (uint32_t)(int32_t)(((((int64_t)CARD_INC[c] * q * 2423) >> 30) * q * 1211) >> 30);   /* a bend is wide enough to need the curve */
    }
    for (o = 0; o < 7u; o++) {
        const int16_t *t = mx + o * 1025u;
        for (c = 0; c < 12u; c++) {
            uint32_t k = o * 12u + c, p = card_ph[c] << o, d = inc[c] << o;
            int32_t g = cur[k], tg = tgt[k];
            if (!(g | tg)) continue;
            n++;
            if (g == tg) {
                int32_t gg = g >> 4;
                for (i = 0; i < SB; i++, p += d) {
                    const int16_t *s = t + (p >> 22);
                    int32_t a = s[0];
                    sum[i] += (gg * (a + (((s[1] - a) * (int32_t)((p >> 12) & 1023u)) >> 10))) >> 12;
                }
            } else {
                for (i = 0; i < SB; i++, p += d) {
                    const int16_t *s = t + (p >> 22);
                    int32_t a = s[0];
                    g += ((tg - g) * 7) >> 7;    /* 0.4 ms */
                    sum[i] += ((g >> 4) * (a + (((s[1] - a) * (int32_t)((p >> 12) & 1023u)) >> 10))) >> 12;
                }
                cur[k] = tg - g < 64 && g - tg < 64 ? tg : g;
            }
        }
    }
    for (c = 0; c < 12u; c++) card_ph[c] += inc[c] * SB;
    tones_on = n;
}

/* ---- the amp */
static int32_t a_hp, a0, a1, a2, a5, a_c1, a_c2, a_u, a_sag, a_gain = 1792;
static uint32_t trem_ph;
static int32_t trem_a;                          /* Q20 */
static void amp(int32_t *x, uint32_t n)         /* Q16 in, Q16 out */
{
    uint32_t i, m = P.amp;
    int32_t vol = (P.vol * P.vol * 901) / (127 * 127), g0 = a_gain, g1, dep;
    trem_ph += (uint32_t)P.tr * 9739u * SB;
    trem_a += (((int32_t)P.td * 10486) - trem_a) / 63;
    dep = 65536 - (int32_t)(((int64_t)trem_a * (32768 - sinq(trem_ph))) >> 20);         /* 1 - d (1 - sin) / 2, Q16 */
    g1 = (int32_t)(117440512u / (uint32_t)(65536 + ((a_sag >> 4) * 9) / 10));           /* 7 / (1 + 0.9 sag), Q8 */
    a_gain = g1;
    for (i = 0; i < n; i++) {
        int32_t v = x[i], y;
        a_hp += ((v - (a_hp >> 8)) * 81) >> 5;  /* 70 Hz */
        v -= a_hp >> 8;
        if (v > 524287) v = 524287;
        if (v < -524287) v = -524287;
        if (m == 2u) {                          /* blown: sagging supply, two lopsided stages at twice the rate, a torn cone */
            int32_t u, h, ax = v < 0 ? -v : v, s;
            a1 += ((v - a1) * 917) >> 16;
            a2 += ((v - a2) * 164) >> 10;
            u = v - ((a1 * 461) >> 10) + (((v - a2) * 819) >> 10);
            u = ((u >> 4) * (g0 + (((g1 - g0) * (int32_t)i) >> 5))) >> 4;
            s = ax * 32 - a_sag;                /* the envelope, Q20 */
            a_sag += (int32_t)(((int64_t)s * (ax * 16 > a_sag ? 262 : 8)) >> 16);
            h = tanhq((((tanhq(((u + a_u) >> 1) + 19661) - 19071) * 2150) >> 10) - 11796);
            y = tanhq((((tanhq(u + 19661) - 19071) * 2150) >> 10) - 11796);
            a_u = u;
            y = ((h + y) >> 1) + 11665;
            a_c1 += ((y - a_c1) * 413) >> 10;
            a_c2 += ((a_c1 - a_c2) * 413) >> 10;
            a5 += ((a_c2 - a5) * 102) >> 10;
            v = (a_c2 * 966 - a5 * 294 + a_c1 * 84) >> 10;
        } else if (m) {                         /* top boost, one soft lopsided stage, a 12 inch speaker */
            a0 += ((v - a0) * 123) >> 10;
            v = v + (((v - a0) * 922) >> 10);
            v = tanhq(((v >> 2) * 1638 >> 8) + 7864) - 7825;
            a_c1 += ((v - a_c1) * 469) >> 10;
            a_c2 += ((a_c1 - a_c2) * 469) >> 10;
            v = (a_c2 * 737 + a_c1 * 164) >> 10;
        }
        v = (int32_t)(((int64_t)v * dep) >> 16);
        x[i] = (tanhq((v >> 2) * vol >> 8) * 922) >> 10;
    }
}

/* ---- the rotary: a treble horn and a bass drum, two microphones */
static int32_t r_dh[128], r_dl[128], r_x1, r_x2, r_mix, r_hs = 52429, r_ds = 43909;     /* speeds in Hz, Q16 */
static uint32_t r_i, r_ph, r_pd;
static int32_t r_tap(const int32_t *b, int32_t back)    /* back: samples, Q12 */
{
    uint32_t pos = (r_i << 12) - (uint32_t)back, j = pos >> 12;
    int32_t a = b[j & 127u], c = b[(j + 1u) & 127u];
    return a + (int32_t)((((c - a) >> 4) * (int32_t)(pos & 4095u)) >> 8);
}
static void rotary(const int32_t *x, int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t i, on = P.rot != 0, fast = P.rot == 2u, ih, id;
    if (!on && r_mix < 2600) { r_mix = 0; for (i = 0; i < n; i++) l[i] = r[i] = x[i]; return; }
    r_hs += ((fast ? 439091 : 52429) - r_hs) / (fast ? 483 : 827);                      /* per 32 samples: 0.35 / 0.6 s */
    r_ds += ((fast ? 373555 : 43909) - r_ds) / (fast ? 2067 : 2618);                    /* 1.5 / 1.9 s */
    ih = (uint32_t)(((uint64_t)(uint32_t)r_hs * 97392u) >> 16);
    id = (uint32_t)(((uint64_t)(uint32_t)r_ds * 97392u) >> 16);
    for (i = 0; i < n; i++) {
        int32_t v = x[i], a, b, c, d, wl, wr, m;
        r_mix += ((on ? 1 << 20 : 0) - r_mix) / 2500;
        r_x1 += ((v - r_x1) * 110) >> 10;       /* 800 Hz */
        r_x2 += ((r_x1 - r_x2) * 110) >> 10;
        r_i = (r_i + 1u) & 127u;
        r_dh[r_i] = v - r_x2; r_dl[r_i] = r_x2;
        r_ph += ih; r_pd -= id;
        a = sinq(r_ph + 0x40000000u); b = sinq(r_ph + 0x40000000u - 1435476000u);       /* 2.1 radians apart */
        c = sinq(r_pd + 0x40000000u); d = sinq(r_pd + 0x40000000u + 1435476000u);
        wl = (int32_t)(((int64_t)r_tap(r_dh, 216771 - ((a * 12419) >> 12)) * (23593 + ((a * 389) >> 10))) >> 15)
           + (int32_t)(((int64_t)r_tap(r_dl, 216771 - ((c * 4064) >> 12)) * (27853 + ((c * 205) >> 10))) >> 15);
        wr = (int32_t)(((int64_t)r_tap(r_dh, 216771 - ((b * 12419) >> 12)) * (23593 + ((b * 389) >> 10))) >> 15)
           + (int32_t)(((int64_t)r_tap(r_dl, 216771 - ((d * 4064) >> 12)) * (27853 + ((d * 205) >> 10))) >> 15);
        m = r_mix >> 8;                         /* Q12 */
        wl = (tanhq((wl * 77) >> 6) * 973) >> 10; wr = (tanhq((wr * 77) >> 6) * 973) >> 10;
        l[i] = (v * (4096 - m) >> 12) + (wl * m >> 12);
        r[i] = (v * (4096 - m) >> 12) + (wr * m >> 12);
    }
}

/* ---- Garage Fire: read out of flash, a step every 32 samples. song_on is set by the main loop, song_live says what the audio does. */
static volatile uint8_t song_on, song_live;
static uint32_t song_pos, song_pass, song_wait;
static void song_step(void)
{
    if (!song_on) {
        if (song_live) { ks[0] = ks[1] = 0; song_live = 0; }
        return;
    }
    if (!song_live) { song_live = 1; song_pass = 0; song_pos = SONG_AT[0]; song_wait = SONG[song_pos] >> 7; }
    else if (song_wait) song_wait--;
    while (!song_wait) {
        uint32_t w = SONG[song_pos++], k = w & 63u;
        if (k < 60u) {
            if (w & 64u) ks[k >> 5] |= 1u << (k & 31u);
            else ks[k >> 5] &= ~(1u << (k & 31u));
        } else if (k < 63u) {
            uint32_t v = SONG[song_pos++];
            if (k == 60u) reg_set(v); else if (k == 61u) P.vd = (uint8_t)v; else P.rot = (uint8_t)v;
        }
        if (song_pos >= SONG_AT[song_pass + 1u]) {
            if (++song_pass >= SONG_PASSES) song_pass = 1u;
            song_pos = SONG_AT[song_pass];
        }
        song_wait = SONG[song_pos] >> 7;
    }
}

static void app_audio(int32_t *out, uint32_t n)
{
    int32_t l[SB], r[SB];
    uint32_t i, j, t0 = fm1_ticks(), tg = 0, us;
    for (j = 0; j + SB <= n; j += SB) {
        uint32_t a = fm1_ticks();
        song_step();
        contacts();
        tones();
        tg += fm1_ticks() - a;
        for (i = 0; i < SB; i++) {              /* x 0.16, Q13 -> Q16 */
            int32_t s = sum[i];
            sum[i] = s > 400000 ? 512000 : s < -400000 ? -512000 : (s * 164) >> 7;
        }
        amp(sum, SB);
        rotary(sum, l, r, SB);
        for (i = 0; i < SB; i++) { out[2u * (j + i)] += l[i] >> 1; out[2u * (j + i) + 1u] += r[i] >> 1; }
    }
    us = (uint32_t)(fm1_ticks() - t0) / FM1_TICKS_PER_US;
    if (us > load_us) load_us = us;
    tg /= FM1_TICKS_PER_US;
    if (tg > load_gen) load_gen = tg;
    if (us - tg > load_fx) load_fx = us - tg;
}

/* ---- keys and MIDI (main loop) */
static uint8_t hold, sus;                       /* HOLD on the panel; a sustain pedal is down */
static void key_bit(volatile uint32_t *m, uint32_t k, int on) { if (on) m[k >> 5] |= 1u << (k & 31u); else m[k >> 5] &= ~(1u << (k & 31u)); }
static void organ_note(uint32_t midi, uint32_t note, int on)
{
    while (note < NOTE0) note += 12u;
    while (note >= NOTE0 + NK) note -= 12u;
    note -= NOTE0;
    if (on && hold) key_bit(kh, note, !(kh[note >> 5] >> (note & 31u) & 1u));           /* HOLD: a key latches, again lets it go */
    else if (!on && !hold) key_bit(kh, note, sus);                                     /* a sustain pedal keeps it */
    key_bit(midi ? km : kp, note, on);
}
static void held_clear(void) { kh[0] = kh[1] = 0; }
static void organ_cc(uint32_t cc, uint32_t v)
{
    if (v > 127u) return;
    if (cc >= 70u && cc <= 75u) { P.bar[cc - 70u] = (uint8_t)((v * 8u + 63u) / 127u); P.reg = 255; return; }   /* 0 in .. 127 all the way out */
    switch (cc) {
    case 1: P.vd = (uint8_t)(v * 60u / 127u); if (v) P.vib = 1; break;
    case 7: case 11: P.vol = (uint8_t)v; break;
    case 64: if (v > 63u) sus = 1; else if (sus) { sus = 0; if (!hold) held_clear(); } break;
    case 76: P.vr = (uint8_t)(20u + v * 80u / 127u); break;
    case 77: P.vd = (uint8_t)(v * 60u / 127u); break;
    case 78: P.vib = v > 63u; break;
    case 80: P.rot = (uint8_t)(v / 43u); break;
    case 81: P.amp = (uint8_t)(v / 43u); break;
    case 92: P.td = (uint8_t)(v * 100u / 127u); break;
    case 93: P.tr = (uint8_t)(20u + v * 100u / 127u); break;
    case 102: song_on = v > 63u; break;
    case 120: case 123: km[0] = km[1] = 0; sus = 0; held_clear(); break;
    default: break;
    }
}
static void organ_midi(uint32_t st, uint32_t d1, uint32_t d2)   /* any channel */
{
    switch (st & 0xF0u) {
    case 0x90u: organ_note(1, d1, d2 != 0); break;
    case 0x80u: organ_note(1, d1, 0); break;
    case 0xB0u: organ_cc(d1, d2); break;
    case 0xC0u: reg_set(d1); break;
    case 0xE0u: P.bend = (int16_t)(((int32_t)(d2 << 7 | d1) - 8192) * 200 / 8192); break;
    default: break;
    }
}
static int quiet(void)
{
    uint32_t i;
    if (song_on || song_live) return 0;
    for (i = 0; i < NT; i++) if (cur[i] | tgt[i]) return 0;
    return 1;
}
