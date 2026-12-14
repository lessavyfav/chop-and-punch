/* 0.31: the block at rest (key 6 off and nothing left to do: tc_settled) changes nothing the whole block wouldn't.
 * A random player (s6 taps and holds, Shift, chop and FX keys, track keys, the knobs and pushes, the tape stopping,
 * the page left, the main loop's service, a beat clock that runs, stops and follows the tape) drives the plugin; each
 * block that rests runs twice from the same memory, at rest and whole (host_no_rest), and all of the program's
 * memory (its data and bss: the plugin's statics, the pool, the outputs, the tape model) must come out the same.
 *   cc -std=gnu99 -DOP1_HOST -O0 -Wall -Wextra -Wno-unused-function -Wno-deprecated-declarations \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_rest.c -o test/host_rest -lm && test/host_rest
 * TRACE=1 prints a line a block instead (a hash of the sound, the track volumes and pans, the locates and the pop-up):
 * the same player against another version's source (-DPLUG='"path/chopunch.c"') shows where they part.
 * -O0 only: at -O1 clang keeps statics in registers across the raw memory copies and the comparison means nothing.
 * (-DOLD_PLUG for a version without the rest.) SEEDS=n, BLKS=n: how many runs, how long; ONLY=n: run n alone. -DTC_CPU: the CPU build's counts too. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#ifndef PLUG
#define PLUG "../chopunch/chopunch.c"
#endif
#include PLUG

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles, host_chop_cycles;
static int32_t pend = -1, pend_n, last_loc = -1; static uint32_t n_locates;
static int transport = OP1_TAPE_PLAYING;
int op1_tape_pos_set(int32_t s) { pend = s; pend_n = 2; n_locates++; last_loc = s; return 0; }
int op1_tape_transport(void) { return transport; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
static uint32_t n_toasts;
void op1_toast(const char *t) { (void)t; n_toasts++; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; }
int16_t host_sine[8192]; int16_t host_vel[8];
static int16_t pool[408 * 512];                       /* the echo pool (in bss: compared with the rest) */

static uint32_t rs;                                   /* the player's dice */
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static int chance(int per_mille) { return (int)(rnd() % 1000) < per_mille; }
static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int page = 2;                                  /* the mode the keys come from (2: tape) */
static void key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, (int16_t)page, 0 }; tc_input(&in); }
static void knob(int k, int d) { op1_input in = { OP1_IN_KNOB, (uint8_t)k, 0, 0, (int16_t)d, (int16_t)page, 0 }; tc_input(&in); }
static uint8_t down[24]; static uint8_t s6_dn, push_dn[4];

