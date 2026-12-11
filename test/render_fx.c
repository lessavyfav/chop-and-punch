/* Chop And Punch's effects on a made-up loop: WAV demos for Tim's ears, and each effect's loudness against the dry loop
 * (K-weighted RMS, as in BS.1770, over the bars it is held). The loop: 120 bpm, kick, snare, hats, a bass line and a
 * chord stab, all synthesised here (no samples). Each demo: 2 bars dry, the effect held 4 bars, 2 bars after.
 *   cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I chopunch test/render_fx.c -o test/render_fx -lm
 *   test/render_fx test/demo [effect names...]   (no names: all; "dry" writes the loop alone) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
int op1_tape_pos_set(int32_t s) { (void)s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_STOPPED; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }   /* 0.26: no saved row */
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }
static int key_of(int f) { for (int i = 0; i < 20; i++) if (KEY_FX[i] == f) return i; return -1; }   /* an effect's key (0.17), -1: none */
static int fxk(int f, int pressed) { return kx(key_of(f), pressed); }

#define SR 44100
#define BEAT 22050
#define BAR (4 * BEAT)
#define NBARS 8
#define N (NBARS * BAR)
static float loop_l[2 * BAR], loop_r[2 * BAR];       /* a 2-bar loop */

static uint32_t rng = 12345;
static float noise(void) { rng = rng * 1664525u + 1013904223u; return (float)((int32_t)rng) / 2147483648.0f; }

static void make_loop(void)
{
    const int L = 2 * BAR;
    for (int i = 0; i < L; i++) loop_l[i] = loop_r[i] = 0;
    const double s16 = BEAT / 4.0;
    /* kick: 1 and 3, and the "and" of 3 in bar 2 */
    const double kicks[] = { 0, 8, 16, 24, 26 };
    for (unsigned k = 0; k < sizeof kicks / sizeof kicks[0]; k++) {
        const int t0 = (int)(kicks[k] * s16); double ph = 0;
        for (int i = 0; i < 12000 && t0 + i < L; i++) {
            const double t = i / (double)SR, f = 48 + 110 * exp(-t / 0.03);
            ph += 2 * M_PI * f / SR;
            const float v = (float)(0.9 * sin(ph) * exp(-t / 0.22) + (i < 60 ? 0.3 * noise() : 0));
            loop_l[t0 + i] += v; loop_r[t0 + i] += v;
        }
    }
    /* snare: 2 and 4 */
    for (int k = 0; k < 4; k++) {
        const int t0 = (int)((4 + 8 * k) * s16); float hp = 0, last = 0; double ph = 0;
        for (int i = 0; i < 9000 && t0 + i < L; i++) {
            const double t = i / (double)SR; const float n = noise();
            hp = 0.7f * (hp + n - last); last = n;
            ph += 2 * M_PI * 190 / SR;
            const float v = (float)(0.45 * hp * exp(-t / 0.12) + 0.35 * sin(ph) * exp(-t / 0.05));
            loop_l[t0 + i] += v * 0.95f; loop_r[t0 + i] += v;
        }
    }
    /* hats: every 1/8, open on the last "and" of each bar */
    for (int k = 0; k < 16; k++) {
        const int t0 = (int)(2 * k * s16); const int open = (k % 8) == 7;
        float a = 0, b = 0, c = 0, la = 0, lb = 0, lc = 0;
        for (int i = 0; i < (open ? 12000 : 3000) && t0 + i < L; i++) {
            const double t = i / (double)SR; const float n = noise();
            a = 0.5f * (a + n - la); la = n; b = 0.5f * (b + a - lb); lb = a; c = 0.5f * (c + b - lc); lc = b;
            const float v = (float)(0.5 * c * exp(-t / (open ? 0.12 : 0.025)) * (k & 1 ? 0.7 : 1.0));
            loop_l[t0 + i] += v * 0.7f; loop_r[t0 + i] += v;
        }
    }
    /* bass: 1/8 notes, A1 A1 C2 A1 G1 G1 E1 G1, a filtered saw */
    const double notes[] = { 55, 55, 65.41, 55, 49, 49, 41.2, 49 };
    for (int k = 0; k < 16; k++) {
        const int t0 = (int)(2 * k * s16); double ph = 0; float lp = 0;
        for (int i = 0; i < (int)(2 * s16) - 200 && t0 + i < L; i++) {
            const double t = i / (double)SR;
            ph += notes[k % 8] / SR; ph -= floor(ph);
            lp += 0.08f * ((float)(2 * ph - 1) - lp);
            const float v = (float)(0.5 * lp * exp(-t / 0.18));
            loop_l[t0 + i] += v; loop_r[t0 + i] += v;
        }
    }
    /* chord stab: A minor 7 on the "a" of 2 and 4, detuned left and right */
    const double ch[] = { 220, 261.63, 329.63, 392 };
    for (int k = 0; k < 4; k++) {
        const int t0 = (int)((7 + 8 * k) * s16); double pl[4] = { 0 }, pr[4] = { 0 }; float ll = 0, lr = 0;
        for (int i = 0; i < 14000 && t0 + i < L; i++) {
            const double t = i / (double)SR; double sl = 0, sr = 0;
            for (int j = 0; j < 4; j++) {
                pl[j] += ch[j] * 1.003 / SR; pl[j] -= floor(pl[j]); pr[j] += ch[j] * 0.997 / SR; pr[j] -= floor(pr[j]);
                sl += 2 * pl[j] - 1; sr += 2 * pr[j] - 1;
            }
            ll += 0.25f * ((float)sl - ll); lr += 0.25f * ((float)sr - lr);
            const float e = (float)(0.09 * exp(-t / 0.22));
            loop_l[t0 + i] += ll * e; loop_r[t0 + i] += lr * e;
        }
    }
    float pk = 0;
    for (int i = 0; i < L; i++) { if (fabsf(loop_l[i]) > pk) pk = fabsf(loop_l[i]); if (fabsf(loop_r[i]) > pk) pk = fabsf(loop_r[i]); }
    const float g = 0.7f / pk;                         /* about -3 dBFS */
    for (int i = 0; i < L; i++) { loop_l[i] *= g; loop_r[i] *= g; }
}

