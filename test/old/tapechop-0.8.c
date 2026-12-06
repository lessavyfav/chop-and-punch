/* tapechop 0.6 (working name): our own s6 for the OP-1's tape (tapetricks/README.md, "s6 rev 3"). Tim's chop juggler
 * on s6, FX mode on Shift.
 *
 * s6 on the tape screen or the mixer (Tim, 0.6, the Shift latch rule): a tap (down and up within ~250 ms, nothing in
 * between) latches it on, a hold is momentary, and s6 again lets a latch go at once. Leaving the tape and mixer pages
 * lets it go too (OP1_EV_MODE). While it's on: the chop juggler. Keys 1..16 (low F .. second G#) are chops of the bar
 * under the head: bars of 4 beats counted from the beat the juggler first came on (the s6 press), so the chops
 * refresh every bar and keep their place in it (Tim, 0.4, as the OP-Z and OP-XY do). One chop key repeats its chop; several play one chop a step in the order pressed, on the
 * length's grid. The top 8: A 1/8, A# back (next build), B 1/4, C 8T, C# up, D 4T, D# down, E 16T. The lengths latch
 * (Tim, 0.5): a tap sets one, another replaces it, the same again goes back to 1/16; letting go of s6 clears it.
 * Chop key k plays chop k mod n (n chops of the length in a bar; at 16T, 24: the keys reach the first 16). No chop
 * key: the tape plays on.
 * Shift, with s6 on, flips to FX mode (Shift latch: a tap flips and stays, a hold flips back on release). Keys F..C
 * are 20 effects, one at a time (the last pressed wins); the top 4 keys (C# D D# E) are tracks 1..4. No track key:
 * the effect is on the whole master (tape + live synth). Track keys held: the level effects (gate, pump, trem, fade)
 * work on those tracks only, through R246's own track volumes; the others stay on the master.
 * A key belongs to the mode it was pressed in. Let go in its own mode: it lets go. Let go in the other mode: it stays
 * latched. Entering a mode lets go of that mode's latched keys that are up. Let go of s6: everything stops, the tape
 * lands where it would be (the tape keeps time), and keys still down stay silent until they come up. A key already
 * sounding when s6 went down keeps its release (R246 halts if a sounding key's release is lost: plugins/latch).
 *
 * The chop engine (audio thread, tape block hook): `x` is the head as if s6 had never been pressed. The juggler is a
 * function material(x), the tape position to play at x; where it jumps, the plugin locates the head, aimed lat blocks
 * early and bias samples back (ttprobe 0.3 on the OP-1: lat 2, bias 64, re-measured on every jump; tapechop 0.1 on
 * the OP-1, 2026-12-05: "it sounds great"). The effects run on R246's output buffers (tape + live, before the
 * metronome and the master FX), in the same hook.
 * Copyright: GPL-3.0-or-later with the OP-1 firmware permission (see the SDK's LICENSE and NOTICE). */
#include "op1_feature.h"
#include "op1_feature_tape.h"
#ifndef OP1_HOST
#include "op1_synth.h"
#endif
#include "tc_tables.h"

#ifdef OP1_HOST
extern int32_t host_pos_q6, host_speed;
extern int16_t host_out_l[64], host_out_r[64], host_vol[4];
extern uint32_t host_cycles;                          /* the test's stand-in for the effects' cycle count */
#define TAPE_POS_Q6   host_pos_q6
#define TAPE_SPEED    host_speed
#define OUT_L         host_out_l
#define OUT_R         host_out_r
#define T_VOL         host_vol
#else
#define TAPE_POS_Q6   (*(volatile int32_t *)0xFF802974)   /* playhead, 1/64 samples */
#define TAPE_SPEED    (*(volatile uint32_t *)0xFF802970)  /* samples per block = speed >> 21 (64 at normal speed) */
#define OUT_L         ((int16_t *)0xFF800D34)             /* out_l16 / out_r16: tape + live, before the metronome */
#define OUT_R         ((int16_t *)0xFF800DB4)
#define T_VOL         ((volatile int16_t *)0xFF801928)    /* the mixer's track volumes (kennel/kn_mx.c writes them too) */
#endif

/* Throw's echo: a declared pool buffer (plugin.json "bigbuf"), stereo int16 pairs; without it Throw is silent */
OP1_BIGBUF(tc_echo, 0, 192 * 1024);

#define K_S6    0x12
#define K_SHIFT 0x26
#define TAP_BLOCKS 172                                /* a Shift tap: down and up within ~250 ms, nothing between */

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

/* ---- the key map ---- */
enum { J_L8 = 16, J_BACK = 17, J_L4 = 18, J_L8T = 19, J_UP = 20, J_L4T = 21, J_DOWN = 22, J_L16T = 23 };
enum { LEN_16, LEN_8, LEN_4, LEN_8T, LEN_4T, LEN_16T };
static const uint8_t LEN_NUM[6] = { 1, 1, 1, 1, 2, 1 }, LEN_DEN[6] = { 4, 2, 1, 3, 3, 6 };   /* beats = num / den */
static const char *const LEN_NAME[6] = { "1/16", "1/8", "1/4", "8t", "4t", "16t" };
enum { FX_CLOSE, FX_THIN, FX_WAH, FX_PHASE, FX_NOLO, FX_NOHI, FX_GATE, FX_PUMP, FX_TREM, FX_WOBBLE, FX_FADE,
       FX_CRUNCH, FX_GRIT, FX_RING, FX_COMB, FX_SWAY, FX_GHOST, FX_LIFT, FX_DROP, FX_THROW, FX_N };
static const char *const FX_NAME[FX_N] = { "close", "thin", "wah", "phase", "no lo", "no hi", "gate", "pump", "trem",
    "wobble", "fade", "crunch", "grit", "ring", "comb", "sway", "ghost", "lift", "drop", "throw" };
static int fx_level(int f) { return f == FX_GATE || f == FX_PUMP || f == FX_TREM || f == FX_FADE; }   /* gain only: per track */

/* ---- key thread state ---- */
typedef struct {
    uint8_t on, mode;                                 /* s6 held; 0 juggler, 1 fx */
    uint8_t nchop, chop[16];                          /* chop keys 0..15 in press order */
    uint8_t len, order, back;                         /* order 0 press, 1 up, 2 down */
    int8_t fx;                                        /* -1 none */
    uint8_t tracks;                                   /* bit t: track t + 1 */
} snap_t;
static snap_t snaps[2];
static volatile uint8_t snap_i, snap_seq;             /* the audio and screen read snaps[snap_i] */
static volatile uint8_t s6_ours, shift_ours, start_req;
static volatile uint32_t taken;                       /* keys whose key-down we took: their key-up too */
static uint32_t owner_fx;                             /* of the taken keys: pressed in FX mode */
static uint8_t mode, shift_other;                    /* mode 0: the juggler (s6 alone), 1: FX */
static uint8_t s6_latched, s6_other, s6_down, s6_eat_up;   /* s6: latched by a tap; a key since its down; held; an up to swallow */
static uint32_t s6_t0;
static volatile uint8_t page_left;                   /* OP1_EV_MODE: not on tape or mixer (main loop sets, key thread clears) */
static uint8_t len_sel;                              /* the latched length (LEN_16: none) */
static uint32_t shift_t0;
static uint8_t ord[2][24], nord[2];                   /* each mode's latched / held keys, in press order */
static volatile uint32_t blk_count;                   /* audio blocks (the tap timer) */
static volatile int32_t lp_on, lp_in, lp_out;         /* the tape loop at the press */

