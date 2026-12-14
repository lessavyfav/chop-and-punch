/* 0.29 (Tim: key 6 off "should not clear the punch recording", kept "even after power save", "off too"; "Yes, pin it"):
 * Record's loop pinned to the tape's bars, kept over key 6, saved to a file and read back at boot. The beat clock follows
 * the tape (on the OP-1 it does while the tape plays). Each case in its own process, from host_tc's start:
 *   keep   wah written a beat long off the bar lines, the tape playing on: it plays at the same tape place each pass;
 *          key 6 off (dry, quiet) and on again off the beat; the tape stopped, moved by hand and played; stopped under
 *          key 6 and moved; the loop's bar 1 a tape bar line all along
 *   tloop  a 3-bar tape loop, a 2-bar FX loop: bars 1 2 1 / 1 2 1 (the tape's bars from its start); stopped under key 6
 *          after the tape loop wrapped (0.29: x had counted the wraps), and the in point off a bar line
 *   seek   key 6 back in: orange as the loop's steps leave it there at once (the last before, else the loop's last), not
 *          for an effect you hold
 *   save   saved half a second after the last change, not while Record is held; a fresh boot reads it back (the rows,
 *          steps, length, bar 1, the order stamps) and it plays at the same tape place; not saved again after reading;
 *          a file that doesn't add up, one cut short, none: an empty loop; key 6 on before it's read: not read
 *   write2 / read2 / v1   0.31b: gate on track 1 and trem on track 2 written together, a fresh boot: the gate still on
 *          its own track under trem (0.29 .. 0.31: the whole mix); a version 1 file still reads, as before
 *   cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-function \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_pin.c -o $T/host_pin -lm
 *   (cd test && $T/host_pin) */
#define main host_main
#include "host_tc.c"
#undef main
#include <sys/wait.h>
#include <sys/mman.h>
#include <unistd.h>

static int64_t head; static int playing = 1; static int32_t Li = 22050;   /* 120 bpm */
#define BAR (4LL * Li)
static void pblk(void)                                /* a block of the tape: the clock on the tape's grid (as R246 with
                                                       * the tape playing), the head on and wrapped by the tape's loop */
{
    transport = playing ? OP1_TAPE_PLAYING : OP1_TAPE_STOPPED;
    host_speed = playing ? 64 << 21 : 0;
    host_pos_q6 = (int32_t)((head + lead) << 6);
    op1_beat_t *bt = host_beat(); const int64_t into = (head % Li + Li) % Li;
    bt->len = Li << 14; bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
    bt->step = playing ? 0x100000 : 0; bt->follows_tape = 1; bt->tape_pos = (int32_t)head;
    for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(8000 * sin((head + i) * 2 * M_PI * 330 / 44100));
    tc_block(); tc_event(OP1_EV_SERVICE, 0);
    if (playing) {
        head += 64; if (pending && --pending == 0) head = pend_target;
        if (tl_on && head + lead >= tl_out) head -= tl_out - tl_in;
    }
}
static void till(int64_t h) { for (int n = 0; n < 200000 && (head < h || head >= h + 64); n++) pblk(); }
static void latch(void) { key(K_S6, 1); key(K_S6, 0); }
static void fxmode(void) { key(K_SHIFT, 1); key(K_SHIFT, 0); }
static void rec(int f, int64_t a, int64_t w)          /* Record and f held from tape place a, w samples */
{
    till(a); fxk(FX_REC, 1); fxk(f, 1);
    while (head < a + w) pblk();
    fxk(f, 0); fxk(FX_REC, 0);
}
/* the loop plays f where it was written on the tape: (h - a) mod the FX loop (lsm samples) under w; dry elsewhere (the
 * blocks near an edge, a fade out, aren't judged) */
