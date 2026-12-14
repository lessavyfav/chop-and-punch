/* 0.30's speed pass: the juggler's bar and step without libgcc's 64-bit divisions (bar_of, frac10, q64 in material,
 * step_at, bar_at and the head's place) against 0.29a's 64-bit code, copied here as it was. Walks of the head as the
 * audio thread makes them (a block on, the locate's place a few blocks ahead, Back's place behind, jumps, places
 * before bar_a, a new tempo, a new bar_a), at tempos from 30 to 300 bpm, every length, 2x, 1..16 chops.
 * cc -std=gnu99 -DOP1_HOST -O1 -fsanitize=address,undefined -fno-sanitize=shift -Wall -Wextra -Wno-unused-function -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_div.c -o test/host_div -lm && test/host_div */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
int op1_tape_pos_set(int32_t s) { (void)s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
int16_t host_sine[8192]; int16_t host_vel[8];
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }

/* 0.29a, as it was */
static int64_t o_chop_len(void) { return lenq * LEN_NUM[cur.len] / LEN_DEN[cur.len]; }
static int32_t o_material(int32_t xv, int *chop)
{
    if (chop) *chop = -1;
    if (!nseq) return xv;
    const int64_t u = (int64_t)(xv - bar_a) << 14;
    if (u < 0) return xv;
    const int64_t bq = 4 * lenq, L = o_chop_len();
    const int n = nchops();
    const int64_t k = u / bq, v = u - k * bq;
    int64_t j = v / L; if (j >= n) j = n - 1;
    const int c = seq[(k * n + j) % nseq];
    if (chop) *chop = c;
    int64_t w = v - j * L;
    if (cur.dbl) { const int64_t h = L >> 1; if (w >= h) w -= h; }
    return bar_a + (int32_t)((k * bq + c * L + w) >> 14);
}
static void o_step_at(int32_t xv, int32_t *b0, int32_t *b1)
{
    const int64_t u = (int64_t)(xv - bar_a) << 14, bq = 4 * lenq, L = o_chop_len();
    const int n = nchops();
    const int64_t k = u / bq, v = u - k * bq;
    int64_t j = v / L; if (j >= n) j = n - 1;
    int64_t a = k * bq + j * L, e = j + 1 < n ? a + L : (k + 1) * bq;
    if (dbl_on()) { const int64_t h = L >> 1; if (v - j * L >= h) a += h; else e = a + h; }
    *b0 = bar_a + (int32_t)((a + 16383) >> 14); *b1 = bar_a + (int32_t)((e + 16383) >> 14);
}
static void o_bar_at(int32_t xv, int32_t *s0, int32_t *s1)
{
    const int64_t bq = 4 * lenq, k = ((int64_t)(xv - bar_a) << 14) / bq;
    *s0 = bar_a + (int32_t)((k * bq + 16383) >> 14); *s1 = bar_a + (int32_t)(((k + 1) * bq + 16383) >> 14);
}
static int16_t o_head(int32_t m)
{
    const int64_t bar = 4 * lenq, v = ((int64_t)(m - bar_a) << 14) % bar;
    return (int16_t)(((v < 0 ? v + bar : v) * 1024) / bar);
}
static uint64_t rs = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)(rs >> 16); }
static long n_ok, n_bad;
static void check(int32_t xv, const char *what)
{
    int c0, c1; const int32_t m0 = o_material(xv, &c0), m1 = material(xv, &c1);
    int32_t a0 = 0, a1 = 0, e0 = 0, e1 = 0, s0 = 0, s1 = 0, t0 = 0, t1 = 0;
    o_step_at(xv, &a0, &e0); step_at(xv, &a1, &e1);
    o_bar_at(xv, &s0, &t0); bar_at(xv, &s1, &t1);
    const int16_t h0 = o_head(m0), h1 = head_of(m1);
    const int64_t L0 = o_chop_len(), L1 = chop_len();
    if (m0 != m1 || c0 != c1 || a0 != a1 || e0 != e1 || s0 != s1 || t0 != t1 || h0 != h1 || L0 != L1) {
        if (n_bad++ < 10) printf("DIFF %s xv %d bar_a %d lenq %lld len %d dbl %d nseq %d: m %d/%d c %d/%d step %d,%d/%d,%d bar %d,%d/%d,%d head %d/%d\n",
            what, xv, bar_a, (long long)lenq, cur.len, cur.dbl, nseq, m0, m1, c0, c1, a0, e0, a1, e1, s0, t0, s1, t1, h0, h1);
    } else n_ok++;
}
static void setup(double bpm)
{
    lenq = (int64_t)(44100.0 * 60.0 / bpm * 16384.0 + 0.5) + (rnd() & 1023);   /* any Q14 fraction */
    cur.len = (uint8_t)(rnd() % 6); cur.dbl = (uint8_t)(rnd() & 1);
    const int n = nchops(); cur.nchop = (uint8_t)(rnd() % 17);
    for (int k = 0; k < cur.nchop; k++) cur.chop[k] = (uint8_t)(rnd() % 16);
    cur.order = (uint8_t)(rnd() % 3); make_seq(); (void)n;
    bar_a = (int32_t)(rnd() % 4000000) - 1000000;
}
int main(void)
{
    static const double BPM[] = { 30, 40.9, 41, 60, 80.7, 103, 120, 133.7, 180, 240, 300 };
    for (int run = 0; run < 3000; run++) {
        setup(BPM[run % 11]);
        int32_t x = bar_a + (int32_t)(rnd() % 200000) - 50000;
        const int lat = 1 + (int)(rnd() % 4);
        for (int b = 0; b < 2000; b++) {             /* the block: the locate's place, the screen's, Back's, a width step */
            const int32_t xe = x + lat * 64 + 63;
            check(xe, "locate");
            check(x, "screen");
            check(x - (int32_t)(rnd() % 6000), "back");
            for (int i = 0; i < 64; i += 21) check(x + i, "inside");
            const uint32_t r = rnd() % 1000;
            if (r < 3) x += (int32_t)(rnd() % 3000000) - 1000000;   /* a jump: a resume, a hand move */
            else if (r < 5) x -= (int32_t)(rnd() % 50000);          /* a tape loop's wrap */
            else if (r < 6) bar_a = x - (int32_t)(rnd() % 100000);  /* a new bar_a (a fresh press) */
            else if (r < 7) { setup(BPM[rnd() % 11]); }               /* a new tempo, length, chops */
            else if (r < 8) lenq += (int64_t)(rnd() % 2001) - 1000;  /* the tempo alone (not in the plugin: the engine starts afresh) */
            else x += 64;
        }
        for (int i = 0; i < 2000; i++) check(bar_a + (int32_t)(rnd() % 40000000) - 20000, "far");   /* far apart, before bar_a */
        check(bar_a, "bar_a"); check(bar_a - 1, "bar_a-1");
    }
    printf("host_div: %ld places identical to 0.29a, %ld differ\n", n_ok, n_bad);
    /* 0.30, the second pass: the divisions by constants made unsigned (sdivc, smodc), the length table, put_i, the width
     * box's 32-bit product, against C's own on edges and 30 million random values */
    long h_ok = 0, h_bad = 0;
    for (int l = 0; l < 6; l++) { if (NCH[l] == 4 * LEN_DEN[l] / LEN_NUM[l]) h_ok++; else { h_bad++; printf("DIFF NCH %d\n", l); } }
    static const uint32_t D[] = { 9, 10, 12, 14, 48, 100, 1000, 3072 };
    const int32_t E[] = { 0, 1, -1, 2, -2, 11, -11, 12, -12, 13, -13, 47, 48, -48, 49, 0x7FFFFFFF, -0x7FFFFFFF, (int32_t)0x80000000, 0x40000000, -0x40000000 };
    for (unsigned di = 0; di < sizeof D / sizeof D[0]; di++) {
        const int32_t d = (int32_t)D[di];
        for (long i = 0; i < 3750000 + (long)(sizeof E / sizeof E[0]); i++) {
            const int32_t x = i < (long)(sizeof E / sizeof E[0]) ? E[i] : (int32_t)(rnd() ^ rnd() << 16) >> (rnd() % 24);
            int32_t q, m;
            switch (d) {                              /* the constant at the call, as in the plugin */
            case 9: q = sdivc(x, 9); m = smodc(x, 9); break;
            case 10: q = sdivc(x, 10); m = smodc(x, 10); break;
            case 12: q = sdivc(x, 12); m = smodc(x, 12); break;
            case 14: q = sdivc(x, 14); m = smodc(x, 14); break;
            case 48: q = sdivc(x, 48); m = smodc(x, 48); break;
            case 100: q = sdivc(x, 100); m = smodc(x, 100); break;
            case 1000: q = sdivc(x, 1000); m = smodc(x, 1000); break;
            default: q = sdivc(x, 3072); m = smodc(x, 3072); break;
            }
            if (q == x / d && m == x % d) h_ok++; else if (h_bad++ < 8) printf("DIFF sdivc %d / %d: %d %d\n", x, d, q, m);
        }
    }
    for (long i = 0; i < 2000000; i++) {
        const int32_t v = i < (long)(sizeof E / sizeof E[0]) ? E[i] : (int32_t)(rnd() ^ rnd() << 16) >> (rnd() % 31);
        char a[16], b[16]; *put_i(a, v) = 0; snprintf(b, sizeof b, "%d", (int)v);
        if (!strcmp(a, b)) h_ok++; else if (h_bad++ < 8) printf("DIFF put_i %s %s\n", a, b);
    }
    for (int32_t c = 0; c <= CW_MAX; c++) {
        const int32_t wq = OP1_Q10(W_X1 - W_X0);
        if (wq - (int32_t)((int64_t)wq * c / CW_FULL) == wbox_keep(c) && wbox_keep(-c) == wbox_keep(c)) h_ok++;   /* (0.29a's) */
        else if (h_bad++ < 8) printf("DIFF width box %d\n", c);
    }
    for (int n = 1; n <= 24; n++) {
        tk_make(n);
        for (int i = 0; i <= n; i++) { if (tk_x[i] == BX0 + BW * i / n) h_ok++; else if (h_bad++ < 8) printf("DIFF tick %d of %d\n", i, n); }
    }
    printf("host_div: helpers %ld identical to C's, %ld differ\n", h_ok, h_bad);
    return n_bad != 0 || h_bad != 0;
}
