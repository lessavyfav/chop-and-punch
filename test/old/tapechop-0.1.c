/* tapechop (working name): our own s6 chop for the OP-1's tape (tapetricks/README.md). First real build: tricks only.
 *
 * Hold s6 on the tape screen or the mixer: the beat under the head repeats. Hold s6 and press a key of the left octave
 * to pick a trick (white keys: bar, 1/2, beat, 1/8, 1/16, 1/32, roll; black: skip, shuffle, 8T, 16T, 6/8). Let go of
 * s6 and the head lands where it would be had s6 never been pressed (Tim's rule: the tape keeps time). The whole tape
 * moves, all four tracks. s4 / s5 stay stock. Keys pressed while s6 is held never sound; a key already sounding when
 * s6 went down keeps its release (R246 halts if a sounding key's release is lost: plugins/latch).
 *
 * The engine (audio thread, tape block hook): `x` is the head as if s6 had never been pressed (the head at the press,
 * plus the samples a block, every block). Each trick is a function material(x): the tape position that should play
 * at x. Where material jumps (a repeat wraps, a beat is skipped), the plugin locates the head. A locate shows on the
 * OP-1 two blocks on and one block (64 samples) past its target (ttprobe 0.2 / 0.3 on the hardware, 2026-12-05):
 * every locate is aimed that early and both numbers are re-measured on every jump. The block where material jumps
 * plays the new position from its start (up to 63 samples early, inaudible on the OP-1: ttprobe 0.3, "No clicks").
 * Each trick starts from where the tape would be now, so changing trick, or letting go, is always back in time.
 * Copyright: GPL-3.0-or-later with the OP-1 firmware permission (see the SDK's LICENSE and NOTICE). */
#include "op1_feature.h"
#include "op1_feature_tape.h"

#ifdef OP1_HOST
extern int32_t host_pos_q6, host_speed;
#define TAPE_POS_Q6   host_pos_q6
#define TAPE_SPEED    host_speed
#else
#define TAPE_POS_Q6   (*(volatile int32_t *)0xFF802974)   /* playhead, 1/64 samples */
#define TAPE_SPEED    (*(volatile uint32_t *)0xFF802970)  /* samples per block = speed >> 21 (64 at normal speed) */
#endif

#define K_S6 0x12

/* KeyHandler key code -> keyboard index 0..23, low F = 0 (plugins/latch, R246's note_key_index 0x019C3322) */
static int key_index(int code)
{
    static const int8_t idx[0x36] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  1,  3,  5,
        -1, -1, -1, -1, -1, -1, 10, 13, 15, 17, 20, 22,  7,  9, 11, 12,
         8, -1, -1, -1, -1, -1, -1,  0,  2,  4,  6, -1, -1, -1, -1, -1,
        14, 16, 18, 19, 21, 23 };
    return code >= 0 && code < 0x36 ? idx[code] : -1;
}

/* ---- tricks ---- */
enum { T_OFF, T_REPEAT, T_ROLL, T_SKIP, T_SHUFFLE, T_SWING };
typedef struct { uint8_t kind, num, den; const char *name; } trick_t;   /* a repeat is num / den beats long */
static const trick_t TRICKS[13] = {                  /* 0: s6 alone; 1 + i: left-octave key i (F F# G .. E) */
    { T_REPEAT, 1, 1, "repeat beat" },
    { T_REPEAT, 4, 1, "repeat bar" },  { T_SKIP, 1, 1, "skip" },
    { T_REPEAT, 2, 1, "repeat 1/2" },  { T_SHUFFLE, 1, 1, "shuffle" },
    { T_REPEAT, 1, 1, "repeat beat" }, { T_REPEAT, 1, 3, "repeat 8t" },
    { T_REPEAT, 1, 2, "repeat 1/8" },
    { T_REPEAT, 1, 4, "repeat 1/16" }, { T_REPEAT, 1, 6, "repeat 16t" },
    { T_REPEAT, 1, 8, "repeat 1/32" }, { T_SWING, 1, 1, "6/8" },
    { T_ROLL, 1, 1, "roll" },
};

/* ---- key thread state ---- */
static volatile uint8_t s6_ours;                     /* we took s6's key-down: its key-up is ours too */
static volatile uint32_t taken;                      /* keyboard keys whose key-down we took: their key-up too */
static uint8_t held[12], n_held;                     /* left-octave keys held with s6, in press order */
static volatile int8_t want = -1;                    /* -1: s6 up; 0: s6 alone; 1..12: a trick key */
static volatile uint8_t want_seq, start_req;
static volatile int32_t lp_on, lp_in, lp_out;        /* the tape loop at the press */

