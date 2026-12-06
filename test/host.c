/* Host test of ttprobe's beat-synced jump: a model tape whose locate shows LAT blocks later.
 * cc -std=gnu99 -DOP1_HOST -I $SDK test/host.c -o test/host && test/host */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../ttprobe/ttprobe.c"

int32_t host_pos_q6, host_speed = 64 << 21, host_transport = OP1_TAPE_PLAYING;
uint8_t host_shift, host_flag[3];
int32_t host_break_q6, host_chop_len_q6;
static int lat_model = 1, pending, stefan;
static int lead, fresh = 1;   /* lead: the head reads this far past the block start (the OP-1: 64); fresh: unlearned */
static int32_t pend_target;
static char last_toast[64];

int op1_tape_pos_set(int32_t s) { pending = lat_model; pend_target = s; return 0; }
int op1_tape_transport(void) { return host_transport; }
int op1_tape_stefan(void) { return stefan; }
static int h_lp_on; static int32_t h_lp_in, h_lp_out;
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = h_lp_on; *in = h_lp_in; *out = h_lp_out; return h_lp_on; }
void op1_toast(const char *t) { strncpy(last_toast, t, 63); }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* run: tape at head0, beat grid: beats at output times phase + k * L */
static void run(int lat, int32_t head0, int32_t phase, int32_t bpm10)
{
    lat_model = lat; pending = 0;
    const int32_t L = (int32_t)(26460000LL / bpm10);          /* samples a beat (44.1 kHz) */
    int64_t head = head0, t = 0;
    host_pos_q6 = (int32_t)((head + lead) << 6);
    if (fresh) { jt_lat = 1; jt_bias = 0; }
    jt_live = 0;
    host_shift = 1; tt_key(K_S6, 1, 1); host_shift = 0;
    int hits = 0; int64_t first_hit = -1; int bad = 0;
    for (int blk = 0; blk < 4000; blk++) {
        host_pos_q6 = (int32_t)((head + lead) << 6);
        op1_beat_t *b = host_beat();
        b->len = L << 14;
        int64_t into = ((t - phase) % L + L) % L;
        b->next = (int32_t)((into == 0 ? 0 : L - into) << 14);
        b->step = 0x100000; b->follows_tape = 0; b->tape_pos = (int32_t)head;
        tt_block();
        /* this block plays head .. head + 63 at output times t .. t + 63: is jt_start in it after a jump? */
        const int64_t js = jt_start - lead;                        /* the beat's start on the tape */
        if (jt_live && jt_jumps > 0 && head <= js && js < head + 64 && blk > 0) {
            int64_t when = t + (js - head);                   /* output time the beat's start sounds again */
            int64_t off = ((when - phase) % L + L) % L;
            if (off > L / 2) off -= L;
            if (jt_jumps > 1 || !fresh || (lat == 1 && !lead)) { if (off != 0) bad++; }  /* a fresh first jump calibrates */
            hits++; if (first_hit < 0) first_hit = when;
        }
        head += 64; t += 64;
        if (pending && --pending == 0) head = pend_target;
    }
    tt_key(K_S6, 0, 1);
    int64_t land = -1;
    for (int blk = 4000; blk < 4020; blk++) {                     /* after release: the slip jump */
        host_pos_q6 = (int32_t)((head + lead) << 6);
        tt_block();
        if (land < 0 && jt_slipped) {                                 /* against never pressed */
            int64_t ideal = head0 + 64LL * blk;
            if (h_lp_on) while (ideal >= h_lp_out) ideal -= h_lp_out - h_lp_in;
            land = head - ideal;
        }
        head += 64; t += 64;
        if (pending && --pending == 0) head = pend_target;
    }
    tt_service();
    CHECK(land == 0, "slip lands %lld off", (long long)land);
    CHECK(jt_slipped && jt_slip_err == 0, "slip err %d", (int)jt_slip_err);
    if (!fresh) CHECK(jt_err_lo == 0 && jt_err_hi == 0, "learned: err %d..%d", (int)jt_err_lo, (int)jt_err_hi);
    printf("lead %d lat %d head0 %d phase %d bpm %d.%d: jumps %d hits %d off-grid %d | %s\n", lead, lat, head0, phase,
           bpm10 / 10, bpm10 % 10, (int)jt_jumps, hits, bad, last_toast);
    CHECK(jt_jumps >= 7, "too few jumps");
    CHECK(bad == 0, "off grid");
    CHECK(jt_meas_lat == lat, "latency measured %d", (int)jt_meas_lat);
    CHECK(!(jt_fail & ~0), "fail flags %d", (int)jt_fail);
}

