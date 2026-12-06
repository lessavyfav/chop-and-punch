/* Host test of tapechop: every trick against a reference model (doubles, written apart from the plugin's integer
 * code), the slip back in time on release, and the key-taking rule. The model tape: a locate shows LAT blocks later,
 * and the head reads LEAD samples past the block start (the OP-1: LAT 2, LEAD 64, ttprobe 0.3).
 * cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock -I $SDK test/host_tc.c -o test/host_tc */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../tapechop/tapechop.c"

int32_t host_pos_q6, host_speed = 64 << 21;
static int transport = OP1_TAPE_PLAYING, lat_model = 2, lead = 64, pending;
static int32_t pend_target;
static char last_toast[64];
int op1_tape_pos_set(int32_t s) { pending = lat_model; pend_target = s; return 0; }
int op1_tape_transport(void) { return transport; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { strncpy(last_toast, t, 63); }
static int n_lines; void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; n_lines++; }

static int fails, quiet;                             /* quiet: a warm-up run that learns the model tape */
#define CHECK(c, ...) do { if (!(c) && !quiet) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed, int mode)
{
    op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, (int16_t)mode, 0 };
    return tc_input(&in);
}

/* ---- the reference: the tape position each trick should play at ideal position x ---- */
typedef struct { int blk, trick; double x0; uint8_t seed; } ev_t;   /* trick -1: s6 let go */
static double G, L;                                  /* a beat's start, the beat length (samples, true frame) */
static double fl(double a, double b) { return floor(a / b); }
static double md(double a, double b) { return a - b * fl(a, b); }
static double ref_material(const ev_t *e, double xv)
{
    if (e->trick < 0) return xv;
    const trick_t *t = &TRICKS[e->trick];
    const double B = G + L * fl(e->x0 - G, L);
    double A = B;
    const double Lr = L * t->num / t->den;
    if (t->kind == T_REPEAT && Lr < L) A = B + Lr * fl(e->x0 - B, Lr);
    const double u = xv - A;
    if (u < 0) return xv;
    const double k = fl(u, L);
    switch (t->kind) {
    case T_REPEAT: return A + md(u, Lr);
    case T_ROLL: return A + md(u - k * L, L / pow(2, k > 3 ? 3 : k));
    case T_SKIP: return xv + k * L;
    case T_SHUFFLE: { uint8_t p[4]; uint8_t s = shuffle_seed; shuffle_seed = e->seed; perm4((int)k / 4, p); shuffle_seed = s;
                      return A + ((double)((int)k / 4 * 4 + p[(int)k % 4]) - k) * L + u; }
    case T_SWING: { const double v = u - k * L; double j = floor(3 * v / L); if (j > 2) j = 2;
                    return A + k * L + j * L / 4 + v - j * L / 3; }
    }
    return xv;
}

