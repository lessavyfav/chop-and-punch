/* A prototype of Back (A#) in the juggler, for Tim's ears before it's built (NOTES "Proposed: Back"). Not the engine:
 * a model of what the proposal plays, sample by sample, on render_fx's demo loop as the tape (120 bpm, a 2-bar loop).
 *   The head runs a step ahead and the plugin records it, so each step can play backwards in its own time. On the press,
 *   the step you're in plays on; the next plays that step backwards (what you just heard); from the one after, each
 *   step plays its own material backwards, in phase. Letting go is at once. Every jump, forward or back, crossfades
 *   over 64 samples (1.45 ms), as the engine would.
 *   With chops held: each step's chop backwards. A length latched, no chops: each step backwards in place. Back alone:
 *   the bar backwards as one piece.
 *   cc -std=gnu99 -O2 test/proto_back.c -o test/proto_back -lm
 *   test/render_fx <dir> dry && test/proto_back <dir>      (reads <dir>/dry.wav, writes <dir>/back-*.wav) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#define SR 44100
#define BEAT 22050
#define BAR (4 * BEAT)
#define T (2 * BAR)                                   /* the tape: render_fx's 2-bar loop */
#define N (8 * BAR)
#define XF 64

static int16_t *tape_lr;
static double tape(int64_t t, int ch) { t %= T; if (t < 0) t += T; return tape_lr[2 * t + ch]; }

typedef struct {
    const char *name;
    double S;                                         /* the step: the length (1/16 unless latched) */
    int nseq, seq[16];                                /* chops held, in play order (none: the tape plays on) */
    int64_t s6_on, s6_off, back_on, back_off;         /* times, samples */
    int alone;                                        /* Back with no chops and no length latched: the bar backwards */
} demo_t;

static int64_t A;                                     /* the s6 press: steps and bars count from it */
static const demo_t *dm;
static int64_t bnd(int64_t j) { return A + (int64_t)floor(j * dm->S); }   /* step j's start */
static int64_t step_of(int64_t x) { int64_t j = (int64_t)floor((x - A) / dm->S); while (bnd(j + 1) <= x) j++; while (bnd(j) > x) j--; return j; }

static int64_t M(int64_t x)                           /* the forward juggler: the tape position to play at x */
{
    if (x < dm->s6_on || x >= dm->s6_off || !dm->nseq) return x;
    const int64_t j = step_of(x), n = (int64_t)llround(BAR / dm->S);
    const int64_t k = (j >= 0 ? j : j - n + 1) / n, jj = j - k * n;
    const int c = dm->seq[(k * n + jj) % dm->nseq];
    return A + k * BAR + (int64_t)floor(c * dm->S) + (x - bnd(j));
}

static void src(int64_t x, int64_t *s, int *dir)      /* what plays at x, and which way */
{
    *dir = 1; *s = M(x);
    if (x < dm->back_on || x >= dm->back_off) return;
    const int64_t jP = step_of(dm->back_on), j = step_of(x);
    if (j <= jP) return;                              /* the step you pressed in plays on */
    const int64_t u = x - bnd(j);
    *dir = -1;
    if (j == jP + 1) {                                /* the step just heard, backwards */
        int64_t y = bnd(j) - 1 - u; if (y < bnd(jP)) y = bnd(jP);
        *s = M(y); return;
    }
    if (dm->alone) {                                  /* the bar backwards */
        const int64_t k = (int64_t)floor((double)(x - A) / BAR), v = x - A - k * BAR;
        *s = A + k * BAR + BAR - 1 - v; return;
    }
    *s = M(bnd(j + 1) - 1 - u);                       /* this step's own, backwards */
}

static void render(const char *dir_out)
{
    static int16_t out[2 * N];
    int64_t ps = 0; int pd = 1;                       /* last sample's source and direction */
    int64_t xo = 0; int xod = 1, xn = 0;              /* a crossfade: the old source carried on */
    for (int64_t x = 0; x < N; x++) {
        int64_t s; int d; src(x, &s, &d);
        if (x > 0 && s != ps + pd) { xo = ps + pd; xod = pd; xn = XF; }   /* a jump: fade from where it was going */
        for (int ch = 0; ch < 2; ch++) {
            double v = tape(s, ch);
            if (xn > 0) { const double w = (double)(XF - xn) / XF; v = w * v + (1 - w) * tape(xo, ch); }
            out[2 * x + ch] = (int16_t)lrint(v);
        }
        if (xn > 0) { xo += xod; xn--; }
        ps = s; pd = d;
    }
    char path[512]; snprintf(path, sizeof path, "%s/%s.wav", dir_out, dm->name);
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
    if (argc < 2) { fprintf(stderr, "proto_back <dir with dry.wav>\n"); return 1; }
    char path[512]; snprintf(path, sizeof path, "%s/dry.wav", argv[1]);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 1; }
    fseek(f, 44, SEEK_SET); tape_lr = malloc((size_t)T * 4);
    if (fread(tape_lr, 4, T, f) != T) { fprintf(stderr, "short dry.wav\n"); return 1; }
    fclose(f);
    const double s16 = BEAT / 4.0, s8 = BEAT / 2.0, late = s16 * 0.4;   /* Back pressed 40 % into a 16th */
    const demo_t demos[] = {
        /* Back alone: 2 bars of the loop, s6 on, Back held 4 bars, then the loop */
        { "back-alone", s16, 0, {0}, 2 * BAR, 6 * BAR, 2 * BAR + (int64_t)late, 6 * BAR, 1 },
        /* 1/8 latched, no chops: each 1/8 backwards in place */
        { "back-in-place-8th", s8, 0, {0}, 2 * BAR, 6 * BAR, 2 * BAR + (int64_t)late, 6 * BAR, 0 },
        /* four chops held at 1/16 from bar 2; Back over bars 3 and 4; the chops forward again in bar 5 */
        { "back-chops", s16, 4, {0, 6, 3, 10}, 2 * BAR, 6 * BAR, 3 * BAR + (int64_t)late, 5 * BAR, 0 },
    };
    for (unsigned i = 0; i < sizeof demos / sizeof demos[0]; i++) { dm = &demos[i]; A = dm->s6_on; render(argv[1]); }
    return 0;
}