static void publish(void)
{
    want = s6_ours ? (int8_t)(n_held ? held[n_held - 1] + 1 : 0) : -1;
    want_seq++;
}

static int tc_input(const op1_input *in)             /* KeyHandler thread, before R246 and the tape hooks */
{
    if (in->type != OP1_IN_KEY) return 0;
    if (in->code == K_S6) {
        if (in->pressed) {
            if (s6_ours || (in->mode != 2 && in->mode != 3) || op1_tape_stefan()) return 0;   /* stock elsewhere */
            int on = 0; int32_t a = 0, b = 0; op1_tape_loop_get(&on, &a, &b);
            const int32_t h = TAPE_POS_Q6 >> 6;
            lp_on = on && a <= h && h < b && b > a; lp_in = a; lp_out = b;
            s6_ours = 1; n_held = 0; start_req = 1; publish();
            return 1;
        }
        if (!s6_ours) return 0;
        s6_ours = 0; n_held = 0; publish();
        return 1;
    }
    const int i = key_index(in->code);
    if (i < 0) return 0;
    const uint32_t bit = 1u << i;
    if (in->pressed) {
        if (!s6_ours) return 0;
        taken |= bit;
        if (i < 12 && n_held < 12) { held[n_held++] = (uint8_t)i; publish(); }
        return 1;                                    /* right octave: the effects, next build (silent for now) */
    }
    if (!(taken & bit)) return 0;                    /* down before s6: R246 gets its release */
    taken &= ~bit;
    if (i < 12 && s6_ours) {
        int k = 0;
        for (int j = 0; j < n_held; j++) if (held[j] != i) held[k++] = held[j];
        if (k != n_held) { n_held = (uint8_t)k; publish(); }
    }
    return 1;
}

/* ---- audio thread ---- */
static uint8_t active, trick, seen_seq, shuffle_seed;
static int8_t cur_want = -1;                         /* want, as this thread last took it */
static int32_t x;                                    /* the head had s6 never been pressed, this block's start */
static int32_t g0;                                   /* a beat's start (samples, same frame as x) */
static int64_t lenq;                                 /* beat length, 1/16384 samples */
static int32_t anchor;                               /* the trick's slice start */
static int32_t cur_off;                              /* x - head, as planned by the locates issued so far */
static int32_t watch, prev, target;                  /* blocks since the last locate (0: none pending) */
int32_t tc_lat = 2, tc_bias = 64;                    /* the OP-1's locate: shows 2 blocks on, 64 past (re-measured) */
static volatile int32_t err_lo, err_hi, n_jumps, fail;
static volatile uint8_t report;
/* the screen: one bar (4 beats from the press's beat) as 0..1024; the slice playing and the head in it */
static volatile int16_t d_lit0 = -1, d_lit1, d_head;

static int32_t wrap_loop(int32_t v)
{
    if (lp_on) while (v >= lp_out) v -= lp_out - lp_in;
    return v;
}

static int64_t fdiv(int64_t a, int64_t b) { int64_t q = a / b; return (a % b && (a < 0) != (b < 0)) ? q - 1 : q; }
static int64_t fmod64(int64_t a, int64_t b) { int64_t r = a % b; return r < 0 ? r + b : r; }

static void perm4(int g, uint8_t p[4])               /* a non-identity order of 4 beats for group g */
{
    uint32_t h = (uint32_t)(g + 1) * 2654435761u ^ (uint32_t)shuffle_seed * 40503u;
    h ^= h >> 15;
    int n = 1 + (int)(h % 23u);                      /* 1..23: never the identity (Lehmer code 0) */
    static const uint8_t fact[4] = { 6, 2, 1, 1 };
    uint8_t left[4] = { 0, 1, 2, 3 };
    for (int k = 0; k < 4; k++) {
        const int j = n / fact[k]; n %= fact[k];
        p[k] = left[j];
        for (int t = j; t < 3 - k; t++) left[t] = left[t + 1];
    }
}