static int in_set(int m, int i) { for (int k = 0; k < nord[m]; k++) if (ord[m][k] == i) return 1; return 0; }
static void set_add(int m, int i) { if (!in_set(m, i) && nord[m] < 24) ord[m][nord[m]++] = (uint8_t)i; }
static void set_del(int m, int i)
{
    int k = 0;
    for (int j = 0; j < nord[m]; j++) if (ord[m][j] != i) ord[m][k++] = ord[m][j];
    nord[m] = (uint8_t)k;
}
static void enter_mode(int m)                         /* the mode's latched keys that are up let go (a key pressed */
{                                                     /* again in the other mode belongs to that one now) */
    int k = 0;
    for (int j = 0; j < nord[m]; j++) {
        const int i = ord[m][j];
        if ((taken >> i & 1u) && (int)(owner_fx >> i & 1u) == m) ord[m][k++] = (uint8_t)i;
    }
    nord[m] = (uint8_t)k;
}
static void publish(void)
{
    snap_t *s = &snaps[snap_i ^ 1];
    s->on = s6_ours; s->mode = mode; s->nchop = 0; s->len = len_sel; s->order = 0; s->back = 0;
    s->fx = -1; s->tracks = 0;
    for (int k = 0; k < nord[0]; k++) {
        const int i = ord[0][k];
        if (i < 16) s->chop[s->nchop++] = (uint8_t)i;
        else if (i == J_UP) s->order = 1;
        else if (i == J_DOWN) s->order = 2;
        else if (i == J_BACK) s->back = 1;
    }
    for (int k = 0; k < nord[1]; k++) {
        const int i = ord[1][k];
        if (i < 20) s->fx = (int8_t)i; else s->tracks |= (uint8_t)(1u << (i - 20));
    }
    snap_i ^= 1; snap_seq++;
}
static void flip(void) { mode ^= 1; enter_mode(mode); }
static int len_of(int i)                              /* a length key's length, or -1 */
{
    return i == J_L8 ? LEN_8 : i == J_L4 ? LEN_4 : i == J_L8T ? LEN_8T : i == J_L4T ? LEN_4T : i == J_L16T ? LEN_16T : -1;
}

static void all_off(void)                             /* s6 lets go: everything stops (keys still down stay taken) */
{
    s6_ours = 0; s6_latched = 0; mode = 0; len_sel = LEN_16; nord[0] = nord[1] = 0; publish();
}
static int tc_input(const op1_input *in)              /* KeyHandler thread, before R246 and the tape hooks */
{
    if (page_left || (s6_ours && in->mode != 2 && in->mode != 3)) {   /* left the page: a latch lets go */
        page_left = 0;
        if (s6_ours) { all_off(); if (s6_down) s6_eat_up = 1; }
    }
    if (in->type != OP1_IN_KEY) return 0;
    if (in->code == K_S6) {
        if (in->pressed) {
            if (s6_ours) { if (s6_latched) { all_off(); s6_down = 1; s6_eat_up = 1; } return 1; }   /* s6 again: off */
            if ((in->mode != 2 && in->mode != 3) || op1_tape_stefan()) return 0;   /* stock elsewhere */
            int on = 0; int32_t a = 0, b = 0; op1_tape_loop_get(&on, &a, &b);
            const int32_t h = TAPE_POS_Q6 >> 6;
            lp_on = on && a <= h && h < b && b > a; lp_in = a; lp_out = b;
            s6_ours = 1; s6_down = 1; s6_latched = 0; s6_other = 0; s6_t0 = blk_count;
            mode = 0; len_sel = LEN_16; nord[0] = nord[1] = 0; start_req = 1; publish();
            return 1;
        }
        if (s6_eat_up) { s6_eat_up = 0; s6_down = 0; return 1; }
        if (!s6_down) return 0;
        s6_down = 0;
        if (!s6_ours || s6_latched) return 1;
        if (!s6_other && blk_count - s6_t0 <= TAP_BLOCKS) { s6_latched = 1; return 1; }   /* a tap: it stays on */
        all_off();                                    /* a hold: momentary */
        return 1;
    }
    if (in->code == K_SHIFT) {
        if (in->pressed) {
            if (!s6_ours) return 0;
            s6_other = 1;
            shift_ours = 1; shift_t0 = blk_count; shift_other = 0; flip(); publish();
            return 1;
        }
        if (!shift_ours) return 0;
        shift_ours = 0;
        if (s6_ours && (blk_count - shift_t0 > TAP_BLOCKS || shift_other)) { flip(); publish(); }   /* a hold: back */
        return 1;
    }
    const int i = key_index(in->code);
    if (i < 0) return 0;
    const uint32_t bit = 1u << i;
    if (in->pressed) {
        if (!s6_ours) return 0;
        taken |= bit; shift_other = 1; s6_other = 1;
        if (mode) owner_fx |= bit; else owner_fx &= ~bit;
        const int l = mode ? -1 : len_of(i);
        if (l >= 0) len_sel = (uint8_t)(len_sel == l ? LEN_16 : l);   /* a length latches: again lets it go */
        else set_add(mode, i);
        publish();
        return 1;
    }
    if (!(taken & bit)) return 0;                     /* down before s6: R246 gets its release */
    taken &= ~bit;
    if (s6_ours) {
        const int m = (owner_fx & bit) ? 1 : 0;
        if (m == mode) { set_del(m, i); publish(); }  /* in its own mode it lets go; in the other it stays latched */
    }
    return 1;
}

/* ---- audio thread: the chop juggler ---- */
static uint8_t active, seen_seq, anchored;          /* anchored: bar_a set (the juggler came on) */
static snap_t cur;                                    /* the snapshot this thread works from */
static int32_t x;                                     /* the head had s6 never been pressed, this block's start */
static int32_t g0;                                    /* a beat's start (samples, same frame as x) */
static int64_t lenq;                                  /* beat length, 1/16384 samples */
static int32_t bar_a;                                 /* the beat the juggler first came on: the bars and steps count from it */
static uint8_t seq[16], nseq;                         /* the chops to play, in play order (after the length's wrap) */
static int32_t cur_off;                               /* x - head, as planned by the locates issued so far */
static int32_t watch, prev, target;                   /* blocks since the last locate (0: none pending) */
int32_t tc_lat = 2, tc_bias = 64;                     /* the OP-1's locate: shows 2 blocks on, 64 past (re-measured) */
static volatile int32_t err_lo, err_hi, n_jumps, fail;
static volatile uint8_t report;
/* the screen: n chops in the bar; the held ones (bits), the one playing, the head 0..1024 across the bar */
static volatile int8_t d_n, d_play = -1;
static volatile uint32_t d_held;
static volatile int16_t d_head;

static int32_t wrap_loop(int32_t v)
{
    if (lp_on) while (v >= lp_out) v -= lp_out - lp_in;
    return v;
}
static int64_t fdiv(int64_t a, int64_t b) { int64_t q = a / b; return (a % b && (a < 0) != (b < 0)) ? q - 1 : q; }

static int nchops(void) { return 4 * LEN_DEN[cur.len] / LEN_NUM[cur.len]; }
static int64_t chop_len(void) { return lenq * LEN_NUM[cur.len] / LEN_DEN[cur.len]; }

static void make_seq(void)                            /* press order, or sorted by the chop's place in the bar */
{
    const int n = nchops();
    nseq = cur.nchop;
    for (int k = 0; k < nseq; k++) seq[k] = (uint8_t)(cur.chop[k] % n);
    if (cur.order)                                    /* stable insertion sort: a chop held twice plays twice in a row */
        for (int k = 1; k < nseq; k++) {
            const uint8_t v = seq[k]; int j = k - 1;
            while (j >= 0 && (cur.order == 1 ? seq[j] > v : seq[j] < v)) { seq[j + 1] = seq[j]; j--; }
            seq[j + 1] = v;
        }
}