static int32_t beat_t, beat_L = 22050; static int clock_mode;   /* 0 runs, 1 stands still, 2 follows the tape */
static uint32_t t_sound;
static void feed(void)                                /* the tape's sound this block, its head, the beat clock */
{
    for (int i = 0; i < 64; i++) {
        t_sound += 1; const uint32_t r = rnd();
        host_out_l[i] = (int16_t)((int32_t)(r >> 17) - 16384 + (int32_t)((t_sound * 37u) & 0x3FF) * 8);
        host_out_r[i] = (int16_t)((int32_t)(r & 0x7FFF) - 16384);
    }
    const int adv = transport == OP1_TAPE_PLAYING ? 64 : 0;
    host_speed = adv << 21;
    if (pend >= 0 && --pend_n <= 0) { host_pos_q6 = pend << 6; pend = -1; } else host_pos_q6 += adv << 6;
    op1_beat_t *b = host_beat();
    b->len = beat_L << 14; b->follows_tape = clock_mode == 2;
    b->step = clock_mode == 2 ? adv << 14 : 0x100000; b->tape_pos = host_pos_q6 >> 6;
    if (clock_mode == 2) { const int32_t tp = host_pos_q6 >> 6; beat_t = tp % beat_L; }
    else if (clock_mode == 0) beat_t = (beat_t + 64) % beat_L;
    b->next = (beat_L - beat_t) << 14;
}
typedef struct { int at, code, pressed, knob; } ev_t;   /* a gesture's later moves */
static ev_t q[96]; static int nq, blk_now;
static void later(int dt, int code, int pressed) { if (nq < 96) q[nq++] = (ev_t){ blk_now + dt, code, pressed, 0 }; }
static void later_knob(int dt, int k, int d) { if (nq < 96) q[nq++] = (ev_t){ blk_now + dt, k, d, 1 }; }
static void press_for(int idx, int dt) { const int c = code_of(idx); if (down[idx]) return; down[idx] = 1; key(c, 1); later(dt, c, 0); }
static void player(int on_phase)                      /* this block's moves */
{
    for (int i = 0; i < nq; ) {                       /* the gestures' moves now due */
        if (q[i].at > blk_now) { i++; continue; }
        const ev_t e = q[i]; q[i] = q[--nq];
        if (e.knob) knob(e.code, e.pressed);
        else { const int idx = key_index(e.code); if (idx >= 0) { if (down[idx] == e.pressed) continue; down[idx] = (uint8_t)e.pressed; } key(e.code, e.pressed); }
    }
    const int busy = on_phase ? 60 : 4;               /* per mille, each kind */
    if (chance(on_phase ? 8 : 6)) {                   /* s6: a tap latches, a hold lets go */
        if (!s6_dn) { key(K_S6, 1); s6_dn = 1; } else { key(K_S6, 0); s6_dn = 0; }
    }
    const int fxm = snaps[snap_i].on && snaps[snap_i].mode;
    if (on_phase && chance(12)) {                     /* gestures (whatever the mode: a wrong one still plays) */
        switch (rnd() % 4) {
        case 0:                                       /* an effect, maybe on tracks, maybe a second */
            if (!fxm) { key(K_SHIFT, 1); key(K_SHIFT, 0); }
            press_for(1 + (int)(rnd() % 19), 30 + (int)(rnd() % 1500));
            if (chance(500)) press_for(20 + (int)(rnd() % 4), 20 + (int)(rnd() % 1500));
            if (chance(400)) press_for(1 + (int)(rnd() % 4), 20 + (int)(rnd() % 800));   /* gate, trem, fade, sway: on tracks */
            if (chance(300)) later_knob((int)(rnd() % 40), 3, (int)(rnd() % 9 - 4) * 1024);
            break;
        case 1: {                                     /* Record: its length on orange, keys while it's held, a pass or two */
            if (!fxm) { key(K_SHIFT, 1); key(K_SHIFT, 0); }
            const int len = 100 + (int)(rnd() % 3000);
            press_for(0, len);
            if (chance(500)) later_knob(2, 3, (int)(rnd() % 5 - 1) * 1024);
            for (int k = 0; k < 3; k++) if (chance(600)) { const int t0 = (int)(rnd() % (unsigned)len); later(t0, code_of(1 + (int)(rnd() % 19)), 1); later(t0 + 20 + (int)(rnd() % 400), code_of(1 + (int)(rnd() % 19)), 0); }
            if (chance(300)) { later(len + 5, K_ORANGE_PUSH, 1); later(len + 9, K_ORANGE_PUSH, 0); }
            break; }
        case 2:                                       /* the juggler: chops, Back, the width */
            if (fxm) { key(K_SHIFT, 1); key(K_SHIFT, 0); }
            for (int k = (int)(rnd() % 4); k > 0; k--) press_for((int)(rnd() % 16), 20 + (int)(rnd() % 900));
            if (chance(400)) press_for(J_BACK, 10 + (int)(rnd() % 600));
            if (chance(400)) later_knob((int)(rnd() % 30), 3, (int)(rnd() % 17 - 8) * 1024);
            if (chance(150)) press_for(16 + (int)(rnd() % 8), 10 + (int)(rnd() % 300));
            break;
        default:                                      /* the length off, or a new one, from orange with Record */
            press_for(0, 40); later_knob(3, 3, chance(500) ? -4096 : (int)(rnd() % 5) * 1024);
        }
    }
    if (chance(busy / 4)) { key(K_SHIFT, 1); key(K_SHIFT, 0); }   /* FX mode and back */
    if (chance(busy)) {                               /* a key on the keyboard: down or up */
        const int i = (int)(rnd() % 24);
        down[i] ^= 1; key(code_of(i), down[i]);
    }
    if (chance(busy / 8)) {                           /* let everything go */
        for (int i = 0; i < 24; i++) if (down[i]) { down[i] = 0; key(code_of(i), 0); }
    }
    if (chance(busy / 2)) knob((int)(rnd() % 4), (int)(rnd() % 9 - 4) * 1024);
    if (chance(busy / 6)) { const int k = (int)(rnd() % 4); push_dn[k] ^= 1; key(0x3B + k, push_dn[k]); }
    if (transport == OP1_TAPE_PLAYING ? chance(1) : chance(8)) transport = transport == OP1_TAPE_PLAYING ? OP1_TAPE_STOPPED : OP1_TAPE_PLAYING;
    if (chance(2)) { clock_mode = (int)(rnd() % 3); if (chance(300)) beat_L = 11025 + (int32_t)(rnd() % 22050); }
    if (chance(1)) { page = 5; tc_event(OP1_EV_MODE, 5); }   /* off the tape page */
    else if (page != 2 && chance(30)) { page = 2; tc_event(OP1_EV_MODE, 2); }
}

