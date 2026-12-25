/* SPDX-License-Identifier: GPL-3.0-only */
/* TWELVE CARDS for the M-VAVE FM-1: a 1960s style transistor combo organ through a blown amp. The engine is cards_core.h; this file is
 * the panel, the screen and the settings. The platform under it is Dinghy's / Felucca's (platform.c), by way of R-Jeb's B3 ORGAN.
 *
 *   keys       play (key 0 = F3), OCT- / OCT+ shift                     MASTER     volume (platform.c)
 *   SELECT     choose a drawbar       ALGORITHM  pull it 0..8           PRESETS    registration
 *   KNOB1      vibrato speed          KNOB2      vibrato depth          KNOB3      tremolo speed      KNOB4   tremolo depth
 *   FX         vibrato on / off       LFO        rotary off slow fast   SEL        amp off / amp / blown
 *   PLAY       Garage Fire, round and round, until pressed again        REC        hold               ARP     everything off
 *   GLO        test values
 *   MIDI       USB and the TRS jack, any channel: cards_core.h, organ_cc()
 *
 * The chip has no FPU and no libgcc: integers only, no 64-bit division. */
#define APP_NAME "TWELVE CARDS"
#include "platform.c"
#if BOARD_SMK37
#error "Twelve cards is for the FM-1 only"
#endif

#ifdef DINGHY_HOST
static uint32_t fm1_ticks(void) { return 0; }
#define FM1_TICKS_PER_US 24u
#endif
#define ORGAN_POOL __attribute__((section(".pool")))    /* zeroed at boot */
#include "cards_core.h"
#include "organ_logo.h"                         /* tools/gen_logo.py */

#define C_RED RGB(239, 64, 35)
#define C_DRK RGB(201, 47, 21)
#define C_INK RGB(20, 10, 7)
#define C_LIT RGB(234, 255, 59)
#define C_PAP RGB(255, 244, 234)