static int plays_(int nblk, int f, int64_t a, int64_t w, int64_t lsm, int strict, const char *what)
{
    int bad = 0, in = 0, out = 0;
    for (int b = 0; b < nblk; b++) {
        const int64_t h = head; pblk();
        const int64_t d = ((h - a) % lsm + lsm) % lsm;
        if (d < 256 || (d > w - 256 && d < w + 16 * 64) || d > lsm - 256) continue;
        const int want = d < w, got = cur.fx == f;
        if (want != got || (strict && !want && cur.fx != -1)) {
            if (!bad++) printf("  %s: block %d, tape %lld (%lld into the FX loop from the write): want %d got fx %d (P0 %lld T0 %lld x0 %d pin %d)\n",
                               what, b, (long long)h, (long long)d, want, cur.fx, (long long)lp_P0, (long long)lp_T0, lp_x0, lp_pin);
        }
        in += want; out += !want;
    }
    if (!bad && (in < 50 || out < 50)) { printf("  %s: %d in, %d out\n", what, in, out); bad = 1; }
    return bad;
}
#define plays(n, f, a, w, l, s) plays_(n, f, a, w, l, 1, s)
static int dry(int nblk, const char *what)
{
    int bad = 0;
    for (int b = 0; b < nblk; b++) {
        pblk();
        if (b > 20) for (int i = 0; i < 64; i++) if (host_out_l[i] != (int16_t)(8000 * sin((head - 64 + i) * 2 * M_PI * 330 / 44100))) { bad++; break; }
    }
    if (bad) printf("  %s: %d blocks not dry\n", what, bad);
    return bad != 0;
}
static void setup(void)
{
    quiet = 1; { static int16_t pool[216 * 1024]; tc_echo.ptr = pool; tc_echo.size = sizeof pool; }
    lat_model = 2; lead = 64; tc_lat = 2; tc_bias = 64; pending = 0; tl_on = 0; playing = 1;
}
#define T(c, ...) do { if (!(c)) { bad++; printf("  "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int c_keep(void)
{
    int bad = 0; setup();
    head = 40LL * Li + Li * 3 / 2 + 1000;             /* off the bar lines and the beats */
    for (int b = 0; b < 60; b++) pblk();   /* (the loop's memory wiped: 48 blocks) */
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    T(lp_pin && lp_P0 == 10 * LP_BAR, "keep: bar 1 the tape's bar 11 (beats 40-43, from the tape's start; %lld)", (long long)lp_P0);
    const int64_t A = 42LL * Li + Li / 3, W = Li, Lsm = 2 * BAR;   /* wah a beat, in the loop's first bar */
    rec(FX_WAH, A, W); const int64_t P0 = lp_P0;
    bad += plays(4 * (int)(Lsm / 64), FX_WAH, A, W, Lsm, "keep: the tape playing on, 4 passes");
    latch(); T(!S()->on, "keep: key 6 off");
    bad += dry(500, "keep: key 6 off");
    T(lp_n == 2 && !lp_empty() && lp_P0 == P0, "keep: off, the loop kept (%d bars)", lp_n);
    till(head + Li / 2 + 333); latch();               /* back in off the beat */
    bad += plays(2 * (int)(Lsm / 64), FX_WAH, A, W, Lsm, "keep: key 6 on again");
    T(lp_P0 == P0, "keep: bar 1 kept (%lld, was %lld)", (long long)lp_P0, (long long)P0);
    latch(); playing = 0; for (int b = 0; b < 200; b++) pblk();
    head += 3 * Li + 12345; playing = 1; for (int b = 0; b < 100; b++) pblk();   /* moved by hand while stopped */
    latch(); bad += plays(2 * (int)(Lsm / 64), FX_WAH, A, W, Lsm, "keep: stopped, moved 3 beats and 12345, played, key 6");
    playing = 0; for (int b = 0; b < 300; b++) pblk();   /* under key 6 */
    head += 7777; playing = 1;
    bad += plays(2 * (int)(Lsm / 64), FX_WAH, A, W, Lsm, "keep: stopped under key 6, moved 7777");
    playing = 0; for (int b = 0; b < 300; b++) pblk(); playing = 1;   /* and not moved */
    bad += plays(2 * (int)(Lsm / 64), FX_WAH, A, W, Lsm, "keep: stopped under key 6 and played");
    T(lp_P0 == P0 && lp_P0 % LP_BAR == 0, "keep: bar 1 a tape bar line all along");
    fxmode(); lenk(-2 * 1024); pblk(); T(!lp_n && lp_empty(), "keep: the length off clears");
    lenk(1024); for (int b = 0; b < 4; b++) pblk();
    { const int64_t t = lp_tx(x); T(lp_n == 1 && lp_P0 % LP_BAR == 0 && t >= lp_P0 && t < lp_P0 + LP_BAR + 64, "keep: on again, empty: the tape's bar it's in (%lld, %lld)", (long long)lp_P0, (long long)t); }
    return bad;
}

