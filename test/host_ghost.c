/* Ghost 0.23 against 0.22 (Tim: "lighter Ghost"; the same sound): 0.22's per-sample ghost_run, copied below with its own
 * state (rf_*), and 0.23's on the same blocks. Random sends and none (long enough for the tail to end and wipe), quiet
 * and full-scale input (the clips), orange and the fade's gain changing: every block's output and, at the end, both
 * rings must match exactly.
 *   cc -std=gnu99 -DOP1_HOST -O1 -fsanitize=address,undefined -Wall -Wextra -I test/mock/harness -I test/mock -I $SDK \
 *      -I chopunch test/host_ghost.c -o test/host_ghost -lm && test/host_ghost */
#include <stdio.h>
#include <string.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles, host_chop_cycles;
int op1_tape_pos_set(int32_t s) { (void)s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }   /* 0.26: no saved row */
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];

/* ---- 0.22's Ghost (chopunch.c 0.22, the state renamed rf_; its memory its own here) ---- */
static int16_t rf_buf[GH_WORDS * 2], rf_l[64], rf_r[64];
static int16_t *rf_mem(void) { return rf_buf; }
static int16_t *rf_ap[3], *rf_ln[4]; static int32_t rf_apw[3], rf_w[4], rf_lp[4], rf_hp, rf_lo;
static int32_t rf_live; static uint32_t rf_ph[2]; static uint8_t rf_init; static uint32_t rf_wipe;
static void rf_reset(void)
{
    for (int k = 0; k < 3; k++) rf_apw[k] = 0;
    for (int j = 0; j < 4; j++) { rf_w[j] = 0; rf_lp[j] = 0; }
    rf_hp = rf_lo = 0;
}
static void rf_clear(void) { if (rf_mem()) { rf_wipe = GH_WORDS; rf_reset(); } }
#ifndef __clang__
__attribute__((optimize("no-tree-loop-distribute-patterns")))   /* plain stores, not a memset kennel doesn't export */
#endif
static int rf_wiping(int16_t *m)                      /* 1 while this block went to the wipe */
{
    if (!rf_wipe) return 0;
    const uint32_t n = rf_wipe < GH_WIPE ? rf_wipe : GH_WIPE;
    uint32_t *w = (uint32_t *)m + (rf_wipe - n);
    for (uint32_t i = 0; i < n; i++) w[i] = 0;
    rf_wipe -= n;
    return 1;
}
static void rf_run(int32_t send, int32_t duck)    /* send 0..32767; duck: the dry's gain while held (Q15) */
{
    int16_t *m = rf_mem(); if (!m) return;
    if (!rf_init) {
        int16_t *q = m;
        for (int k = 0; k < 3; k++) { rf_ap[k] = q; q += GH_AP[k]; }
        for (int j = 0; j < 4; j++) { rf_ln[j] = q; q += GH_N[j] + GH_MOD; }
        rf_reset(); rf_wipe = 0; rf_init = 1;
    }
    if (rf_wiping(m)) return;
    const int gk = kv[FX_GHOST];
    if (send) rf_live = (gk + 1) * 66150;              /* 1.5 times its decay after the last send: under -80 dB */
    if (rf_live <= 0) return;
    const int32_t d0 = ((GH_N[0] + GH_MOD / 2) << 8) + ((sinq(rf_ph[0] >> 16) * 9) >> 7);   /* +-9 samples, Q8 */
    const int32_t d2 = ((GH_N[2] + GH_MOD / 2) << 8) + ((sinq(rf_ph[1] >> 16) * 9) >> 7);
    rf_ph[0] += 3116530u; rf_ph[1] += 2306232u;        /* 0.5 Hz, 0.37 Hz */
    for (int i = 0; i < 64; i++) {
        int32_t s = 0;                                 /* nothing sent: nothing in (no rounding's DC either) */
        if (send) {
            s = mul16((rf_l[i] + rf_r[i]) >> 1, send) >> 15;
            rf_hp += ((s * 128 - rf_hp) * 171) >> 12; s -= rf_hp >> 7;    /* 300 Hz .. (Q7: no DC left) */
            rf_lo += ((s - rf_lo) * 11397) >> 15; s = sat16(rf_lo);       /* .. 3 kHz */
        } else rf_hp = rf_lo = 0;
        for (int k = 0; k < 3; k++) {                  /* allpasses, g 0.625 */
            int16_t *b = rf_ap[k]; const int32_t z = b[rf_apw[k]];
            const int32_t v = s - ((z * 20480) >> 15);
            b[rf_apw[k]] = sat16(v); s = sat16(z + ((v * 20480) >> 15));
            if (++rf_apw[k] >= GH_AP[k]) rf_apw[k] = 0;
        }
        int32_t o[4];
        for (int j = 0; j < 4; j++) {
            const int32_t S = GH_N[j] + GH_MOD; const int16_t *b = rf_ln[j];
            int32_t v;
            if (!(j & 1)) {                            /* lines 0 and 2 wander: read between two samples */
                const int32_t d = j ? d2 : d0, di = d >> 8, fr = d & 255;
                int32_t ra = rf_w[j] - di; if (ra < 0) ra += S;
                int32_t rb = ra - 1; if (rb < 0) rb += S;
                v = lerp8(b[ra], b[rb], fr);
            } else { int32_t ra = rf_w[j] - GH_N[j]; if (ra < 0) ra += S; v = b[ra]; }
            rf_lp[j] += (mul16(v, 9830) - mul16(rf_lp[j], 9830) + 16384) >> 15;   /* 2.5 kHz: darker each time round
                                                      * (it stays between its inputs: 16 bits) */
            o[j] = rf_lp[j];
        }
        const int32_t a = o[0] + o[1], bb = o[0] - o[1], c = o[2] + o[3], e = o[2] - o[3];
        const int32_t f[4] = { (a + c) >> 1, (bb + e) >> 1, (a - c) >> 1, (bb - e) >> 1 };   /* Hadamard / 2 */
        const int32_t in4 = s >> 1;
        for (int j = 0; j < 4; j++) {
            rf_ln[j][rf_w[j]] = sat16(in4 + ((f[j] * GH_G[gk][j] + 16384) >> 15));   /* rounded: no creeping DC */
            if (++rf_w[j] >= GH_N[j] + GH_MOD) rf_w[j] = 0;
        }
        const int32_t wl = ((o[0] + o[2]) * gh_gain) >> 15, wr = ((o[1] + o[3]) * gh_gain) >> 15;
        rf_l[i] = sat16((mul16(rf_l[i], duck) >> 15) + ((wl * GHOST_WET) >> 14));   /* |wl| < 2^16: fits */
        rf_r[i] = sat16((mul16(rf_r[i], duck) >> 15) + ((wr * GHOST_WET) >> 14));
    }
    rf_live -= 64;
    if (rf_live <= 0) rf_clear();
}


