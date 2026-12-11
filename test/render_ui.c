/* Chop And Punch's pop-up as its own code draws it (0.18): each scene sets the state the screen reads (the snap, the chop
 * bar's d_* and the knobs) and prints tc_draw's lines and texts for test/render_ui.py, which draws them in the OP-1's
 * font (as Heaven's Gates' preview does).
 * cc -std=gnu99 -DOP1_HOST -I test/mock/harness -I test/mock -I $SDK -I chopunch test/render_ui.c -o test/render_ui -lm
 * test/render_ui <scene>      (punch-1 .. punch-5, chop-1 .. chop-4)
 * test/render_ui chop:len,order,width,n,held,play,head,back,nomem | punch:fx,k,tracks,mem   (any state: the manual's
 *   figures, manual/make_page.py, and the GitHub page's GIFs, test/readme_gifs.py); 0.24: LOOP=bars,tick,writing,rec and LATCH=1
 *   in the environment add Record's loop and Latch; 0.27: DBL=1, 2x */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TC_HOST_TEXT
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
int op1_tape_pos_set(int32_t s) { (void)s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }   /* 0.26: no saved row */
int16_t host_sine[8192]; int16_t host_vel[8];
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    printf("%d %d %d %d %d %d %d %d %d\n", p->x, p->y, q->x, q->y, w, c[0], c[1], c[2], c[3]);
}
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c)
{
    printf("TEXT %d %d %d %d %d %d %d %s\n", xq, y, size, align, c[0], c[1], c[2], s);   /* x in Q10 */
}

static void punch(int f, int k, uint8_t tracks)
{
    snap_t *s = &snaps[snap_i]; s->on = 1; s->mode = 1; s->fx = (int8_t)f; s->tracks = tracks; if (f >= 0) kv[f] = (uint8_t)k;
}
static void chop(int len, int order, int32_t width, int n, uint32_t held, int play, int head, int back)
{
    snap_t *s = &snaps[snap_i]; s->on = 1; s->mode = 0; s->len = (uint8_t)len; s->order = (uint8_t)order; s->back = (uint8_t)back;
    s->nchop = 3; cw = width; d_n = (int8_t)n; d_held = held; d_play = (int8_t)play; d_head = (int16_t)head; bk_nomem = 0;
}
int main(int argc, char **argv)
{
    const char *sc = argc > 1 ? argv[1] : "chop-1";
    memset(snaps, 0, sizeof snaps); snap_i = 0; kn_fx = -1; for (int f = 0; f < FX_N; f++) kv[f] = KN_D[f];
    snaps[0].fx2 = snaps[1].fx2 = -1;                 /* one effect unless a scene says two */
    if (!strcmp(sc, "punch-1")) punch(FX_FORMANT, 24, 0);             /* mouth, eh (0.20: orange 0 .. 32, oo .. ee): a master effect */
    else if (!strcmp(sc, "punch-2")) punch(FX_THROW, 2, 0);           /* echo, 1/8 dotted (needs its memory: give it) */
    else if (!strcmp(sc, "punch-3")) punch(FX_GATE, 1, 0);            /* gate, 1/16, no tracks */
    else if (!strcmp(sc, "punch-4")) punch(FX_GATE, 1, 1 | 4);        /* tracks 1 and 3 */
    else if (!strcmp(sc, "punch-5")) punch(-1, 0, 0);                 /* nothing held */
    else if (!strcmp(sc, "chop-1")) chop(LEN_16, 0, -CW_FULL / 4, 16, 1u << 2 | 1u << 5 | 1u << 9, 5, 358, 0);
    else if (!strcmp(sc, "chop-2")) chop(LEN_8, 1, 0, 8, 1u << 1 | 1u << 3 | 1u << 6, 3, 435, 0);
    else if (!strcmp(sc, "chop-3")) chop(LEN_8T, 2, CW_FULL / 2, 12, 1u << 2 | 1u << 7 | 1u << 10, 7, 657, 0);
    else if (!strcmp(sc, "chop-4")) chop(LEN_16, 0, -CW_FULL / 4, 16, 1u << 2 | 1u << 5 | 1u << 9, 5, 358, 1);
    else if (!strncmp(sc, "chop:", 5)) {              /* any juggler state (the manual's and README's frames):          */
        int len, order, width, n, play, head, back, nomem; unsigned held;   /* chop:len,order,width,n,held,play,head,back,nomem */
        if (sscanf(sc + 5, "%d,%d,%d,%d,%u,%d,%d,%d,%d", &len, &order, &width, &n, &held, &play, &head, &back, &nomem) != 9) return 1;
        chop(len, order, width, n, held, play, head, back); bk_nomem = (uint8_t)nomem;
    } else if (!strncmp(sc, "punch:", 6)) {           /* any FX state: punch:fx,k,tracks,mem (fx -1: none held; mem: the pool buffer) */
        int f, k, tracks, mem;
        if (sscanf(sc + 6, "%d,%d,%d,%d", &f, &k, &tracks, &mem) != 4) return 1;
        punch(f, k, (uint8_t)tracks);
        if (mem) { static int16_t pool[16]; tc_echo.ptr = pool; tc_echo.size = 408 * 1024; }   /* the view only checks it's there */
    }
    else if (!strncmp(sc, "two:", 4)) {               /* two effects (0.22, Tim's B): two:older,k_older,newer,k_newer,tracks */
        int f1, k1, f2, k2, tracks;
        if (sscanf(sc + 4, "%d,%d,%d,%d,%d", &f1, &k1, &f2, &k2, &tracks) != 5) return 1;
        kv[f1] = (uint8_t)k1; punch(f2, k2, (uint8_t)tracks); snaps[snap_i].fx2 = (int8_t)f1;
        static int16_t pool[16]; tc_echo.ptr = pool; tc_echo.size = 408 * 1024;
    }
    else { fprintf(stderr, "render_ui: no scene %s\n", sc); return 1; }
    if (!strcmp(sc, "punch-2")) { static int16_t mem[16]; tc_echo.ptr = mem; }
    const char *lp = getenv("LOOP");                  /* 0.24: LOOP=bars,tick,writing,rec: Record's loop on the edge (rec: Record */
    if (lp) {                                         /* held, the fist turned over; it needs the pool, punch's mem 1) */
        int b, t, w, r, wn = 0; if (sscanf(lp, "%d,%d,%d,%d,%d", &b, &t, &w, &r, &wn) < 4) return 1;   /* (wn: the red's ticks) */
        lp_bars = (uint8_t)b; lp_pos = t; lp_wr = (uint8_t)w; snaps[snap_i].rec = (uint8_t)r; lp_wn = wn;
    }
    const char *mp = getenv("MAP");                   /* 0.24: MAP=a-b,a-b,...: the ticks the loop holds effects at (the map's */
    for (int a, b, k; mp && sscanf(mp, "%d-%d%n", &a, &b, &k) == 2; mp += k, mp += *mp == ',') /* cells, by their middles) */
        for (int c = 0; c < LP_ROWS / LP_CELL; c++) { const int m = c * LP_CELL + LP_CELL / 2; if (m >= a && m < b) lp_mset(c * LP_CELL, 1); }
    if (getenv("LATCH")) lat_on = 1;                  /* 0.24: Latch on (the juggler) */
    if (getenv("LEN")) { kv[FX_REC] = (uint8_t)atoi(getenv("LEN")); kn_fx = FX_REC; kn_push = 1; }   /* 0.27: orange pushed, the length */
    if (getenv("DBL")) snaps[snap_i].dbl = 1;         /* 0.27: 2x on */
    printf("FRAME\n"); tc_draw();
    return 0;
}