static int c_tloop(int off)                           /* off: the in point a beat past the bar line */
{
    int bad = 0; setup();
    tl_in = 40LL * Li + (off ? Li : 0); tl_out = tl_in + 3 * BAR; tl_on = 1;   /* a 3-bar tape loop */
    head = tl_in + 200;
    for (int b = 0; b < 60; b++) pblk();   /* (the loop's memory wiped: 48 blocks) */
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    const int64_t A = 40LL * Li + (off ? 2 * Li : Li / 2), W = Li, Lsm = 2 * BAR;
    rec(FX_WAH, A, W);
    const char *w = off ? "tloop, in off the bar line" : "tloop";
    char m[96];
    snprintf(m, sizeof m, "%s: 3 tape passes, FX bars 1 2 1 / 1 2 1", w);
    bad += plays(3 * (int)(3 * BAR / 64), FX_WAH, A, W, Lsm, m);
    { int cnt = 0, was = cur.fx == FX_WAH; for (int b = 0; b < (int)(3 * BAR / 64); b++) { pblk(); const int on = cur.fx == FX_WAH; cnt += on && !was; was = on; }
      T(cnt == 2, "%s: wah %d times a tape pass (the tape's bars 11 and 13, from its start)", w, cnt); }
    for (int k = 0; k < 2; k++) {                     /* stopped under key 6 after the wraps; then moved */
        playing = 0; for (int b = 0; b < 300; b++) pblk(); if (k) head += 5000; playing = 1;
        snprintf(m, sizeof m, "%s: stopped under key 6 after %d wraps%s", w, (int)n_wraps, k ? ", moved" : "");
        bad += plays(3 * (int)(3 * BAR / 64), FX_WAH, A, W, Lsm, m);
    }
    latch(); for (int b = 0; b < 777; b++) pblk(); latch();
    snprintf(m, sizeof m, "%s: key 6 off and on", w);
    bad += plays(3 * (int)(3 * BAR / 64), FX_WAH, A, W, Lsm, m);
    return bad;
}

static int c_seek(void)
{
    int bad = 0; setup();
    head = 40LL * Li + 5000;
    for (int b = 0; b < 60; b++) pblk();   /* (the loop's memory wiped: 48 blocks) */
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    const int64_t H1 = 41LL * Li, H2 = H1 + BAR;      /* filter steps 3 and 5, a bar apart */
    till(H1); ke_put(lp_pos, FX_FILTER, 3); till(H2); ke_put(lp_pos, FX_FILTER, 5);
    latch(); for (int b = 0; b < 50; b++) pblk();
    till(H1 + BAR / 2 + 2 * BAR); kv[FX_FILTER] = 9; latch(); pblk(); pblk();
    T(kv[FX_FILTER] == 3, "seek: back in after the first step: its 3 (%d)", kv[FX_FILTER]);
    latch(); till(H1 - Li + 4 * BAR); kv[FX_FILTER] = 9; latch(); pblk(); pblk();
    T(kv[FX_FILTER] == 5, "seek: back in before it: the loop's last, 5 (%d)", kv[FX_FILTER]);
    latch(); till(H1 + BAR / 2 + 6 * BAR); kv[FX_FILTER] = 9; latch(); fxmode(); fxk(FX_FILTER, 1); pblk(); pblk();
    T(kv[FX_FILTER] == 9, "seek: filter held as key 6 comes on: yours (%d)", kv[FX_FILTER]);
    fxk(FX_FILTER, 0); for (int b = 0; b < 30; b++) pblk();
    T(kv[FX_FILTER] == 9, "seek: let go, yours till the next step (%d)", kv[FX_FILTER]);
    till(H2 + 8 * BAR); pblk(); T(kv[FX_FILTER] == 5, "seek: the next step plays (%d)", kv[FX_FILTER]);
    return bad;
}