static void write_wav(const char *path, const int16_t *lr, int frames)
{
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    const uint32_t data = (uint32_t)frames * 4, riff = 36 + data, sr = SR, br = SR * 4, fmt = 16;
    const uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f);
    fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(lr, 2, (size_t)frames * 2, f); fclose(f);
}

/* K-weighting (BS.1770's two stages, designed for 44.1 kHz with the RBJ formulas) */
typedef struct { double b0, b1, b2, a1, a2, z1, z2; } bq_t;
static double bq(bq_t *q, double x) { const double y = q->b0 * x + q->z1; q->z1 = q->b1 * x - q->a1 * y + q->z2; q->z2 = q->b2 * x - q->a2 * y; return y; }
static void kw_init(bq_t k[2])
{
    { const double A = pow(10, 4.0 / 40), w = 2 * M_PI * 1681.97 / SR, al = sin(w) / (2 * 0.7071), c = cos(w), sa = 2 * sqrt(A) * al;
      const double a0 = (A + 1) - (A - 1) * c + sa;
      k[0] = (bq_t){ A * ((A + 1) + (A - 1) * c + sa) / a0, -2 * A * ((A - 1) + (A + 1) * c) / a0, A * ((A + 1) + (A - 1) * c - sa) / a0,
                     2 * ((A - 1) - (A + 1) * c) / a0, ((A + 1) - (A - 1) * c - sa) / a0, 0, 0 }; }
    { const double w = 2 * M_PI * 38.13 / SR, al = sin(w) / (2 * 0.5003), c = cos(w), a0 = 1 + al;
      k[1] = (bq_t){ (1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - al) / a0, 0, 0 }; }
}
static double loud(const int16_t *lr, int from, int to)   /* LUFS-like: K-weighted mean square of both channels */
{
    bq_t kl[2], kr[2]; kw_init(kl); kw_init(kr); double acc = 0; int n = 0;
    for (int i = 0; i < to; i++) {
        const double l = bq(&kl[1], bq(&kl[0], lr[2 * i] / 32768.0)), r = bq(&kr[1], bq(&kr[0], lr[2 * i + 1] / 32768.0));
        if (i >= from) { acc += l * l + r * r; n++; }
    }
    return -0.691 + 10 * log10(acc / n + 1e-20);
}

