/* Where a block's time goes, on the host (hub via OP1 Werkshop, 2026-12-13: Chop And Punch's cost in Tim's heavy scene).
 * Runs tc_block's stages one by one (prof_block: the same calls in the same order; checked against tc_block, the sound
 * bit for bit) in each state, and times each stage on this Mac. These are host nanoseconds, not Blackfin cycles: they
 * give the shares and the shape (mean against peak). The tape is a mock that follows locates two blocks late, the
 * input a noise "tape" every block, 120 bpm.
 *   cc -std=gnu99 -DOP1_HOST -O2 -Wall -Wextra -Wno-unused-function -Wno-deprecated-declarations \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_prof.c -o test/host_prof -lm && test/host_prof
 * CHECK=1 runs each state through tc_block too and compares the output. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles, host_chop_cycles;   /* (the second: the CPU build's) */
static int32_t pend = -1, pend_n; static long n_locates;
int op1_tape_pos_set(int32_t s) { pend = s; pend_n = 2; n_locates++; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }
static int key_of(int f) { for (int i = 0; i < 20; i++) if (KEY_FX[i] == f) return i; return -1; }
static int fxk(int f, int pressed) { return kx(key_of(f), pressed); }
static void knob(int k, int d) { op1_input in = { OP1_IN_KNOB, (uint8_t)k, 0, 0, (int16_t)d, 2, 0 }; tc_input(&in); }

static inline uint64_t now(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }
enum { ST_REC, ST_CHOP, ST_BACK, ST_WIDTH, ST_FX, ST_N };
static const char *const ST_NAME[ST_N] = { "rec+merge", "chop", "back", "width", "fx" };
static double st_sum[ST_N]; static uint64_t blk_max; static double blk_sum; static long nblk;
static int use_tc;                                    /* CHECK: through tc_block itself */
static uint32_t rs = 7;
static void feed(void)                                /* the tape's sound this block, and its head */
{
    for (int i = 0; i < 64; i++) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; host_out_l[i] = (int16_t)(rs >> 18); host_out_r[i] = (int16_t)(rs >> 2 & 0x3FFF) - 8192; }
    if (pend >= 0 && --pend_n <= 0) { host_pos_q6 = pend << 6; pend = -1; } else host_pos_q6 += 64 << 6;
}
static void prof_block(int timed)                     /* tc_block, stage by stage (the host branch: no CYCLES) */
{
    uint64_t t[ST_N + 1];
    t[0] = now();
    blk_count++;
    if (snap_seq != seen_seq) {
        seen_seq = snap_seq;
        const volatile uint8_t *a = (const volatile uint8_t *)&snaps[snap_i]; uint8_t *b = (uint8_t *)&cur;
        for (unsigned k = 0; k < sizeof cur; k++) b[k] = a[k];
        lv_fx = cur.fx; lv_fx2 = cur.fx2; lv_tr = cur.tracks; lv_tr2 = cur.tracks2;
    }
    if (page_left) cur.on = 0;
    const int32_t p = TAPE_POS_Q6 >> 6;
    const int32_t adv = (int32_t)(TAPE_SPEED >> 21);
    rec_block(adv); merge();
    t[1] = now(); chop_block(p, adv);
    t[2] = now(); back_run();
    t[3] = now(); width_run();
    t[4] = now(); fx_block(adv);
    t[5] = now();
    fx_over = 0;                                      /* (host_cycles 0: the guard's else) */
    if (!timed) return;
    for (int s = 0; s < ST_N; s++) st_sum[s] += (double)(t[s + 1] - t[s]);
    const uint64_t d = t[ST_N] - t[0]; blk_sum += (double)d; if (d > blk_max) blk_max = d; nblk++;
}
static uint64_t outsum;
static void run(int n, int timed)
{
    for (int b = 0; b < n; b++) {
        feed();
        if (use_tc) tc_block(); else prof_block(timed);
        for (int i = 0; i < 64; i++) outsum = outsum * 1000003u + (uint16_t)host_out_l[i] * 31u + (uint16_t)host_out_r[i];
    }
}
static void reset_stats(void) { memset(st_sum, 0, sizeof st_sum); blk_max = 0; blk_sum = 0; nblk = 0; n_locates = 0; }
static void prof_report(const char *name)
{
    printf("%-34s mean %6.0f ns  max %6llu ns |", name, blk_sum / nblk, (unsigned long long)blk_max);
    for (int s = 0; s < ST_N; s++) printf(" %s %5.0f", ST_NAME[s], st_sum[s] / nblk);
    printf(" | locates/1000 blk %.1f\n", n_locates * 1000.0 / nblk);
}
static int NB = 40000;
static void state(int k)                              /* set up state k from a fresh s6 (keys as a player would) */
{
    switch (k) {
    case 0: break;                                    /* s6 off */
    case 1: key(K_S6, 1); key(K_S6, 0); break;         /* latched on, the juggler, nothing held */
    case 2: case 3: case 4: case 5:
        key(K_S6, 1); key(K_S6, 0); run(4, 0);
        kx(2, 1); kx(5, 1); kx(9, 1);                 /* 3 chops at 1/16, held */
        if (k == 3) knob(3, -16 * 1024);              /* width: a quarter off the end */
        if (k == 4) kx(J_BACK, 1);
        if (k == 5) { kx(J_BACK, 1); knob(3, -16 * 1024); }
        break;
    default: {                                        /* FX mode, one effect held (k - 6: the effect, -1 none) */
        key(K_S6, 1); key(K_S6, 0); run(4, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); run(4, 0);
        static const int8_t FXS[] = { -1, FX_GATE, FX_TREM, FX_FILTER, FX_COMB, FX_RING, FX_FORMANT, FX_GHOST, FX_THROW, FX_CRUNCH };
        const int f = FXS[k - 6]; if (f >= 0) fxk(f, 1);
    }
    }
}
static const char *const SNAME[] = { "s6 off", "s6 on, juggler, nothing held", "3 chops 1/16", "3 chops + width", "3 chops + Back",
    "3 chops + Back + width", "FX mode, nothing held", "FX Gate", "FX Trem", "FX Filter", "FX Comb", "FX Ring", "FX Mouth", "FX Ghost",
    "FX Echo", "FX Crunch" };
#define NS (int)(sizeof SNAME / sizeof SNAME[0])
int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    static int16_t mem[408 * 512]; tc_echo.ptr = mem; tc_echo.size = sizeof mem;
    { op1_beat_t *bt = host_beat(); bt->len = (int64_t)22050 << 14; bt->next = 0; }
    const int check = getenv("CHECK") != 0;
    const char *only = getenv("ONLY"); if (getenv("NBLK")) NB = atoi(getenv("NBLK"));
    for (int k = 0; k < NS; k++) {
        if (only && atoi(only) != k) continue;
        uint64_t sums[2] = { 0, 0 };
        for (int pass = 0; pass < (check ? 2 : 1); pass++) {
            use_tc = pass;
            /* a fresh plugin each state: the statics as at load, the pool's memory and the beat clock kept */
            pid_t pid = fork();
            if (pid == 0) {
                host_pos_q6 = 0; outsum = 0; run(400, 0);   /* booted, the tape playing */
                state(k); run(300, 0); reset_stats(); run(NB, 1);
                if (check) { printf("%016llx\n", (unsigned long long)outsum); fflush(stdout); _exit(0); }
                prof_report(SNAME[k]); fflush(stdout);
#ifdef COV
                exit(0);                      /* (a coverage build writes its counts at exit) */
#endif
                _exit(0);
            }
            int st; waitpid(pid, &st, 0);
            (void)sums;
        }
    }
    return 0;
}