/* the tape position to play at xv; *chop: the chop playing (-1: the tape as it is) */
static int32_t material(int32_t xv, int *chop)
{
    if (chop) *chop = -1;
    if (!nseq) return xv;
    const int64_t u = (int64_t)(xv - bar_a) << 14;    /* a whole number of samples: exact in Q14 */
    if (u < 0) return xv;
    const int64_t bq = 4 * lenq, L = chop_len();
    const int n = nchops();
    const int64_t k = u / bq, v = u - k * bq;         /* the bar under xv, and the place in it */
    int64_t j = v / L; if (j >= n) j = n - 1;         /* the step in the bar (a triplet bar's last is a hair long) */
    const int c = seq[(k * n + j) % nseq];
    if (chop) *chop = c;
    return bar_a + (int32_t)((k * bq + c * L + (v - j * L)) >> 14);   /* chop c of that bar: c == j is xv exactly */
}

static int32_t beat_floor(int32_t v) { return g0 + (int32_t)((fdiv((int64_t)(v - g0) << 14, lenq) * lenq) >> 14); }

static void stop(void) { active = 0; cur_off = 0; watch = 0; d_play = -1; if (n_jumps || fail) report = 1; }

static void chop_block(int32_t p, int32_t adv)
{
    if (start_req) { start_req = 0; anchored = 0; }   /* a new press: the juggler anchors again */
    if (!active && cur.on) {                          /* s6 on: start, and again when the tape plays after a stop */
        op1_beat_t b; op1_beat_clock(&b);
        if (b.len > 0 && adv > 0 && op1_tape_transport() == OP1_TAPE_PLAYING && !op1_tape_stefan()) {
            lenq = b.len;
            const int32_t to_next = (int32_t)(((int64_t)b.next * adv) >> 20);   /* tape samples to the next beat */
            x = p; g0 = p + to_next - (int32_t)(lenq >> 14);
            anchored = 0;
            cur_off = 0; watch = 0; active = 1; nseq = 0;
            err_lo = 0x7FFFFFFF; err_hi = -0x7FFFFFFF; n_jumps = 0; fail = 0;
        }
    }
    if (!active) return;
    if (op1_tape_transport() != OP1_TAPE_PLAYING || adv <= 0 || op1_tape_stefan()) { fail |= 1; stop(); return; }
    if (watch) {                                      /* the last locate: find the block where it shows */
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
    if (!anchored && cur.on && cur.mode == 0) { bar_a = beat_floor(x); anchored = 1; }
    make_seq();
    if (!watch) {
        const int32_t xl = x + tc_lat * adv;          /* where a locate issued now shows: that block, its last sample */
        const int32_t xe = xl + adv - 1;
        const int32_t off = cur.on ? xe - material(xe, 0) : 0;
        if (off != cur_off) {
            const int32_t t = wrap_loop(xl - off) - tc_bias;
            if (t >= 0 && op1_tape_pos_set(t) == 0) { target = t; watch = 1; cur_off = off; n_jumps++; }
        } else if (!cur.on) { stop(); return; }
    }
    if (cur.on && anchored) {                         /* the screen (the juggler's bar) */
        int c; const int32_t m = material(x, &c);
        const int n = nchops(); uint32_t h = 0;
        for (int k = 0; k < cur.nchop; k++) h |= 1u << (cur.chop[k] % n);
        d_n = (int8_t)n; d_held = h; d_play = (int8_t)c;
        const int64_t bar = 4 * lenq, v = ((int64_t)(m - bar_a) << 14) % bar;
        d_head = (int16_t)(((v < 0 ? v + bar : v) * 1024) / bar);
    }
    x += adv;                                         /* unwrapped: a tape loop wraps only the locates (wrap_loop) */
}

/* ---- audio thread: the effects ---- */
static int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
static int32_t sinq(uint32_t ph)                      /* ph: a full turn = 2^16; Q15 */
{
    const uint32_t q = (ph >> 14) & 3, f = ph & 0x3FFF;     /* quadrant, 0..16383 in it */
    const uint32_t a = q & 1 ? 0x4000 - f : f;             /* 0..16384 -> 0..256 */
    const uint32_t i = a >> 6, fr = a & 63;
    const int32_t v = SINQ[i] + (i < 256 ? ((SINQ[i + 1] - SINQ[i]) * (int32_t)fr >> 6) : 0);
    return q & 2 ? -v : v;
}
static int32_t exp2_q14(int32_t e16)                 /* 2^(e16 / 65536) in Q14, e16 in -14..1 octaves */
{
    const int32_t ip = e16 >> 16; const uint32_t fr = (uint32_t)e16 & 0xFFFF;
    const uint32_t i = fr >> 10, t = fr & 1023;
    const int32_t m = EXP2T[i] + (int32_t)(((int32_t)EXP2T[i + 1] - EXP2T[i]) * (int32_t)t >> 10);
    return ip >= 0 ? m << ip : m >> -ip;
}
static int32_t log2_q16(uint32_t v)                   /* log2 v in Q16, v >= 1; linear between octaves (< 0.09 off) */
{
    int n = 0; while (n < 31 && (v >> (n + 1))) n++;
    const uint32_t m = n >= 16 ? v >> (n - 16) : v << (16 - n);   /* 1.x in Q16 */
    return (n << 16) + (int32_t)(m - 65536);
}
/* grit's levels: a sign and 16 levels half an octave apart, -46 .. -1 dBFS (5 companded bits); quieter is 0 */
static const int16_t GRIT_LV[16] = { 160, 226, 320, 453, 640, 905, 1280, 1810, 2560, 3620, 5120, 7241, 10240, 14482, 20480, 28963 };
static const int16_t GRIT_TH[16] = { 190, 269, 381, 538, 761, 1076, 1522, 2153, 3044, 4305, 6089, 8611, 12177, 17222, 24355, 32767 };
static int32_t grit_q(int32_t v)
{
    const int32_t a = v < 0 ? -v : v;
    if (a < 113) return 0;
    int k = 0; while (k < 15 && a >= GRIT_TH[k]) k++;
    return v < 0 ? -GRIT_LV[k] : GRIT_LV[k];
}
static int32_t svf_f(int32_t fc)                      /* Chamberlin f = 2 sin(pi fc / fs), Q14, capped for stability */
{
    int32_t f = sinq((uint32_t)((int64_t)fc * 32768 / 44100)) ;   /* sin(pi fc/fs) Q15 = 2 sin Q14 */
    return f > 15000 ? 15000 : f < 1 ? 1 : f;
}
typedef struct { int32_t lo, bd; } svf_t;
static int32_t clampst(int32_t v) { return v > (1 << 26) ? (1 << 26) : v < -(1 << 26) ? -(1 << 26) : v; }
static int32_t svf(svf_t *s, int32_t x4, int32_t f, int32_t q, int32_t *hp)   /* Q4 in, low out (Q4); hp too */
{
    s->lo = clampst(s->lo + (int32_t)(((int64_t)f * s->bd) >> 14));
    const int32_t h = x4 - s->lo - (int32_t)(((int64_t)q * s->bd) >> 14);
    s->bd = clampst(s->bd + (int32_t)(((int64_t)f * h) >> 14));
    if (hp) *hp = h;
    return s->lo;
}

#define CRUNCH_G 19661                                /* crunch's level: -4.5 dB (Tim: too loud) */
#define GRIT_DRIVE 8192                               /* grit's drive into its clip, Q12 (x 2) */
#define GRIT_OUT 26214                                /* and its level after (-2 dB): about the dry loop's loudness */
#define RING_G 28500                                  /* ring's level (-1.2 dB), as loud as 0.7 on the demo loop */
#define GHOST_WET 27000                               /* ghost's level (Q14: x 1.65) */
static int8_t fx_cur = -1;                            /* the effect running (it may be fading out) */
#define FX_MAX_CYCLES 120000u                         /* an FX gets 193k a block; we stay well under */
static volatile int8_t fx_slow = -1;                  /* the effect found too slow: off until s6 is let go */
static uint8_t fx_over;
static int32_t wet;                                   /* 0..32767: the effect's share, ramps 4 blocks */
static int32_t fx_t;                                  /* samples since the effect started */
static svf_t sv[2];
static int32_t ap[2][4][2];                           /* phase: 4 allpasses a channel, x1 / y1 */
static int16_t hold[2]; static int hold_n;            /* crunch */
static uint32_t ring_ph; static int32_t ring_env;      /* ring: its phase; the input's envelope (a Q15 peak) */
static svf_t sv2[2];                                  /* no lo: the second stage */
static int32_t gr_hp[2], gr_lp[2][2];                 /* grit: its band (one-poles) */
#define COMB_N 512
static int16_t comb[2][COMB_N]; static int comb_w;
#define PS_N 4096                                     /* lift / drop: a 4096-sample window a channel (Q8 delays) */
static int16_t psb[2][PS_N]; static int ps_w; static int32_t ps_q;
static int32_t echo_w, echo_fill, echo_live, echo_gain = 32767;   /* throw */
/* per track: the volume before us, what we wrote last, ours */
static int16_t vol_base[4], vol_last[4]; static uint8_t vol_ours;

static void fx_reset(void)
{
    fx_t = 0; for (int c = 0; c < 2; c++) { sv[c].lo = sv[c].bd = 0; hold[c] = 0; }
    for (int c = 0; c < 2; c++) for (int k = 0; k < 4; k++) ap[c][k][0] = ap[c][k][1] = 0;
    hold_n = 0; ring_ph = 0; ring_env = 0; comb_w = 0; ps_w = 0; ps_q = 0;
    for (int c = 0; c < 2; c++) { sv2[c].lo = sv2[c].bd = 0; gr_hp[c] = gr_lp[c][0] = gr_lp[c][1] = 0; }
    for (int c = 0; c < 2; c++) { for (int i = 0; i < COMB_N; i++) comb[c][i] = 0; for (int i = 0; i < PS_N; i++) psb[c][i] = 0; }
}

static void vols_release(uint8_t keep)               /* give back the tracks not in keep */
{
    for (int t = 0; t < 4; t++) {
        const uint8_t b = (uint8_t)(1u << t);
        if ((vol_ours & b) && !(keep & b)) {
            if (T_VOL[t] == vol_last[t]) T_VOL[t] = vol_base[t];   /* the knob moved meanwhile: theirs stays */
            vol_ours &= (uint8_t)~b;
        }
    }
}
static void vols_set(uint8_t tracks, int32_t g)       /* g Q15: track volumes = their own x g */
{
    for (int t = 0; t < 4; t++) {
        const uint8_t b = (uint8_t)(1u << t);
        if (!(tracks & b)) continue;
        if (!(vol_ours & b)) { vol_base[t] = T_VOL[t]; vol_ours |= b; }
        else if (T_VOL[t] != vol_last[t]) vol_base[t] = T_VOL[t];  /* the knob moved: from theirs */
        vol_last[t] = (int16_t)((vol_base[t] * g) >> 15);
        T_VOL[t] = vol_last[t];
    }
}

/* a level effect's gain (Q15) at sample i of the block; Lb: beat (samples), bp: place in the beat at sample 0 */
static int32_t level_gain(int f, int32_t Lb, int64_t pos, int32_t t)
{
    switch (f) {
    case FX_GATE: {
        int32_t P = Lb / 4;                           /* 1/16 on-off */
        if (P < 128) P = 128;
        int64_t r = pos % P; if (r < 0) r += P;
        const int32_t half = P / 2, e = 44;           /* 1 ms edges */
        if (r < e) return (int32_t)(r * 32767 / e);
        if (r < half) return 32767;
        if (r < half + e) return (int32_t)(32767 - (r - half) * 32767 / e);
        return 0;
    }
    case FX_PUMP: {                                   /* ducks on every beat, back up over 60 % of it */
        int64_t r = pos % Lb; if (r < 0) r += Lb;
        if (r < 88) return (int32_t)(32767 - r * (32767 - 4915) / 88);
        const int64_t u = r * 32768 / (Lb * 6 / 10);
        if (u >= 32768) return 32767;
        return 4915 + (int32_t)(((u * u) >> 15) * (32767 - 4915) >> 15);
    }
    case FX_TREM: {                                   /* 1/8 sine, full depth */
        const int64_t P = Lb / 2 > 0 ? Lb / 2 : 1; int64_t r = pos % P; if (r < 0) r += P;
        return 16383 + (sinq((uint32_t)(r * 65536 / P) + 0xC000) >> 1);
    }
    case FX_FADE: {                                   /* out over a bar */
        const int64_t u = (int64_t)t * 32767 / (4 * (int64_t)Lb);
        const int32_t v = u > 32767 ? 0 : 32767 - (int32_t)u;
        return (int32_t)(((int64_t)v * v) >> 15);
    }
    }
    return 32767;
}

static void sway_gains(int32_t Lb, int64_t pos, int32_t *gl, int32_t *gr)   /* autopan once a beat, equal power */
{
    int64_t r = pos % Lb; if (r < 0) r += Lb;
    const int32_t pan = sinq((uint32_t)(r * 65536 / Lb));                 /* -1..1 Q15 */
    const uint32_t a = (uint32_t)(((int64_t)(pan + 32768) * 16384) >> 16); /* 0..quarter turn */
    *gl = (int32_t)(((int64_t)sinq(a + 0x4000) * 46341) >> 15); *gr = (int32_t)(((int64_t)sinq(a) * 46341) >> 15);
}
/* wobble's delay (Q8 samples) at pos: wow, a sine over 2 beats, +-4 ms (about 40 cents at 120 bpm); flutter, a sine
 * a 1/16, +-0.15 ms; around 5.8 ms, inside comb's 512 */
static int32_t wobble_delay(int32_t Lb, int64_t pos)
{
    const int64_t W = 2 * (int64_t)Lb, F = Lb / 4 > 0 ? Lb / 4 : 1;
    int64_t rw = pos % W; if (rw < 0) rw += W;
    int64_t rf = pos % F; if (rf < 0) rf += F;
    return (256 << 8) + ((sinq((uint32_t)(rw * 65536 / W)) * 176) >> 7) + ((sinq((uint32_t)(rf * 65536 / F)) * 7) >> 7);
}
static void fx_sample(int f, int32_t *l, int32_t *r, int32_t fq, int32_t aux)
{
    int32_t in[2] = { *l, *r }, out[2];
    switch (f) {
    case FX_CLOSE: case FX_NOHI:
        for (int c = 0; c < 2; c++) out[c] = svf(&sv[c], in[c] * 16, fq, 16384, 0) >> 4;
        break;
    case FX_THIN:
        for (int c = 0; c < 2; c++) { int32_t h; svf(&sv[c], in[c] * 16, fq, 16384, &h); out[c] = h >> 4; }
        break;
    case FX_NOLO:                                     /* 4 poles: two stages, Q 0.54 and 1.31 (Butterworth) */
        for (int c = 0; c < 2; c++) { int32_t h, h2; svf(&sv[c], in[c] * 16, fq, 30274, &h); svf(&sv2[c], h, fq, 12540, &h2); out[c] = h2 >> 4; }
        break;
    case FX_WAH:
        for (int c = 0; c < 2; c++) { svf(&sv[c], in[c] * 16, fq, 4096, 0); out[c] = ((sv[c].bd / 16) * 3 / 4) + in[c] / 8; }
        break;
    case FX_PHASE:                                    /* 4 first-order allpasses, aux = the coefficient (Q15) */
        for (int c = 0; c < 2; c++) {
            int32_t v = in[c];
            for (int k = 0; k < 4; k++) {                /* y = x1 + a (y1 - x): a Q14 <= 14746, |y1 - x| <= 2^17 */
                const int32_t y = ap[c][k][0] + (((aux >> 1) * (ap[c][k][1] - v)) >> 14);
                ap[c][k][0] = v; ap[c][k][1] = y > 65535 ? 65535 : y < -65535 ? -65535 : y; v = ap[c][k][1];
            }
            out[c] = (in[c] + v) >> 1;
        }
        break;
    case FX_GATE: case FX_PUMP: case FX_TREM: case FX_FADE:   /* aux: the gain (Q15) */
        for (int c = 0; c < 2; c++) out[c] = (int32_t)(((int64_t)in[c] * aux) >> 15);
        break;
    case FX_CRUNCH:                                   /* a quarter of the sample rate, 5 bits; CRUNCH_G down (Tim: too loud) */
        if (hold_n-- <= 0) { hold_n = 3; for (int c = 0; c < 2; c++) hold[c] = (int16_t)(((int32_t)(sat16(in[c]) & (int16_t)0xF800) * CRUNCH_G) >> 15); }
        out[0] = hold[0]; out[1] = hold[1];
        break;
    case FX_GRIT: {                                   /* lo-fi: a narrow band, driven, 1/6 of the sample rate, 5 companded */
        int32_t v[2];                                 /* bits; 32-bit only (0.2's Grit divided in 64 bits: too slow) */
        for (int c = 0; c < 2; c++) {
            gr_hp[c] += ((in[c] - gr_hp[c]) * 1147) >> 15;                   /* below 250 Hz: taken off */
            const int32_t b = in[c] - gr_hp[c];
            gr_lp[c][0] += ((b - gr_lp[c][0]) * 12291) >> 15;                /* above 3.3 kHz, twice */
            gr_lp[c][1] += ((gr_lp[c][0] - gr_lp[c][1]) * 12291) >> 15;
            int32_t n = (gr_lp[c][1] * GRIT_DRIVE) >> 12;                    /* drive into a cubic soft clip */
            if (n > 32767) n = 32767;
            if (n < -32767) n = -32767;
            v[c] = (n - (((((n * n) >> 15) * n) >> 15) * 10923 >> 15)) * 3 >> 1;   /* n - n^3/3, x 1.5 */
        }
        if (hold_n-- <= 0) { hold_n = 5; for (int c = 0; c < 2; c++) hold[c] = (int16_t)((grit_q(v[c]) * GRIT_OUT) >> 15); }
        out[0] = hold[0]; out[1] = hold[1];
        break;
    }
    case FX_RING: {                                   /* aux: the sine's step (a turn = 2^32) */
        const int32_t s = (sinq(ring_ph >> 16) * RING_G) >> 15; ring_ph += (uint32_t)aux;
        for (int c = 0; c < 2; c++) out[c] = (int32_t)(((int64_t)in[c] * s) >> 15);
        break;
    }
    case FX_COMB: {                                   /* aux: the delay (samples) */
        const int rd = (comb_w - aux) & (COMB_N - 1);
        for (int c = 0; c < 2; c++) {
            const int32_t y = in[c] + (comb[c][rd] * 3 >> 2);
            comb[c][comb_w] = sat16(y); out[c] = y >> 1;
        }
        comb_w = (comb_w + 1) & (COMB_N - 1);
        break;
    }
    case FX_SWAY: {                                   /* aux: the left gain, fq: the right (Q15, x sqrt 2 in) */
        const int32_t m = (in[0] + in[1]) >> 1;
        out[0] = (int32_t)(((int64_t)m * aux) >> 15); out[1] = (int32_t)(((int64_t)m * fq) >> 15);
        break;
    }
    case FX_WOBBLE: {                                 /* aux: the delay (Q8 samples), in comb's buffer */
        for (int c = 0; c < 2; c++) comb[c][comb_w] = sat16(in[c]);
        const int32_t di = aux >> 8, fr = aux & 255;
        const int a = (comb_w - di) & (COMB_N - 1), b = (a - 1) & (COMB_N - 1);
        for (int c = 0; c < 2; c++) out[c] = comb[c][a] + (((comb[c][b] - comb[c][a]) * fr) >> 8);
        comb_w = (comb_w + 1) & (COMB_N - 1);
        break;
    }
    case FX_LIFT: case FX_DROP: {                     /* two taps half a window apart, triangle crossfade */
        for (int c = 0; c < 2; c++) psb[c][ps_w] = sat16(in[c]);
        const int32_t W8 = PS_N << 8;
        for (int c = 0; c < 2; c++) {
            int32_t acc = 0;
            for (int k = 0; k < 2; k++) {
                const int32_t d = (ps_q + k * (W8 / 2)) & (W8 - 1);               /* delay, Q8 */
                const int32_t g = (((d < W8 / 2 ? d : W8 - d) >> 4) * 32767) >> 15;   /* W8 / 2 = 2^19 */
                const int32_t di = d >> 8, fr = d & 255;
                const int a = (ps_w - di) & (PS_N - 1), b = (a - 1) & (PS_N - 1);
                const int32_t v = psb[c][a] + (((psb[c][b] - psb[c][a]) * fr) >> 8);
                acc += (int32_t)(((int64_t)v * g) >> 15);
            }
            out[c] = acc;
        }
        ps_w = (ps_w + 1) & (PS_N - 1);
        ps_q += f == FX_LIFT ? -256 : 128;            /* up: the delay shrinks a sample a sample; down: grows half */
        if (ps_q < 0) ps_q += W8;
        if (ps_q >= W8) ps_q -= W8;
        break;
    }
    default: out[0] = in[0]; out[1] = in[1];
    }
    *l = out[0]; *r = out[1];
}

/* ghost (Tim: "some kind of ghosty reverb"): a dark, slow, wide reverb. A narrow band in, three diffusers, then four
 * delay lines mixed by a Hadamard matrix, darker each time round, two of them wandering a little. It lives in the last
 * 26 KB of the pool buffer (throw has the rest). Like throw, it sends while held and rings on after; s6 up fades it. */
#define GH_MOD 20
static const int16_t GH_AP[3] = { 211, 337, 563 };              /* diffusers */
static const int16_t GH_N[4] = { 2203, 2687, 3163, 3709 };      /* 50 .. 84 ms, primes */
static const int16_t GH_G[4] = { 30060, 29495, 28951, 28338 };  /* 4 s to -60 dB, before the darkening */
#define GH_LEN (211 + 337 + 563 + 2203 + 2687 + 3163 + 3709 + 4 * GH_MOD)
#define GH_BYTES ((uint32_t)(GH_LEN * 2 + 3) & ~3u)
static int16_t *gh_ap[3], *gh_ln[4]; static int32_t gh_apw[3], gh_w[4], gh_lp[4], gh_hp, gh_lo;
static int32_t gh_live, gh_gain = 32767; static uint32_t gh_ph[2]; static uint8_t gh_init;
static int16_t *gh_mem(void)
{
    if (!tc_echo.ptr || tc_echo.size < 64 * 1024) return 0;
    return (int16_t *)((uint8_t *)tc_echo.ptr + ((tc_echo.size - GH_BYTES) & ~3u));
}
static int32_t echo_cap(void) { return (int32_t)((gh_mem() ? (tc_echo.size - GH_BYTES) & ~3u : tc_echo.size) / 4); }
static void gh_clear(void)
{
    int16_t *m = gh_mem(); if (!m) return;
    for (int i = 0; i < GH_LEN; i++) m[i] = 0;
    for (int k = 0; k < 3; k++) gh_apw[k] = 0;
    for (int j = 0; j < 4; j++) { gh_w[j] = 0; gh_lp[j] = 0; }
    gh_hp = gh_lo = 0;
}
static void ghost_run(int32_t send, int32_t duck)    /* send 0..32767; duck: the dry's gain while held (Q15) */
{
    int16_t *m = gh_mem(); if (!m) return;
    if (!gh_init) {
        int16_t *q = m;
        for (int k = 0; k < 3; k++) { gh_ap[k] = q; q += GH_AP[k]; }
        for (int j = 0; j < 4; j++) { gh_ln[j] = q; q += GH_N[j] + GH_MOD; }
        gh_clear(); gh_init = 1;
    }
    if (send) gh_live = 6 * 44100;                     /* 6 s after the last send: under -80 dB */
    if (gh_live <= 0) return;
    const int32_t d0 = ((GH_N[0] + GH_MOD / 2) << 8) + ((sinq(gh_ph[0] >> 16) * 9) >> 7);   /* +-9 samples, Q8 */
    const int32_t d2 = ((GH_N[2] + GH_MOD / 2) << 8) + ((sinq(gh_ph[1] >> 16) * 9) >> 7);
    gh_ph[0] += 3116530u; gh_ph[1] += 2306232u;        /* 0.5 Hz, 0.37 Hz */
    for (int i = 0; i < 64; i++) {
        int32_t s = 0;                                 /* nothing sent: nothing in (no rounding's DC either) */
        if (send) {
            s = (((OUT_L[i] + OUT_R[i]) >> 1) * send) >> 15;
            gh_hp += ((s * 128 - gh_hp) * 171) >> 12; s -= gh_hp >> 7;    /* 300 Hz .. (Q7: no DC left) */
            gh_lo += ((s - gh_lo) * 11397) >> 15; s = sat16(gh_lo);       /* .. 3 kHz */
        } else gh_hp = gh_lo = 0;
        for (int k = 0; k < 3; k++) {                  /* allpasses, g 0.625 */
            int16_t *b = gh_ap[k]; const int32_t z = b[gh_apw[k]];
            const int32_t v = s - ((z * 20480) >> 15);
            b[gh_apw[k]] = sat16(v); s = sat16(z + ((v * 20480) >> 15));
            if (++gh_apw[k] >= GH_AP[k]) gh_apw[k] = 0;
        }
        int32_t o[4];
        for (int j = 0; j < 4; j++) {
            const int32_t S = GH_N[j] + GH_MOD; const int16_t *b = gh_ln[j];
            int32_t v;
            if (!(j & 1)) {                            /* lines 0 and 2 wander: read between two samples */
                const int32_t d = j ? d2 : d0, di = d >> 8, fr = d & 255;
                int32_t ra = gh_w[j] - di; if (ra < 0) ra += S;
                int32_t rb = ra - 1; if (rb < 0) rb += S;
                v = b[ra] + (((b[rb] - b[ra]) * fr) >> 8);
            } else { int32_t ra = gh_w[j] - GH_N[j]; if (ra < 0) ra += S; v = b[ra]; }
            gh_lp[j] += ((v - gh_lp[j]) * 9830 + 16384) >> 15;   /* 2.5 kHz: darker each time round */
            o[j] = gh_lp[j];
        }
        const int32_t a = o[0] + o[1], bb = o[0] - o[1], c = o[2] + o[3], e = o[2] - o[3];
        const int32_t f[4] = { (a + c) >> 1, (bb + e) >> 1, (a - c) >> 1, (bb - e) >> 1 };   /* Hadamard / 2 */
        const int32_t in4 = s >> 1;
        for (int j = 0; j < 4; j++) {
            gh_ln[j][gh_w[j]] = sat16(in4 + ((f[j] * GH_G[j] + 16384) >> 15));   /* rounded: no creeping DC */
            if (++gh_w[j] >= GH_N[j] + GH_MOD) gh_w[j] = 0;
        }
        const int32_t wl = ((o[0] + o[2]) * gh_gain) >> 15, wr = ((o[1] + o[3]) * gh_gain) >> 15;
        OUT_L[i] = sat16(((OUT_L[i] * duck) >> 15) + ((wl * GHOST_WET) >> 14));   /* |wl| < 2^16: fits */
        OUT_R[i] = sat16(((OUT_R[i] * duck) >> 15) + ((wr * GHOST_WET) >> 14));
    }
    gh_live -= 64;
    if (gh_live <= 0) gh_clear();
}

static void echo_run(int32_t Lb, int32_t send)       /* throw: 1/8 dotted, rings on after the key (send 0..32767) */
{
    int16_t *buf = (int16_t *)tc_echo.ptr;
    const int32_t cap = echo_cap();
    if (!buf || cap < 256) return;
    int32_t D = Lb * 3 / 4; if (D > cap - 64) D = cap - 64; if (D < 64) D = 64;
    if (send) echo_live = 12 * D;                      /* ~12 repeats after the last send: -40 dB */
    if (echo_live <= 0) { echo_fill = 0; return; }
    for (int i = 0; i < 64; i++) {
        int32_t yl = 0, yr = 0;
        if (echo_fill >= D) { int rd = echo_w - D; if (rd < 0) rd += cap; yl = buf[2 * rd]; yr = buf[2 * rd + 1]; }
        else echo_fill++;
        buf[2 * echo_w] = sat16((int32_t)(((int64_t)OUT_L[i] * send) >> 15) + (yl * 115 >> 8));
        buf[2 * echo_w + 1] = sat16((int32_t)(((int64_t)OUT_R[i] * send) >> 15) + (yr * 115 >> 8));
        if (++echo_w >= cap) echo_w = 0;
        OUT_L[i] = sat16(OUT_L[i] + (int32_t)(((int64_t)yl * echo_gain) >> 15) * 3 / 4);
        OUT_R[i] = sat16(OUT_R[i] + (int32_t)(((int64_t)yr * echo_gain) >> 15) * 3 / 4);
    }
    echo_live -= 64;
}

static uint32_t ring_step(int32_t Lb, int32_t env)   /* ring's sine: a beat / 2^k in 700..1400 Hz; loud: half an octave up */
{
    int32_t P = Lb; while (P > 63) P >>= 1;
    int32_t o = log2_q16((uint32_t)env + 1) - (8 << 16);   /* -42 dBFS and under: the base */
    if (o < 0) o = 0;
    o = o / 14;                                       /* 0 dBFS: half an octave (0.7: 1.5, Tim: too high) */
    return ((0xFFFFFFFFu / (uint32_t)P) >> 14) * (uint32_t)exp2_q14(o);
}
static int32_t sweep_t(int32_t t, int32_t bar)        /* close, thin: there over a bar, back over the next, and again */
{
    const int32_t r = t % (2 * bar);
    return r > bar ? 2 * bar - r : r;
}

static void fx_block(int32_t adv)
{
    int32_t Lb; int64_t pos;                          /* beat length; this block's place on the beat grid */
    if (active) { Lb = (int32_t)(lenq >> 14); pos = (int64_t)x - g0; }
    else {                                            /* the beat clock; if it stands still, our own count */
        static int32_t last_next = -1; static int64_t own;
        op1_beat_t b; op1_beat_clock(&b);
        Lb = b.len > 0 ? (int32_t)(b.len >> 14) : 22050;
        if (b.next != last_next) { own = (int64_t)Lb - (((int64_t)b.next * (adv > 0 ? adv : 64)) >> 20); last_next = b.next; }
        pos = own; own += 64;
    }
    if (Lb < 512) Lb = 512;
    if (!cur.on) fx_slow = -1;                         /* s6 let go: a too-slow effect may run again next time */
    const int8_t want = cur.on && cur.fx != fx_slow ? cur.fx : -1;
    if (want != fx_cur) {                              /* fade the running one out, then start the new one */
        wet -= 8192;
        if (wet <= 0 || fx_cur < 0) { wet = 0; vols_release(0); fx_cur = want; fx_reset(); }
    } else if (fx_cur >= 0 && wet < 32767 && !(fx_cur == FX_WOBBLE && fx_t < 448)) {   /* wobble: once its delay is full */
        wet += 8192; if (wet > 32767) wet = 32767;
    }
    /* throw: its echo runs on its own; s6 up fades it out */
    if (cur.on) echo_gain = 32767; else { echo_gain -= 2048; if (echo_gain <= 0) { echo_gain = 0; echo_live = 0; } }
    if (cur.on) gh_gain = 32767;
    else { gh_gain -= 2048; if (gh_gain <= 0) { gh_gain = 0; if (gh_live > 0) { gh_live = 0; gh_clear(); } } }
    echo_run(Lb, fx_cur == FX_THROW ? wet : 0);
    ghost_run(fx_cur == FX_GHOST ? wet : 0, fx_cur == FX_GHOST ? 32767 - (wet >> 1) : 32767);   /* the dry dips 6 dB */
    if (fx_cur < 0 || fx_cur == FX_THROW || fx_cur == FX_GHOST) return;
    const uint8_t tracks = cur.on ? cur.tracks : 0;
    if (fx_level(fx_cur) && tracks) {                  /* per track: R246's track volumes, once a block */
        const int32_t g = level_gain(fx_cur, Lb, pos, fx_t);
        vols_set(tracks, 32767 - (int32_t)(((int64_t)(32767 - g) * wet) >> 15));
        vols_release(tracks);
        fx_t += 64;
        return;
    }
    vols_release(0);
    int32_t fq = 0, aux = 0;                           /* once a block: the filter's f, the effect's extra */
    const int32_t bar = 4 * Lb;
    const int32_t tq = sweep_t(fx_t, bar);
    switch (fx_cur) {
    case FX_CLOSE: fq = svf_f(exp2_q14((int32_t)(-(int64_t)tq * (6 << 16) / bar)) * 8000 >> 14); break;   /* 8 kHz -> 125 Hz */
    case FX_THIN: fq = svf_f(30 * exp2_q14((int32_t)((int64_t)tq * (7 << 16) / bar - (1 << 16))) >> 13); break; /* 30 Hz -> 3.8 kHz */
    case FX_NOLO: fq = svf_f(500); break;
    case FX_NOHI: fq = svf_f(1000); break;
    case FX_WAH: {                                    /* 400 Hz .. 2.4 kHz, a triangle at 1/8 */
        const int32_t P = Lb / 2; int64_t r = pos % P; if (r < 0) r += P;
        const int32_t tri = (int32_t)(r * 2 * 65536 / P); const int32_t e = tri > 65536 ? 131072 - tri : tri;
        fq = svf_f(400 * exp2_q14((int32_t)((int64_t)e * 166 / 64 - (1 << 16))) >> 13);  /* 2^(2.6 tri) */
        break;
    }
    case FX_PHASE: {                                  /* the coefficient sweeps 0.2 .. 0.9, a sine over a bar */
        int64_t r = pos % bar; if (r < 0) r += bar;
        aux = 18022 + (int32_t)(((int64_t)sinq((uint32_t)(r * 65536 / bar)) * 11469) >> 15);
        break;
    }
    case FX_RING: {                                   /* the envelope: this block's peak, falling back over ~120 ms */
        int32_t pk = 0;
        for (int i = 0; i < 64; i++) {
            const int32_t a = OUT_L[i] < 0 ? -OUT_L[i] : OUT_L[i], b = OUT_R[i] < 0 ? -OUT_R[i] : OUT_R[i];
            if (a > pk) pk = a;
            if (b > pk) pk = b;
        }
        if (pk >= ring_env) ring_env = pk; else ring_env -= (ring_env * 395) >> 15;
        aux = (int32_t)ring_step(Lb, ring_env);
        break;
    }
    case FX_COMB: { int32_t D = Lb; while (D > 200) D >>= 1; aux = D; break; }   /* 220 .. 440 Hz */
    }
    int32_t a0 = 0, a1 = 0, b0 = 0, b1 = 0;            /* level and sway: block-rate values, ramped across the block */
    const int lv = fx_level(fx_cur), sw = fx_cur == FX_SWAY, wb = fx_cur == FX_WOBBLE;
    if (lv) { a0 = level_gain(fx_cur, Lb, pos, fx_t); a1 = level_gain(fx_cur, Lb, pos + 64, fx_t + 64); }
    if (wb) { a0 = wobble_delay(Lb, pos); a1 = wobble_delay(Lb, pos + 64); }
    if (sw) { sway_gains(Lb, pos, &a0, &b0); sway_gains(Lb, pos + 64, &a1, &b1); }
    const int32_t w0 = wet;
    for (int i = 0; i < 64; i++) {
        int32_t l = OUT_L[i], r = OUT_R[i];
        if (lv || sw || wb) { aux = a0 + (((a1 - a0) * i) >> 6); fq = b0 + (((b1 - b0) * i) >> 6); }
        fx_sample(fx_cur, &l, &r, fq, aux);
        const int32_t dl = OUT_L[i], dr = OUT_R[i];   /* 32-bit: |sat16(l) - dl| < 2^16, w0 < 2^15 */
        OUT_L[i] = (int16_t)(dl + (((sat16(l) - dl) * w0) >> 15));
        OUT_R[i] = (int16_t)(dr + (((sat16(r) - dr) * w0) >> 15));
    }
    fx_t += 64;
}

static void tc_block(void)
{
    blk_count++;
    if (snap_seq != seen_seq) {                       /* a byte copy: kennel exports no memcpy */
        seen_seq = snap_seq;
        const volatile uint8_t *a = (const volatile uint8_t *)&snaps[snap_i]; uint8_t *b = (uint8_t *)&cur;
        for (unsigned k = 0; k < sizeof cur; k++) b[k] = a[k];
    }
    if (page_left) cur.on = 0;                         /* off the page: as if s6 let go */
    const int32_t p = TAPE_POS_Q6 >> 6;
    const int32_t adv = (int32_t)(TAPE_SPEED >> 21);
    chop_block(p, adv);
#ifdef OP1_HOST
    fx_block(adv);
    const uint32_t cyc = host_cycles;
#else
    uint32_t c0, c1; __asm__ volatile ("%0 = CYCLES;" : "=d"(c0));
    fx_block(adv);
    __asm__ volatile ("%0 = CYCLES;" : "=d"(c1));
    const uint32_t cyc = c1 - c0;
#endif
    /* too slow 16 blocks running: that effect stops at once (the label says so); the others still work */
    if (fx_cur >= 0 && cyc > FX_MAX_CYCLES) {
        if (++fx_over >= 16) { fx_over = 0; fx_slow = fx_cur; fx_cur = -1; wet = 0; vols_release(0); fx_reset(); }
    } else fx_over = 0;
}

/* ---- main loop: the error report (only if a locate went wrong: the numbers for Tim's photo) ---- */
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
    if (report) {
        report = 0;
        if ((fail & ~1) || err_lo != 0 || err_hi != 0) {   /* fail 1: the tape stopped under s6, nothing wrong */
            char t[48], *o = t;
            o = put_s(o, "s6 jumps "); o = put_i(o, n_jumps);
            if (err_hi >= err_lo) { o = put_s(o, " err"); o = put_i(o, err_lo); o = put_s(o, ".."); o = put_i(o, err_hi); }
            o = put_s(o, " lat"); o = put_i(o, tc_lat); o = put_s(o, " b"); o = put_i(o, tc_bias);
            if (fail) { o = put_s(o, " f"); o = put_i(o, fail); }
            *o = 0; op1_toast(t);
        }
    }
}
static void tc_event(int id, int32_t arg)
{
    if (id == OP1_EV_SERVICE) tc_service();
    else if (id == OP1_EV_MODE && arg != 2 && arg != 3) page_left = 1;   /* off tape and mixer: let s6 go */
}

