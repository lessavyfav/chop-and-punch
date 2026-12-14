/* 0.30's speed pass: the pop-up's still part (kept as pixel runs, put back) against drawing it all, pixel for pixel,
 * in a stand-in rasterizer (Heaven's Gates' test/harness.c: not R246's, but lines blend over what is there, so the
 * order shows). Each frame first paints a "tape screen" that changes every frame (R246's page under the pop-up), then
 * runs tc_draw; the moving parts move (the head, the chop playing, the loop's place, Record's red), the still part
 * changes now and then (a turn, a key), and one frame in 7 is a frame skip's record frame (drawn into a scratch buffer,
 * not shown). Every scene runs twice, the still part never kept (host_still_off) and kept, on the three panels, and
 * every shown frame must match. Prints the calls a frame, the words kept, and the window's hash on a black tape screen
 * (BLACK=1) for old against new: built with -DSRC_OLD it draws 0.29a's code (test/old/chopunch-0.29a.c) instead.
 * cc -std=gnu99 -DOP1_HOST -O1 -fsanitize=address,undefined -fno-sanitize=shift -Wall -Wextra -Wno-unused-function -I test/mock/harness -I test/mock -I $SDK -I chopunch test/host_still.c -o test/host_still -lm && test/host_still */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define TC_HOST_TEXT
#ifdef SRC_OLD
#include "old/chopunch-0.29a.c"
uint16_t *host_rast_pix; int host_still_off, host_stl_puts, host_stl_keeps, host_stl_max;   /* (0.29a has no still part) */
#else
#include "../chopunch/chopunch.c"
#endif

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
int op1_tape_pos_set(int32_t s) { (void)s; return 0; }
int op1_tape_transport(void) { return OP1_TAPE_PLAYING; }
int op1_tape_stefan(void) { return 0; }
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = 0; *in = 0; *out = 0; return 0; }
void op1_toast(const char *t) { (void)t; }
int op1_setting_get_str(const char *f, const char *k, char *o, int n) { (void)f; (void)k; (void)o; (void)n; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
int16_t host_sine[8192]; int16_t host_vel[8];

/* the stand-in raster (Heaven's Gates' test/harness.c, its panel mapping and blend) */
static uint16_t shown[400 * 256], scratch[400 * 256], *dst = shown;
static long nlines, ntexts, npix;                   /* npix: pixels the raster touched (PIX=1 prints them) */
static void blend(int x, int y, const uint8_t *c, double a)
{
    const int rows = op1_panel_rows_of(op1_dev_scale(), 400);
    if (x < 0 || x >= rows || y < 0 || y >= rows / 2 || a <= 0) return;
    if (a > 1) a = 1;
    npix++;
    uint16_t *d = &dst[(rows - 1 - x) * 256 + y];
    const double al = a * c[3] / 255.0;
    int r = (*d >> 11) & 31, g = (*d >> 5) & 63, b = *d & 31;
    r = (int)(r + ((c[0] >> 3) - r) * al + 0.5); g = (int)(g + ((c[1] >> 2) - g) * al + 0.5); b = (int)(b + ((c[2] >> 3) - b) * al + 0.5);
    *d = (uint16_t)(r << 11 | g << 5 | b);
}
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    nlines++;
    const double s = op1_dev_scale() / 1024.0, xo = op1_dev_xoff() / 1024.0;
    const double x0 = (p->x * s + xo * 1024) / 1024, y0 = p->y * s / 1024, x1 = (q->x * s + xo * 1024) / 1024, y1 = q->y * s / 1024;
    const double hw = w / 2048.0, dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy);
    if (l <= 0) return;
    const double ux = dx / l, uy = dy / l;
    const int xa = (int)floor((x0 < x1 ? x0 : x1) - hw - 1), xb = (int)ceil((x0 > x1 ? x0 : x1) + hw + 1);
    const int ya = (int)floor((y0 < y1 ? y0 : y1) - hw - 1), yb = (int)ceil((y0 > y1 ? y0 : y1) + hw + 1);
    for (int x = xa; x <= xb; x++)
        for (int y = ya; y <= yb; y++) {
            int in = 0;
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++) {
                    const double ex = x + 0.125 + i * 0.25 - x0, ey = y + 0.125 + j * 0.25 - y0;
                    const double along = ex * ux + ey * uy, across = -ex * uy + ey * ux;
                    in += along >= 0 && along < l && across >= -hw && across < hw;
                }
            blend(x, y, c, in / 16.0);
        }
}
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c)
{
    ntexts++;
    /* each character a block shaded by the character: as the OP-1 font sits (test/opfont_render.py), y is the top and a
     * glyph reaches about 0.75 of its size down; 6 units a character, right-aligned ones ending at x */
    const double sc = op1_dev_scale() / 1024.0;
    const int n = (int)strlen(s), x = (int)(xq >> 10) - (align == 2 ? 6 * n : 0), hgt = (int)(size * 0.75 * sc);
    for (int k = 0; s[k]; k++) {
        const int X = (int)((x + k * 6) * sc), Y = (int)(y * sc);
        const uint8_t cc[4] = { (uint8_t)(c[0] ^ (uint8_t)s[k]), (uint8_t)(c[1] | 8), (uint8_t)(c[2] ^ (uint8_t)(s[k] * 7)), 255 };
        for (int i = 0; i < 6; i++) for (int j = 0; j <= hgt; j++) if ((s[k] >> ((i + j) % 7)) & 1 || !j) blend(X + i, Y + j, cc, 1);
    }
}

