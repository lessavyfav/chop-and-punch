/* ttprobe2: can the keyboard steer a tape trick while s6 is held? (NOTES.md). Not a plugin for release.
 *
 * While s6 (0x12) is held on the tape screen or the mixer (modes 2 / 3), the features' input filter takes every
 * keyboard key-down, so no note sounds, and toasts it. s6 itself always goes on (the stock chop or ttprobe's Shift + s6
 * test still run). The key-up of a taken key is taken too, even after s6 is let go. A key that was already down when
 * s6 went down keeps its key-up: R246 marks a sounding key (0x01AAD488[index], plugins/latch) and halts when a key
 * whose mark is still set is pressed again, so a sounding key's key-up must always reach it.
 * Copyright: GPL-3.0-or-later with the OP-1 firmware permission (see the SDK's LICENSE and NOTICE). */
#include "op1_feature.h"

#define K_S6 0x12

/* KeyHandler key code -> keyboard index 0..23 (as plugins/latch, R246's note_key_index 0x019C3322), -1 for others */
static int key_index(int code)
{
    static const int8_t idx[0x36] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  1,  3,  5,
        -1, -1, -1, -1, -1, -1, 10, 13, 15, 17, 20, 22,  7,  9, 11, 12,
         8, -1, -1, -1, -1, -1, -1,  0,  2,  4,  6, -1, -1, -1, -1, -1,
        14, 16, 18, 19, 21, 23 };
    return code >= 0 && code < 0x36 ? idx[code] : -1;
}

static volatile uint8_t s6_held;
static volatile uint32_t taken;                      /* keys whose key-down was taken: their key-up is ours too */
static volatile uint32_t down;                       /* keyboard keys physically down */
static volatile int32_t n_dn, n_up, n_pass;
static volatile int8_t last_key = -1;
static volatile uint8_t last_down, last_taken, toast_key, toast_s6, last_mode;

static char *put_s(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static char *put_i(char *o, int32_t v)
{
    char t[12]; int n = 0; uint32_t u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0) *o++ = '-';
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *o++ = t[--n];
    return o;
}
static int popcount(uint32_t m) { int n = 0; while (m) { m &= m - 1; n++; } return n; }

static int tt2_input(const op1_input *in)            /* KeyHandler thread, before R246 and the tape hooks */
{
    if (in->type != OP1_IN_KEY) return 0;
    if (in->code == K_S6) {
        if (in->pressed) {
            if (in->mode == 2 || in->mode == 3) { s6_held = 1; n_dn = n_up = n_pass = 0; last_mode = (uint8_t)in->mode; }
        } else if (s6_held) { s6_held = 0; toast_s6 = 1; }
        return 0;                                    /* s6 always goes on */
    }
    const int i = key_index(in->code);
    if (i < 0) return 0;
    const uint32_t bit = 1u << i;
    int take = 0;
    if (in->pressed) {
        down |= bit;
        if (s6_held) { taken |= bit; take = 1; n_dn++; }
    } else {
        down &= ~bit;
        if (taken & bit) { taken &= ~bit; take = 1; n_up++; }
        else if (s6_held) n_pass++;                  /* down before s6: R246 must get its key-up */
    }
    if (take || s6_held) { last_key = (int8_t)i; last_down = in->pressed; last_taken = (uint8_t)take; toast_key = 1; }
    return take;
}

static void tt2_service(void)                        /* main loop: the toasts */
{
    char t[48], *o = t;
    if (toast_s6) {
        toast_s6 = 0; toast_key = 0;
        o = put_s(o, "s6 up: took dn"); o = put_i(o, n_dn);
        o = put_s(o, " up"); o = put_i(o, n_up);
        o = put_s(o, " held"); o = put_i(o, popcount(taken));
        if (n_pass) { o = put_s(o, " pass"); o = put_i(o, n_pass); }
        *o = 0; op1_toast(t); return;
    }
    if (toast_key) {
        toast_key = 0;
        o = put_s(o, last_mode == 3 ? "mix key" : "tape key"); o = put_i(o, last_key + 1);
        o = put_s(o, last_down ? " dn" : " up");
        o = put_s(o, last_taken ? " taken" : " passed");
        *o = 0; op1_toast(t);
    }
}

static void tt2_event(int id, int32_t arg) { (void)arg; if (id == OP1_EV_SERVICE) tt2_service(); }

static const char *const tt2_claims[] = { 0 };
const op1_feature_t FEATURE_ttprobe2 = {
    .api = OP1_FEATURE_API, .priority = 890, .name = "ttprobe2", .input = tt2_input, .event = tt2_event,
    .claims = tt2_claims,
};
