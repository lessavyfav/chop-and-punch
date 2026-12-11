/* 2x (0.27) through the engine, for Tim's ears: render_width's harness (render_fx's loop as the tape, 120 bpm, a model
 * tape whose locates show 2 blocks on and 64 past). Two bars of the loop; s6 with chops held, two bars as they are,
 * then 2x tapped on for two bars; the loop again. Width, Back and the order as each demo says.
 *   cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I chopunch test/render_dbl.c -o test/render_dbl -lm
 *   test/render_fx <dir> dry && test/render_dbl <dir>    (reads <dir>/dry.wav, writes <dir>/2x-*.wav) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
static int pending; static int32_t pend_t;
int op1_tape_pos_set(int32_t s) { pending = 2; pend_t = s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { printf("  toast: %s\n", t); }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];
static int knob(int k, int delta) { op1_input in = { OP1_IN_KNOB, (uint8_t)k, 0, 0, (int16_t)delta, 2, 0 }; return tc_input(&in); }
static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }

#define SR 44100
#define BEAT 22050
#define BAR (4 * BEAT)
#define T (2 * BAR)
#define N (8 * BAR)
static int16_t *tape_lr;
typedef struct { const char *name; int len_key, nch, ch[8], width, back, order; } demo_t;   /* width in ticks (1/64 of the chop,
                                                       * < 0 the first part); back: held over both halves; order: Order taps */
static int blk_at(double t) { return (int)ceil(t / 64); }

static void render(const demo_t *d, const char *dir)
{
    static int16_t out[2 * N];
    static int16_t pool[216 * 1024]; tc_echo.ptr = pool; tc_echo.size = sizeof pool;
    int64_t head = 0; pending = 0; tc_lat = 2; tc_bias = 64; cw = 0;
    const int b_on = blk_at(2 * BAR), b_dbl = blk_at(4 * BAR), b_off = blk_at(6 * BAR);
    for (int blk = 0; blk * 64 < N + 64 * 40; blk++) {
        if (blk == b_on) {
            key(K_S6, 1); if (d->len_key >= 0) { kx(d->len_key, 1); kx(d->len_key, 0); }
            for (int k = 0; k < d->order; k++) { kx(J_ORDER, 1); kx(J_ORDER, 0); }
            for (int k = 0; k < d->nch; k++) kx(d->ch[k], 1);
            for (int k = 0; k < (d->width < 0 ? -d->width : d->width); k++) knob(3, d->width < 0 ? -1024 : 1024);
            if (d->back) kx(J_BACK, 1);
        }
        if (blk == b_dbl) { kx(J_DBL, 1); kx(J_DBL, 0); }
        if (blk == b_off) {
            if (d->back) kx(J_BACK, 0);
            key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0);   /* width whole again */
            key(K_S6, 0); for (int k = 0; k < d->nch; k++) kx(d->ch[k], 0);
        }
        host_pos_q6 = (int32_t)((head + 64) << 6);
        op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % BEAT;
        bt->len = (int64_t)BEAT << 14; bt->next = (int32_t)((into == 0 ? 0 : BEAT - into) << 14);
        for (int i = 0; i < 64; i++) { const int64_t p = (head + i) % T; host_out_l[i] = tape_lr[2 * p]; host_out_r[i] = tape_lr[2 * p + 1]; }
        tc_block();
        for (int i = 0; i < 64; i++) { const int64_t t = 64LL * blk + i; if (t < N) { out[2 * t] = host_out_l[i]; out[2 * t + 1] = host_out_r[i]; } }
        head += 64; if (pending && --pending == 0) head = pend_t;
    }
    if (head != 64LL * (N / 64 + 40 + (N % 64 != 0))) printf("  %s: slip off by %lld\n", d->name, (long long)(head - 64LL * (N / 64 + 40 + (N % 64 != 0))));
    printf("  %s: %d jumps, err %d..%d, fail %d\n", d->name, (int)n_jumps, (int)err_lo, (int)err_hi, (int)fail);
    char path[512]; snprintf(path, sizeof path, "%s/%s.wav", dir, d->name);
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
    if (argc < 2) { fprintf(stderr, "render_dbl <dir with dry.wav>\n"); return 1; }
    char path[512]; snprintf(path, sizeof path, "%s/dry.wav", argv[1]);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 1; }
    fseek(f, 44, SEEK_SET); tape_lr = malloc((size_t)T * 4);
    if (fread(tape_lr, 4, T, f) != T) { fprintf(stderr, "short dry.wav\n"); return 1; }
    fclose(f);
    const demo_t demos[] = {
        { "2x-16th", -1, 4, {0, 6, 3, 10}, 0, 0, 0 },
        { "2x-8th", J_L8, 4, {0, 3, 1, 6}, 0, 0, 0 },
        { "2x-8t", J_L8T, 4, {0, 7, 4, 9}, 0, 0, 0 },
        { "2x-16th-forward", -1, 4, {10, 3, 6, 0}, 0, 0, 1 },
        { "2x-16th-width-75", -1, 4, {0, 6, 3, 10}, -16, 0, 0 },
        { "2x-16th-back", -1, 4, {0, 6, 3, 10}, 0, 1, 0 },
    };
    const char *only = argc > 2 ? argv[2] : 0;
    for (unsigned i = 0; i < sizeof demos / sizeof demos[0]; i++) if (!only || !strcmp(only, demos[i].name)) render(&demos[i], argv[1]);
    return 0;
}