/* the program's memory: its data and bss (the plugin is in this translation unit, so all its statics are here) */
typedef struct { uint8_t *p; unsigned long n; } sect_t;
static sect_t sec[3]; static int nsec; static uint8_t *snap0, *snap1; static unsigned long total;
static void mem_init(void)
{
    static const char *const NAME[3] = { "__data", "__bss", "__common" };
    for (int k = 0; k < 3; k++) {
        unsigned long n = 0; uint8_t *p = getsectiondata(&_mh_execute_header, "__DATA", NAME[k], &n);
        if (p && n) { sec[nsec].p = p; sec[nsec].n = n; nsec++; total += n; }
    }
    snap0 = malloc(total); snap1 = malloc(total);
}
static void mem_save(uint8_t *to) { unsigned long o = 0; for (int k = 0; k < nsec; k++) { memcpy(to + o, sec[k].p, sec[k].n); o += sec[k].n; } }
static void mem_load(const uint8_t *from) { unsigned long o = 0; for (int k = 0; k < nsec; k++) { memcpy(sec[k].p, from + o, sec[k].n); o += sec[k].n; } }
static long mem_diff(const uint8_t *a)                /* the first byte that differs from the memory now, or -1 */
{
    unsigned long o = 0;
    for (int k = 0; k < nsec; k++) {
        if (memcmp(a + o, sec[k].p, sec[k].n)) for (unsigned long i = 0; i < sec[k].n; i++) if (a[o + i] != sec[k].p[i]) return (long)(o + i);
        o += sec[k].n;
    }
    return -1;
}
static const uint8_t *addr_of(long off)
{
    unsigned long o = 0;
    for (int k = 0; k < nsec; k++) { if ((unsigned long)off < o + sec[k].n) return sec[k].p + (off - o); o += sec[k].n; }
    return 0;
}

static long *cov;                                  /* COV=1: how often the player got each state (blocks) */
static const char *const COVN[16] = { "s6 on", "FX mode", "an effect", "two effects", "echo tail", "bounce tail", "ghost tail",
    "Back held", "width on", "track volume ours", "Record loop bars", "loop rows clearing", "wipe", "tape stopped", "off the page", "rest" };
