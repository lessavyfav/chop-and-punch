/* 0.31: the CPU build's split readout (TC_CPU), its toasts. A model clock: each block 580,499 cycles on, each read of it
 * 1,000 more; the locate 34,000 (so L reads 35k on a block that locates); the stock tape draw 2,000,000 (5.0 ms) between
 * pre_draw and our draw; a frame every 32 blocks (21.5 fps). s6 latched in the juggler, three chops, Back.
 *   cc -std=gnu99 -DOP1_HOST -DTC_CPU -DTC_HOST_CYC -fsanitize=address,undefined -Wall -Wextra -Wno-unused-function \
 *      -Wno-deprecated-declarations -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_split.c -o test/host_split -lm */
#include <stdio.h>
#include <string.h>
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles, host_chop_cycles;
static uint32_t hc_base, hc_k; static long n_loc;
uint32_t host_cyc(void) { return hc_base + (hc_k += 1000); }
static int32_t pend = -1, pend_n;
int op1_tape_pos_set(int32_t s) { pend = s; pend_n = 2; n_loc++; hc_k += 34000; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
static char toasts[32][64]; static int n_toasts; static uint32_t toast_blk[32];
void op1_toast(const char *t) { if (n_toasts < 32) { snprintf(toasts[n_toasts], 64, "%s", t); toast_blk[n_toasts] = blk_count; } n_toasts++; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static void key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; tc_input(&in); }
static void kx(int idx, int pressed) { key(code_of(idx), pressed); }
static uint32_t nb;
static void run(int n)
{
    for (int b = 0; b < n; b++, nb++) {
        hc_base = nb * 580499u; hc_k = 0;
        for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i * 97);
        if (pend >= 0 && --pend_n <= 0) { host_pos_q6 = pend << 6; pend = -1; } else host_pos_q6 += 64 << 6;
        op1_beat_t *bt = host_beat(); bt->len = 22050 << 14; bt->next = (22050 - (int32_t)((nb * 64u) % 22050u)) << 14;
        tc_block();
        if (nb % 8 == 0) tc_event(OP1_EV_SERVICE, 0);
        if (nb % 32 == 16) {                          /* a frame: the stock draw 2,000,000 cycles, then ours */
            hc_k = 0; tc_hooks.pre_draw(0); hc_base += 2000000u; hc_k = 0; tc_hooks.draw();
        }
    }
}
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    static int16_t mem[408 * 512]; tc_echo.ptr = mem; tc_echo.size = sizeof mem;
    run(400);
    CHECK(n_toasts == 0, "toasts with s6 off: %d (%s)", n_toasts, toasts[0]);
    key(K_S6, 1); key(K_S6, 0);                       /* latched: the juggler */
    run(8); kx(2, 1); kx(5, 1); kx(9, 1);             /* three chops */
    run(5000);
    kx(J_BACK, 1); run(400); kx(J_BACK, 0);
    run(12000);
    int split = 0, scr = 0;
    for (int i = 0; i < n_toasts && i < 32; i++) {
        const char *t = toasts[i];
        CHECK(strlen(t) <= 47, "toast too long for kennel's 47: \"%s\"", t);
        int v[14] = { 0 };
        if (t[0] == 'T') {
            const int n = sscanf(t, "T%d/%d F%d/%d C%d/%d L%d/%d B%d/%d W%d/%d R%d/%d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                                 &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13]);
            CHECK(n == 14, "the split's format: \"%s\"", t);
            CHECK(v[7] == 35, "the locate's peak 35k (the model's 34k and a read): \"%s\"", t);
            CHECK(v[2] >= 1 && v[4] >= 1 && v[12] >= 1 && v[0] > v[2] + v[4] + v[12], "parts and total: \"%s\"", t);
            split++;
        } else if (!strncmp(t, "os ", 3)) {
            int a, b, c, d, e, f, g, h, gv;
            const int n = sscanf(t, "os %d.%d/%d.%d us %d.%d/%d.%d ms %d.%d fps gov %d", &a, &b, &c, &d, &e, &f, &g, &h, &v[0], &v[1], &gv);
            CHECK(n == 11, "the screen's format: \"%s\"", t);
            CHECK(a == 5 && b == 0 && c == 5 && d == 0, "the stock draw 5.0 ms: \"%s\"", t);
            CHECK(v[0] == 21 && v[1] >= 4 && v[1] <= 6, "21.5 fps: \"%s\"", t);
            CHECK(gv == 0, "the governor: \"%s\"", t);
            scr++;
            if (i) CHECK(toast_blk[i] - toast_blk[i - 1] >= SP_WIN / 2 - 8, "the screen's toast ~3 s after the split's");
        } else CHECK(!strncmp(t, "s6 j", 4), "an unknown toast: \"%s\"", t);   /* (the locate report: this model's tape lands 64 off) */
    }
    CHECK(split >= 3 && scr >= 2, "toasts: %d splits, %d screens", split, scr);
    for (int i = 0; i < n_toasts && i < 4; i++) printf("  %u: %s\n", toast_blk[i], toasts[i]);
    const int before = n_toasts;
    key(K_S6, 1); key(K_S6, 0); run(9000);            /* s6 off again: no readout (the locate report may come) */
    int more = 0;
    for (int i = before; i < n_toasts && i < 32; i++) more += toasts[i][0] == 'T' || !strncmp(toasts[i], "os ", 3);
    CHECK(n_toasts <= 32 && !more, "the readout with s6 off: %d", more);
    printf("%s\n", fails ? "FAILED" : "split: the CPU build's toasts, the parts and the screen's, every ~3 s with s6 on, none off, 47 characters at most");
    return fails != 0;
}
