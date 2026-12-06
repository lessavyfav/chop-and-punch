/* ttprobe: a feasibility probe for our own tape tricks (NOTES.md). Not a plugin for release.
 *
 * 1. Logs the stock trick keys. R246's tape screen key-down table (0x01A589A8, codes 0x06..0x2F at 0x018FC038) starts
 *    the tricks on s4 = 0x10 (break: saves the head in 0xFF8029C0, flag 0xFF8029CB), s5 = 0x11 (reverse, 0x1A585A8,
 *    flag 0xFF8029CC) and s6 = 0x12 (chop: a loop of beat / 4 ending at the head, 0x1A56BFC, flag 0xFF8029CD); the
 *    mixer's key-down (0x019DB7C4) starts the same three. A global key-up (0x019ACD60) ends them on any screen. This
 *    probe lets every key through to R246 and toasts, on the tape screen: the key, Shift, and which stock trick flag
 *    is set right after (b r c), with the stock chop's length in samples (L).
 *    s4 release also toasts how far the break's saved head (0xFF8029C0) moved while held and how long it was held:
 *    if it moved about as far as the time held, R246 keeps a running shadow head and the break resumes in time.
 * 2. One beat-synced jump test, Shift + s6 (taken: R246 never sees it): while held, the beat under the head repeats
 *    (beat grid from the metronome's beat clock), by op1_tape_pos_set (R246's locate) issued from the tape block hook.
 *    The jump is aimed so the head reaches the beat's start exactly when the beat ends (it lands a few samples early
 *    and plays the sound just before the beat). The first jump measures how many blocks the locate takes to show and
 *    how far off it lands; later jumps use that. On release the head slips: one more jump, aimed the same way, to where
 *    it would be had Shift + s6 never been pressed (press head + elapsed, wrapped into the tape loop the press was in).
 *    Then a toast: jumps, latency (blocks), error (samples) and slip (how far the release jump landed off, samples).
 * 3. (0.2) Stock drift: 8 blocks after s4 / s5 / s6 alone are let go, a toast of how far the head is from where it
 *    would be had the trick never been pressed (ms; 0 = R246 kept it in time), s4 with the break's saved-head move.
 * 4. (0.3) On the OP-1 (0.2, 2026-12-05) every jump showed one block late and 64 samples past its target ("lat2
 *    err64..64 slip64"): the head is read a block after the locate lands. Each jump now learns that bias and the
 *    latency, aims bias samples early, and makes up its own error on the next one (0.2 did that only once).
 * Copyright: GPL-3.0-or-later with the OP-1 firmware permission (see the SDK's LICENSE and NOTICE). */
#include "op1_feature.h"
#include "op1_feature_tape.h"

#ifdef OP1_HOST
extern int32_t host_pos_q6, host_speed, host_transport;
extern uint8_t host_shift, host_flag[3];
extern int32_t host_break_q6, host_chop_len_q6;
#define TAPE_POS_Q6   host_pos_q6
#define TAPE_SPEED    host_speed
#define SHIFT_HELD    host_shift
#define FLAG_BREAK    host_flag[0]
#define FLAG_REV      host_flag[1]
#define FLAG_CHOP     host_flag[2]
#define BREAK_Q6      host_break_q6
#define CHOP_LEN_Q6   host_chop_len_q6
#else
#define TAPE_POS_Q6   (*(volatile int32_t *)0xFF802974)   /* playhead, 1/64 samples */
#define TAPE_SPEED    (*(volatile uint32_t *)0xFF802970)  /* samples per block = speed >> 21 (64 at normal speed) */
#define SHIFT_HELD    (*(volatile uint8_t *)0x01DD7F78)
#define FLAG_BREAK    (*(volatile uint8_t *)0xFF8029CB)
#define FLAG_REV      (*(volatile uint8_t *)0xFF8029CC)
#define FLAG_CHOP     (*(volatile uint8_t *)0xFF8029CD)
#define BREAK_Q6      (*(volatile int32_t *)0xFF8029C0)   /* the break's saved head, 1/64 samples */
#define CHOP_LEN_Q6   (*(volatile int32_t *)0xFF802984)   /* the stock chop's length, 1/64 samples */
#endif

