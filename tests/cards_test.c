/* SPDX-License-Identifier: GPL-3.0-only */
/* Renders one case of the engine to raw stereo s16: cards_test SECONDS vib vr vd amp rot td b0..b5 note... | song */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ORGAN_POOL
#define FM1_TICKS_PER_US 1u
static uint32_t fm1_ticks(void) { return 0; }
#include "../firmware/src/cards_core.h"
int main(int c, char **v)
{
    uint32_t n = (uint32_t)(atof(v[1]) * 44100) / 256u, i, k;
    for (i = 0; i < 12u; i++) { card_ph[i] = rnd(); card_wob[i] = rnd(); }
    P.vib = (uint8_t)atoi(v[2]); P.vr = (uint8_t)atoi(v[3]); P.vd = (uint8_t)atoi(v[4]); P.amp = (uint8_t)atoi(v[5]); P.rot = (uint8_t)atoi(v[6]); P.td = (uint8_t)atoi(v[7]);
    for (i = 0; i < 6u; i++) P.bar[i] = (uint8_t)atoi(v[8 + i]);
    if (c > 14 && !strcmp(v[14], "song")) song_on = 1; else for (k = 14; k < (uint32_t)c; k++) organ_note(0, (uint32_t)atoi(v[k]), 1);
    for (i = 0; i < n; i++) { int32_t o[512] = {0}; int16_t s[512]; mix_update(); app_audio(o, 256); for (k = 0; k < 512u; k++) s[k] = (int16_t)(o[k] > 32767 ? 32767 : o[k] < -32767 ? -32767 : o[k]); fwrite(s, 4, 256, stdout); }
    return 0;
}
