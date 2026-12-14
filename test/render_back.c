/* Back (0.12) through the engine, for Tim's ears: render_fx's loop as the tape (120 bpm, a 2-bar loop), a model tape
 * whose locates show 2 blocks on and 64 past (the OP-1's, ttprobe 0.3), and the same three scripts as proto_back's
 * demos (Back pressed 40 % into a 16th). What you hear is the engine's: its ring, its mutes and fades, its jumps.
 *   cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I chopunch test/render_back.c -o test/render_back -lm
 *   test/render_fx <dir> dry && test/render_back <dir>     (reads <dir>/dry.wav, writes <dir>/back-*-engine.wav) */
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
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }   /* 0.26: no saved row */
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];
static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }

#define SR 44100
#define BEAT 22050
#define BAR (4 * BEAT)
#define T (2 * BAR)
#define N (8 * BAR)
static int16_t *tape_lr;
typedef struct { const char *name; int len_key, nch, ch[8]; double s6_on, s6_off, back_on, back_off; } demo_t;
static int blk_at(double t) { return (int)ceil(t / 64); }

static void render(const demo_t *d, const char *dir)
{
    static int16_t out[2 * N];
    static int16_t pool[216 * 1024]; tc_echo.ptr = pool; tc_echo.size = sizeof pool;
    int64_t head = 0; pending = 0; tc_lat = 2; tc_bias = 64;
    len_sel = LEN_16; dir_sel = 0; dbl_sel = 0; lat_on = 0; publish();   /* 0.29: each demo afresh (key 6 off keeps them) */
    const int b_on = blk_at(d->s6_on), b_off = blk_at(d->s6_off), b_bon = blk_at(d->back_on), b_boff = blk_at(d->back_off);
    for (int blk = 0; blk * 64 < N + 64 * 40; blk++) {
        if (blk == b_on) { key(K_S6, 1); if (d->len_key >= 0) { kx(d->len_key, 1); kx(d->len_key, 0); } for (int k = 0; k < d->nch; k++) kx(d->ch[k], 1); }
        if (blk == b_bon) kx(J_BACK, 1);
        if (blk == b_boff) kx(J_BACK, 0);
        if (blk == b_off) { key(K_S6, 0); for (int k = 0; k < d->nch; k++) kx(d->ch[k], 0); }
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
    char path[512]; snprintf(path, sizeof path, "%s/%s-engine.wav", dir, d->name);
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
    if (argc < 2) { fprintf(stderr, "render_back <dir with dry.wav>\n"); return 1; }
    char path[512]; snprintf(path, sizeof path, "%s/dry.wav", argv[1]);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 1; }
    fseek(f, 44, SEEK_SET); tape_lr = malloc((size_t)T * 4);
    if (fread(tape_lr, 4, T, f) != T) { fprintf(stderr, "short dry.wav\n"); return 1; }
    fclose(f);
    const double late = BEAT / 4.0 * 0.4;
    const demo_t demos[] = {
        { "back-alone", -1, 0, {0}, 2 * BAR, 6 * BAR, 2 * BAR + late, 6 * BAR },
        { "back-in-place-8th", J_L8, 0, {0}, 2 * BAR, 6 * BAR, 2 * BAR + late, 6 * BAR },
        { "back-chops", -1, 4, {0, 6, 3, 10}, 2 * BAR, 6 * BAR, 3 * BAR + late, 5 * BAR },
    };
    for (unsigned i = 0; i < sizeof demos / sizeof demos[0]; i++) render(&demos[i], argv[1]);
    return 0;
}