static int16_t out[2 * N];
static void render(int f)                            /* f < 0: dry */
{
    static int16_t echo_mem[120 * 1024]; tc_echo.ptr = echo_mem; tc_echo.size = sizeof echo_mem;
    { op1_beat_t *bt = host_beat(); bt->len = (int64_t)BEAT << 14; bt->next = 0; }
    for (int i = 0; i < 200; i++) { for (int k = 0; k < 64; k++) host_out_l[k] = host_out_r[k] = 0; host_pos_q6 += 64 << 6; tc_block(); }
    if (f >= 0) { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); }
    { static int32_t nx = 1; host_beat()->next = nx++; }       /* the beat clock moves: the loop's first beat is a beat */
    for (int b0 = 0; b0 < N; b0 += 64) {
        if (f >= 0 && b0 == 2 * BAR / 64 * 64) fxk(f, 1);
        if (f >= 0 && b0 == 6 * BAR / 64 * 64) fxk(f, 0);
        if (f >= 0 && getenv("SWEEP") && b0 >= 2 * BAR && b0 < 6 * BAR)   /* SWEEP=1: orange turned end to end over the hold */
            kv[f] = (uint8_t)((int64_t)(b0 - 2 * BAR) * KN_N[f] / (4 * BAR));
        for (int k = 0; k < 64; k++) {
            const int i = (b0 + k) % (2 * BAR);
            const int gap = getenv("DEMO_GAP") && b0 >= 6 * BAR;      /* the loop stops at the release: the tail alone */
            host_out_l[k] = gap ? 0 : (int16_t)lrintf(loop_l[i] * 32767); host_out_r[k] = gap ? 0 : (int16_t)lrintf(loop_r[i] * 32767);
        }
        host_pos_q6 += 64 << 6; tc_block();
        for (int k = 0; k < 64 && b0 + k < N; k++) { out[2 * (b0 + k)] = host_out_l[k]; out[2 * (b0 + k) + 1] = host_out_r[k]; }
    }
    if (f >= 0) key(K_S6, 0);
    for (int i = 0; i < 100; i++) { for (int k = 0; k < 64; k++) host_out_l[k] = host_out_r[k] = 0; host_pos_q6 += 64 << 6; tc_block(); }
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "render_fx <out dir> [names]\n"); return 1; }
    make_loop();
    char path[512];
    render(-1);
    const double dry = loud(out, 2 * BAR + SR / 2, 6 * BAR);
    snprintf(path, sizeof path, "%s/dry.wav", argv[1]); write_wav(path, out, N);
    printf("dry loop: %.1f LUFS over the held bars\n", dry);
    for (int f = 0; f < FX_N; f++) {
        int want = argc == 2;
        for (int a = 2; a < argc; a++) if (!strcmp(argv[a], FX_NAME[f])) want = 1;
        if (!want || key_of(f) < 0) continue;        /* pump: no key since 0.17 */
        const int all = getenv("KN_ALL") != 0;       /* KN_ALL=1: every orange step, name-<step>.wav */
        const int k0 = all ? 0 : kv[f], k1 = all ? KN_N[f] : kv[f] + 1;
        for (int k = k0; k < k1; k++) {
            kv[f] = (uint8_t)k;
            render(f);
            const double held = loud(out, 2 * BAR + SR / 2, 6 * BAR), after = loud(out, 6 * BAR + SR / 4, 7 * BAR);
            char name[24]; int j = 0; for (const char *c = FX_NAME[f]; *c; c++) name[j++] = *c == ' ' || *c == '/' ? '_' : *c; name[j] = 0;
            if (all) snprintf(name + j, sizeof name - j, "-%d", k);
            snprintf(path, sizeof path, "%s/%s.wav", argv[1], name); write_wav(path, out, N);
            printf("  %-9s held %+5.1f dB against dry   the bar after %+5.1f dB\n", name, held - dry, after - dry);
        }
        kv[f] = KN_D[f];
    }
    return 0;
}