/* ---- the tape screen while s6 is held: a panel like the pop-up, its label and the chop bar; gone on release ---- */
static const uint8_t c_bg[4] = { 0, 0, 0, 0xFF }, c_frame[4] = { 0xB0, 0xB0, 0xBC, 0xFF }, c_lit[4] = { 0xB0, 0xB0, 0xBC, 0xFF },
                     c_dim[4] = { 0x60, 0x60, 0x68, 0xFF }, c_tick[4] = { 0x4B, 0x4B, 0x53, 0xFF },
                     c_head[4] = { 0xFF, 0xFF, 0xFF, 0xFF }, c_text[4] = { 0xFF, 0xFF, 0xFF, 0xFF },
                     c_fx[4] = { 0xFF, 0x5B, 0x37, 0xFF };
#define PX0 28
#define PX1 292
#define PY0 56
#define PY1 100
#define BAR_Y 90
static void tc_line(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, const uint8_t *c)
{
    op1_pt a = { x0, y0 }, b = { x1, y1 };
    op1_raster_line(r, &a, &b, w, c);
}
char tc_label[40];                                    /* the label, as last drawn (the host test reads it) */
static void make_label(const snap_t *s, char *o)
{
    if (s->mode == 0) {
        o = put_s(o, "chop "); o = put_s(o, LEN_NAME[s->len]);
        if (s->order) o = put_s(o, s->order == 1 ? " up" : " down");
        if (s->back) o = put_s(o, "  back soon");
    } else {
        o = put_s(o, "fx");
        if (s->fx >= 0) {
            o = put_s(o, " "); o = put_s(o, FX_NAME[s->fx]);
            if (s->tracks) {
                if (fx_level(s->fx)) { o = put_s(o, "  trk"); for (int t = 0; t < 4; t++) if (s->tracks >> t & 1) { *o++ = ' '; *o++ = (char)('1' + t); } }
                else o = put_s(o, "  master");
            }
            if ((s->fx == FX_THROW && !tc_echo.ptr) || (s->fx == FX_GHOST && !gh_mem())) o = put_s(o, "  no memory");
            if (s->fx == fx_slow) o = put_s(o, "  too slow");
        }
    }
    *o = 0;
}
#ifndef OP1_HOST
static uint32_t tobj[OP1_TEXT_SIZE / 4]; static uint8_t tmade, tcol; static char tshown[40];
static const int32_t ident[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
#endif
#ifndef OP1_HOST
static int streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
#endif
static void tc_draw(void)
{
    const snap_t *s = &snaps[snap_i];
    if (!s->on || page_left || op1_tape_stefan()) return;
    void *r = op1_raster();
    tc_line(r, OP1_Q10(PX0), OP1_Q10((PY0 + PY1) / 2), OP1_Q10(PX1), OP1_Q10((PY0 + PY1) / 2), OP1_Q10(PY1 - PY0), c_bg);
    tc_line(r, OP1_Q10(PX0), OP1_Q10(PY0), OP1_Q10(PX1), OP1_Q10(PY0), OP1_Q10(1), c_frame);
    tc_line(r, OP1_Q10(PX0), OP1_Q10(PY1), OP1_Q10(PX1), OP1_Q10(PY1), OP1_Q10(1), c_frame);
    tc_line(r, OP1_Q10(PX0), OP1_Q10(PY0), OP1_Q10(PX0), OP1_Q10(PY1), OP1_Q10(1), c_frame);
    tc_line(r, OP1_Q10(PX1), OP1_Q10(PY0), OP1_Q10(PX1), OP1_Q10(PY1), OP1_Q10(1), c_frame);
    make_label(s, tc_label);
#ifndef OP1_HOST
    const uint8_t col = s->mode;
    if (!tmade || tcol != col) { op1_text_ctor_a(tobj, OP1_Q10(PX0 + 9), PY0 + 6, 11, col ? c_fx : c_text, 0); tmade = 1; tcol = col; tshown[0] = 1; }
    if (!streq(tshown, tc_label)) { put_s(tshown, tc_label)[0] = 0; op1_text_set(tobj, tshown); }
    op1_text_draw(tobj, r, ident);
#endif
    if (s->mode) return;                              /* fx: the label only */
    const int n = d_n, play = d_play; const uint32_t held = d_held; const int h = d_head;
    if (n <= 0) return;
    const int32_t X0 = OP1_Q10(PX0 + 8), W = OP1_Q10(PX1 - PX0 - 16);
    for (int i = 0; i <= n; i++) {
        const int32_t xq = X0 + W * i / n;
        tc_line(r, xq, OP1_Q10(BAR_Y - 3), xq, OP1_Q10(BAR_Y + 3), 0x4CC, c_tick);
    }
    for (int c = 0; c < n; c++) {
        if (!(held >> c & 1) && c != play) continue;
        const int32_t xa = X0 + W * c / n + OP1_Q10(1.5), xb = X0 + W * (c + 1) / n - OP1_Q10(1.5);
        tc_line(r, xa, OP1_Q10(BAR_Y), xb > xa ? xb : xa + OP1_Q10(1), OP1_Q10(BAR_Y), OP1_Q10(4), c == play ? c_lit : c_dim);
    }
    const int32_t xh = X0 + W * h / 1024;
    tc_line(r, xh, OP1_Q10(BAR_Y - 6), xh, OP1_Q10(BAR_Y + 6), OP1_Q10(1.4), c_head);
}

static const struct op1_tape_hooks tc_hooks = { .block = tc_block, .draw = tc_draw };
static const char *const tc_claims[] = { 0 };
const op1_feature_t FEATURE_tapechop = {
    .api = OP1_FEATURE_API, .priority = 880, .name = "tapechop", .input = tc_input, .event = tc_event,
    .tape = &tc_hooks, .claims = tc_claims,
};