/* one run: press s6, play every trick key in turn, let go. Returns the worst miss (samples) outside the grace blocks */
static double run(int lat, int ld, int32_t bpm10, int32_t phase, int64_t head0, int verbose)
{
    lat_model = lat; lead = ld; pending = 0;
    const int32_t Li = (int32_t)(26460000LL / bpm10);
    L = Li;
    int64_t head = head0;
    ev_t ev[40]; int nev = 0;
    const int hold = (int)(2.3 * Li / 64);           /* blocks a trick is held: 2.3 beats */
    int sched[40][3]; int ns = 0;                    /* block, code, pressed */
    int b = 10;
    sched[ns][0] = b; sched[ns][1] = K_S6; sched[ns][2] = 1; ns++;
    b += hold;
    for (int i = 0; i < 12; i++) {
        sched[ns][0] = b; sched[ns][1] = code_of(i); sched[ns][2] = 1; ns++; b += hold;
        sched[ns][0] = b; sched[ns][1] = code_of(i); sched[ns][2] = 0; ns++; b += 3;
    }
    sched[ns][0] = b; sched[ns][1] = K_S6; sched[ns][2] = 0; ns++;
    const int end = b + 40;
    double worst = 0; int misses = 0, si = 0, press_blk = -1, rel_blk = -1;
    G = (double)head0 + phase;                       /* beats at ideal head0 + phase + k L */
    for (int blk = 0; blk < end; blk++) {
        while (si < ns && sched[si][0] == blk) {
            const int took = key(sched[si][1], sched[si][2], 2);
            CHECK(took, "key %d %d taken", sched[si][1], sched[si][2]);
            si++;
        }
        const uint8_t seq_before = seen_seq;
        host_pos_q6 = (int32_t)((head + ld) << 6);
        op1_beat_t *bt = host_beat();
        const int64_t t = head0 + 64LL * blk - head0;   /* output time = ideal - head0 */
        bt->len = Li << 14;
        const int64_t into = ((t - phase) % Li + Li) % Li;
        bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
        bt->step = 0x100000; bt->follows_tape = 0; bt->tape_pos = (int32_t)head;
        const uint8_t seed_before = shuffle_seed;
        tc_block();
        const double xt = (double)head0 + 64.0 * blk;   /* the true ideal head at this block's start */
        if (seen_seq != seq_before || (press_blk < 0 && active)) {
            if (press_blk < 0) press_blk = blk;
            ev[nev].blk = blk; ev[nev].trick = cur_want; ev[nev].x0 = xt;
            ev[nev].seed = (uint8_t)(cur_want >= 0 ? seed_before + 1 : 0); nev++;
            if (cur_want < 0) rel_blk = blk;
        }
        /* expected: the head at this block's start, as decided lat blocks ago */
        if (press_blk >= 0 && blk >= press_blk + lat) {
            const ev_t *e = 0;
            for (int k = 0; k < nev; k++) if (ev[k].blk <= blk - lat) e = &ev[k];
            int grace = 0;
            for (int k = 0; k < nev; k++) if (blk >= ev[k].blk && blk <= ev[k].blk + lat + 1) grace = 1;
            if (e) {
                double miss = 1e9, expect = 0;               /* a slice edge within a sample of the block's end may round either way */
                for (int dx = -1; dx <= 1; dx++) {
                    const double xe = xt + 63 + dx, ex = xt - (xe - ref_material(e, xe)), m = fabs((double)head - ex);
                    if (m < miss) { miss = m; expect = ex; }
                }
                if (!grace) { if (miss > 1.5) misses++; if (miss > worst) worst = miss; }
                if (verbose && miss > 1.5 && !grace) printf("  blk %d trick %d head %lld expect %.1f (ev blk %d x0 %.0f G %.0f)\n", blk, e->trick, (long long)head, expect, e->blk, e->x0, G);
            }
        }
        head += 64;
        if (pending && --pending == 0) head = pend_target - ld + ld;   /* the locate lands (true frame = target + 0) */
    }
    (void)rel_blk;
    const int64_t ideal = head0 + 64LL * end;
    CHECK(!active, "still active after release");
    CHECK(head == ideal, "slip: head %lld, never pressed %lld (lat %d lead %d bpm %d)", (long long)head, (long long)ideal, lat, ld, bpm10);
    CHECK(misses == 0, "%d blocks off (worst %.1f) lat %d lead %d bpm %d phase %d", misses, worst, lat, ld, bpm10, phase);
    return worst;
}