/* the tape position to play at x for the current trick; seg: the source slice now playing */
static int32_t material(int32_t xv, int32_t *seg0, int32_t *seg1)
{
    const trick_t *t = &TRICKS[trick];
    const int64_t u = (int64_t)(xv - anchor) << 14;
    int64_t m14, s0, sl;
    if (u < 0) { if (seg0) { *seg0 = *seg1 = xv; } return xv; }   /* before the trick's slice: as the tape */
    switch (trick == 0xFF ? T_OFF : t->kind) {
    case T_REPEAT: {
        const int64_t L = lenq * t->num / t->den;
        m14 = fmod64(u, L); s0 = 0; sl = L; break;
    }
    case T_ROLL: {                                   /* beat k of the hold repeats the first beat / 2^k of the first */
        const int64_t kk = u / lenq;
        const int64_t L = lenq >> (kk > 3 ? 3 : kk);
        m14 = fmod64(u - kk * lenq, L); s0 = 0; sl = L; break;
    }
    case T_SKIP: {                                   /* beat k plays beat 2k: every other beat */
        const int64_t k = u / lenq;
        m14 = u + k * lenq; s0 = 2 * k * lenq; sl = lenq; break;
    }
    case T_SHUFFLE: {                                /* each group of 4 beats plays in a new order */
        const int64_t k = u / lenq;
        const int g = (int)(k >> 2), j = (int)(k & 3);
        uint8_t p[4]; perm4(g, p);
        s0 = ((int64_t)g * 4 + p[j]) * lenq; m14 = s0 + (u - k * lenq); sl = lenq; break;
    }
    case T_SWING: {                                  /* a beat's first three 16ths, each a triplet long */
        const int64_t k = u / lenq;
        const int64_t v = u - k * lenq;
        int64_t j = 3 * v / lenq; if (j > 2) j = 2;
        s0 = k * lenq + j * lenq / 4; m14 = s0 + v - j * lenq / 3; sl = lenq / 3; break;
    }
    default:
        if (seg0) { *seg0 = xv; *seg1 = xv; }
        return xv;
    }
    if (seg0) { *seg0 = anchor + (int32_t)(s0 >> 14); *seg1 = anchor + (int32_t)((s0 + sl) >> 14); }
    return anchor + (int32_t)(m14 >> 14);
}

static void set_anchor(void)                         /* the trick's slice: from where the tape would be now */
{
    const trick_t *t = &TRICKS[trick];
    const int64_t kb = fdiv((int64_t)(x - g0) << 14, lenq);
    const int32_t beat = g0 + (int32_t)((kb * lenq) >> 14);
    anchor = beat;
    if (t->kind == T_REPEAT && t->num < t->den) {
        const int64_t L = lenq * t->num / t->den;
        const int64_t sub = fdiv((int64_t)(x - beat) << 14, L);
        anchor = beat + (int32_t)((sub * L) >> 14);
    }
    shuffle_seed++;
}

static int16_t bar_pos(int32_t v)                    /* 0..1024 across the bar on screen */
{
    const int64_t bar = 4 * lenq;
    return (int16_t)((fmod64((int64_t)(v - g0) << 14, bar) * 1024) / bar);
}

static void stop(void) { active = 0; cur_off = 0; watch = 0; d_lit0 = -1; if (n_jumps || fail) report = 1; }

static void tc_block(void)
{
    const int32_t p = TAPE_POS_Q6 >> 6;
    const int32_t adv = (int32_t)(TAPE_SPEED >> 21);
    if (start_req) {
        start_req = 0;
        if (!active) {
            op1_beat_t b; op1_beat_clock(&b);
            if (b.len > 0 && adv > 0 && op1_tape_transport() == OP1_TAPE_PLAYING) {
                lenq = b.len;
                const int32_t to_next = (int32_t)(((int64_t)b.next * adv) >> 20);   /* tape samples to the next beat */
                x = p; g0 = p + to_next - (int32_t)(lenq >> 14);
                cur_off = 0; watch = 0; active = 1; seen_seq = (uint8_t)(want_seq - 1);
                err_lo = 0x7FFFFFFF; err_hi = -0x7FFFFFFF; n_jumps = 0; fail = 0;
            }
        }
    }
    if (!active) return;
    if (op1_tape_transport() != OP1_TAPE_PLAYING || adv <= 0 || op1_tape_stefan()) { fail |= 1; stop(); return; }
    if (watch) {                                     /* the last locate: find the block where it shows */
        const int32_t d = p - prev;
        if (d < adv - 8 || d > adv + 8) {
            const int32_t raw = p - target;
            const int32_t err = raw - (tc_bias + (watch - tc_lat) * adv);
            if (err < err_lo) err_lo = err;
            if (err > err_hi) err_hi = err;
            tc_lat = watch; tc_bias = raw; watch = 0;
        } else if (++watch > 8) { fail |= 4; watch = 0; }
    }
    prev = p;
    if (want_seq != seen_seq) {                      /* a new trick (or s6 let go): it starts from here */
        seen_seq = want_seq; cur_want = want;
        trick = cur_want < 0 ? 0xFF : (uint8_t)cur_want;
        if (cur_want >= 0) set_anchor();
    }
    if (!watch) {
        const int32_t xl = x + tc_lat * adv;         /* where a locate issued now shows: that block, its last sample */
        const int32_t xe = xl + adv - 1;
        const int32_t off = cur_want < 0 ? 0 : xe - material(xe, 0, 0);
        if (off != cur_off) {
            const int32_t t = wrap_loop(xl - off) - tc_bias;
            if (t >= 0 && op1_tape_pos_set(t) == 0) { target = t; watch = 1; cur_off = off; n_jumps++; }
        } else if (cur_want < 0) { stop(); return; }
    }
    if (cur_want >= 0) {                             /* the screen */
        int32_t s0, s1; const int32_t m = material(x, &s0, &s1);
        const int16_t l0 = bar_pos(s0);
        d_head = bar_pos(m); d_lit1 = (int16_t)(l0 + ((((int64_t)(s1 - s0)) << 14) * 1024) / (4 * lenq)); d_lit0 = l0;
    } else d_lit0 = -1;
    x += adv;                                        /* unwrapped: a tape loop wraps only the locates (wrap_loop) */
}

