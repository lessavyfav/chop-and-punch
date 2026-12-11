/* 0.27 (Tim: "beat 1 was playing beat 2", "I found the kick/1 on 16"): s6 latched, a chop held, the tape stopped (or one
 * block of it glitched), then played again, then key 1. Key 1 must be the tape's bar line, whatever the beat clock does at
 * a tape start: A restarts on a beat (Heaven's Gates 0.3 saw it on the OP-1), B keeps its play time (our locates don't move
 * it), C sits on the tape's position (our locates move it). Also the tape going on a while after the stop (a spin-down)
 * and moved while stopped. Then no chops: the tape must be where it'd have played. A new tempo while stopped starts afresh. Each case runs in its own process,
 * from host_tc's start.
 *   cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-function \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_restart.c -o $T/host_restart -lm
 *   (cd test && $T/host_restart) */
#define main host_main
#include "host_tc.c"
#undef main
#include <sys/wait.h>
#include <unistd.h>

enum { CK_A, CK_B, CK_C };
/* one case: 0 right; else prints why */
static int one(int bpm10, int clock, int keyheld, int stopoff, int stopn, int coast, int moved, int tempo)
{
    quiet = 1; { static int16_t pool[216 * 1024]; tc_echo.ptr = pool; tc_echo.size = sizeof pool; }
    const int32_t Li = (int32_t)(26460000LL / bpm10); const int64_t bar = 4LL * Li, L = Li / 4;
    lat_model = 2; lead = 64; tc_lat = 2; tc_bias = 64; pending = 0;
    int64_t head = (int64_t)Li * 40;                  /* on a bar line */
    tl_in = head; tl_out = tl_in + 2 * bar; tl_on = 1; /* a 2-bar loop on the bar markers */
    int64_t cp = head, nat = head;                    /* the clock: on the tape's grid to begin with; the tape as it'd play */
    int playing = 1, was = 1, bad = 0;
    const int sb = 10 + 500 + stopoff;                /* the stop: some way into the held chop's steps */
    for (int blk = 0; blk < sb + 1100; blk++) {
        if (blk == 10) { key(K_S6, 1); key(K_S6, 0); }   /* latched: the juggler */
        if (blk == 20) kx(keyheld, 1);                /* a chop held */
        if (blk == sb) playing = 0;                   /* the tape stopped */
        if (blk == sb + stopn) playing = 1;           /* and played again */
        if (blk == sb + 400) { kx(keyheld, 0); kx(0, 1); }   /* now key 1 */
        if (blk == sb + 800) kx(0, 0);                /* and none: the tape as it'd have played */
        transport = playing ? OP1_TAPE_PLAYING : OP1_TAPE_STOPPED;
        if (playing && !was && clock == CK_A) cp = 0; /* A: a beat at the tape's start */
        if (clock == CK_C) cp = head;
        was = playing;
        const int moving = playing || blk < sb + coast;   /* a spin-down: stopped, the tape still going */
        host_speed = moving ? 64 << 21 : 0;
        host_pos_q6 = (int32_t)((head + lead) << 6);
        op1_beat_t *bt = host_beat();
        const int64_t into = (cp % Li + Li) % Li;
        bt->len = (tempo && blk >= sb + 100 ? Li * 9 / 10 : Li) << 14; bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
        bt->step = playing ? 0x100000 : 0; bt->follows_tape = 1; bt->tape_pos = (int32_t)head;
        tc_block();
        if (!tempo && blk > sb + 810 && (head < nat - 8 || head > nat + 8)) {   /* no chops: the tape where it'd be, as if never chopped */
            if (!bad++) printf("  bpm %d clock %c key %d stop %d +%d coast %d moved %d: blk %d, no chops, the head %+lld from the tape's own\n",
                               bpm10, "ABC"[clock], keyheld + 1, stopoff, stopn, coast, moved, blk, (long long)(head - nat));
        }
        if (!tempo && blk > sb + 400 + 2 * (L / 64 + 1) && blk < sb + 800) {   /* key 1 a while: the head in the bar's first step, where the step is */
            const int64_t w = (((int64_t)x - bar_a) % L + L) % L, hb = ((head - tl_in) % bar + bar) % bar;   /* the head we hear */
            if (w > 256 && w < L - 256 && (hb < w - 160 || hb > w + 160)) {
                if (!bad++) printf("  bpm %d clock %c key %d stop %d +%d coast %d moved %d: blk %d, the head %lld into the bar, want %lld (bar_a %+lld)\n",
                                   bpm10, "ABC"[clock], keyheld + 1, stopoff, stopn, coast, moved, blk, (long long)hb, (long long)w,
                                   (long long)((((int64_t)bar_a - lead - tl_in) % bar + bar) % bar));
            }
        }
        if (!playing && moved && blk == sb + stopn - 1) {   /* moved by hand while stopped */
            head += moved; nat += moved;
            while (head + lead >= tl_out) head -= tl_out - tl_in;
            while (nat + lead >= tl_out) nat -= tl_out - tl_in;
        }
        if (moving) {
            head += 64; nat += 64; cp += 64;
            if (pending && --pending == 0) head = pend_target;
            if (tl_on && head + lead >= tl_out) head -= tl_out - tl_in;
            if (tl_on && nat + lead >= tl_out) nat -= tl_out - tl_in;
        }
    }
    const int64_t off = (((int64_t)bar_a - lead - tl_in) % bar + bar) % bar;   /* bar_a is on the head we read, a lead ahead */
    if (tempo) { if (lenq != (Li * 9 / 10) << 14 || !active) { bad = 1; printf("  bpm %d clock %c key %d: a new tempo while stopped, still the old (%d)\n", bpm10, "ABC"[clock], keyheld + 1, (int)(lenq >> 14)); } return bad; }   /* afresh */
    if (!bad && off) { bad = 1; printf("  bpm %d clock %c key %d stop %d +%d: bar_a %+lld off the bar line\n", bpm10, "ABC"[clock], keyheld + 1, stopoff, stopn, (long long)off); }
    if (!bad && !active) { bad = 1; printf("  bpm %d clock %c key %d: not playing at the end\n", bpm10, "ABC"[clock], keyheld + 1); }
    return bad != 0;
}