int main(void)
{
    /* the timing: every trick, on the model OP-1 and others; a first run learns, the second must be exact */
    const int32_t bpms[] = { 1200, 1337, 900, 1745 };
    const int32_t phases[] = { 0, 17, 9001 };
    for (int ld = 0; ld <= 64; ld += 64)
        for (int lat = 1; lat <= 3; lat++)
            for (int bi = 0; bi < 4; bi++) for (int pi = 0; pi < 3; pi++) {
                tc_lat = 2; tc_bias = 64;            /* as shipped: the OP-1's numbers */
                const int learned_already = (lat == 2 && ld == 64);
                if (!learned_already) { quiet = 1; run(lat, ld, bpms[bi], phases[pi], 100000, 0); quiet = 0; }
                run(lat, ld, bpms[bi], phases[pi], 100000 + 777 * bi, 0);
                CHECK(err_lo == 0 && err_hi == 0, "jump err %d..%d (lat %d lead %d)", (int)err_lo, (int)err_hi, lat, ld);
                CHECK(tc_lat == lat && tc_bias == ld, "learned lat %d bias %d", (int)tc_lat, (int)tc_bias);
            }
    printf("timing: %s\n", fails ? "FAILED" : "every trick on the reference, slip exact");
    tc_lat = 2; tc_bias = 64;
    /* the OP-1 out of the box: right from the first jump */
    run(2, 64, 1200, 9001, 50000, 1);
    CHECK(err_lo == 0 && err_hi == 0, "out of the box err %d..%d", (int)err_lo, (int)err_hi);
    /* the pop-up names the trick */
    key(K_S6, 1, 2); tc_service(); CHECK(strcmp(last_toast, "repeat beat") == 0, "toast %s", last_toast);
    key(code_of(7), 1, 2); tc_service(); CHECK(strcmp(last_toast, "repeat 1/16") == 0, "toast %s", last_toast);
    key(code_of(11), 1, 2); tc_service(); CHECK(strcmp(last_toast, "roll") == 0, "toast %s", last_toast);
    key(code_of(11), 0, 2); tc_service(); CHECK(strcmp(last_toast, "repeat 1/16") == 0, "back to the key still held: %s", last_toast);
    key(code_of(7), 0, 2); tc_service(); CHECK(strcmp(last_toast, "repeat beat") == 0, "s6 alone again: %s", last_toast);
    key(K_S6, 0, 2);
    /* the key rule (as ttprobe2, proven on the OP-1) */
    const int K1 = code_of(0), K2 = code_of(14), K3 = code_of(10);
    CHECK(key(K1, 1, 2) == 0, "note before s6 plays");
    CHECK(key(K_S6, 1, 2) == 1, "s6 taken on the tape screen");
    CHECK(key(K2, 1, 2) == 1, "right-octave key taken (silent)");
    CHECK(key(K1, 0, 2) == 0, "a sounding key's up must pass");
    CHECK(key(K3, 1, 2) == 1, "trick key taken");
    CHECK(key(K_S6, 0, 2) == 1, "s6 up taken");
    CHECK(key(K2, 0, 2) == 1 && key(K3, 0, 2) == 1, "taken keys' ups after s6 up are taken");
    CHECK(key(K2, 1, 2) == 0 && key(K2, 0, 2) == 0, "after: notes play again");
    CHECK(key(K_S6, 1, 3) == 1 && key(K1, 1, 3) == 1 && key(K1, 0, 3) == 1 && key(K_S6, 0, 3) == 1, "mixer");
    CHECK(key(K_S6, 1, 0) == 0 && key(K1, 1, 0) == 0 && key(K1, 0, 0) == 0 && key(K_S6, 0, 0) == 0, "synth mode: stock s6");
    /* tape stopped: s6 taken (no stock chop), nothing moves */
    for (int i = 0; i < 4; i++) tc_block();
    transport = OP1_TAPE_STOPPED; key(K_S6, 1, 2); for (int i = 0; i < 10; i++) tc_block();
    CHECK(!active, "stopped: no engine"); key(K_S6, 0, 2); transport = OP1_TAPE_PLAYING;
    /* the screen draws only while s6 is held */
    n_lines = 0; tc_draw(); CHECK(n_lines == 0, "no bar when idle");
    host_pos_q6 = 1000 << 6; key(K_S6, 1, 2); tc_block(); tc_draw(); CHECK(n_lines == 19, "bar: 17 ticks, the slice, the head (%d)", n_lines);
    key(K_S6, 0, 2); for (int i = 0; i < 10; i++) { host_pos_q6 += 64 << 6; tc_block(); }
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