/* the save: one process writes, another boots from it (shared memory between them) */
typedef struct { uint8_t data[1 << 18]; int len, n, nk; int64_t P0, A, W; uint32_t ke[KE_N], rows[LP_ROWS], sc, st[24]; } saved_t;
static saved_t *sp;
static int c_write(void)
{
    int bad = 0; setup();
    head = 40LL * Li + 7000;
    for (int b = 0; b < 60; b++) pblk();
    T(hf_len < 0 && hf_writes == 0, "write: no file at the start, none written (%d)", hf_writes);
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    const int64_t A = 42LL * Li + 900, W = Li * 2 / 3;
    lenk(1024); rec(FX_WAH, A, W); ke_put(100, FX_FILTER, 4); lp_chg++;
    const int w0 = hf_writes;
    for (int b = 0; b < 340; b++) pblk();
    T(hf_writes == w0, "write: not before half a second (%d)", hf_writes - w0);
    for (int b = 0; b < 10; b++) pblk();
    T(hf_writes == w0 + 1 && hf_len > 4 * LPF_HDR, "write: saved once, half a second after the last change (%d, %d bytes)", hf_writes - w0, hf_len);
    for (int b = 0; b < 800; b++) pblk();
    T(hf_writes == w0 + 1, "write: not again while nothing changes (%d)", hf_writes - w0);
    fxk(FX_REC, 1); fxk(FX_GATE, 1); for (int b = 0; b < 40; b++) pblk(); fxk(FX_GATE, 0);   /* gate written, then */
    for (int b = 0; b < 600; b++) pblk();             /* Record held alone: quiet as it goes, nothing changed yet */
    T(hf_writes == w0 + 1, "write: not while Record is held (%d)", hf_writes - w0);
    fxk(FX_REC, 0); for (int b = 0; b < 340; b++) pblk();
    T(hf_writes == w0 + 1, "write: let go (the quiet kept), not yet (%d)", hf_writes - w0);
    for (int b = 0; b < 10; b++) pblk();
    T(hf_writes == w0 + 2, "write: saved again half a second after (%d)", hf_writes - w0);
    latch(); for (int b = 0; b < 400; b++) pblk();
    T(hf_writes == w0 + 2, "write: key 6 off: nothing to save (%d)", hf_writes - w0);
    memcpy(sp->data, hf_data, (size_t)hf_len); sp->len = hf_len; sp->n = lp_n; sp->nk = ke_n; sp->P0 = lp_P0; sp->A = A; sp->W = W;
    memcpy(sp->ke, ke, sizeof ke); sp->sc = lp_sc; memcpy(sp->st, lp_st, sizeof lp_st);
    for (int r = 0; r < LP_ROWS; r++) sp->rows[r] = lp_row(lp_mem(), r);
    return bad;
}
static void boot(int how)                             /* 0 whole, 1 a word changed, 2 cut short, 3 none, 4 key 6 first */
{
    setup();
    if (how != 3) { memcpy(hf_data, sp->data, (size_t)sp->len); hf_len = sp->len; snprintf(hf_path, sizeof hf_path, "%s", LPF_PATH); }
    if (how == 1) hf_data[4 * (LPF_HDR + 3) + 1] ^= 0x10;
    if (how == 2) hf_len -= 8;
    head = 40LL * Li + 300;
    if (how == 4) latch();
    tc_event(OP1_EV_BOOT_DONE, 0);
    for (int b = 0; b < 80; b++) pblk();
    if (getenv("TC_DEBUG")) printf("  boot %d: m %p init %d wipe %d done %d used %d ours %d len %d reads %d\n", how, (void *)lp_m0, lp_init, (int)lp_wipe, lpf_done, lp_used, s6_ours, hf_len, hf_reads);
}
static int c_read(void)
{
    int bad = 0; boot(0);
    T(lp_n == sp->n && kv[FX_REC] == sp->n && ke_n == sp->nk && lp_P0 == sp->P0 && hf_reads == 1, "read: the length %d, %d steps, bar 1 %lld (%d reads)", lp_n, ke_n, (long long)lp_P0, hf_reads);
    T(!memcmp(ke, sp->ke, sizeof(uint32_t) * (size_t)ke_n) && lp_sc == sp->sc && !memcmp(lp_st, sp->st, sizeof lp_st), "read: the steps and stamps as saved");
    { int rb = 0; for (int r = 0; r < LP_ROWS; r++) rb += lp_row(lp_mem(), r) != sp->rows[r]; T(!rb, "read: the rows as saved (%d differ)", rb); }
    { int mb = 0; for (int r = 0; r < LP_ROWS; r += LP_CELL) { int any = 0; for (int k = r; k < r + LP_CELL; k++) any |= (sp->rows[k] & 0x000FFFFEu) != 0; mb += any != lp_mget(r); }
      T(!mb, "read: the edge's map as the rows (%d cells differ)", mb); }
    const int w0 = hf_writes; for (int b = 0; b < 800; b++) pblk();
    T(hf_writes == w0, "read: not saved again after (%d)", hf_writes - w0);
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    T(lp_P0 == sp->P0, "read: key 6 on, bar 1 kept");
    bad += plays_(4 * (int)(sp->n * BAR / 64), FX_WAH, sp->A, sp->W, sp->n * BAR, 0, "read: plays at the same tape place");
    return bad;
}
static int c_bad(int how)
{
    int bad = 0; boot(how);
    static const char *const H[] = { "", "a word changed", "cut short", "none", "key 6 first" };
    T(kv[FX_REC] == KN_D[FX_REC] && !ke_n && !lp_dirty && hf_reads <= 1, "%s: an empty loop, %d bars (%d, %d steps, dirty %d)", H[how], KN_D[FX_REC], kv[FX_REC], ke_n, lp_dirty);
    { uint32_t any = 0; for (int r = 0; r < LP_ROWS; r++) any |= lp_row(lp_mem(), r); T(!any, "%s: no rows", H[how]); }
    if (how == 4) { for (int b = 0; b < 30; b++) pblk(); T(S()->on && lp_anch, "key 6 first: it plays"); }
    T(!hf_writes, "%s: nothing written (%d)", H[how], hf_writes);
    return bad;
}

