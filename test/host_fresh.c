/* 0.27 (Tim, after the release: "pressing low F showed looping at the first 1/16th but I could hear that it was playing
 * the second, that offset went all the way up the scale. Then I turned the mode on and off a few times, and it resolved
 * itself"): a fresh key 6 press must put key 1 on the tape's bar line whatever the beat clock's phase is then. The clock
 * models: A restarts on a beat at the tape's start (Heaven's Gates 0.3 saw that on the OP-1), B keeps its play time, C sits
 * on the tape's position (our locates move it), D starts on the tape's grid where the head is when the tape starts, then
 * keeps its play time (our locates don't move it: the SDK's "restarts on a beat when the tape starts" with "a beat sits at
 * a multiple of len"). The cases: the tape stopped and played again under key 6 with a chop playing, then key 6 off, then
 * a fresh press; the tape stopped somewhere in a bar and played again with key 6 off, then a press; a plain press.
 *   cc -std=gnu99 -DOP1_HOST -O1 -Wall -Wextra -Wno-deprecated-declarations -Wno-unused-function \
 *      -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_fresh.c -o test/host_fresh -lm && (cd test && ./host_fresh) */
#define main host_main
#include "host_tc.c"
#undef main
#include <sys/wait.h>
#include <unistd.h>

enum { CK_A, CK_B, CK_C, CK_D };
enum { SC_UNDER, SC_OFF, SC_PLAIN };
/* one case: 0 right; else prints why */
static int one(int bpm10, int clock, int scene, int keyheld, int stopoff)
{
    quiet = 1; { static int16_t pool[216 * 1024]; tc_echo.ptr = pool; tc_echo.size = sizeof pool; }
    const int32_t Li = (int32_t)(26460000LL / bpm10); const int64_t bar = 4LL * Li, L = Li / 4;
    lat_model = 2; lead = 64; tc_lat = 2; tc_bias = 64; pending = 0;
    int64_t head = (int64_t)Li * 40;                  /* on a bar line */
    tl_in = head; tl_out = tl_in + 2 * bar; tl_on = 1; /* a 2-bar loop on the bar markers */
    int64_t cp = head; int playing = 1, was = 1, bad = 0;
    /* the first part: under key 6 (latched, a chop held, the tape stopped and played), or the tape alone */
    const int sb = 10 + 500 + stopoff, sp = sb + 200, s6off = sp + 300, s2 = s6off + 300 + (scene == SC_PLAIN ? stopoff : 0);
    const int nblk = s2 + 700;
    for (int blk = 0; blk < nblk; blk++) {
        if (scene == SC_UNDER) {
            if (blk == 10) { key(K_S6, 1); key(K_S6, 0); }   /* latched: the juggler */
            if (blk == 20) kx(keyheld, 1);            /* a chop held */
            if (blk == s6off) { kx(keyheld, 0); key(K_S6, 1); key(K_S6, 0); }   /* let go, key 6 off */
        }
        if (scene != SC_PLAIN) {
            if (blk == sb) playing = 0;               /* the tape stopped */
            if (blk == sp) playing = 1;               /* and played again */
        }
        if (blk == s2) { key(K_S6, 1); key(K_S6, 0); kx(0, 1); }   /* a fresh press, key 1 */
        transport = playing ? OP1_TAPE_PLAYING : OP1_TAPE_STOPPED;
        if (playing && !was) {
            if (clock == CK_A) cp = 0;                /* A: a beat at the tape's start */
            if (clock == CK_D) cp = head;             /* D: the tape's grid where the head is */
        }
        if (clock == CK_C) cp = head;
        was = playing;
        host_speed = playing ? 64 << 21 : 0;
        host_pos_q6 = (int32_t)((head + lead) << 6);
        op1_beat_t *bt = host_beat();
        const int64_t into = (cp % Li + Li) % Li;
        bt->len = Li << 14; bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
        bt->step = playing ? 0x100000 : 0; bt->follows_tape = 1; bt->tape_pos = (int32_t)head;
        tc_block();
        if (blk > s2 + 2 * (L / 64 + 1) && blk < s2 + 600) {   /* key 1 a while: the head in the bar's first step, where the step is */
            const int64_t w = (((int64_t)x - bar_a) % L + L) % L, hb = ((head - tl_in) % bar + bar) % bar;   /* the head we hear */
            if (w > 256 && w < L - 256 && (hb < w - 160 || hb > w + 160)) {
                if (!bad++) printf("  bpm %d clock %c %s key %d stop %d: blk %d, key 1 plays %lld into the bar, want %lld (bar_a %+lld)\n",
                                   bpm10, "ABCD"[clock], scene == SC_UNDER ? "under" : scene == SC_OFF ? "off" : "plain", keyheld + 1,
                                   stopoff, blk, (long long)hb, (long long)w, (long long)((((int64_t)bar_a - lead - tl_in) % bar + bar) % bar));
            }
        }
        if (playing) {
            head += 64; cp += 64;
            if (pending && --pending == 0) head = pend_target;
            if (tl_on && head + lead >= tl_out) head -= tl_out - tl_in;
        }
    }
    const int64_t off = (((int64_t)bar_a - lead - tl_in) % bar + bar) % bar;   /* bar_a is on the head we read, a lead ahead */
    if (!bad && off && off != bar) { bad = 1; printf("  bpm %d clock %c: bar_a %+lld off the bar line\n", bpm10, "ABCD"[clock], (long long)off); }
    if (!bad && !active) { bad = 1; printf("  bpm %d clock %c: not playing at the end\n", bpm10, "ABCD"[clock]); }
    return bad != 0;
}

int main(void)
{
    const int BPM[] = { 1030, 1200, 1337 }, KEY[] = { 1, 2, 7, 15 }; int OFF[24]; for (int i = 0; i < 24; i++) OFF[i] = 15 * i;   /* through a beat and more */
    int runs = 0, bad = 0, badc[4] = { 0 }, bads[3] = { 0 };
    for (unsigned b = 0; b < 3; b++) for (int c = 0; c < 4; c++) for (int sc = 0; sc < 3; sc++)
        for (unsigned k = 0; k < (sc == SC_UNDER ? 4u : 1u); k++) for (unsigned o = 0; o < 24; o++) {
            fflush(stdout);
            const pid_t pid = fork();
            if (pid == 0) { const int r = one(BPM[b], c, sc, KEY[k], OFF[o]); fflush(stdout); _exit(r); }
            int st = 0; waitpid(pid, &st, 0); runs++;
            const int f = !WIFEXITED(st) || WEXITSTATUS(st) != 0; bad += f; badc[c] += f; bads[sc] += f;
        }
    printf("fresh: key 6 pressed afresh after a stop under key 6, after a stop with it off, and plainly; key 1 the bar line, "
           "clocks A B C D (%d of %d wrong: %d %d %d %d; under %d, off %d, plain %d)\n", bad, runs, badc[0], badc[1], badc[2], badc[3], bads[0], bads[1], bads[2]);
    printf(bad ? "1 FAILED\n" : "all passed\n");
    return bad != 0;
}