static uint32_t rnd = 12345;
static uint32_t rn(void) { rnd = rnd * 1664525u + 1013904223u; return rnd >> 8; }
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    int bad = -1, wipes = 0, clips = 0, wraps[7] = { 0 }; int32_t send = 0, amp = 0; int16_t ph = 0;
    for (int blk = 0; blk < 40000; blk++) {
        const uint32_t w0 = gh_wipe;
        if (blk % 97 == 0) {                          /* a new stretch: what's sent, how loud, orange, the gain */
            const uint32_t r = rn();
            send = r % 5 == 0 ? 0 : r % 5 == 1 ? 32767 : (int32_t)(rn() % 32768);
            amp = rn() % 4 == 0 ? 32767 : (int32_t)(rn() % 20000);
            if (rn() % 3 == 0) kv[FX_GHOST] = (uint8_t)(rn() % 10);
            gh_gain = rn() % 4 == 0 ? (int32_t)(rn() % 32768) : 32767;
        }
        if (blk >= 11990 && blk < 14400) { send = blk < 12000 ? 32767 : 0; kv[FX_GHOST] = 0; }   /* the tail ends (1,034 blocks
                                                      * on): its wipe, then it rings again */
        if (blk >= 30000 && blk < 30400) gh_gain = gh_gain > 2048 ? gh_gain - 2048 : 0;   /* s6 up's fade, then its cut */
        if (blk == 30020) { gh_live = rf_live = 0; gh_clear(); rf_clear(); }
        for (int i = 0; i < 64; i++) {
            int32_t v = amp == 32767 ? (((ph += 1500) & 0x4000) ? 32767 : -32768) : (int32_t)(rn() % (2 * (uint32_t)amp + 1)) - amp;
            host_out_l[i] = rf_l[i] = (int16_t)v; v = amp == 32767 ? -v - 1 : (int32_t)(rn() % (2 * (uint32_t)amp + 1)) - amp;
            host_out_r[i] = rf_r[i] = (int16_t)v;
        }
        const int32_t duck = send ? 32767 - (send >> 1) : 32767;
        ghost_run(send, duck); rf_run(send, duck);
        if (gh_wipe > w0) wipes++;
        for (int i = 0; i < 64; i++) if (host_out_l[i] == 32767 || host_out_l[i] == -32768) clips++;
        for (int k = 0; k < 3; k++) if (gh.apw[k] < 64) wraps[k]++;
        for (int j = 0; j < 4; j++) if (gh.w[j] < 64) wraps[3 + j]++;
        if (bad < 0 && (memcmp(host_out_l, rf_l, sizeof rf_l) || memcmp(host_out_r, rf_r, sizeof rf_r) || gh_live != rf_live || gh_wipe != rf_wipe
                        || memcmp(gh.lp, rf_lp, sizeof rf_lp) || memcmp(gh.w, rf_w, sizeof rf_w) || memcmp(gh.apw, rf_apw, sizeof rf_apw)
                        || gh.hp != rf_hp || gh.lo != rf_lo || gh.ph[0] != rf_ph[0] || gh.ph[1] != rf_ph[1])) bad = blk;
    }
    CHECK(bad < 0, "0.23's Ghost differs from 0.22's from block %d", bad);
    CHECK(!memcmp(gh_buf, rf_buf, sizeof rf_buf), "the rings differ at the end");
    CHECK(wipes >= 2 && clips > 1000, "covered: %d wipes, %d clipped samples", wipes, clips);
    for (int k = 0; k < 7; k++) CHECK(wraps[k] > 10, "ring %d wrapped %d times", k, wraps[k]);
    printf("%s\n", fails ? "FAILED" : "ghost: 0.23 bit for bit 0.22 (40,000 blocks: sends and none, clips, orange, gains, tails and wipes, every ring wrapping)");
    return fails != 0;
}
