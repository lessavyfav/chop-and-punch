/* A prototype of Formant (Tim, after 0.16: a new FX key, "can you demo formant"), for his ears before it's built. Not
 * the engine: a model on render_fx's demo loop (120 bpm, a 2-bar loop), two bars dry, four with Formant, two dry.
 *   Formant is a vowel filter: three band-passes (Chamberlin state-variable filters, as the engine's Filter uses) at a
 *   vowel's first three formants, the second 6 dB and the third 12 dB under the first, summed, levelled to the dry loop
 *   (held under clipping).
 *   Moving between vowels, the three frequencies glide in octaves and the levels in a straight line. The wet comes in
 *   and goes over 4 blocks, as the engine's effects do.
 *   Three ways orange could work: the vowels cycling a e i o u once a bar; ah and oo swapping on the beat (a talking
 *   wah); one vowel held, a bar each of a, e, i, o.
 *   cc -std=gnu99 -O2 test/proto_formant.c -o test/proto_formant -lm
 *   test/render_fx <dir> dry && test/proto_formant <dir>     (reads <dir>/dry.wav, writes <dir>/formant-*.wav) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#define SR 44100
#define BEAT 22050
#define BAR (4 * BEAT)
#define T (2 * BAR)
#define N (8 * BAR)
#define ON (2 * BAR)
#define OFF (6 * BAR)
#define RAMP 256                                      /* 4 blocks */

static int16_t *tape_lr;
typedef struct { double f[3]; } vowel_t;
static const vowel_t VOW[5] = {                       /* a e i o u: the first three formants, Hz (Peterson and Barney) */
    { { 730, 1090, 2440 } }, { { 530, 1840, 2480 } }, { { 270, 2290, 3010 } }, { { 570, 840, 2410 } }, { { 300, 870, 2240 } } };
static const double GAIN[3] = { 1.0, 0.5, 0.25 }, Q[3] = { 8, 10, 12 };

typedef struct { double lo, bd; } svf_t;
static double bandpass(svf_t *s, double in, double fc, double q)   /* peak gain 1 */
{
    const double f = 2 * sin(M_PI * fc / SR);
    s->lo += f * s->bd; const double hi = in - s->lo - s->bd / q; s->bd += f * hi;
    return s->bd / q;
}
static void vowel_at(double v, double fr[3])          /* v: 0 .. 5, a e i o u and round to a; between two, a glide */
{
    v = fmod(v, 5); if (v < 0) v += 5;
    const int a = (int)v, b = (a + 1) % 5; const double t = v - a;
    for (int k = 0; k < 3; k++) fr[k] = VOW[a].f[k] * pow(VOW[b].f[k] / VOW[a].f[k], t);
}

typedef double (*motion_t)(int64_t t);                /* t: samples since the press; returns the vowel, 0 .. 5 */
static double cycle_bar(int64_t t) { return 5.0 * (double)(t % BAR) / BAR; }
static double talk_beat(int64_t t)                   /* ah (0) and oo (4) swap on the beat: a triangle */
{
    const double u = (double)(t % (2 * BEAT)) / (2 * BEAT), tri = u < 0.5 ? 2 * u : 2 - 2 * u;
    return 4.0 + tri;                                 /* 4 oo .. 5 (= a): the short way round */
}
static double held(int64_t t) { return (double)(t / BAR % 4); }

static void render(const char *dir, const char *name, motion_t mv)
{
    static int16_t out[2 * N]; static double wet[2 * N];
    svf_t s[2][3] = { { { 0 } } };
    double e_dry = 0, e_wet = 0;
    for (int64_t x = 0; x < N; x++) {
        double fr[3]; vowel_at(mv(x - ON), fr);
        for (int c = 0; c < 2; c++) {
            const double in = tape_lr[2 * (x % T) + c];
            double y = 0;
            for (int k = 0; k < 3; k++) y += GAIN[k] * bandpass(&s[c][k], in, fr[k], Q[k]);
            wet[2 * x + c] = y;
            if (x >= ON && x < OFF) { e_dry += in * in; e_wet += y * y; }
        }
    }
    double g = sqrt(e_dry / e_wet), pk = 0;           /* as loud as the dry loop (RMS), but no clipping */
    for (int64_t i = 2 * (int64_t)ON; i < 2 * (int64_t)OFF; i++) if (fabs(wet[i]) > pk) pk = fabs(wet[i]);
    if (g * pk > 32000) g = 32000 / pk;
    for (int64_t x = 0; x < N; x++) {
        const double w = x < ON || x >= OFF + RAMP ? 0 : x < ON + RAMP ? (double)(x - ON) / RAMP : x >= OFF ? 1 - (double)(x - OFF) / RAMP : 1;
        for (int c = 0; c < 2; c++) {
            const double in = tape_lr[2 * (x % T) + c], v = (1 - w) * in + w * g * wet[2 * x + c];
            out[2 * x + c] = (int16_t)lrint(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
    printf("  %s: wet x %.2f (%+.1f dB) to match the dry loop\n", name, g, 20 * log10(g));
    char path[512]; snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    const uint32_t data = (uint32_t)N * 4, riff = 36 + data, sr = SR, br = SR * 4, fmt = 16;
    const uint16_t pcm = 1, chn = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f);
    fwrite(&pcm, 2, 1, f); fwrite(&chn, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(out, 2, (size_t)N * 2, f); fclose(f);
    printf("%s\n", path);
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "proto_formant <dir with dry.wav>\n"); return 1; }
    char path[512]; snprintf(path, sizeof path, "%s/dry.wav", argv[1]);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 1; }
    fseek(f, 44, SEEK_SET); tape_lr = malloc((size_t)T * 4);
    if (fread(tape_lr, 4, T, f) != T) { fprintf(stderr, "short dry.wav\n"); return 1; }
    fclose(f);
    render(argv[1], "formant-vowels-a-bar", cycle_bar);
    render(argv[1], "formant-talk-on-the-beat", talk_beat);
    render(argv[1], "formant-one-vowel-a-bar", held);
    return 0;
}