int main(void)
{
    const int32_t heads[] = { 1000, 44100 * 7 + 13, 500000 };
    const int32_t phases[] = { 0, 17, 9001 };
    const int32_t bpms[] = { 1200, 1337, 900, 1745 };
    for (lead = 0; lead <= 64; lead += 64)
        for (int lat = 1; lat <= 3; lat++)
            for (int h = 0; h < 3; h++) for (int p = 0; p < 3; p++) for (int b = 0; b < 4; b++) {
                fresh = 1; run(lat, heads[h], phases[p], bpms[b]);
                fresh = 0; run(lat, heads[h], phases[p], bpms[b]);   /* a second hold: learned, every jump on the grid */
            }
    fresh = 1;
    lead = 0;
    h_lp_on = 1; h_lp_in = 900; h_lp_out = 900 + 4 * 22050 + 123;    /* a loop round the press: ideal wraps */
    run(1, 1000, 0, 1200); run(2, 1000, 17, 1337);
    h_lp_on = 0;
    { /* stock s6 alone: the head stays 1000 samples behind -> drift -1000 (22 ms) */
      int64_t head = 5000; host_pos_q6 = (int32_t)(head << 6);
      tt_key(K_S6, 1, 1);
      for (int i = 0; i < 100; i++) { host_pos_q6 = (int32_t)(head << 6); tt_block(); head += 64; if (i == 50) head -= 1000; }
      tt_key(K_S6, 0, 1);
      for (int i = 0; i < 12; i++) { host_pos_q6 = (int32_t)(head << 6); tt_block(); head += 64; }
      tt_service(); printf("drift: %s\n", last_toast);
      CHECK(strcmp(last_toast, "s6 off: drift -22ms") == 0, "drift text"); }
    /* stopped tape: no jumps, fail flag 1 */
    host_transport = OP1_TAPE_STOPPED; jt_reset();
    host_shift = 1; tt_key(K_S6, 1, 1); host_shift = 0; tt_block(); tt_key(K_S6, 0, 1); tt_service();
    CHECK(jt_jumps == 0 && (jt_fail & 1), "stopped"); printf("stopped: %s\n", last_toast);
    host_transport = OP1_TAPE_PLAYING;
    /* the key log: s6 down, R246's chop flag up */
    host_flag[2] = 1; host_chop_len_q6 = 5512 << 6;
    CHECK(tt_key(K_S6, 1, 1) == 0, "plain s6 must pass to R246"); tt_service(); printf("log: %s\n", last_toast);
    CHECK(strcmp(last_toast, "s6 dn sh0 b0 r0 c1 L5512") == 0, "log text");
    /* s4 break: saved head moves 44100 while held */
    host_flag[0] = 1; host_break_q6 = 1000 << 6; host_pos_q6 = 1000 << 6;
    tt_key(K_S4, 1, 1); tt_service(); host_break_q6 = 45100 << 6; host_pos_q6 = 2000 << 6;
    tt_key(K_S4, 0, 1); tt_service(); printf("break: %s\n", last_toast);
    CHECK(strncmp(last_toast, "s4 up: saved +44100 head +1000", 30) == 0, "break text");
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