/* ---- main loop: the pop-up ---- */
static uint8_t shown_seq;
static char *put_s(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static char *put_i(char *o, int32_t v)
{
    char t[12]; int n = 0; uint32_t u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0) *o++ = '-';
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *o++ = t[--n];
    return o;
}
static void tc_service(void)
{
    const uint8_t s = want_seq; const int8_t w = want;
    if (s != shown_seq) { shown_seq = s; if (w >= 0) op1_toast(TRICKS[w].name); }
    if (report) {                                    /* only if a locate went wrong: the numbers for Tim's photo */
        report = 0;
        if (fail || err_lo != 0 || err_hi != 0) {
            char t[48], *o = t;
            o = put_s(o, "s6 jumps "); o = put_i(o, n_jumps);
            if (err_hi >= err_lo) { o = put_s(o, " err"); o = put_i(o, err_lo); o = put_s(o, ".."); o = put_i(o, err_hi); }
            o = put_s(o, " lat"); o = put_i(o, tc_lat); o = put_s(o, " b"); o = put_i(o, tc_bias);
            if (fail) { o = put_s(o, " f"); o = put_i(o, fail); }
            *o = 0; op1_toast(t);
        }
    }
}
static void tc_event(int id, int32_t arg) { (void)arg; if (id == OP1_EV_SERVICE) tc_service(); }

/* ---- the tape screen: the slice bar above the tracks (as approved in test/mock_s6) ---- */
static const uint8_t c_lit[4] = { 0xB0, 0xB0, 0xBC, 0xFF }, c_beat[4] = { 0x72, 0x72, 0x7A, 0xFF },
                     c_tick[4] = { 0x4B, 0x4B, 0x53, 0xFF }, c_head[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
#define BAR_X0 24
#define BAR_W  272
#define BAR_Y  110
static void tc_line(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, const uint8_t *c)
{
    op1_pt a = { x0, y0 }, b = { x1, y1 };
    op1_raster_line(r, &a, &b, w, c);
}
static void tc_draw(void)
{
    const int16_t l0 = d_lit0, l1 = d_lit1, h = d_head;
    if (l0 < 0 || op1_tape_stefan()) return;
    void *r = op1_raster();
    for (int i = 0; i <= 16; i++) {
        const int32_t xq = OP1_Q10(BAR_X0) + OP1_Q10(BAR_W) * i / 16, hh = i % 4 ? OP1_Q10(2.5) : OP1_Q10(5);
        tc_line(r, xq, OP1_Q10(BAR_Y) - hh, xq, OP1_Q10(BAR_Y) + hh, 0x4CC, i % 4 ? c_tick : c_beat);
    }
    int32_t a = l0, b = l1 > 1024 ? 1024 : l1;
    const int32_t xa = OP1_Q10(BAR_X0) + OP1_Q10(BAR_W) * a / 1024 + OP1_Q10(1.2);
    int32_t xb = OP1_Q10(BAR_X0) + OP1_Q10(BAR_W) * b / 1024 - OP1_Q10(1.2);
    if (xb < xa + OP1_Q10(1)) xb = xa + OP1_Q10(1);
    tc_line(r, xa, OP1_Q10(BAR_Y), xb, OP1_Q10(BAR_Y), OP1_Q10(4), c_lit);
    const int32_t xh = OP1_Q10(BAR_X0) + OP1_Q10(BAR_W) * h / 1024;
    tc_line(r, xh, OP1_Q10(BAR_Y - 7), xh, OP1_Q10(BAR_Y + 7), OP1_Q10(1.4), c_head);
}

static const struct op1_tape_hooks tc_hooks = { .block = tc_block, .draw = tc_draw };
static const char *const tc_claims[] = { 0 };
const op1_feature_t FEATURE_tapechop = {
    .api = OP1_FEATURE_API, .priority = 880, .name = "tapechop", .input = tc_input, .event = tc_event,
    .tape = &tc_hooks, .claims = tc_claims,
};
