/* barcpu's readout (the CPU build, TC_CPU): the pop-up's value is "<last ~0.4 s>k <peak since the change>k".
 *   cc -std=gnu99 -DOP1_HOST -DTC_CPU -fsanitize=address,undefined -Wall -Wextra -Wno-deprecated-declarations \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_cpu.c -o test/host_cpu -lm && test/host_cpu */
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

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }
static int key_of(int f) { for (int i = 0; i < 20; i++) if (KEY_FX[i] == f) return i; return -1; }
static int fxk(int f, int pressed) { return kx(key_of(f), pressed); }
static void knob(int k, int d) { op1_input in = { OP1_IN_KNOB, (uint8_t)k, 0, 0, (int16_t)d, 2, 0 }; tc_input(&in); }
static void run(int n, uint32_t fx, uint32_t chop)
{
    for (int b = 0; b < n; b++) { host_cycles = fx; host_chop_cycles = chop; for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 0; host_pos_q6 += 64 << 6; tc_block(); }
}
static const char *val(void) { static view_t v; make_view(&snaps[snap_i], &v); return v.val; }
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    static int16_t mem[96 * 1024]; tc_echo.ptr = mem; tc_echo.size = sizeof mem;
    { op1_beat_t *bt = host_beat(); bt->len = (int64_t)22050 << 14; bt->next = 0; }
    run(50, 0, 0);
    CHECK(!strcmp(FEATURE_chopunch.name, "chopunch") && !strcmp(FEATURE_chopunch.claims[0], "key:tape:s6") && !strcmp(FEATURE_chopunch.claims[1], "key:mixer:s6") && !FEATURE_chopunch.claims[2]
          && !strcmp(LPF_PATH, "/yaffs2/user/chopunch-loop.bin"),
          "the id chopunch (0.30, Tim: a version of the plugin), its saved loop, s6 claimed on the tape and the mixer");
    key(K_S6, 1); run(2, 0, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_FORMANT, 1);
    run(6, 99000, 0);                                 /* 0.22: the switch and its first blocks count too */
    run(600, 31000, 0);
    CHECK(!strcmp(val(), "31k 99k"), "0.22: the first blocks count: 31k 99k (%s)", val());
    fxk(FX_FORMANT, 0); run(20, 0, 0); fxk(FX_FORMANT, 1);
    run(600, 31000, 0);
    CHECK(!strcmp(val(), "31k 31k"), "mouth held: 31k 31k (%s)", val());
    run(1, 45000, 0); run(100, 31000, 0);
    CHECK(!strcmp(val(), "45k 45k") || !strcmp(val(), "31k 45k"), "a 45k block: the peak 45k (%s)", val());
    run(600, 31000, 0);
    CHECK(!strcmp(val(), "31k 45k"), "two windows on: 31k now, 45k the peak (%s)", val());
    run(10, 30001, 0); run(300, 30001, 0);
    knob(3, 1024); run(20, 0, 0); run(600, 20000, 0);
    CHECK(kv[FX_FORMANT] == 17 && !strcmp(val(), "20k 20k"), "orange turned: counted again, 20k 20k (%s)", val());
    fxk(FX_RING, 1); run(600, 52000, 0);             /* 0.22: a second effect: both counted, from its press */
    CHECK(!strcmp(val(), "52k 52k"), "two effects: counted together, from the second's press (%s)", val());
    fxk(FX_RING, 0); run(600, 20000, 0);
    CHECK(!strcmp(val(), "20k 20k"), "the second gone: counted again (%s)", val());
    fxk(FX_FORMANT, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); kx(2, 1);   /* the juggler: chop 3 held */
    run(20, 0, 7000); run(600, 0, 5000);
    CHECK(!strcmp(val(), "5k 7k") || !strcmp(val(), "5k 5k"), "the juggler: its own cycles (%s)", val());
    kx(2, 0); key(K_S6, 1); key(K_S6, 0); run(20, 0, 0);
    printf("%s\n", fails ? "FAILED" : "barcpu: the readout in FX mode and the juggler, reset on a change, every block counted (0.22), two effects together, s6 claimed");
    return fails != 0;
}