static void cover(int rest)
{
    const int c[16] = { cur.on, cur.on && cur.mode, sl[0].f >= 0 || sl[1].f >= 0, sl[0].f >= 0 && sl[1].f >= 0, echo_live > 0,
        bo_live != 0, gh_live > 0, bk_on, cw != 0 && active, vol_ours != 0, lp_n != 0, lp_ezn != 0,
        wp_left[0] || wp_left[1] || wp_left[2] || lp_wipe || gh_wipe, transport != OP1_TAPE_PLAYING, page_left, rest };
    for (int k = 0; k < 16; k++) cov[k] += c[k] != 0;
}
static uint64_t h;
static void mix(const void *p, size_t n) { const uint8_t *b = p; for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 0x100000001B3ull; }
static void trace_line(uint32_t blk)
{
    h = 0xCBF29CE484222325ull;
    mix(host_out_l, sizeof host_out_l); mix(host_out_r, sizeof host_out_r); mix(host_vol, sizeof host_vol); mix(host_pan, sizeof host_pan);
    mix(&n_locates, sizeof n_locates); mix(&last_loc, sizeof last_loc); mix(&n_toasts, sizeof n_toasts);
    view_t v; memset(&v, 0, sizeof v); make_view(&snaps[snap_i], &v); mix(&v, sizeof v);
    const int8_t dn = d_n, dp = d_play; const uint32_t dh = d_held; const int16_t hd = d_head;
    mix(&dn, 1); mix(&dp, 1); mix(&dh, 4); mix(&hd, 2);
    printf("%u %016llx\n", blk, (unsigned long long)h);
}

int main(void)
{
    const int trace = getenv("TRACE") != 0;
    const int seeds = getenv("SEEDS") ? atoi(getenv("SEEDS")) : 24, blks = getenv("BLKS") ? atoi(getenv("BLKS")) : 30000;
    tc_echo.ptr = pool; tc_echo.size = sizeof pool;
    mem_init(); cov = calloc(16, sizeof *cov);   /* (on the heap: the memory put back each run leaves it) */
    long rests = 0, whole = 0, bad = 0;               /* (locals: the memory put back each run leaves them) */
    const int only = getenv("ONLY") ? atoi(getenv("ONLY")) : 0;   /* ONLY=n: run n alone, from the program's start (a
                                                      * sanitizer build: no memory put back) */
    uint8_t *boot = malloc(total); if (!only) mem_save(boot);   /* each run from the program's start */
    for (int seed = only ? only : 1; seed <= (only ? only : seeds); seed++) {
        if (!only) mem_load(boot); rs = 0x9E3779B9u * (uint32_t)seed | 1u;
        tc_echo.ptr = pool; tc_echo.size = sizeof pool;
        if (seed % 3 == 0) tc_echo.size = 160 * 1024;    /* some runs: a pool too small for Record's loop */
        tc_event(OP1_EV_BOOT_DONE, 0);
        int on_phase = 0, phase_left = 200;
        for (int b = 0; b < blks; b++) {
            if (--phase_left <= 0) { on_phase ^= 1; phase_left = 50 + (int)(rnd() % (on_phase ? 3000 : 5000)); }
            blk_now = b; player(on_phase);
            if (b % 8 == 0) tc_event(OP1_EV_SERVICE, 0);
            feed();
#ifndef OLD_PLUG                                      /* (-DOLD_PLUG: a version before 0.31, TRACE only) */
            if (!trace && tc_settled()) {
                mem_save(snap0);
                tc_block();                           /* at rest */
                mem_save(snap1);
                mem_load(snap0);
                host_no_rest = 1; tc_block(); host_no_rest = 0;   /* whole */
                const long d = mem_diff(snap1);
                if (d >= 0) {
                    if (bad < 8) printf("seed %d block %d: the rest differs at %p (memory offset %ld)\n", seed, b, (const void *)addr_of(d), d);
                    bad++;
                }
                rests++;
            } else
#endif
            { tc_block(); whole++; }
            if (trace) trace_line((uint32_t)b);
#ifndef OLD_PLUG
            if (getenv("COV")) cover(tc_settled());
#endif
        }
    }
    if (!trace) {
        if (getenv("COV")) for (int k = 0; k < 16; k++) printf("%-20s %ld\n", COVN[k], cov[k]);
        printf("%ld blocks at rest, each against the whole block (%lu bytes compared), %ld whole; %ld differ\n", rests, total, whole, bad);
        return bad != 0 || rests == 0;
    }
    return 0;
}