/* 0.31b (Tim: "let's fix that", the older effect on the whole mix after a reboot): gate on track 1 and trem on track 2
 * written in the same instant: the loop never has the gate alone, so the gate's own track comes only from when it was
 * written. Saved, a fresh boot: trem on 2, the gate still on 1 under it; a 0.29-0.31 file (no tracks):
 * read as before, the gate on the whole mix */
typedef struct { uint8_t data[1 << 18]; int len, n; int64_t A, W; } saved2_t;
static saved2_t *sq;
static int64_t T_A, T_W; static int T_n;
static int two_(int nblk, const char *what, int want2)   /* in the overlap: trem on 2, the gate the older on want2 */
{
    int bad = 0, in = 0; const int64_t lsm = (int64_t)T_n * BAR;
    for (int b = 0; b < nblk; b++) {
        const int64_t h = head; pblk();
        const int64_t d = ((h - T_A) % lsm + lsm) % lsm;
        if (d < 1024 || d > T_W - 1024) continue;
        in++;
        if (cur.fx != FX_TREM || cur.fx2 != FX_GATE || cur.tracks != 2 || cur.tracks2 != want2) {
            if (!bad++) printf("  %s: block %d, %lld into the gate: fx %d / %d, tracks %d / %d (want trem / gate, 2 / %d)\n",
                               what, b, (long long)d, cur.fx, cur.fx2, cur.tracks, cur.tracks2, want2);
        }
    }
    if (!bad && in < 50) { printf("  %s: %d blocks in the overlap\n", what, in); bad = 1; }
    return bad;
}
static int c_write2(void)
{
    int bad = 0; setup();
    head = 40LL * Li + 7000;
    for (int b = 0; b < 60; b++) pblk();
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    T_n = lp_n; const int64_t lsm = (int64_t)T_n * BAR;
    T_A = 42LL * Li + 900; T_W = Li;
    till(T_A); fxk(FX_REC, 1); fxk(FX_GATE, 1); kx(20, 1);   /* the gate on track 1, trem on 2 in the same instant: */
    fxk(FX_TREM, 1); kx(20, 0); kx(21, 1);            /* the loop never has the gate alone */
    while (head < T_A + T_W) pblk();
    fxk(FX_TREM, 0); kx(21, 0); fxk(FX_GATE, 0); fxk(FX_REC, 0);
    bad += two_(2 * (int)(lsm / 64), "write2: before a reboot", 1);
    for (int b = 0; b < 400; b++) pblk();
    T(hf_len > 4 * LPF_HDR, "write2: saved (%d bytes)", hf_len);
    memcpy(sq->data, hf_data, (size_t)hf_len); sq->len = hf_len; sq->n = T_n; sq->A = T_A; sq->W = T_W;
    return bad;
}
static int c_read2(int v1)                            /* v1: the file as 0.29 .. 0.31 wrote it */
{
    int bad = 0; setup();
    memcpy(hf_data, sq->data, (size_t)sq->len); hf_len = sq->len; snprintf(hf_path, sizeof hf_path, "%s", LPF_PATH);
    if (v1) {                                         /* the tracks' words out, version 1, the sum again */
        uint32_t *w = (uint32_t *)hf_data; const int nw = hf_len / 4;
        int k = LPF_HDR; for (uint32_t r = 0; r < w[4]; r++) k += 2;
        k += (int)w[5];
        const int nt = nw - 1 - k;
        T(nt == LPF_NT, "v1: %d track words (want %d)", nt, LPF_NT);
        w[1] = 1; uint32_t sum = 0; for (int i = 0; i < k; i++) sum += w[i];
        w[k] = sum; hf_len = 4 * (k + 1);
    }
    T_n = sq->n; T_A = sq->A; T_W = sq->W;
    head = 40LL * Li + 300;
    tc_event(OP1_EV_BOOT_DONE, 0);
    for (int b = 0; b < 80; b++) pblk();
    T(lp_n == T_n && ke_n >= 0 && hf_reads == 1, "%s: read (%d bars, %d reads)", v1 ? "v1" : "read2", lp_n, hf_reads);
    latch(); fxmode(); for (int b = 0; b < 4; b++) pblk();
    bad += two_(2 * (int)((int64_t)T_n * BAR / 64), v1 ? "v1: after a reboot (the gate on the whole mix, as 0.31)" : "read2: after a reboot", v1 ? 0 : 1);
    const int w0 = hf_writes; for (int b = 0; b < 800; b++) pblk();
    if (!v1) T(hf_writes == w0, "read2: not saved again after (%d)", hf_writes - w0);
    return bad;
}