static char *sp(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *su(char *p, uint32_t v)
{
    char t[10];
    uint32_t n = 0;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}
static uint32_t hmix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint8_t clampu(int32_t v, int32_t lo, int32_t hi) { return (uint8_t)(v < lo ? lo : v > hi ? hi : v); }

/* text with its edges mixed into the ground (cv_text mixes them into black: right for black letters, wrong for light ones on red) */
static void text_on(int32_t x, int32_t y, const char *s, uint16_t c) { cv_text(x, y, &FONT_S, s, c); }
static void text_mid(int32_t x, int32_t w, int32_t y, const char *s, uint16_t c) { text_on(x + (w - text_w(&FONT_S, s)) / 2, y, s, c); }

/* ---- the 84 tones: card across, octave down, lit as they sound */
#define GRID_H 80
static uint8_t cell_shown[NT];
static void draw_grid(int all)
{
    uint32_t i, left = 24;                      /* a few at a time: the main loop has USB to look after */
    static uint32_t at;
    if (all) { lcd_fill(0, 0, 240, GRID_H, C_INK); for (i = 0; i < NT; i++) cell_shown[i] = 255; }
    for (i = 0; i < NT && left; i++) {
        uint32_t k, v, r, g, b;
        if (++at >= NT) at = 0;
        k = at; v = lit[k];
        if (cell_shown[k] == v) continue;
        cell_shown[k] = (uint8_t)v; left--;
        r = 51u + (234u - 51u) * v / 15u; g = 32u + (255u - 32u) * v / 15u; b = 26u + (59u - 26u) * v / 15u;
        lcd_fill(1u + 20u * (k % 12u), 2u + 11u * (6u - k / 12u), 18, 9, RGB(r, g, b));
    }
}

static uint32_t sel_bar, page;
static uint8_t octs;
static void band_name(void)
{
    char t[24];
    cv_begin(240, 20, C_RED);
    sp(t, P.reg < NREG ? REGN[P.reg] : "BY HAND");
    text_on(4, 2, t, C_INK);
    if (song_on) { cv_rect(240 - 96, 1, 94, 18, C_INK); text_on(240 - 93, 2, "GARAGE FIRE", C_LIT); }
    else if (hold) { cv_rect(240 - 42, 1, 40, 18, C_INK); text_on(240 - 38, 2, "HOLD", C_LIT); }
    else { sp(t, "v" APP_VER); text_on(236 - text_w(&FONT_S, t), 2, t, C_INK); }
    cv_blit(0, GRID_H);
}
#define BARS_Y 100
static const char *const BARN[NBAR] = {"16", "8", "4", "IV", "~", "M"};
static void band_bars(void)
{
    uint32_t i;
    cv_begin(240, 64, C_RED);
    for (i = 0; i < NBAR; i++) {
        int32_t x = 3 + 39 * (int32_t)i + (i > 3u ? 3 : 0), h = 32 + P.bar[i] * 15 / 4;
        char d[2] = {(char)('0' + P.bar[i]), 0};
        cv_rect(x, 0, 35, 64, C_DRK);
        cv_rect(x, 0, 35, h, i > 3u ? C_INK : C_PAP);
        text_mid(x, 35, h - 32, d, i > 3u ? C_PAP : C_INK);
        text_mid(x, 35, h - 17, BARN[i], i > 3u ? C_PAP : C_INK);
        if (i == sel_bar) { cv_rect(x, h - 2, 35, 2, C_LIT); cv_rect(x, 0, 2, h, C_LIT); cv_rect(x + 33, 0, 2, h, C_LIT); }
    }
    cv_blit(0, BARS_Y);
}
static void chip(int32_t x, int32_t w, const char *t, int on)
{
    cv_rect(x, 0, w, 20, C_INK);
    if (!on) cv_rect(x + 2, 2, w - 4, 16, C_RED);
    text_mid(x, w, 2, t, on ? C_LIT : C_INK);
}
static void band_chips(void)
{
    static const char *const AN[3] = {"AMP OFF", "AMP", "BLOWN"}, *const RN[3] = {"ROT OFF", "ROT SLOW", "ROT FAST"};
    cv_begin(240, 20, C_RED);
    chip(3, 74, P.vib ? "VIBRATO" : "VIB OFF", P.vib);
    chip(83, 74, AN[P.amp % 3u], P.amp != 0);
    chip(163, 74, RN[P.rot % 3u], P.rot != 0);
    cv_blit(0, 169);
}
static void tenths(char *t, uint32_t v) { char *q = su(t, v / 10u); *q++ = '.'; *q++ = (char)('0' + v % 10u); *q = 0; }
static void band_knobs(void)
{
    static const char *const KN[4] = {"VIB HZ", "DEPTH", "TREM HZ", "DEPTH"};
    char t[4][8];
    uint32_t i;
    tenths(t[0], P.vr); sp(su(t[1], P.vd), "ct"); tenths(t[2], P.tr); sp(su(t[3], P.td), "%");
    cv_begin(240, 32, C_RED);
    for (i = 0; i < 4u; i++) { text_mid((int32_t)i * 60, 60, 0, KN[i], C_INK); text_mid((int32_t)i * 60, 60, 15, t[i], C_INK); }
    cv_blit(0, 191);
}
static void draw_foot(uint32_t bat)             /* octave, battery (bars 0..4, bit 3: a USB host) */
{
    char t[16];
    uint32_t k, bars = bat & 7u;
    cv_begin(240, 17, C_RED);
    sp(t, "OCTAVE "); t[7] = octs < 2u ? '-' : octs > 2u ? '+' : ' '; t[8] = (char)('0' + (octs < 2u ? 2u - octs : octs - 2u)); t[9] = 0;
    text_on(4, 0, t, C_INK);
    if (bat & 8u) text_on(236 - text_w(&FONT_S, "USB"), 0, "USB", C_INK);
    else {
        cv_rect(209, 2, 25, 13, C_INK); cv_rect(210, 3, 23, 11, C_RED); cv_rect(234, 5, 2, 7, C_INK);
        for (k = 0; k < bars; k++) cv_rect(212 + 5 * (int32_t)k, 5, 4, 7, C_INK);
    }
    cv_blit(0, 223);
}

/* ---- the logo: at the start and after a minute alone */
#define LOGO_IDLE_MS 60000u
static void draw_logo(void)
{
    uint32_t r0, i = 0, left = 0, c = 0;
    for (r0 = 0; r0 < LOGO_H; r0 += cv_h) {
        uint32_t p = 0, n, h = LOGO_H - r0;
        if (h > CV_MAX / 240u) h = CV_MAX / 240u;
        cv_begin(240, h, C_INK);
        n = 240u * cv_h;
        while (p < n) {
            if (!left) {
                if (i >= sizeof LOGO_RLE) break;
                c = LOGO_RLE[i] >> 4; left = (LOGO_RLE[i] & 15u) + 1u; i++;
            }
            for (; left && p < n; left--) cv_px[p++] = swap16(LOGO_PAL[c]);
        }
        cv_blit(0, r0);
    }
}

/* ---- test values */
static uint32_t ld_all, ld_peak, ld_gen, ld_fx, ld_n, midi_n, midi_last;
static uint32_t test_hash(uint32_t r) { return hmix(hmix(7, r), r == 0 ? ld_all : r == 1 ? ld_peak : r == 2 ? ld_gen : r == 3 ? ld_fx : r == 4 ? ld_n : midi_n * 65536u + midi_last); }
static void band_test(uint32_t r)
{
    char t[40], *q = t;
    cv_begin(240, 18, C_INK);
    switch (r) {
    case 0: q = sp(su(sp(q, "LOAD "), ld_all), " us OF 5800"); break;
    case 1: q = sp(su(sp(q, "PEAK "), ld_peak), " us"); break;
    case 2: q = sp(su(sp(q, "TONES "), ld_gen), " us"); break;
    case 3: q = sp(su(sp(q, "AMP + ROTARY "), ld_fx), " us"); break;
    case 4: q = su(sp(q, "RUNNING TONES "), ld_n); break;
    default: q = su(sp(su(sp(q, "MIDI "), midi_n), "   LAST "), midi_last); break;
    }
    text_on(4, 1, t, r < 2u && ld_all > 5000u ? C_LIT : C_PAP);
    cv_blit(0, 30u + 24u * r);
}

typedef struct { uint8_t magic, bar[NBAR], vib, vr, vd, tr, td, amp, rot, reg, oct; } set_t;
static void set_fill(set_t *s, uint32_t oct)
{
    uint32_t i;
    s->magic = 0xC1;
    for (i = 0; i < NBAR; i++) s->bar[i] = P.bar[i];
    s->vib = P.vib; s->vr = P.vr; s->vd = P.vd; s->tr = P.tr; s->td = P.td; s->amp = P.amp; s->rot = P.rot; s->reg = P.reg; s->oct = (uint8_t)oct;
}
static int set_use(const set_t *s)              /* 0: out of range, nothing taken */
{
    uint32_t i;
    if (s->magic != 0xC1 || s->vib > 1u || s->vr < 20u || s->vr > 100u || s->vd > 60u || s->tr < 20u || s->tr > 120u || s->td > 100u ||
        s->amp > 2u || s->rot > 2u || s->oct > 4u) return 0;
    for (i = 0; i < NBAR; i++) if (s->bar[i] > 8u) return 0;
    for (i = 0; i < NBAR; i++) P.bar[i] = s->bar[i];
    P.vib = s->vib; P.vr = s->vr; P.vd = s->vd; P.tr = s->tr; P.td = s->td; P.amp = s->amp; P.rot = s->rot; P.reg = s->reg;
    return 1;
}
static uint32_t set_hash(const set_t *s)
{
    const uint8_t *p = (const uint8_t *)s;
    uint32_t i, h = 1;
    for (i = 0; i < sizeof *s; i++) h = hmix(h, p[i]);
    return h;
}

static set_t before;                            /* the player's own sound, put back when the song stops */
static void song_set(int on)
{
    if (on == song_on) return;
    if (on) {
        set_fill(&before, octs);
        P.vib = 1; P.vr = 72; P.vd = 20; P.td = 0; P.rot = 0; P.amp = 2; reg_set(3);
        song_on = 1;
    } else {
        song_on = 0;
        set_use(&before);
    }
}

static void app_main(void)
{
    set_t set;
    uint32_t prev = 0, k, i, t_change = 0, t_load = 0, t_input = 0, saved, last, hash[8], full = 1, logo = 1, logo_drawn = 0, bat = 0, song_was = 0;
    uint8_t held[27];
    octs = 2;
    for (i = 0; i < 12u; i++) { card_ph[i] = rnd(); card_wob[i] = rnd(); }
    for (i = 0; i < 27u; i++) held[i] = 255;
    if (settings_load(&set, sizeof set) == 0 && set_use(&set)) octs = set.oct;
    set_fill(&set, octs);
    saved = last = set_hash(&set);
    mix_fl = mix_rd = 99; mix_update(); mix_fl = 99; mix_update();                      /* both copies */

    for (;;) {
        uint32_t keys, b, rel, h;
        int32_t e;
        uint8_t st, d1, d2;
        platform_poll();
        keys = fm1_in.notes;
        for (k = 0; k < 27u; k++) {             /* a key lets go of the note it started, whatever the octave is now */
            uint32_t bit = 1u << k;
            if (keys & ~prev & bit) { held[k] = (uint8_t)(53u - 24u + 12u * octs + k); organ_note(0, held[k], 1); }
            if (prev & ~keys & bit && held[k] != 255) { organ_note(0, held[k], 0); held[k] = 255; }
        }
        prev = keys;
        b = fm1_input_edges(&rel);
        if (keys || b) t_input = fm1_ms;
#define ENC(id) ((e = fm1_enc_take(id)) != 0 && (t_input = fm1_ms, 1))
        if (ENC(ENC_SELECT)) sel_bar = clampu((int32_t)sel_bar + e, 0, 5);
        if (ENC(ENC_ALGORITHM)) { P.bar[sel_bar] = clampu((int32_t)P.bar[sel_bar] + e, 0, 8); P.reg = 255; }
        if (ENC(ENC_PRESETS)) reg_set(P.reg < NREG ? (uint32_t)((int32_t)P.reg + e % 16 + 16) % NREG : 0u);
        if (ENC(ENC_KNOB1)) P.vr = clampu((int32_t)P.vr + e, 20, 100);
        if (ENC(ENC_KNOB2)) { P.vd = clampu((int32_t)P.vd + e, 0, 60); P.vib = 1; }
        if (ENC(ENC_KNOB3)) P.tr = clampu((int32_t)P.tr + e, 20, 120);
        if (ENC(ENC_KNOB4)) P.td = clampu((int32_t)P.td + 2 * e, 0, 100);
        if (b & 1u << BTN_OCT_DOWN && octs > 0u) octs--;
        if (b & 1u << BTN_OCT_UP && octs < 4u) octs++;
        if (b & 1u << BTN_FX) P.vib ^= 1u;
        if (b & 1u << BTN_LFO) P.rot = (uint8_t)((P.rot + 1u) % 3u);
        if (b & 1u << BTN_SEL) P.amp = (uint8_t)((P.amp + 1u) % 3u);
        if (b & 1u << BTN_REC) { hold ^= 1u; if (!hold) held_clear(); }
        if (b & 1u << BTN_GLO) { page ^= 1u; full = 1; }
        if (b & 1u << BTN_PLAY) song_set(!song_on);
        if (b & 1u << BTN_ARP) { song_set(0); organ_cc(123, 0); }

        if (midi_in_overflow) { midi_in_overflow = 0; organ_cc(123, 0); }              /* a lost message may have been a note off */
        while (midi_get(&st, &d1, &d2)) {
            if (st < 0xF0u) { midi_n = (midi_n + 1u) % 10000u; midi_last = d1; t_input = fm1_ms; }
            if ((st & 0xF0u) == 0xB0u && d1 == 102u) song_set(d2 > 63u); else organ_midi(st, d1, d2);
        }
        { const uint8_t *sx; uint32_t n; if (sysex_get(&sx, &n)) sysex_done(); }        /* none of ours */
        mix_update();
        if (song_on) t_input = fm1_ms;
        if (song_was && !song_live && !song_on) set_use(&before);                       /* the audio may have moved a control as it stopped */
        song_was = song_live;

        for (k = 0; k < 27u; k++) {             /* the keys light for the song and for MIDI too */
            uint32_t n = 53u - 24u + 12u * octs + k, on = 0;
            if (n >= NOTE0 && n < NOTE0 + NK) { n -= NOTE0; on = (kp[n >> 5] | km[n >> 5] | kh[n >> 5] | ks[n >> 5]) >> (n & 31u) & 1u; }
            fm1_led_key(KEY_LED(k), (int)on);
        }
        fm1_led_key(BTN_OCT_DOWN, octs < 2u); fm1_led_key(BTN_OCT_UP, octs > 2u);
        fm1_led_key(BTN_FX, P.vib != 0); fm1_led_key(BTN_REC, hold != 0); fm1_led_key(BTN_PLAY, song_on != 0); fm1_led_key(BTN_GLO, page != 0);
        fm1_led_key(BTN_LFO, P.rot == 2u ? (int)(fm1_ms / 100u & 1u) : P.rot != 0);
        fm1_led_key(BTN_SEL, P.amp == 2u ? (int)(fm1_ms / 100u & 1u) : P.amp != 0);

        if (fm1_ms - t_load > 500u) {
            t_load = fm1_ms;
            ld_all = load_us; ld_gen = load_gen; ld_fx = load_fx; ld_n = tones_on; load_us = load_gen = load_fx = 0;
            if (ld_all > ld_peak) ld_peak = ld_all;
            bat = battery_state();
        }
        if (logo) {
            if (!logo_drawn) { logo_drawn = 1; draw_logo(); }
            if (t_input && fm1_ms - t_input < 1000u) { logo = 0; full = 1; }
        } else if (fm1_ms - t_input > LOGO_IDLE_MS) { logo = 1; logo_drawn = 0; t_input = 0; }
        if (!logo) {
            int all = full != 0;
            if (full) { full = 0; for (i = 0; i < 8u; i++) hash[i] = 0xFFFFFFFFu; lcd_fill(0, 0, 240, 240, page ? C_INK : C_RED); }
            if (page) {
                for (i = 0; i < 6u; i++) if ((h = test_hash(i)) != hash[i]) { hash[i] = h; band_test(i); }
            } else {
                draw_grid(all);
                h = hmix(hmix(hmix(1, P.reg), song_on), hold); if (h != hash[0]) { hash[0] = h; band_name(); }
                for (h = hmix(2, sel_bar), i = 0; i < NBAR; i++) h = hmix(h, P.bar[i]);
                if (h != hash[1]) { hash[1] = h; band_bars(); }
                h = hmix(hmix(hmix(3, P.vib), P.amp), P.rot); if (h != hash[2]) { hash[2] = h; band_chips(); }
                h = hmix(hmix(hmix(hmix(4, P.vr), P.vd), P.tr), P.td); if (h != hash[3]) { hash[3] = h; band_knobs(); }
                h = hmix(hmix(5, octs), bat); if (h != hash[4]) { hash[4] = h; draw_foot(bat); }
            }
        }
        if (!song_on && !song_live) {           /* saving stalls the sound: only once it is silent */
            set_fill(&set, octs);
            h = set_hash(&set);
            if (h != last) { last = h; t_change = fm1_ms; }
            if (last != saved && quiet() && fm1_ms - t_change > 2000u) { settings_save(&set, sizeof set); saved = last; }
        }
    }
}