#define K_S4 0x10
#define K_S8 0x14
#define K_S6 0x12

/* ---- text: no libc ---- */
static char *put_s(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static char *put_i(char *o, int32_t v)
{
    char t[12]; int n = 0; uint32_t u;
    if (v < 0) { *o++ = '-'; u = (uint32_t)(-(v + 1)) + 1u; } else u = (uint32_t)v;
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *o++ = t[--n];
    return o;
}

/* ---- 1. key log (KeyHandler thread -> main loop) ---- */
static volatile uint8_t log_code, log_down, log_shift, log_pending;
static volatile int32_t brk_start_q6, brk_pos_q6;    /* s4 down: the saved head and the playhead */
static volatile uint32_t brk_cyc;
static volatile uint8_t brk_held, brk_report;
static volatile int32_t brk_moved, brk_ms, brk_head_moved;

static uint32_t cycles(void)
{
#ifdef OP1_HOST
    return 0;
#else
    uint32_t c; __asm__ volatile ("%0 = CYCLES;" : "=d"(c)); return c;
#endif
}

/* ---- 2. beat-synced jump (key thread arms, audio thread jumps) ---- */
static volatile uint8_t jt_on;                       /* Shift + s6 held */
static uint8_t jt_live;                              /* audio: a beat chosen */
static int32_t jt_start, jt_len;                     /* the beat being repeated, samples */
static int32_t jt_lat = 1;                           /* blocks from locate to the head showing it (measured) */
static int32_t jt_d;                                 /* samples the head runs behind the grid (the last jump's error) */
static int32_t jt_bias;                              /* (0.3) the head shows bias samples past the target (64 on the OP-1) */
static int32_t jt_watch, jt_prev, jt_target;  /* blocks since the last locate (0 = not watching) */
static volatile int32_t jt_jumps, jt_meas_lat, jt_err_lo, jt_err_hi, jt_fail;
static volatile uint8_t jt_report;
/* slip: where the head would be had the trick never been pressed (press head + elapsed), jumped to on release */
static volatile uint8_t jt_track_req, jt_slip_req;
static uint8_t jt_track, jt_slip_meas;
static int32_t jt_ideal;                             /* the head on the grid at this block's start */
static volatile int32_t lp_on, lp_in, lp_out;        /* the tape loop at the press */
static volatile int32_t jt_slip_err, jt_slipped;
/* stock drift: s4 / s5 / s6 alone, the head after release against press head + elapsed */
static volatile uint32_t blk;                        /* audio blocks */
static volatile uint8_t sd_code, sd_code_shown, sd_report, sd_req;
static volatile int32_t sd_pos, sd_check, sd_drift;
static volatile uint32_t sd_blk;

static int32_t wrap_loop(int32_t x)                  /* into the loop the press was in, if one was on */
{
    if (lp_on && lp_out > lp_in) while (x >= lp_out) x -= lp_out - lp_in;
    return x;
}

static void jt_reset(void)
{
    jt_slip_err = 0; jt_slipped = 0; jt_d = 0; jt_jumps = 0; jt_meas_lat = 0; jt_err_lo = 0x7FFFFFFF; jt_err_hi = -0x7FFFFFFF; jt_fail = 0; jt_watch = 0;
}

static void tt_block(void)                           /* audio thread, once per block */
{
    const int32_t p = TAPE_POS_Q6 >> 6;
    const int32_t adv = (int32_t)(TAPE_SPEED >> 21); /* samples a block */
    blk++;
    if (sd_req) { sd_req = 0; sd_pos = p; sd_blk = blk; }
    if (sd_check && (int32_t)(blk - (uint32_t)sd_check) >= 0) {   /* stock trick let go 8 blocks ago */
        sd_drift = p - (sd_pos + (int32_t)(blk - sd_blk) * adv);
        sd_check = 0; sd_report = 1;
    }
    if (jt_track_req) { jt_track_req = 0; jt_track = 1; jt_ideal = p; }
    if (jt_watch) {                                  /* after a locate: find the block where it shows */
        const int32_t d = p - jt_prev;
        if (d < adv - 8 || d > adv + 8) {            /* the head jumped this block */
            const int32_t lat = jt_watch;
            /* where it would be without the jump is jt_prev + adv; the locate replaced the head at a block start */
            /* (0.3) raw: how far past the target the head shows; err: how far off the grid that leaves the head */
            const int32_t raw = p - jt_target;
            const int32_t err = raw - (jt_bias + (lat - jt_lat) * adv);
            if (jt_slip_meas) {                      /* the release jump: report it, stop tracking */
                jt_slip_meas = 0; jt_track = 0; jt_slip_err = err; jt_slipped = 1; jt_watch = 0; jt_report = 1;
                jt_prev = p;
                return;
            }
            if (!jt_meas_lat) jt_meas_lat = lat;
            else if (jt_meas_lat != lat) jt_fail |= 2;   /* latency varies */
            if (err < jt_err_lo) jt_err_lo = err;
            if (err > jt_err_hi) jt_err_hi = err;
            jt_lat = lat; jt_bias = raw; jt_d = -err;     /* (0.3) every jump: learn latency and bias, make up the error */
            jt_watch = 0;
        } else if (++jt_watch > 8) {                 /* never showed */
            jt_fail |= 4; jt_watch = 0;
            if (jt_slip_meas) { jt_slip_meas = 0; jt_track = 0; jt_report = 1; }
        }
    }
    jt_prev = p;
    if (jt_track) {
        if (jt_slip_req && !jt_watch) {              /* released: to the head as if never pressed */
            jt_slip_req = 0;
            const int32_t target = wrap_loop(jt_ideal + jt_lat * adv - jt_bias);
            if (op1_tape_transport() == OP1_TAPE_PLAYING && op1_tape_pos_set(target) == 0) {
                jt_target = target; jt_watch = 1; jt_slip_meas = 1;
            } else { jt_track = 0; jt_report = 1; }
        }
        jt_ideal = wrap_loop(jt_ideal + adv);        /* the next block's start */
    }
    if (!jt_on) { jt_live = 0; return; }
    if (op1_tape_transport() != OP1_TAPE_PLAYING || adv <= 0 || op1_tape_stefan()) { jt_fail |= 1; return; }
    if (!jt_live) {                                  /* the beat under the head, from the beat clock */
        op1_beat_t b; op1_beat_clock(&b);
        if (b.len <= 0) { jt_fail |= 1; return; }
        jt_len = b.len >> 14;
        const int32_t to_next = (int32_t)(((int64_t)b.next * adv) >> 20);  /* x adv / 64, >> 14 */   /* tape samples to the next beat */
        jt_start = p + to_next - jt_len;
        if (jt_start < 0) jt_start += jt_len;
        jt_live = 1;
    }
    if (jt_watch) return;                            /* one locate at a time */
    const int32_t end = jt_start + jt_len;
    const int32_t q = p + jt_d + jt_lat * adv;       /* the head (on the grid) where a locate issued now takes effect */
    if (q <= end && end < q + adv) {                 /* the beat ends in that block */
        const int32_t target = jt_start - (end - q) - jt_bias;   /* reach jt_start exactly when the beat ends */
        if (target >= 0 && op1_tape_pos_set(target) == 0) {
            jt_target = target; jt_watch = 1; jt_jumps++; jt_d = 0;
        }
    } else if (q > end + adv) {                      /* behind (a slow start): restart on this beat */
        jt_live = 0;
    }
}

/* tape key hook: every key event before the stock code */
static int tt_key(int code, int pressed, int tape_screen)
{
    if (code == K_S6 && (jt_on || (pressed && SHIFT_HELD && tape_screen))) {   /* Shift + s6: our jump test */
        if (pressed) {
            jt_reset(); jt_on = 1; jt_slip_req = 0;
            int on = 0; int32_t in = 0, out = 0; op1_tape_loop_get(&on, &in, &out);
            const int32_t h = TAPE_POS_Q6 >> 6;
            lp_on = on && in <= h && h < out; lp_in = in; lp_out = out;
            jt_track_req = 1;
        } else { jt_on = 0; jt_slip_req = 1; }       /* the report follows the release jump */
        return 1;
    }
    if (code < K_S4 || code > K_S8) return 0;
    if (!tape_screen && pressed) return 0;
    if (code <= K_S6) {                              /* stock break / reverse / chop: measure the drift */
        if (pressed) { sd_code = (uint8_t)code; sd_check = 0; sd_req = 1; }   /* the audio thread notes the head */
        else if (code == sd_code) { sd_code_shown = sd_code; sd_code = 0; sd_check = (int32_t)(blk + 8u); if (!sd_check) sd_check = 1; }
    }
    if (code == K_S4) {
        if (pressed) { brk_held = 1; brk_cyc = cycles(); brk_pos_q6 = TAPE_POS_Q6; brk_start_q6 = -1; }
        else if (brk_held) {
            brk_held = 0;
            const int32_t s = brk_start_q6 >= 0 ? brk_start_q6 : BREAK_Q6;
            brk_moved = (BREAK_Q6 - s) >> 6;
            brk_head_moved = (TAPE_POS_Q6 - brk_pos_q6) >> 6;
            brk_ms = (int32_t)((cycles() - brk_cyc) / 400000u);
            brk_report = 1;
        }
    }
    log_code = (uint8_t)code; log_down = (uint8_t)pressed; log_shift = SHIFT_HELD != 0; log_pending = 1;
    return 0;                                        /* R246 still gets it */
}

/* main loop: the toasts */
static void tt_service(void)
{
    char t[48], *o = t;
    if (brk_held && brk_start_q6 < 0 && FLAG_BREAK) brk_start_q6 = BREAK_Q6;   /* after R246 saved it */
    if (jt_report) {
        jt_report = 0;
        o = put_s(o, "jump n"); o = put_i(o, jt_jumps);
        o = put_s(o, " lat"); o = put_i(o, jt_meas_lat);
        if (jt_jumps && jt_err_hi >= jt_err_lo) { o = put_s(o, " err"); o = put_i(o, jt_err_lo); o = put_s(o, ".."); o = put_i(o, jt_err_hi); }
        if (jt_slipped) { o = put_s(o, " slip"); o = put_i(o, jt_slip_err); }
        o = put_s(o, " b"); o = put_i(o, jt_bias);
        if (jt_fail) { o = put_s(o, " f"); o = put_i(o, jt_fail); }
        *o = 0; op1_toast(t); return;
    }
    if (sd_report) {                                 /* after the release: drift (and the break's saved head) */
        sd_report = 0; brk_report = 0; log_pending = 0;
        const int32_t c = sd_code_shown;
        o = put_s(o, "s"); o = put_i(o, c - K_S4 + 4);
        o = put_s(o, " off: drift "); o = put_i(o, sd_drift * 10 / 441); o = put_s(o, "ms");
        if (c == K_S4) { o = put_s(o, " saved+"); o = put_i(o, brk_moved * 10 / 441); o = put_s(o, "ms"); }
        *o = 0; op1_toast(t); return;
    }
    if (brk_report) {
        brk_report = 0;
        o = put_s(o, "s4 up: saved +"); o = put_i(o, brk_moved);
        o = put_s(o, " head +"); o = put_i(o, brk_head_moved);
        o = put_s(o, " ms"); o = put_i(o, brk_ms);
        *o = 0; op1_toast(t); return;
    }
    if (log_pending) {
        log_pending = 0;
        o = put_s(o, "s"); o = put_i(o, log_code - K_S4 + 4);
        o = put_s(o, log_down ? " dn" : " up");
        o = put_s(o, log_shift ? " sh1" : " sh0");
        o = put_s(o, " b"); o = put_i(o, FLAG_BREAK != 0);
        o = put_s(o, " r"); o = put_i(o, FLAG_REV != 0);
        o = put_s(o, " c"); o = put_i(o, FLAG_CHOP != 0);
        if (FLAG_CHOP) { o = put_s(o, " L"); o = put_i(o, CHOP_LEN_Q6 >> 6); }
        *o = 0; op1_toast(t);
    }
}

static const struct op1_tape_hooks tt_hooks = { .block = tt_block, .service = tt_service, .key = tt_key };
static const char *const tt_claims[] = { 0 };
const op1_feature_t FEATURE_ttprobe = {
    .api = OP1_FEATURE_API, .priority = 900, .name = "ttprobe", .tape = &tt_hooks, .claims = tt_claims,
};