int main(void)
{
    const int BPM[] = { 1030, 1200, 1337 }, KEY[] = { 0, 2, 7, 15 }; int OFF[27]; for (int i = 0; i < 27; i++) OFF[i] = 3 * i;   /* every 3rd block of a step and more */
    const struct { int n, coast, moved, tempo; } ST[] = { { 200, 0, 0, 0 }, { 1, 0, 0, 0 }, { 200, 40, 0, 0 }, { 200, 0, 12345, 0 }, { 200, 0, 0, 1 } };
    int runs = 0, bad = 0, badc[3] = { 0 };
    for (unsigned b = 0; b < 3; b++) for (int c = 0; c < 3; c++) for (unsigned k = 0; k < 4; k++)
        for (unsigned o = 0; o < 27; o++) for (unsigned s = 0; s < 5; s++) {
            fflush(stdout);
            const pid_t pid = fork();
            if (pid == 0) { const int r = one(BPM[b], c, KEY[k], OFF[o], ST[s].n, ST[s].coast, ST[s].moved, ST[s].tempo); fflush(stdout); _exit(r); }
            int st = 0; waitpid(pid, &st, 0); runs++;
            const int f = !WIFEXITED(st) || WEXITSTATUS(st) != 0; bad += f; badc[c] += f;
        }
    printf("restart: the tape stopped under s6 with a chop playing, a glitch, a spin-down, moved, a new tempo; key 1 the bar line after, the tape its own with none, "
           "clocks A B C (%d of %d wrong: %d %d %d)\n", bad, runs, badc[0], badc[1], badc[2]);
    printf(bad ? "1 FAILED\n" : "all passed\n");
    return bad != 0;
}