int main(void)
{
    sp = mmap(0, sizeof *sp, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    sq = mmap(0, sizeof *sq, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    if (sp == MAP_FAILED || sq == MAP_FAILED) { printf("no shared memory\n"); return 1; }
    static const char *const N[] = { "keep", "tloop", "tloop off a bar line", "seek", "write", "read", "a word changed", "cut short", "no file", "key 6 first",
                                     "write2", "read2", "v1" };
    int bad = 0, runs = 0;
    for (int c = 0; c < 13; c++) {
        fflush(stdout);
        const pid_t pid = fork();
        if (pid == 0) {
            const int r = c == 0 ? c_keep() : c == 1 ? c_tloop(0) : c == 2 ? c_tloop(1) : c == 3 ? c_seek() : c == 4 ? c_write() : c == 5 ? c_read()
                        : c == 10 ? c_write2() : c == 11 ? c_read2(0) : c == 12 ? c_read2(1) : c_bad(c - 5);
            fflush(stdout); _exit(r != 0);
        }
        int st = 0; waitpid(pid, &st, 0); runs++;
        const int f = !WIFEXITED(st) || WEXITSTATUS(st) != 0; bad += f;
        if (f) printf("  (%s: FAILED)\n", N[c]);
    }
    printf("pin: the FX loop on the tape's bars over key 6, tape stops, moves and its loop; back in at once; saved and read back, two effects on their own tracks after a reboot (%d of %d wrong)\n", bad, runs);
    printf(bad ? "1 FAILED\n" : "all passed\n");
    return bad != 0;
}