static uint32_t rs = 1;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static int black;                                     /* BLACK=1: the tape screen all black (old against new) */
static void tape_page(uint16_t *m, int f)             /* the tape screen under the pop-up, new every frame */
{
    if (black) { memset(m, 0, 400 * 256 * 2); return; }
    uint32_t h = 0x9E3779B9u * (uint32_t)(f + 1);
    for (int i = 0; i < 400 * 256; i++) { h ^= h << 13; h ^= h >> 17; h ^= h << 5; m[i] = (uint16_t)h; }
}
/* the scenes: render_ui.c's state setters */
static void punch(int f, int k, uint8_t tracks)
{
    snap_t *s = &snaps[snap_i]; s->on = 1; s->mode = 1; s->fx = (int8_t)f; s->tracks = tracks; if (f >= 0) kv[f] = (uint8_t)k;
}
static void chop(int len, int order, int32_t width, int n, uint32_t held, int play, int head, int back)
{
    snap_t *s = &snaps[snap_i]; s->on = 1; s->mode = 0; s->len = (uint8_t)len; s->order = (uint8_t)order; s->back = (uint8_t)back;
    s->nchop = 3; cw = width; d_n = (int8_t)n; d_held = held; d_play = (int8_t)play; d_head = (int16_t)head; bk_nomem = 0;
}
static int16_t pool[16];
static void reset(void)
{
    memset(snaps, 0, sizeof snaps); snap_i = 0; kn_fx = -1; kn_push = 0; for (int f = 0; f < FX_N; f++) kv[f] = KN_D[f];
    snaps[0].fx2 = snaps[1].fx2 = -1; lp_bars = 0; lp_pos = 0; lp_wr = 0; lp_wn = 0; lat_on = 0; bk_nomem = 0;
    tc_echo.ptr = pool; tc_echo.size = 408 * 1024; memset((void *)lp_map, 0, sizeof lp_map); blk_count = 100000; len_t = 0;
}
#define NSC 22
static void scene(int k)
{
    reset();
    switch (k) {
    case 0: chop(LEN_16, 0, -CW_FULL / 4, 16, 1u << 2 | 1u << 5 | 1u << 9, 5, 358, 0); break;
    case 1: chop(LEN_8, 1, 0, 8, 1u << 1 | 1u << 3 | 1u << 6, 3, 435, 0); break;
    case 2: chop(LEN_8T, 2, CW_FULL / 2, 12, 1u << 2 | 1u << 7 | 1u << 10, 7, 657, 0); break;
    case 3: chop(LEN_16, 0, -CW_FULL / 4, 16, 1u << 2 | 1u << 5 | 1u << 9, 5, 358, 1); break;   /* Back: mirrored */
    case 4: chop(LEN_16, 0, CW_FULL / 3, 16, 0x8421, 0, 100, 1); lat_on = 1; snaps[0].dbl = 1; break;   /* mirrored latch, 2x */
    case 5: chop(LEN_4, 1, 0, 4, 0x5, 2, 900, 0); lat_on = 1; snaps[0].dbl = 1; break;
    case 6: chop(LEN_16, 0, 0, 16, 0, -1, 512, 1); bk_nomem = 1; break;   /* no memory: the warning */
    case 7: chop(LEN_4T, 0, CW_FULL, 6, 0x3, 1, 10, 0); break;
    case 8: punch(FX_FORMANT, 24, 0); break;
    case 9: punch(FX_THROW, 2, 0); break;
    case 10: punch(FX_GATE, 1, 1 | 4); break;
    case 11: punch(-1, 0, 0); break;
    case 12: kv[FX_GHOST] = 1; punch(FX_TREM, 3, 5); snaps[0].fx2 = FX_GHOST; break;   /* two effects */
    case 13: punch(FX_FILTER, 3, 0); lp_bars = 4; lp_pos = 300; break;   /* the loop's edge */
    case 14: punch(-1, 0, 0); lp_bars = 2; lp_pos = 1000; snaps[0].rec = 1; lp_wr = 1; lp_wn = 400; break;   /* Record held: orange */
    case 15: punch(-1, 0, 0); lp_bars = 3; lp_pos = 50; kv[FX_REC] = 3; kn_fx = FX_REC; kn_push = 1; break;   /* the loop sign */
    case 16: punch(-1, 0, 0); kv[FX_REC] = 0; kn_fx = FX_REC; kn_push = 1; break;   /* off */
    case 17: punch(FX_SWAY, 4, 0xF); lp_bars = 1; lp_pos = 2000; break;
    case 18: tc_echo.ptr = 0; tc_echo.size = 0; punch(FX_THROW, 2, 0); break;   /* no memory */
    case 19: punch(FX_RING, 5, 2); lp_bars = 4; lp_pos = 5000; snaps[0].rec = 1; lp_wr = 1; lp_wn = 900; break;
    case 20: chop(LEN_8T, 0, -CW_FULL / 2, 12, 0xFFF, 11, 1000, 1); lat_on = 1; break;
    case 21: chop(LEN_16, 2, 0, 0, 0, -1, 0, 0); break;   /* no chops yet: no ticks */
    }
    for (int c = 0; c < LP_ROWS / LP_CELL; c++) if (c % 5 < 2) lp_mset(c * LP_CELL, 1);
}
static void move(int k, int f)                        /* what moves each frame, and now and then a change */
{
    snap_t *s = &snaps[snap_i];
    d_head = (int16_t)((d_head + 13) % 1024);
    if (f % 9 == 0 && d_n > 0) d_play = (int8_t)((d_play + 1) % d_n);
    if (lp_bars) { lp_pos = (lp_pos + 37) % (lp_bars * LP_BAR); if (lp_wr) lp_wn += 37; }
    if (f % 40 == 20) d_held ^= 1u << (f / 40 % 16);  /* a chop key */
    if (f == 150) { if (s->mode) { if (s->fx >= 0) kv[s->fx] = (uint8_t)(kv[s->fx] ? kv[s->fx] - 1 : 1); else s->tracks ^= 2; } else cw = cw + CW_FULL / 8; }   /* a turn */
    if (f == 230) { if (s->mode) s->tracks ^= 1; else s->order = (uint8_t)((s->order + 1) % 3); }
    if (f == 300 && !s->mode) s->back ^= 1;           /* the mirror on or off */
    if (f == 100 && k == 21) d_n = 16;                /* the anchor: the ticks come */
    if (f == 260 && k == 0) { s->len = LEN_8; d_n = 8; }   /* a length */
    if (f == 350 && k % 4 == 1) host_dev_scale = host_dev_scale == 0x500 ? 0x400 : 0x500;   /* (another panel: never at run time, but kept apart) */
}
#define NF 420
static uint64_t win_hash(const uint16_t *m)           /* the pop-up's box on the panel, and a little around it */
{
    uint64_t h = 1469598103934665603ull;
    const int rows = op1_panel_rows_of(op1_dev_scale(), 400);
    for (int x = 20; x < rows - 20 && x < 380; x++) for (int y = 60; y < 135; y++) h = (h ^ m[(rows - 1 - x) * 256 + y]) * 1099511628211ull;
    return h;
}
static uint16_t ref[NF][400 * 256 / 8];               /* (a hash a frame is enough to compare; kept small) */
static uint64_t refh[NF];
int main(void)
{
    black = getenv("BLACK") != 0;
    static const int32_t SC[3] = { 0x500, 0x4B3, 0x400 };
    long bad = 0, frames = 0, calls_off = 0, calls_on = 0, shown_n = 0, puts = 0, keeps = 0; int maxw = 0;
    (void)ref;
    for (int pn = 0; pn < 3; pn++) {
        host_dev_scale = SC[pn];
        for (int k = 0; k < NSC; k++) {
            long sc_off = 0, sc_on = 0, px_off = 0, px_on = 0, w_on = 0;
            for (int pass = 0; pass < 2; pass++) {    /* 0: drawn every frame (0.29's way), 1: the still part kept */
                host_still_off = pass == 0; host_stl_puts = host_stl_keeps = 0;
#ifndef SRC_OLD
                stl_n = -1; stl_prev = stl_fail = 0; stl_run = 0;
#endif
                scene(k); rs = 12345u + (uint32_t)k;
                for (int f = 0; f < NF; f++) {
                    const int rec = f % 7 == 3;       /* a frame skip's record frame: drawn to scratch, not shown */
                    host_raster_record = rec; dst = rec ? scratch : shown; host_rast_pix = dst;
                    tape_page(dst, f + 1000 * k);
                    nlines = ntexts = npix = 0;
#ifndef SRC_OLD
                    const int puts0 = host_stl_puts;
#endif
                    tc_draw();
                    if (pass) sc_on += nlines + ntexts; else sc_off += nlines + ntexts;
                    if (pass) px_on += npix; else px_off += npix;
#ifndef SRC_OLD
                    if (pass && host_stl_puts != puts0) w_on += stl_n;
#endif
                    if (rec) { move(k, f); continue; }    /* (what moves moves in record frames too) */
                    const uint64_t h = win_hash(shown);
                    {                                 /* HASHES=file: every shown frame's hash, for one source against another */
                        static FILE *hf; static int hf_tried;
                        if (!hf_tried) { hf_tried = 1; const char *hn = getenv("HASHES"); if (hn) hf = fopen(hn, "w"); }
                        if (hf) fprintf(hf, "%d %d %d %d %016llx\n", pn, k, f, pass, (unsigned long long)h);
                    }
                    if (!pass) refh[f] = h;
                    else { frames++; if (h != refh[f]) { if (bad++ < 8) printf("DIFF panel %d scene %d frame %d\n", pn, k, f); } }
                    if (pn == 0 && pass == 0 && (f == 0 || f == 200)) {
                        printf("WIN scene %d frame %d %016llx\n", k, f, (unsigned long long)h);
                        const char *dd = getenv("DUMP");   /* DUMP=dir: the shown pixels, for old against new */
                        if (dd) { char fn[256]; snprintf(fn, sizeof fn, "%s/s%02d_f%03d.raw", dd, k, f); FILE *o = fopen(fn, "wb"); if (o) { fwrite(shown, 2, 400 * 256, o); fclose(o); } }
                    }
                    move(k, f);
                }
                if (pass) { puts += host_stl_puts; keeps += host_stl_keeps; }
                host_dev_scale = SC[pn];
                move(k, -1);
            }
            if (host_stl_max > maxw) maxw = host_stl_max;
            calls_off += sc_off; calls_on += sc_on; shown_n += NF;
            if (pn == 0) printf("scene %2d: calls a frame %6.1f drawn, %6.1f kept\n", k, sc_off / (double)NF, sc_on / (double)NF);
            if (pn == 0 && getenv("PIX")) printf("scene %2d: pixels a frame %7.0f drawn, %7.0f kept + %6.0f words put\n", k, px_off / (double)NF, px_on / (double)NF, w_on / (double)NF);
        }
    }
    printf("host_still: %ld frames shown, %ld differ; calls a frame %.1f drawn, %.1f kept; %ld puts, %ld keeps, at most %d words\n",
           frames, bad, calls_off / (double)shown_n, calls_on / (double)shown_n, puts, keeps, maxw);
    return bad != 0;
}
