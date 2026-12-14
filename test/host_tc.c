/* Host test of Chop And Punch (chopunch; tapechop until 0.21), from 0.10 (the chop juggler on s6, which latches on a tap; FX mode on Shift, orange sets each effect;
 * 0.10: Filter, 6/8, Crunch a fuzz, Pitch, Bounce). The juggler against a reference model (doubles, written
 * apart from the plugin's integer code), the slip back in time on release, the key rules (modes, latching, Shift tap /
 * hold, Tim's walk-through), every effect (bounded, really changes the sound, dry again after s6), the per-track
 * volumes (given back exactly), Throw with and without its buffer, and the labels.
 * The model tape: a locate shows LAT blocks later; the head reads LEAD samples past the block start (the OP-1: LAT 2,
 * LEAD 64, ttprobe 0.3). Older versions' tests are in test/old/.
 * cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -Wall -Wextra -I test/mock -I $SDK -I chopunch test/host_tc.c -o test/host_tc -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define TC_HOST_TEXT
#define TC_HOST_FILES                                 /* 0.29: the files below (the saved loop) */
#include "../chopunch/chopunch.c"

int32_t host_pos_q6, host_speed = 64 << 21;
int16_t host_out_l[64], host_out_r[64], host_vol[4], host_pan[4];
uint32_t host_cycles;
static int transport = OP1_TAPE_PLAYING, lat_model = 2, lead = 64, pending;
static int32_t pend_target;
static char last_toast[64];
int op1_tape_pos_set(int32_t s) { pending = lat_model; pend_target = s; return 0; }
int op1_tape_transport(void) { return transport; }
int op1_tape_stefan(void) { return 0; }
static int tl_on; static int64_t tl_in, tl_out;       /* 0.27: the model tape's loop (R246 wraps the head we read at its end) */
int op1_tape_loop_get(int *on, int32_t *in, int32_t *out) { *on = tl_on; *in = (int32_t)tl_in; *out = (int32_t)tl_out; return 0; }
void op1_toast(const char *t) { strncpy(last_toast, t, 47); last_toast[47] = 0; }   /* kennel shows 47 characters */
static char hs_row[160]; static int hs_writes;      /* 0.26: op1.db's row "chopunch.orange", as the core keeps it */
int op1_setting_get_str(const char *f, const char *k, char *o, int n)
{ if (strcmp(f, "chopunch") || strcmp(k, "orange") || !hs_row[0]) return 0; strncpy(o, hs_row, n - 1); o[n - 1] = 0; return (int)strlen(o); }
void op1_setting_set_str(const char *f, const char *k, const char *v)
{ if (!strcmp(f, "chopunch") && !strcmp(k, "orange")) { strncpy(hs_row, v, sizeof hs_row - 1); hs_writes++; } }
/* 0.29: one file under /yaffs2/user/, as kennel keeps it (the saved loop); hf_len -1: there's none */
static uint8_t hf_data[1 << 18]; static int hf_len = -1, hf_pos, hf_open, hf_writes, hf_reads; static char hf_path[128];
int op1_file_open(const char *p, int fl)
{
    if (hf_open || strncmp(p, "/yaffs2/user/", 13) || strlen(p) >= 120) return -1;
    if (hf_len >= 0 && strcmp(p, hf_path)) return -1;
    if (hf_len < 0 && !(fl & OP1_FILE_CREATE)) return -1;
    snprintf(hf_path, sizeof hf_path, "%s", p);
    if (hf_len < 0 || (fl & OP1_FILE_TRUNC)) hf_len = 0;
    hf_pos = 0; hf_open = (fl & 3) ? 2 : 1; if (hf_open == 2) hf_writes++; else hf_reads++;
    return 5;
}
int op1_file_read(int fd, void *d, int n)
{ if (fd != 5 || !hf_open) return -1; if (n > hf_len - hf_pos) n = hf_len - hf_pos; memcpy(d, hf_data + hf_pos, (size_t)n); hf_pos += n; return n; }
int op1_file_write(int fd, const void *src, int n)
{ if (fd != 5 || hf_open != 2 || hf_pos + n > (int)sizeof hf_data) return -1; memcpy(hf_data + hf_pos, src, (size_t)n); hf_pos += n; if (hf_pos > hf_len) hf_len = hf_pos; return n; }
int32_t op1_file_seek(int fd, int32_t off, int wh)
{ if (fd != 5 || !hf_open) return -1; hf_pos = wh == 0 ? off : wh == 1 ? hf_pos + off : hf_len + off; return hf_pos; }
int op1_file_close(int fd) { if (fd != 5 || !hf_open) return -1; hf_open = 0; return 0; }
typedef struct { int32_t x0, y0, x1, y1, w; const uint8_t *c; } ln_t;   /* the lines and texts of the last draws */
static ln_t lines[512]; static int n_lines;
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    if (n_lines < 512) lines[n_lines] = (ln_t){ p->x, p->y, q->x, q->y, w, c };
    n_lines++;
}
typedef struct { int32_t x; int y, size, align; char s[24]; const uint8_t *c; } tx_t;
static tx_t texts[8]; static int n_texts;
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c)
{
    if (n_texts < 8) { tx_t *t = &texts[n_texts]; t->x = xq; t->y = y; t->size = size; t->align = align; t->c = c; snprintf(t->s, sizeof t->s, "%s", s); }
    n_texts++;
}
static int loop_sign(void)                            /* 0.27: IC_LOOP's lines in the last draw, all of them, in orange */
{
    int k = 0, want = 0;
    for (const int16_t *p = IC_LOOP; *p; p += 1 + 2 * *p)
        for (int i = 1; i < *p; i++) {
            want++;
            for (int j = 0; j < n_lines && j < 512; j++)
                if (lines[j].x0 == p[2 * i - 1] * 16 && lines[j].y0 == p[2 * i] * 16 && lines[j].x1 == p[2 * i + 1] * 16 &&
                    lines[j].y1 == p[2 * i + 2] * 16 && lines[j].c == c_fx) { k++; break; }
        }
    return k == want ? 1 : k ? -1 : 0;
}
static const tx_t *txt(const char *s) { for (int i = 0; i < n_texts && i < 8; i++) if (!strcmp(texts[i].s, s)) return &texts[i]; return 0; }
static int segs(const int16_t *p) { int k = 0; for (int n; (n = *p++) != 0; p += 2 * n) k += n - 1; return k; }   /* tc_ui.h's lines */
int16_t host_sine[8192]; int16_t host_vel[8];

static int fails, quiet;
#define CHECK(c, ...) do { if (!(c) && !quiet) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int code_of(int idx) { for (int c = 0; c < 0x36; c++) if (key_index(c) == idx) return c; return -1; }
static int key(int code, int pressed) { op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, 0, 0, 2, 0 }; return tc_input(&in); }
static int kx(int idx, int pressed) { return key(code_of(idx), pressed); }
static int key_of(int f) { for (int i = 0; i < 20; i++) if (KEY_FX[i] == f) return i; return -1; }   /* an effect's key (0.17), -1: none */
static int fxk(int f, int pressed) { return kx(key_of(f), pressed); }
static int fx_keyed(int f) { return f != FX_REC && key_of(f) >= 0; }   /* an effect on a key (pump: none since 0.17; 0.24 Record isn't one) */
static int knob(int k, int delta) { op1_input in = { OP1_IN_KNOB, (uint8_t)k, 0, 0, (int16_t)delta, 2, 0 }; return tc_input(&in); }
static int lenk(int delta) { key(K_ORANGE_PUSH, 1); const int r = knob(3, delta); key(K_ORANGE_PUSH, 0); return r; }   /* 0.27: orange pushed and turned */
static void tone_blocks(int n, double hz, int amp, int *ph)   /* n blocks of a tone in, the tape stopped */
{
    for (int b = 0; b < n; b++) {
        for (int i = 0; i < 64; i++, (*ph)++) host_out_l[i] = host_out_r[i] = (int16_t)(amp * sin(*ph * 2 * M_PI * hz / 44100));
        host_pos_q6 += 64 << 6; tc_block();
    }
}
static void mix_blocks(int n, int *ph)                /* n blocks of 35 Hz, 330 Hz and 4 kHz in (the every-step mix) */
{
    for (int b = 0; b < n; b++) {
        for (int i = 0; i < 64; i++, (*ph)++)
            host_out_l[i] = host_out_r[i] = (int16_t)(7000 * sin(*ph * 2 * M_PI * 330 / 44100) + 6000 * sin(*ph * 2 * M_PI * 4000 / 44100) + 7000 * sin(*ph * 2 * M_PI * 35 / 44100));
        host_pos_q6 += 64 << 6; tc_block();
    }
}
static const snap_t *S(void) { return &snaps[snap_i]; }
/* the pop-up (0.18), as a string the checks compare: chop "chop <length>[ up| down][  first|last N %][  back][  <warning>]",
 * punch "fx[ <name>][  <value or warning>][  trk <held>]"; tc_view.trk tells the bar (0) from the squares (1) */
static char tc_label[64];
static void draw(void)
{
    tc_draw(); const view_t *v = &tc_view; char *o = tc_label;
    if (v->mode == 0) {
        o += sprintf(o, "chop %s%s", v->name, v->arrow > 0 ? " up" : v->arrow < 0 ? " down" : "");
        if (v->dbl) o += sprintf(o, "  2x");          /* 0.27 */
        if (v->cw) {
            int pc = (int)((100 * (CW_FULL - (v->cw < 0 ? -v->cw : v->cw)) + CW_FULL / 2) >> 16);
            if (pc > 99) pc = 99; if (pc < 1) pc = 1;
            o += sprintf(o, "  %s %d %%", v->cw < 0 ? "first" : "last", pc);
        }
        if (v->mirror) o += sprintf(o, "  back");
        if (v->val[0]) o += sprintf(o, "  %s", v->val);
    } else {
        o += sprintf(o, "fx");
        if (v->name[0]) o += sprintf(o, " %s", v->name);
        if (v->lic) o += sprintf(o, " loop");          /* 0.27: the loop sign */
        if (v->val[0]) o += sprintf(o, "  %s", v->val);
        if (v->lbar[0]) o += sprintf(o, "  %s %s", v->lnum, v->lbar);   /* 0.27: the loop's length */
        if (v->held) { o += sprintf(o, "  trk"); for (int t = 0; t < 4; t++) if (v->held >> t & 1) o += sprintf(o, " %d", t + 1); }
        if (v->name2[0]) o += sprintf(o, "  with %s", v->name2);   /* 0.22: the older of two */
    }
    *o = 0;
}

/* ---- the juggler's reference ---- */
typedef struct { int blk; int on; double a, bar, L; int per, n, dbl; int seq[16]; } ev_t;   /* per: chops a bar; dbl: 2x (0.27) */
static double fl(double a, double b) { return floor(a / b); }
static double ref_material(const ev_t *e, double xv)
{
    if (!e->on || !e->n) return xv;
    const double u = xv - e->a;
    if (u < 0) return xv;
    const double k = fl(u, e->bar), v = u - k * e->bar;          /* Tim (0.4): the chops refresh every bar */
    double j = fl(v, e->L); if (j > e->per - 1) j = e->per - 1;
    const int c = e->seq[((long)k * e->per + (long)j) % e->n];
    double w = v - j * e->L;
    if (e->dbl && w >= e->L / 2) w -= e->L / 2;                  /* 0.27: 2x, the first half twice */
    return e->a + k * e->bar + c * e->L + w;
}
/* the reference's own reading of the held keys: lengths, the wrap, the order (written apart from make_seq) */
static void ref_state(ev_t *e, double Lb, const int *chops, int nchops, int len, int order)
{
    static const double beats[6] = { 0.25, 0.5, 1.0, 1.0 / 3, 2.0 / 3, 1.0 / 6 };
    e->L = Lb * beats[len]; e->bar = 4 * Lb;
    const int n = (int)lround(4 / beats[len]);
    e->per = n;
    e->n = nchops;
    for (int k = 0; k < nchops; k++) e->seq[k] = chops[k] % n;
    if (order) for (int a = 0; a < nchops; a++) for (int b = 0; b + 1 < nchops - a; b++) {
        const int sw = order == 1 ? e->seq[b] > e->seq[b + 1] : e->seq[b] < e->seq[b + 1];
        if (sw) { int t = e->seq[b]; e->seq[b] = e->seq[b + 1]; e->seq[b + 1] = t; }
    }
}

/* a script step: at block blk, press (1) / release (0) keyboard index idx (-1: s6, -2: Shift) */
typedef struct { int blk, idx, down; } step_t;

static int n_late, n_tlw;                             /* n_tlw: the model loop's wraps */
static int ft_on;                                     /* 0.27: the beat clock follows the tape (its beats on the tape's grid) */
static void clean(void)                              /* 0.29: what key 6 keeps let go (for a test that wants a fresh key 6) */
{ len_sel = LEN_16; dir_sel = 0; dbl_sel = 0; nord[0] = nord[1] = 0; lat_on = 0; publish(); }
static void run(int lat, int ld, int32_t bpm10, int32_t phase, int64_t head0, const step_t *sc, int ns, const char *what)
{
    lat_model = lat; lead = ld; pending = 0; clean();
    const int32_t Li = (int32_t)(26460000LL / bpm10);
    const double Lb = Li;
    int64_t head = head0;
    const double G = (double)head0 + phase;
    ev_t ev[64]; int nev = 0;
    int chops[16], nch = 0, len = 0, order = 0, dbl = 0;
    double a = 0; int on = 0, latched = 0, tap = 0, t0 = 0, late_ev = -1;
    int end = sc[ns - 1].blk + 40, si = 0, misses = 0; double worst = 0;
    for (int blk = 0; blk < end; blk++) {
        const double xt = (double)head0 + 64.0 * blk;
        int changed = 0;
        while (si < ns && sc[si].blk == blk) {
            const step_t *s = &sc[si++];
            if (s->down && s->idx != -1) tap = 0;
            const int took = s->idx == -1 ? key(K_S6, s->down) : s->idx == -2 ? key(K_SHIFT, s->down) : kx(s->idx, s->down);
            CHECK(took, "%s: key %d %d taken", what, s->idx, s->down);
            if (s->idx == -1) {                       /* s6: a tap latches, a hold is momentary, s6 again lets a latch go */
                if (s->down) {
                    if (!on) {
                        on = 1; latched = 0; tap = 1; t0 = blk; nch = order = len = dbl = 0; a = G + Lb * fl(xt - G, Lb);
                        if (ft_on) a -= Lb * (double)(lround(a / Lb) % 4);   /* 0.27: back to the tape's bar line */
                    }
                    else if (latched) { on = latched = 0; nch = order = len = dbl = 0; }
                } else if (on && !latched) {
                    if (tap && blk - t0 <= TAP_BLOCKS) latched = 1; else { on = 0; nch = order = len = dbl = 0; }
                }
            } else if (s->idx == -2) { if (s->down) tap = 0; }   /* the scripts don't leave the juggler */
            else if (s->idx < 16) {
                if (s->down) chops[nch++] = s->idx;
                else { int k = 0; for (int j = 0; j < nch; j++) if (chops[j] != s->idx) chops[k++] = chops[j]; nch = k; }
            } else if (s->idx == J_ORDER) {           /* 0.27 (Tim): one key, a tap the next: as played, up, down */
                if (s->down) order = (order + 1) % 3;
            } else if (s->idx == J_DBL) {             /* 0.27: 2x, latched */
                if (s->down) dbl = !dbl;
            } else if (s->idx != J_BACK && s->down) { /* a length latches; the same again lets it go (Tim, 0.5) */
                const int l = s->idx == J_L8 ? 1 : s->idx == J_L4 ? 2 : s->idx == J_L8T ? 3 : s->idx == J_L4T ? 4 : 5;
                len = len == l ? 0 : l;
            }
            changed = 1;
        }
        if (changed) {
            ev_t *e = &ev[nev++]; e->blk = blk; e->on = on; e->a = a;
            ref_state(e, Lb, chops, nch, len, order); e->dbl = dbl;
        }
        host_pos_q6 = (int32_t)((head + ld) << 6);
        op1_beat_t *bt = host_beat();
        const int64_t t = 64LL * blk;
        bt->len = Li << 14;
        const int64_t into = ((t - phase) % Li + Li) % Li;
        bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
        bt->step = 0x100000; bt->follows_tape = (uint8_t)ft_on; bt->tape_pos = (int32_t)head;
        memset(host_out_l, 0, sizeof host_out_l); memset(host_out_r, 0, sizeof host_out_r);
        tc_block();
        if (nev && blk >= ev[0].blk + lat) {
            const ev_t *e = 0;
            for (int k = 0; k < nev; k++) if (ev[k].blk <= blk - lat) e = &ev[k];
            int grace = 0, after = -1;
            for (int k = 0; k < nev; k++) {
                if (blk >= ev[k].blk && blk <= ev[k].blk + lat + 1) grace = 1;
                if (blk > ev[k].blk + lat + 1 && blk <= ev[k].blk + 2 * lat + 1) after = k;
            }
            if (e) {
                double miss = 1e9;
                for (int dx = -1; dx <= 1; dx++) {
                    const double xe = xt + 63 + dx, ex = xt - (xe - ref_material(e, xe));
                    double dd = (double)head - ex;
                    if (tl_on) { const double Ll = (double)(tl_out - tl_in); dd -= Ll * floor(dd / Ll + 0.5); }   /* in the loop */
                    const double m = fabs(dd);
                    if (m < miss) miss = m;
                }
                if (!grace && after >= 0 && miss > 1.5 && watch && late_ev != after) { late_ev = after; if (!quiet) n_late++; CHECK(lat == 3, "%s: a chop a block late at lat %d", what, lat); if (getenv("TC_DEBUG") && !quiet) printf("  late: lat %d lead %d bpm %d blk %d\n", lat, ld, bpm10, blk); }   /* one late block a press, at most */
                else if (!grace) { if (miss > 1.5) { misses++; if (getenv("TC_DEBUG") && !quiet) { int pe = -1; for (int k = 0; k < nev; k++) if (ev[k].blk <= blk) pe = ev[k].blk; printf("  off at blk %d (last event %d) miss %.0f watch %d\n", blk, pe, miss, (int)watch); } } if (miss > worst) worst = miss; }
            }
        }
        head += 64;
        if (pending && --pending == 0) head = pend_target;
        if (tl_on && head + ld >= tl_out) { head -= tl_out - tl_in; n_tlw++; }   /* 0.27: R246's own wrap */
    }
    CHECK(!active, "%s: still active after release", what);
    const int64_t hn = head0 + 64LL * end, Ll = tl_out - tl_in;
    CHECK(tl_on ? ((head - hn) % Ll + Ll) % Ll == 0 : head == hn, "%s: slip: head %lld, never pressed %lld (lat %d lead %d bpm %d)", what,
          (long long)head, (long long)(head0 + 64LL * end), lat, ld, bpm10);
    CHECK(misses == 0, "%s: %d blocks off (worst %.1f) lat %d lead %d bpm %d phase %d", what, misses, worst, lat, ld, bpm10, phase);
}

static void idle(int n) { for (int i = 0; i < n; i++) { host_pos_q6 += 64 << 6; tc_block(); } }

/* ---- 0.24: Record's loop. A block of the mix in (kept, to compare); till the loop's at a tick; what was written where ---- */
static int16_t lb_in[64]; static int32_t lb_a;      /* the first tick the block covered (it may be the last one's last) */
static void lblk(int *ph)
{
    for (int i = 0; i < 64; i++, (*ph)++)
        host_out_l[i] = host_out_r[i] = lb_in[i] = (int16_t)(7000 * sin(*ph * 2 * M_PI * 330 / 44100) + 6000 * sin(*ph * 2 * M_PI * 4000 / 44100));
    host_pos_q6 += 64 << 6; const int32_t x0 = x; tc_block();
    const int32_t L = lp_n * LP_BAR;
    lb_a = L && lp_anch ? (int32_t)r64(lp_tx(x0) - lp_P0, L) : 0; if (lb_a < 0) lb_a += L;
}
static int lb_dry(void) { for (int i = 0; i < 64; i++) if (host_out_l[i] != lb_in[i] || host_out_r[i] != lb_in[i]) return 0; return 1; }
static int ke_cnt(int f, int32_t a, int32_t e)       /* effect f's steps at ticks a .. e */
{ int n = 0; for (int k = 0; k < ke_n; k++) { const int32_t t = (int32_t)(ke[k] >> 12); n += (int)(ke[k] >> 7 & 31u) == f && t >= a && t <= e; } return n; }
static uint32_t lp_at(int32_t t)                      /* the keys the loop holds at tick t */
{ const uint32_t w = lp_mem()[t]; return (w >> 24) == lp_bg[lp_bar(t)] ? w & LP_KEYS : 0; }
static int edge(ln_t *o, int max)                    /* the loop edge's runs as drawn (Tim: what the loop holds) */
{ int k = 0; for (int i = 0; i < n_lines && i < 512 && k < max; i++) if (lines[i].y0 == OP1_Q10(PY1) && lines[i].y1 == OP1_Q10(PY1) && lines[i].x0 >= OP1_Q10(IX1)) o[k++] = lines[i]; return k; }
static int32_t ex(int i, int n, int32_t t)            /* where tick t (of bar i) is on the edge of n bars */
{ const int32_t G = OP1_Q10(EDGE_GAP), seg = (OP1_Q10(PX1 - IX1) - G * (n - 1)) / n; return OP1_Q10(IX1) + i * (seg + G) + seg * (t - i * LP_BAR) / LP_BAR; }
static void lp_to(int32_t t, int *ph) { for (int n = 0; n < 40000 && (lp_pos < t || lp_pos >= t + 3); n++) lblk(ph); }
typedef struct { int32_t a, e; int fx, tr; } lw_t;   /* ticks a .. e hold effect fx (on tracks tr) */
static lw_t lw[8]; static int lw_n;
static void lw_rec(int f, int trk, int32_t at, int blocks, int *ph)   /* Record, the track keys, then f held over blocks */
{
    lp_to(at, ph); fxk(FX_REC, 1);
    for (int t = 0; t < 4; t++) if (trk >> t & 1) kx(20 + t, 1);
    fxk(f, 1);
    lw_t *w = &lw[lw_n++]; w->fx = f; w->tr = trk;
    for (int b = 0; b < blocks; b++) { lblk(ph); if (!b) w->a = lb_a; }
    w->e = lp_pos; fxk(f, 0);
    for (int t = 0; t < 4; t++) if (trk >> t & 1) kx(20 + t, 0);
    fxk(FX_REC, 0);
}
static int lw_pass(int blocks, int *ph)               /* the loop plays: each block's effect (and tracks) what was written over its */
{                                                     /* ticks, running; the sound dry away from them */
    int bad = 0;
    for (int b = 0; b < blocks; b++) {
        lblk(ph); const int32_t a = lb_a, e = lp_pos;
        int want = -1, wtr = 0, near = 0, into = 0;
        for (int k = 0; k < lw_n; k++) {
            const lw_t *w = &lw[k];
            if (a <= e ? a <= w->e && e >= w->a : w->a <= e || w->e >= a) { want = w->fx; wtr = w->tr; into = a - w->a; }
            if (a <= e && a <= w->e + 16 && e >= w->a) near = 1;   /* in it, or its fade out */
        }
        const int ok = cur.fx == want && cur.fx2 == -1 && (want < 0 || cur.tracks == wtr) && (want < 0 || into < 14 || fx_running(want)) && (near || lb_dry());
        if (!ok && !bad && getenv("TC_DEBUG")) printf("  lw_pass: ticks %d..%d want %d (trk %d) got %d %d (trk %d) dry %d\n", a, e, want, wtr, cur.fx, cur.fx2, cur.tracks, lb_dry());
        if (!ok && !bad && getenv("TC_DEBUG")) printf("    active %d anch %d n %d x0 %d x %d on %d mode %d jumps %d pending %d\n", active, lp_anch, lp_n, lp_x0, x, S()->on, S()->mode, (int)n_jumps, pending);
        bad += !ok;
    }
    return bad;
}

/* ---- Back (0.12): the model tape plays sound, each sample naming its place on the tape (L, R: two base-32749
 * digits). The reference (doubles, apart from the plugin's code) says which place each sample should come from ---- */
static int16_t tv_l(int64_t p) { return (int16_t)(p % 32749 - 16374); }
static int16_t tv_r(int64_t p) { return (int16_t)((p / 32749) % 32749 - 16374); }
static int64_t tv_pos(int l, int r) { return (int64_t)(r + 16374) * 32749 + (l + 16374); }
static ev_t bk_e; static int bk_alone;
static void bk_step(double t, double *b0, double *b1)          /* the step holding t: the exact grid, rounded up */
{
    const double k = fl(t - bk_e.a, bk_e.bar), v = t - bk_e.a - k * bk_e.bar;
    double j = fl(v, bk_e.L); if (j > bk_e.per - 1) j = bk_e.per - 1;
    double a = k * bk_e.bar + j * bk_e.L, e = j + 1 < bk_e.per ? a + bk_e.L : (k + 1) * bk_e.bar;
    if (bk_e.dbl && bk_e.n) { const double h = bk_e.L / 2; if (v - j * bk_e.L >= h) a += h; else e = a + h; }   /* 0.27: 2x's halves */
    *b0 = bk_e.a + ceil(a); *b1 = bk_e.a + ceil(e);
}
static double bk_M(double t) { return floor(ref_material(&bk_e, t)); }   /* what the juggler plays at t */
static double bk_reg(double b0, double b1)                     /* step [b0, b1) plays this tape backwards: its start */
{
    if (!bk_alone) return bk_M(b0);                            /* its chop; with none, itself */
    const double s0 = bk_e.a + bk_e.bar * fl(b0 - bk_e.a, bk_e.bar);
    return s0 + (s0 + bk_e.bar) - b1;                          /* alone: its mirror in the bar */
}
static int bk_jumps_at(double b0, double bF)                   /* the head jumps where step b0 starts (Back on) */
{
    double q0, q1, b1, b2, c1; bk_step(b0 - 1, &q0, &q1); bk_step(b0, &q1, &b1); bk_step(b1, &c1, &b2);
    const double before = b0 == bF ? q0 - bk_M(q0) : q0 - bk_reg(b0, b1), after = b0 - bk_reg(b1, b2);
    return fabs(after - before) > 2;
}
typedef struct { const char *what; int32_t bpm10; int lenkey, nch, ch[8], alone, exact; double press, rel; int32_t phase; int dbl; } bk_case_t;   /* dbl: 2x (0.27) */
static int bk_full, bk_muted;
static void back_case(const bk_case_t *c, int lat, int ld)
{
    lat_model = lat; lead = ld; pending = 0; tc_lat = lat; tc_bias = ld;
    const int32_t Li = (int32_t)(26460000LL / c->bpm10);
    const int64_t head0 = 200000 + 333 * lat; const int32_t phase = c->phase ? c->phase : 17;
    int64_t head = head0;
    const double G = (double)head0 + phase, Lb = Li;
    const int b_s6 = 10;
    const int lk = c->lenkey == J_L8 ? 1 : c->lenkey == J_L4 ? 2 : c->lenkey == J_L8T ? 3 : c->lenkey == J_L4T ? 4 : 0;
    bk_e.on = 1; bk_e.a = G + Lb * fl((double)head0 + 64.0 * b_s6 - G, Lb);
    ref_state(&bk_e, Lb, c->ch, c->nch, lk, 0); bk_e.dbl = c->dbl;
    bk_alone = c->alone;
    const int b_press = (int)ceil((bk_e.a + c->press * bk_e.L - head0) / 64), b_rel = (int)ceil((bk_e.a + c->rel * bk_e.L - head0) / 64);
    const int b_off = b_rel + (int)(3 * bk_e.L / 64), end = b_off + 60;
    double p0, p1, bF; const double xp = (double)head0 + 64.0 * b_press;
    const double rec0 = (double)head0 + 64.0 * b_s6;          /* the ring starts with s6 */
    bk_step(xp, &p0, &p1); bF = p1;                            /* the next step, if the locates can still reach it */
    if ((int64_t)bF - (((int64_t)bF - (int64_t)xp) & 63) < xp + (2 * lat + 1) * 64 || rec0 > p0 + 64) { p0 = p1; bk_step(p1, &p1, &bF); }
    const double tail = rec0 > p0 ? rec0 - p0 : 0;             /* the first step's end: from before the ring, muted */
    const double bFblk = bF - (double)(((int64_t)bF - head0) & 63);
    const int jF = bk_jumps_at(bF, bF);
    int ended = 0; double t_end = 0; int bad_fwd = 0, bad_rev = 0, bad_mute = 0, bad_after = 0, full = 0; double worst = 0;
    for (int blk = 0; blk < end; blk++) {
        if (blk == b_s6) { clean(); key(K_S6, 1); }
        if (lk && blk == b_s6 + 2) kx(c->lenkey, 1);
        if (lk && blk == b_s6 + 4) kx(c->lenkey, 0);
        if (c->dbl && blk == b_s6 + 3) { kx(J_DBL, 1); kx(J_DBL, 0); }   /* 0.27: 2x */
        for (int k = 0; k < c->nch; k++) if (blk == b_s6 + 6 + k) kx(c->ch[k], 1);
        if (blk == b_press) kx(J_BACK, 1);
        if (blk == b_rel) kx(J_BACK, 0);
        if (blk == b_off) { key(K_S6, 0); for (int k = 0; k < c->nch; k++) kx(c->ch[k], 0); }
        host_pos_q6 = (int32_t)((head + ld) << 6);
        op1_beat_t *bt = host_beat();
        const int64_t tt = 64LL * blk, into = ((tt - phase) % Li + Li) % Li;
        bt->len = Li << 14; bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
        bt->step = 0x100000; bt->follows_tape = 0; bt->tape_pos = (int32_t)head;
        int16_t in_l[64], in_r[64];
        for (int i = 0; i < 64; i++) { host_out_l[i] = in_l[i] = tv_l(head + i); host_out_r[i] = in_r[i] = tv_r(head + i); }
        tc_block();
        const double xt = (double)head0 + 64.0 * blk;
        if (blk >= b_rel && !ended && xt >= bF) {              /* let go: over once the head plays forward again */
            const double fh = blk >= b_off ? xt : bk_M(xt + 63) - 63;
            if (fabs((double)head - fh) <= 2) { ended = 1; t_end = xt; }
        }
        for (int i = 0; i < 64; i++) {
            const double t = xt + i;
            const int same = host_out_l[i] == in_l[i] && host_out_r[i] == in_r[i], zero = !host_out_l[i] && !host_out_r[i];
            if (t < bFblk - 16) { if (!same) bad_fwd++; }      /* before Back: the juggler as it was */
            else if (ended && t >= t_end + 32) { if (!same) bad_after++; }
            else if (t >= bFblk && t < bF) { if (jF ? !zero : !same) bad_mute++; }   /* the first step's block, before it */
            else if (t >= bF && (!ended || t < t_end)) {
                double b0, b1, q0, q1; bk_step(t, &b0, &b1); bk_step(b0 - 1, &q0, &q1);
                const double u = t - b0, left = b1 - 1 - t, plen = b0 - q0;
                const double pos = b0 == bF ? bk_M(q0 + plen - 1 - u) : bk_reg(b0, b1) + (b1 - b0) - 1 - u;   /* the tape backwards */
                const double lt = left - (b0 == bF ? tail : 0);
                if (c->exact) {
                    const double k = bk_jumps_at(b0, bF) ? (double)(((int64_t)b0 - head0) & 63) : 0;   /* the head jumped in its block */
                    if (u < k || lt < 0) { if (!zero) bad_mute++; else bk_muted++; }
                    else if (u >= k + 32 && lt >= 16 && !(ended && t >= t_end)) {
                        full++; if ((double)tv_pos(host_out_l[i], host_out_r[i]) != pos) { if (!bad_rev && getenv("TC_DEBUG")) printf("  %s: t %.0f (u %.0f of %.0f) got %lld want %.0f\n", c->what, t, u, b1 - b0, (long long)tv_pos(host_out_l[i], host_out_r[i]), pos); bad_rev++; }
                    }
                } else if (u >= 100 && lt >= 20) {
                    full++; const double e = fabs((double)tv_pos(host_out_l[i], host_out_r[i]) - pos);
                    if (e > worst) worst = e;
                    if (e > 2) bad_rev++;
                }
            }
        }
        head += 64;
        if (pending && --pending == 0) head = pend_target;
    }
    bk_full += full;
    if (getenv("TC_DEBUG")) printf("  %s lat %d: bF step %.2f, tail %.0f, %d full, worst %.0f, end %.0f after\n", c->what, lat, (bF - bk_e.a) / bk_e.L, tail, full, worst, t_end - (head0 + 64.0 * b_rel));
    CHECK(!bad_fwd && !bad_after, "%s (lat %d lead %d): %d samples changed before Back, %d after", c->what, lat, ld, bad_fwd, bad_after);
    CHECK(!bad_rev && full > 4 * bk_e.L, "%s (lat %d lead %d): %d of %d backwards samples off (worst %.0f)", c->what, lat, ld, bad_rev, full, worst);
    CHECK(!bad_mute, "%s (lat %d lead %d): %d samples not muted / not the tape", c->what, lat, ld, bad_mute);
    CHECK(ended && t_end - (head0 + 64.0 * b_rel) <= 64.0 * (lat + 1), "%s: back to forward %.0f samples after the release", c->what, t_end - (head0 + 64.0 * b_rel));
    CHECK(!active && head == head0 + 64LL * end, "%s (lat %d lead %d): slip: head %lld, never pressed %lld", c->what, lat, ld, (long long)head, (long long)(head0 + 64LL * end));
    CHECK(err_lo >= 0 && err_hi <= 0 && !(fail & ~1), "%s: jumps err %d..%d fail %d", c->what, (int)err_lo, (int)err_hi, (int)fail);
}

int main(void)
{
    /* 0.21: q64 and r64, exactly C's / and % (a 32-bit division when both fit) */
    { int bad = 0; uint64_t z = 88172645463325252ull;
      const int64_t A[] = { 0, 1, -1, 5, -5, 0x7FFFFFFF, -0x7FFFFFFF, -0x80000000ll, 0x80000000ll, 0xFFFFFFFFll, 0x100000000ll,
                            -0x100000000ll, -0xFFFFFFFFll, 0x7FFFFFFFFFFFll, -0x7FFFFFFFFFFFll };
      const int64_t B[] = { 1, 2, 3, 44, 88, 22050, 44100, 0x7FFFFFFF, 0x80000000ll, 0xFFFFFFFFll, 0x100000000ll, -1, -3, -22050, -0x7FFFFFFF };
      for (unsigned i = 0; i < sizeof A / sizeof *A; i++)
          for (unsigned j = 0; j < sizeof B / sizeof *B; j++) bad += q64(A[i], B[j]) != A[i] / B[j] || r64(A[i], B[j]) != A[i] % B[j];
      for (int n = 0; n < 2000000; n++) {
          z ^= z << 13; z ^= z >> 7; z ^= z << 17; const int64_t a = (int64_t)z >> (z & 63);
          z ^= z << 13; z ^= z >> 7; z ^= z << 17; int64_t b = (int64_t)(z >> 1) >> (z & 63); if (!b) b = 7;
          bad += q64(a, b) != a / b || r64(a, b) != a % b;
      }
      CHECK(!bad, "q64, r64: %d of 2000225 differ from / and %%", bad);
      printf("maths: %s\n", bad ? "FAILED" : "q64 and r64 give / and %'s results (2,000,225 pairs)"); }
    /* the juggler: one chop, an arp in press order, a wrap at 1/8 (keys landing on one chop), up, down, triplets,
     * 4t (and tapped off), a key let go mid-arp, then let go of s6; the steps are 100 blocks, so the arp runs over
     * several bars. Run held, and latched (a tap, then s6 again to let go). */
    const int B = 100;
    const step_t sc[] = {
        { 10, -1, 1 },                                               /* s6: the juggler */
        { 10 + B, 4, 1 },                                            /* chop 5 repeats */
        { 10 + 3 * B, 1, 1 }, { 10 + 3 * B, 9, 1 },                  /* arp 5 2 10, press order */
        { 10 + 6 * B, J_L8, 1 }, { 10 + 6 * B + 5, J_L8, 0 },        /* 1/8, latched: 5 2 10 -> 4 1 1 (key 9 wraps) */
        { 10 + 9 * B, J_ORDER, 1 }, { 10 + 9 * B + 4, J_ORDER, 0 },  /* order, tapped: up, it stays (0.24) */
        { 10 + 11 * B, J_ORDER, 1 },                                 /* again: down, held (0.27: one key) */
        { 10 + 12 * B, J_L4T, 1 }, { 10 + 12 * B + 3, J_L4T, 0 },    /* 4t replaces 1/8 (0.24: 16t gone) */
        { 10 + 12 * B + 50, J_L4T, 1 }, { 10 + 12 * B + 53, J_L4T, 0 },     /* 4t again: off, 1/16 */
        { 10 + 13 * B, J_L8T, 1 },                                   /* 8t: 12 a bar */
        { 10 + 15 * B, 1, 0 },                                       /* let go of one */
        { 10 + 17 * B, J_L4T, 1 }, { 10 + 19 * B, J_L4, 1 },         /* 4t, then 1/4 */
        { 10 + 21 * B, J_L8, 1 },                                    /* 1/8: 8 a bar, the keys wrap */
        { 10 + 23 * B, J_ORDER, 0 },                                 /* let go: down stays */
        { 10 + 24 * B, J_ORDER, 1 }, { 10 + 24 * B + 2, J_ORDER, 0 },   /* again: the press order */
        { 10 + 26 * B, 4, 0 }, { 10 + 26 * B, 9, 0 },                /* no chop: the tape plays on */
        { 10 + 28 * B, J_L8T, 0 }, { 10 + 28 * B, J_L4T, 0 }, { 10 + 28 * B, J_L4, 0 }, { 10 + 28 * B, J_L8, 0 },
        { 10 + 29 * B, -1, 0 },
    };
    const int ns = (int)(sizeof sc / sizeof sc[0]);
    const int32_t bpms[] = { 1200, 1337, 900, 1745 };
    const int32_t phases[] = { 0, 17, 9001 };
    for (int ld = 0; ld <= 64; ld += 64)
        for (int lat = 1; lat <= 3; lat++)
            for (int bi = 0; bi < 4; bi++) for (int pi = 0; pi < 3; pi++) {
                tc_lat = 2; tc_bias = 64;
                if (!(lat == 2 && ld == 64)) { quiet = 1; run(lat, ld, bpms[bi], phases[pi], 100000, sc, ns, "learn"); quiet = 0; }
                run(lat, ld, bpms[bi], phases[pi], 100000 + 777 * bi, sc, ns, "juggler");
                CHECK(err_lo == 0 && err_hi == 0, "jump err %d..%d (lat %d lead %d)", (int)err_lo, (int)err_hi, lat, ld);
                CHECK(tc_lat == lat && tc_bias == ld, "learned lat %d bias %d", (int)tc_lat, (int)tc_bias);
            }
    /* 0.27: 2x, each step its chop's first half twice: on with no chop (the tape as it is), chops, an arp, lengths
     * and triplets, the order, off and on mid-arp, a chop alone, none */
    const step_t s2[] = {
        { 10, -1, 1 },
        { 10 + B, J_DBL, 1 }, { 10 + B + 3, J_DBL, 0 },             /* 2x, no chop: nothing to halve */
        { 10 + 2 * B, 4, 1 },                                        /* chop 5, its first half twice */
        { 10 + 3 * B, 1, 1 }, { 10 + 3 * B, 9, 1 },                  /* arp 5 2 10 */
        { 10 + 5 * B, J_L8, 1 }, { 10 + 5 * B + 5, J_L8, 0 },        /* 1/8 */
        { 10 + 7 * B, J_ORDER, 1 }, { 10 + 7 * B + 4, J_ORDER, 0 },  /* up */
        { 10 + 9 * B, J_L8T, 1 },                                    /* 8t */
        { 10 + 11 * B, J_DBL, 1 }, { 10 + 11 * B + 2, J_DBL, 0 },    /* off mid-arp */
        { 10 + 12 * B + 37, J_DBL, 1 }, { 10 + 12 * B + 39, J_DBL, 0 },   /* and on */
        { 10 + 13 * B, J_L4T, 1 }, { 10 + 15 * B, J_L4, 1 },         /* 4t, 1/4 */
        { 10 + 17 * B, J_ORDER, 1 }, { 10 + 17 * B + 2, J_ORDER, 0 },   /* down */
        { 10 + 18 * B, 1, 0 }, { 10 + 18 * B, 9, 0 },                /* chop 5 alone */
        { 10 + 19 * B, 4, 0 },                                       /* no chop: the tape plays on */
        { 10 + 20 * B, J_L8T, 0 }, { 10 + 20 * B, J_L4T, 0 }, { 10 + 20 * B, J_L4, 0 },
        { 10 + 21 * B, -1, 0 },
    };
    const int n2 = (int)(sizeof s2 / sizeof s2[0]);
    for (int lat = 1; lat <= 3; lat++)
        for (int bi = 0; bi < 4; bi++) for (int pi = 0; pi < 3; pi++) {
            tc_lat = lat; tc_bias = 64;
            run(lat, 64, bpms[bi], phases[pi], 100000 + 777 * bi, s2, n2, "juggler 2x");
            CHECK(err_lo == 0 && err_hi == 0, "2x: jump err %d..%d (lat %d)", (int)err_lo, (int)err_hi, lat);
        }
    /* every chop of the bar held in order: the tape as it is, bar after bar, not one jump (the refresh is exact) */
    { static const int lk[5] = { -2, J_L8, J_L4, J_L8T, J_L4T }, per[5] = { 16, 8, 4, 12, 6 };
      for (int li = 0; li < 5; li++) for (int bi = 0; bi < 4; bi++) {
          step_t q[48]; int nq = 0;
          q[nq++] = (step_t){ 10, -1, 1 };
          if (lk[li] >= 0) q[nq++] = (step_t){ 20, lk[li], 1 };
          for (int c = 0; c < per[li]; c++) q[nq++] = (step_t){ 20, c, 1 };
          if (lk[li] >= 0) q[nq++] = (step_t){ 22, lk[li], 0 };             /* a length tapped: it latches */
          q[nq++] = (step_t){ 6000, -1, 0 };                         /* 3 bars and more at 90 bpm */
          for (int c = 0; c < per[li]; c++) q[nq++] = (step_t){ 6002, c, 0 };   /* their ups after s6: taken, silent */
          run(2, 64, bpms[bi], 17, 300000, q, nq, "all chops");
          CHECK(n_jumps == 0, "all %d chops in order at %d bpm: %d jumps", per[li], bpms[bi], (int)n_jumps);
      } }
    /* the same script with s6 latched: a tap at the start, s6 again at the end */
    { step_t q[64]; int nq = 0;
      q[nq++] = (step_t){ 10, -1, 1 }; q[nq++] = (step_t){ 12, -1, 0 };
      for (int k = 1; k < ns - 1; k++) q[nq++] = sc[k];
      q[nq++] = (step_t){ sc[ns - 1].blk, -1, 1 }; q[nq++] = (step_t){ sc[ns - 1].blk + 3, -1, 0 };
      for (int bi = 0; bi < 4; bi++) for (int pi = 0; pi < 3; pi++) {
          tc_lat = 2; tc_bias = 64;
          run(2, 64, bpms[bi], phases[pi], 100000 + 777 * bi, q, nq, "latched");
          CHECK(err_lo == 0 && err_hi == 0, "latched: jump err %d..%d", (int)err_lo, (int)err_hi);
      } }
    /* 0.27 (Tim's photo: "s6 jumps 1223 err-102749..101968 lat2 b64 f1"): the tape loop on, a bar long, its end where
     * chop 5 ends, so R246's own wrap of the head comes as our jump is due. It isn't taken for ours: on the reference
     * (in the loop), every jump exact, lat and bias kept */
    { int wr = 0, tw = 0;
      for (int ld = 0; ld <= 64; ld += 64) for (int lat = 1; lat <= 3; lat++) for (int bi = 0; bi < 4; bi++) for (int oi = 0; oi < 3; oi++) {
          const int32_t Li = (int32_t)(26460000LL / bpms[bi]), ph = 17, off = (int32_t[]){ 0, -40, 50 }[oi]; const int64_t h0 = 100000 + 777 * bi;
          const double G = (double)h0 + ph, xt = (double)h0 + 640, a = G + Li * floor((xt - G) / Li);
          tl_out = llround(a + 5.0 * Li / 4) + off; tl_in = tl_out - 4LL * Li; tl_on = 1;
          tc_lat = 2; tc_bias = 64;
          if (!(lat == 2 && ld == 64)) { quiet = 1; run(lat, ld, bpms[bi], ph, h0, sc, ns, "learn, a tape loop"); quiet = 0; }
          n_tlw = 0;
          run(lat, ld, bpms[bi], ph, h0, sc, ns, "juggler, a tape loop");
          wr += n_wraps; tw += n_tlw;
          if (getenv("TC_DEBUG")) printf("  tape loop: lat %d lead %d bpm %d off %d: %d of %d wraps met a jump, err %d..%d\n", lat, ld, bpms[bi], off, (int)n_wraps, n_tlw, (int)err_lo, (int)err_hi);
          CHECK(err_lo > err_hi || (err_lo == 0 && err_hi == 0), "a tape loop: jump err %d..%d (lat %d lead %d off %d, %d wraps seen)", (int)err_lo, (int)err_hi, lat, ld, off, (int)n_wraps);
          CHECK(tc_lat == lat && tc_bias == ld, "a tape loop: lat %d bias %d kept (lat %d lead %d)", (int)tc_lat, (int)tc_bias, lat, ld);
      }
      /* the bar's last chop held: it ends where the loop does, every step */
      const step_t q16[] = { { 10, -1, 1 }, { 20, 15, 1 }, { 1800, 15, 0 }, { 1900, -1, 0 } };
      for (int ld = 0; ld <= 64; ld += 64) for (int lat = 1; lat <= 3; lat++) for (int bi = 0; bi < 4; bi++) for (int oi = 0; oi < 4; oi++) {
          const int32_t Li = (int32_t)(26460000LL / bpms[bi]), ph = 17, off = (int32_t[]){ 0, -40, 50, -100 }[oi]; const int64_t h0 = 200000 + 777 * bi;
          const double G = (double)h0 + ph, xt = (double)h0 + 640, a = G + Li * floor((xt - G) / Li);
          tl_out = llround(a + 4.0 * Li) + off; tl_in = tl_out - 4LL * Li; tl_on = 1;
          tc_lat = lat; tc_bias = ld; n_tlw = 0;
          run(lat, ld, bpms[bi], ph, h0, q16, 4, "the last chop, a tape loop");
          wr += n_wraps; tw += n_tlw;
          CHECK(err_lo > err_hi || (err_lo == 0 && err_hi == 0), "the last chop, a tape loop: jump err %d..%d (lat %d lead %d off %d, %d wraps seen)", (int)err_lo, (int)err_hi, lat, ld, off, (int)n_wraps);
          CHECK(tc_lat == lat && tc_bias == ld, "the last chop, a tape loop: lat %d bias %d kept (lat %d lead %d off %d)", (int)tc_lat, (int)tc_bias, lat, ld, off);
      }
      tl_on = 0;
      CHECK(wr > 0 && tw > wr, "a tape loop: its wraps met our jumps (%d of %d wraps)", wr, tw);
      if (getenv("TC_DEBUG")) printf("  tape loop: %d of %d wraps met a jump\n", wr, tw); }
    /* 0.28, the report's "off": a locate that lands 5,000 samples from where it was aimed is counted, with its time from
     * the play; the ones after, exact, aren't */
    { const op1_beat_t bt0 = *host_beat(); const int32_t pos0 = host_pos_q6;   /* put back after: later tests run on them */
      int64_t hd = 900000; int hit = 0; pending = 0; tc_lat = 2; tc_bias = 64; lat_model = 2; lead = 64; tl_on = 0;
      for (int blk = 0; blk < 400; blk++) {
          if (blk == 10) { clean(); key(K_S6, 1); }
          if (blk == 14) kx(3, 1);
          if (blk == 300) { kx(3, 0); key(K_S6, 0); }
          host_pos_q6 = (int32_t)((hd + 64) << 6);
          op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 21600;
          bt->len = 21600 << 14; bt->next = (int32_t)((into == 0 ? 0 : 21600 - into) << 14); bt->step = 0x100000; bt->follows_tape = 0;
          tc_block();
          hd += 64; if (pending && --pending == 0) { hd = pend_target; if (!hit++) hd += 5000; }
      }
      idle(20);
      CHECK(hit > 2 && n_off == 1 && off_t1 > 0 && off_t1 < 20 && !run_rs && err_hi > 4900 && tc_bias == 64 && (fail & 4) && off_k < 0,
            "a locate 5,000 off: counted once, %d blocks after the play, not learned, never seen where aimed (f%d) (%d of %d, err %d..%d)",
            (int)off_t1, (int)fail, (int)n_off, hit, (int)err_lo, (int)err_hi);
      CHECK(run_t1 - off_tl > 250 && run_t1 - off_tl < 295,
            "and the run ended %u blocks after it (key 6 let go)", (unsigned)(run_t1 - off_tl));
      *host_beat() = bt0; host_pos_q6 = pos0; }
    /* 0.28 (Tim's photos: "s6 jumps 69 err-5817..0 lat2 b64 off15 at5.2s", "a series of tape stops", "only did reverse"; "it
     * all sounded and worked the way I expected"): the stock tape stop and reverse (keys 4 and 5) move the head themselves,
     * and the speed we read may not follow. Chops held through them: nothing learned, nothing called an error or never
     * seen, no report; the head's moves counted apart. Each way: the tape stop (slowing to a stand, then back to where it
     * went down), the reverse (backwards, then on from there), with the speed we read the tape's or not */
    for (int c = 0; c < 4; c++) {
        const op1_beat_t bt0 = *host_beat(); const int32_t pos0 = host_pos_q6;
        int64_t hd = 700000, saved = 0; int hit = 0, lrn = 0; pending = 0; tc_lat = 2; tc_bias = 64; lat_model = 2; lead = 64; tl_on = 0;
        const int ks = c & 1 ? K_S5 : K_S4, follow = c >> 1;
        for (int blk = 0; blk < 1400; blk++) {
            if (blk == 10) { clean(); key(K_S6, 1); }
            if (blk == 14) kx(3, 1);
            const int held = (blk >= 200 && blk < 320) || (blk >= 600 && blk < 640) || (blk >= 900 && blk < 905);
            if (held && !(st_dn)) { key(ks, 1); saved = hd; }
            if (!held && st_dn) { key(ks, 0); if (ks == K_S4) hd = saved; }   /* the tape stop: back where it went down */
            int32_t step = 64;
            if (held) { const int t = blk < 320 ? blk - 200 : blk < 640 ? blk - 600 : blk - 900;
                        step = ks == K_S4 ? (t < 40 ? 64 - 64 * t / 40 : 0) : -100; }
            host_speed = (int32_t)((follow ? step : 64) * (1 << 21));
            if (follow && step <= 0) transport = OP1_TAPE_STOPPED; else transport = OP1_TAPE_PLAYING;
            host_pos_q6 = (int32_t)((hd + 64) << 6);
            op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 21600;
            bt->len = 21600 << 14; bt->next = (int32_t)((into == 0 ? 0 : 21600 - into) << 14); bt->step = 0x100000; bt->follows_tape = 0;
            const int32_t l0 = tc_lat, b0 = tc_bias;
            tc_block();
            lrn += tc_lat != l0 || tc_bias != b0;
            hd += step; if (pending && --pending == 0) { hd = pend_target; hit++; }
        }
        transport = OP1_TAPE_PLAYING; host_speed = 64 << 21;
        kx(3, 0); key(K_S6, 0); idle(3); last_toast[0] = 0; tc_event(OP1_EV_SERVICE, 0);
        CHECK(hit > 10 && !lrn && tc_lat == 2 && tc_bias == 64 && !n_off && !(fail & 4) && (follow || n_st > 0) && last_toast[0] == 0,
              "key %d held through chops (speed we read %s): nothing learned or off, the head's own moves apart (%d), no report (%d jumps, %d learned, %d off, f%d, err %d..%d: %s)",
              ks == K_S4 ? 4 : 5, follow ? "the tape's" : "unchanged", (int)n_st, hit, lrn, (int)n_off, (int)fail, (int)err_lo, (int)err_hi, last_toast);
        *host_beat() = bt0; host_pos_q6 = pos0; st_n = 0; st_dn = 0; tc_lat = 2; tc_bias = 64; fail = 0; n_st = 0;
#ifdef TC_REPORT
        rep_n = 0;
#endif
    }
    /* 0.27 (Tim: "I'd expect to be on the 1 of the bar and hear that kick"; "let's try from bar lines"): with the clock
     * on the tape's grid, the bar starts on the tape's bar line, whichever beat s6 goes down in; the whole script on
     * the reference, at each beat of the bar, 4 tempos, lat 1..3 */
    { int at = 1;
      for (int bi = 0; bi < 4; bi++) for (int q = 0; q < 4; q++) for (int lat = 1; lat <= 3; lat++) {
          const int32_t Li = (int32_t)(26460000LL / bpms[bi]);
          const int64_t line = 160LL * Li, h0 = line + (int64_t)q * Li + Li / 3 - 640;   /* s6 at block 10, a third into beat q + 1 */
          tc_lat = lat; tc_bias = 64; ft_on = 1;
          run(lat, 64, bpms[bi], (int32_t)((Li - h0 % Li) % Li), h0, sc, ns, "juggler, bar lines");
          ft_on = 0;
          if (bar_a != line + 64) { at = 0; printf("  bar lines: %d bpm, beat %d: bar_a %d, the line %lld\n", bpms[bi], q + 1, bar_a, (long long)line + 64); }
          CHECK(err_lo == 0 && err_hi == 0, "bar lines: jump err %d..%d (lat %d)", (int)err_lo, (int)err_hi, lat);
      }
      CHECK(at, "bar lines: the bar on the tape's bar line, s6 in any beat of it");
      const int32_t sg = g0, sl = lp_on, si = lp_in, so = lp_out; const int64_t sq = lenq; const uint8_t st = tape_grid;
      const int32_t Bt = 22050; lenq = (int64_t)Bt << 14; g0 = 7 * Bt; tape_grid = 1;   /* 120 bpm, beats on the tape */
      lp_on = 0;
      const int t1 = bar_floor(10 * Bt + 99) == 8 * Bt && bar_floor(8 * Bt) == 8 * Bt && bar_floor(8 * Bt - 1) == 4 * Bt;
      lp_on = 1; lp_in = 20 * Bt; lp_out = 28 * Bt;             /* a 2-bar loop on the tape's bars */
      const int t2 = bar_floor(26 * Bt + 5) == 24 * Bt && bar_floor(28 * Bt + 5 * Bt + 7) == 28 * Bt + 4 * Bt && bar_floor(28 * Bt + 3 * Bt) == 28 * Bt;
      lp_in = 21 * Bt; lp_out = 29 * Bt;                       /* one off them: its first bar from its first beat */
      const int t3 = bar_floor(23 * Bt + 5) == 21 * Bt && bar_floor(24 * Bt + 5) == 24 * Bt && bar_floor(29 * Bt + 5) == 29 * Bt
                     && bar_floor(29 * Bt + 4 * Bt) == 29 * Bt + 3 * Bt;
      tape_grid = 0;                                           /* the clock off the tape: the beat, as before */
      const int t4 = bar_floor(26 * Bt + 5) == 26 * Bt && bar_floor(10 * Bt + 99) == 10 * Bt;
      lp_on = 0; tape_grid = 1; lenq = ((int64_t)Bt << 14) + 8192; g0 = 0;   /* a beat half a sample over: beat 5 a half under */
      const int t5 = bar_floor(5 * Bt + 100) == 4 * Bt + 2;    /* its 5 * 22050.5, so the tape's beat 5: back one, to 4 */
      CHECK(t1 && t2 && t3 && t4 && t5, "bar_floor: the tape's bar lines %d, a loop on them (wrapped too) %d, a loop off them %d, no tape grid %d, a beat off whole samples %d", t1, t2, t3, t4, t5);
      g0 = sg; lp_on = sl; lp_in = si; lp_out = so; lenq = sq; tape_grid = st; }
    printf("juggler: %s (%d presses, all at lat 3, with one chop a block late: pressed just before its edge)\n",
           fails ? "FAILED" : "every step on the reference, held and latched, the chops refresh each bar, lengths latch, 2x, slip exact", n_late);
    tc_lat = 2; tc_bias = 64;

    /* ---- Back (0.12): every sample backwards from the place it should come from; muted only where the head had
     * already jumped; forward again on release; the slip exact. 122.5 bpm: whole-sample steps, exact; 133.7 bpm:
     * steps a half sample off, so the ring is a sample or two off the grid (no locates for a sample) ---- */
    int f0 = fails;
    { static int16_t bk_pool[216 * 1024]; tc_echo.ptr = bk_pool; tc_echo.size = sizeof bk_pool;
      static const bk_case_t cs[] = {
          { "back alone", 1225, -1, 0, {0}, 1, 1, 6.4, 22.5, 0, 0 },
          { "back in place 1/8", 1225, J_L8, 0, {0}, 0, 1, 6.4, 14.5, 0, 0 },
          { "back in place 8t", 1225, J_L8T, 0, {0}, 0, 1, 5.4, 15.5, 0, 0 },
          { "back chops", 1225, -1, 4, {0, 6, 3, 10}, 0, 1, 6.4, 22.5, 0, 0 },
          { "back one chop", 1225, -1, 1, {4}, 0, 1, 6.4, 22.5, 0, 0 },
          { "back pressed late", 1225, -1, 4, {0, 6, 3, 10}, 0, 1, 6.97, 22.5, 0, 0 },
          { "back chops 1/4", 1225, J_L4, 3, {2, 0, 3}, 0, 1, 2.4, 9.5, 0, 0 },
          { "back alone 133.7", 1337, -1, 0, {0}, 1, 0, 6.4, 22.5, 0, 0 },
          { "back in place 8t 133.7", 1337, J_L8T, 0, {0}, 0, 0, 5.4, 15.5, 0, 0 },
          { "back chops 133.7", 1337, -1, 4, {0, 6, 3, 10}, 0, 0, 6.4, 22.5, 0, 0 },
          { "back chops 8t 133.7", 1337, J_L8T, 5, {7, 1, 12, 4, 9}, 0, 0, 9.4, 40.5, 0, 0 },   /* 0.24: 16t gone */
          { "back right after s6", 1225, -1, 0, {0}, 1, 1, 0.4, 14.5, 600, 0 },         /* the ring 40 samples into step 0 */
          { "back right after s6 1/8", 1225, J_L8, 0, {0}, 0, 1, 0.3, 9.5, 600, 0 },
          { "back right after s6, late", 1225, -1, 0, {0}, 1, 1, 0.4, 14.5, 400, 0 },   /* 240 in: a step later */
          { "back chops 2x", 1225, -1, 4, {0, 6, 3, 10}, 0, 1, 6.4, 22.5, 0, 1 },   /* 0.27: each half backwards */
          { "back one chop 1/8 2x", 1225, J_L8, 1, {4}, 0, 1, 3.4, 11.5, 0, 1 },
          { "back chops 1/4 2x", 1225, J_L4, 3, {2, 0, 3}, 0, 1, 2.4, 9.5, 0, 1 },
          { "back chops 8t 2x 133.7", 1337, J_L8T, 5, {7, 1, 12, 4, 9}, 0, 0, 9.4, 40.5, 0, 1 },
          { "back chops 2x 133.7", 1337, -1, 4, {0, 6, 3, 10}, 0, 0, 6.4, 22.5, 0, 1 },
      };
      static const int lats[3][2] = { { 2, 64 }, { 1, 0 }, { 3, 64 } };
      for (unsigned k = 0; k < sizeof cs / sizeof cs[0]; k++) for (int l = 0; l < 3; l++) back_case(&cs[k], lats[l][0], lats[l][1]);
      tc_lat = 2; tc_bias = 64; lat_model = 2; lead = 64;
      /* 0.27: 2x on and off while Back plays: the ring's steps are the grid's at once (its step's end, every block) */
      { int64_t hd = 700000; int odd = 0, rings = 0, flips = 0; pending = 0;
        for (int blk = 0; blk < 900; blk++) {
            if (blk == 10) { clean(); key(K_S6, 1); }
            if (blk == 14) { kx(0, 1); kx(6, 1); kx(3, 1); kx(10, 1); }
            if (blk == 40) kx(J_BACK, 1);
            if (blk > 60 && blk < 800 && blk % 37 == 0) { kx(J_DBL, 1); kx(J_DBL, 0); flips++; }
            if (blk == 820) kx(J_BACK, 0);
            if (blk == 860) { kx(0, 0); kx(6, 0); kx(3, 0); kx(10, 0); key(K_S6, 0); if (S()->dbl) flips++; }
            host_pos_q6 = (int32_t)((hd + 64) << 6);
            op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 21600;
            bt->len = 21600 << 14; bt->next = (int32_t)((into == 0 ? 0 : 21600 - into) << 14);
            for (int i = 0; i < 64; i++) { host_out_l[i] = tv_l(hd + i); host_out_r[i] = tv_r(hd + i); }
            tc_block();
            if (bk_ring && active && anchored && blk < 820) {
                int32_t s0, s1; step_at(bk_x + 63, &s0, &s1); rings++;
                if (bk_bnext != s1) { if (!odd && getenv("TC_DEBUG")) printf("  2x back: blk %d bnext %d, the step %d .. %d\n", blk, bk_bnext, s0, s1); odd++; }
            }
            hd += 64; if (pending && --pending == 0) hd = pend_target;
        }
        CHECK(!odd && rings > 600 && flips >= 20 && !active, "back, 2x on and off: the ring on the grid (%d of %d blocks off, %d flips)", odd, rings, flips); idle(100); }
      /* keys at random while Back comes and goes (chops, lengths, up / down): nothing breaks, the head comes home exact,
       * and once all is let go the tape plays as it is */
      for (int seed = 1; seed <= 6; seed++) {
          uint32_t rs = 0x9E3779B9u * (uint32_t)seed; int64_t hd = 300000 + 1000 * seed; int down[24] = { 0 }, bad = 0;
          lat_model = 2; lead = 64; pending = 0; tc_lat = 2; tc_bias = 64;
          const int32_t Li = seed & 1 ? 21600 : 19790;
          for (int blk = 0; blk < 4000; blk++) {
              if (blk == 10) { clean(); key(K_S6, 1); }
              if (blk > 12 && blk < 3800 && (rs = rs * 1664525u + 1013904223u) >> 28 == 0) {   /* a key, one block in 16 */
                  static const int pick[12] = { 0, 3, 5, 9, 12, 15, J_BACK, J_BACK, J_L8, J_L4T, J_ORDER, J_DBL };
                  const int k = pick[(rs >> 8) % 12];
                  if (k == J_L8 || k == J_L4T) { kx(k, 1); kx(k, 0); }
                  else { down[k] ^= 1; kx(k, down[k]); }
              }
              if (blk == 3800) { for (int k = 0; k < 24; k++) if (down[k]) { kx(k, 0); down[k] = 0; } }
              if (blk == 3850) key(K_S6, 0);
              host_pos_q6 = (int32_t)((hd + 64) << 6);
              op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % Li;
              bt->len = Li << 14; bt->next = (int32_t)((into == 0 ? 0 : Li - into) << 14);
              int16_t in_l[64], in_r[64];
              for (int i = 0; i < 64; i++) { host_out_l[i] = in_l[i] = tv_l(hd + i); host_out_r[i] = in_r[i] = tv_r(hd + i); }
              tc_block();
              if (blk > 3900) for (int i = 0; i < 64; i++) if (host_out_l[i] != in_l[i] || host_out_r[i] != in_r[i]) bad++;
              hd += 64; if (pending && --pending == 0) hd = pend_target;
          }
          CHECK(!active && !bk_on && !bk_rel && !bad && hd == 300000 + 1000 * seed + 64LL * 4000 && err_lo >= 0 && err_hi <= 0 && !(fail & ~1),
                "back, keys at random (seed %d): active %d on %d rel %d, %d changed after, slip %lld, err %d..%d fail %d", seed, active, bk_on, bk_rel, bad,
                (long long)(hd - 300000 - 1000 * seed - 64LL * 4000), (int)err_lo, (int)err_hi, (int)fail);
      }
      /* the juggler as before with the ring recording: still every step on the reference */
      run(2, 64, 1200, 17, 100000, sc, ns, "juggler, ring on");
      CHECK(err_lo == 0 && err_hi == 0, "ring on: jump err %d..%d", (int)err_lo, (int)err_hi);
      /* Throw's tail rings on into the juggler; Back takes its memory and stops it */
      { int64_t hd = 500000; int ph = 0;
        for (int blk = 0; blk < 400; blk++) {
            if (blk == 10) { clean(); key(K_S6, 1); }
            if (blk == 12) { key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_THROW, 1); }
            if (blk == 60) { fxk(FX_THROW, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); }   /* back in the juggler, the tail on */
            if (blk == 80) { CHECK(echo_live > 0 && !bk_ring, "throw's tail rings on, the ring waits (%d, %d)", (int)echo_live, bk_ring); kx(J_BACK, 1); }
            if (blk == 81) CHECK(echo_live == 0 && bk_ring, "back stops throw's tail (%d, %d)", (int)echo_live, bk_ring);
            if (blk == 300) { kx(J_BACK, 0); key(K_S6, 0); }
            host_pos_q6 = (int32_t)((hd + 64) << 6);
            op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 22050;
            bt->len = 22050 << 14; bt->next = (int32_t)((into == 0 ? 0 : 22050 - into) << 14);
            for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(blk < 60 ? 8000 * sin(ph * 0.05) : 0);
            tc_block();
            hd += 64; if (pending && --pending == 0) hd = pend_target;
        }
        CHECK(!active && hd == 500000 + 64 * 400, "back over throw: slip %lld", (long long)(hd - 500000 - 64 * 400)); }
      /* 1/4 at 30 bpm is longer than the memory: "no memory", and the tape plays on forward */
      { int64_t hd = 700000; int changed = 0;
        for (int blk = 0; blk < 300; blk++) {
            if (blk == 10) { clean(); key(K_S6, 1); }
            if (blk == 12) { kx(J_L4, 1); kx(J_L4, 0); }
            if (blk == 20) kx(J_BACK, 1);
            if (blk == 200) { draw(); CHECK(strcmp(tc_label, "chop 1/4  no memory") == 0 && !tc_view.mirror, "label %s (no memory: no mirror)", tc_label); }
            if (blk == 250) { kx(J_BACK, 0); key(K_S6, 0); }
            host_pos_q6 = (int32_t)((hd + 64) << 6);
            op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 88200;
            bt->len = 88200 << 14; bt->next = (int32_t)((into == 0 ? 0 : 88200 - into) << 14);
            int16_t in[64];
            for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = in[i] = tv_l(hd + i);
            tc_block();
            for (int i = 0; i < 64; i++) if (host_out_l[i] != in[i]) changed++;
            hd += 64; if (pending && --pending == 0) hd = pend_target;
        }
        CHECK(!changed && !n_jumps, "no memory: forward (%d changed, %d jumps)", changed, (int)n_jumps); }
      tc_echo.ptr = 0; tc_echo.size = 0; }
    printf("back: %s (%d samples checked backwards, %d muted)\n", fails > f0 ? "FAILED" : "alone, in place, chops, one chop, late, triplets, 2x: each sample from its place, in phase, forward again on release, slip exact; throw stopped; no memory",
           bk_full, bk_muted);

    /* ---- the key rules ---- */
    f0 = fails;
    const int K1 = code_of(0);
    CHECK(key(K1, 1) == 0, "a note before s6 plays");
    CHECK(key(K_SHIFT, 1) == 0 && key(K_SHIFT, 0) == 0, "Shift without s6: stock");
    CHECK(key(K_S6, 1) == 1 && S()->on && S()->mode == 0, "s6: the juggler");
    CHECK(key(K1, 0) == 0, "a sounding key's up passes");
    /* Tim's walk-through */
    kx(1, 1); kx(0, 1);
    CHECK(S()->nchop == 2 && S()->chop[0] == 1 && S()->chop[1] == 0, "1: chops 2 1");
    key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(S()->mode == 1 && S()->fx == -1 && S()->nchop == 2, "2: fx mode, no effect, chops on");
    kx(1, 0); kx(0, 0);
    CHECK(S()->nchop == 2, "3: chops let go in fx mode keep looping");
    fxk(FX_CLOSE, 1); kx(21, 1);
    CHECK(S()->fx == FX_CLOSE && S()->tracks == 2 && S()->nchop == 2, "4: close on track 2, chops on");
    key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(S()->mode == 0 && S()->nchop == 0 && S()->fx == FX_CLOSE && S()->tracks == 2, "5: chops let go, close stays");
    fxk(FX_CLOSE, 0); kx(21, 0);
    CHECK(S()->fx == FX_CLOSE, "5b: fx keys let go in the juggler stay latched");
    key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(S()->mode == 1 && S()->fx == -1 && S()->tracks == 0, "6: shift again: close lets go");
    /* a Shift hold is momentary */
    key(K_SHIFT, 1); CHECK(S()->mode == 0, "hold: flips at once");
    kx(4, 1); key(K_SHIFT, 0); CHECK(S()->mode == 1 && S()->nchop == 1, "hold + a key: back on release, the chop held");
    kx(4, 0); CHECK(S()->nchop == 1, "its up in the other mode: latched");
    key(K_SHIFT, 1); for (int i = 0; i < TAP_BLOCKS + 5; i++) blk_count++; key(K_SHIFT, 0);
    CHECK(S()->mode == 1 && S()->nchop == 0, "a long hold flips back; entering the juggler let the chop go");
    /* monophonic fx: the last pressed wins, letting go returns to the one still held */
    fxk(FX_GATE, 1); fxk(FX_RING, 1); CHECK(S()->fx == FX_RING, "last pressed wins");
    fxk(FX_RING, 0); CHECK(S()->fx == FX_GATE, "back to the one still held");
    /* the lengths latch (Tim, 0.5): a tap sets one, another replaces it, the same again lets it go */
    key(K_SHIFT, 1); key(K_SHIFT, 0); kx(J_L8T, 1);
    CHECK(S()->mode == 0 && S()->len == LEN_8T, "high C: 8t");
    kx(J_L8T, 0); CHECK(S()->len == LEN_8T, "let go: still 8t");
    kx(J_L8, 1); kx(J_L8, 0); CHECK(S()->len == LEN_8, "1/8 replaces it");
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 1 && S()->len == LEN_8, "fx and back: kept");
    kx(J_L8, 1); CHECK(S()->fx == KEY_FX[J_L8], "the same key in fx: an effect"); kx(J_L8, 0);
    CHECK(S()->len == LEN_8 && S()->fx == FX_GATE, "let go: gate (still held) again, the length kept");
    key(K_SHIFT, 1); key(K_SHIFT, 0);
    kx(J_L8, 1); kx(J_L8, 0); CHECK(S()->mode == 0 && S()->len == LEN_16, "1/8 again: back to 1/16");
    kx(J_L4T, 1); kx(J_L4T, 0); CHECK(S()->len == LEN_4T, "4t latched for s6 up");
    /* s6 up: everything stops; keys still down stay silent until up */
    kx(7, 1);
    CHECK(key(K_S6, 0) == 1 && !S()->on && S()->fx == -1 && S()->nchop == 0, "s6 up: all off");
    CHECK(kx(7, 0) == 1 && fxk(FX_GATE, 0) == 1, "keys still down at s6 up: their ups are taken");
    CHECK(kx(7, 1) == 0 && kx(7, 0) == 0, "after: notes play again");
    CHECK(key(K_S6, 1) == 1 && S()->mode == 0 && S()->fx == -1 && S()->nchop == 0 && S()->len == LEN_4T,
          "s6 again: the juggler, the keys that were down gone, 4t kept (0.29, Tim: what's latched stays)");
    /* the s6 latch: a tap stays on; s6 again lets go at once (its up swallowed); a hold, or a key during it, is momentary */
    CHECK(key(K_S6, 0) == 1 && S()->on, "a tap: latched");
    kx(J_L4T, 1); kx(J_L4T, 0); CHECK(S()->len == LEN_16, "4t again: 1/16");
    CHECK(kx(3, 1) == 1 && S()->nchop == 1, "latched: the keys are ours");
    kx(3, 0); CHECK(S()->nchop == 0, "latched: a chop's up lets it go");
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 1, "latched: Shift flips to fx");
    CHECK(key(K_S6, 1) == 1 && !S()->on, "s6 again: off at the press");
    CHECK(key(K_S6, 0) == 1 && !S()->on, "its up: swallowed, still off");
    CHECK(kx(3, 1) == 0 && kx(3, 0) == 0, "off: notes play");
    key(K_S6, 1); for (int i = 0; i < TAP_BLOCKS + 5; i++) blk_count++;
    CHECK(key(K_S6, 0) == 1 && !S()->on, "a long hold: momentary");
    key(K_S6, 1); kx(5, 1); kx(5, 0);
    CHECK(key(K_S6, 0) == 1 && !S()->on, "a key during it: momentary");
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(key(K_S6, 0) == 1 && !S()->on, "Shift during it: momentary");
    /* leaving the page lets a latch go: at once for the sound and screen, the keys at the next key */
    key(K_S6, 1); key(K_S6, 0); kx(6, 1); CHECK(S()->on && S()->nchop == 1, "latched, a chop held");
    tc_event(OP1_EV_MODE, 0); n_lines = 0; draw(); CHECK(n_lines == 0, "off the page: no panel");
    { op1_input in = { OP1_IN_KEY, (uint8_t)code_of(9), 1, 0, 0, 0, 0 };
      CHECK(tc_input(&in) == 0 && !S()->on, "synth page: the latch let go, a note plays"); in.pressed = 0; tc_input(&in);
      in.code = (uint8_t)code_of(6); CHECK(tc_input(&in) == 1, "the chop held before: its up still ours"); }
    tc_event(OP1_EV_MODE, 2);
    /* while latched the engine follows the tape: stopped, then played again, the chops come back */
    { op1_beat_t *bt = host_beat(); bt->len = 22050 << 14; bt->next = 0; }
    transport = OP1_TAPE_PLAYING; key(K_S6, 1); key(K_S6, 0); idle(3); CHECK(S()->on && active, "latched: the engine runs");
    last_toast[0] = 0;
    transport = OP1_TAPE_STOPPED; idle(3); CHECK(S()->on && !active, "tape stopped: the engine stops, s6 stays latched");
    tc_event(OP1_EV_SERVICE, 0);                      /* 0.21: Tim's "s6 jumps 0 lat2 b64 f1": a plain stop says nothing */
    CHECK(last_toast[0] == 0, "tape stopped under s6, nothing jumped: no report (%s)", last_toast);
#ifndef TC_REPORT
    fail = 4; err_lo = -100; err_hi = 100; report = 1; tc_event(OP1_EV_SERVICE, 0);   /* 0.27 (Tim): public builds say nothing */
    CHECK(last_toast[0] == 0 && !report, "no TC_REPORT: a locate off or never seen, no report (%s)", last_toast);
    err_lo = 0x7FFFFFFF; err_hi = -0x7FFFFFFF;
#else
    fail = 4; report = 1; tc_event(OP1_EV_SERVICE, 0);
    CHECK(strncmp(last_toast, "s6 j0", 5) == 0 && strstr(last_toast, " f4"), "a locate never seen: reported (%s)", last_toast);
    { int again = 0, early = 0;                       /* 0.27 (Tim): again every ~2 s, 3 more times */
      for (int k = 0; k < 6; k++) {
          last_toast[0] = 0; blk_count += REP_GAP - 1; tc_event(OP1_EV_SERVICE, 0); early += last_toast[0] != 0;
          blk_count += 1; tc_event(OP1_EV_SERVICE, 0); again += strncmp(last_toast, "s6 j0", 5) == 0;
      }
      CHECK(again == 3 && !early, "the report: 3 more times, ~2 s apart (%d, %d early)", again, early);
      report = 1; tc_event(OP1_EV_SERVICE, 0); const uint8_t s0 = lp_sess; lp_sess++;
      last_toast[0] = 0; blk_count += REP_GAP; tc_event(OP1_EV_SERVICE, 0); lp_sess = s0;
      CHECK(last_toast[0] == 0 && !rep_n, "s6 down again: the report stops (%s)", last_toast); }
    /* 0.28: the jumps far off, how many and the first's time from the play, and a resume */
    fail = 1; err_lo = -17208; err_hi = 10911; n_off = 2; off_k = -1; off_t1 = 689 * 3 + 70; run_t1 = 50000; off_tl = 50000 - 689; run_rs = 1; report = 1; last_toast[0] = 0; tc_event(OP1_EV_SERVICE, 0);
    CHECK(!strcmp(last_toast, "s6 j0 o2 z1.0 a3.1 e-17208..10911 f1 r"), "far off: how many, the last before the end, the first after the play, a resume (%s)", last_toast);
    run_rs = 0; n_off = 1; off_t1 = 34; off_tl = run_t1; off_k = -1; report = 1; last_toast[0] = 0; tc_event(OP1_EV_SERVICE, 0);
    CHECK(strstr(last_toast, " o1 z0.0 a0.0 ") && !strstr(last_toast, " r"), "a fresh run: no r (%s)", last_toast);
    /* 0.28 (Tim's photo, cut after "off": kennel's toast shows 47 characters): Tim's numbers fit, the far-off ones first;
     * the most it can say keeps them; lat and bias only when they moved from 2 and 64 */
    { const int32_t j0 = n_jumps, w0 = n_wraps;
      n_jumps = 1133; n_off = 3; off_t1 = 8476; off_tl = run_t1; err_lo = -74860; err_hi = 273738; report = 1; last_toast[0] = 0; tc_event(OP1_EV_SERVICE, 0);
      CHECK(!strcmp(rep_t, "s6 j1133 o3 z0.0 a12.3 e-74860..273738 f1") && !strcmp(last_toast, rep_t), "Tim's photo, whole (%s)", rep_t);
      n_jumps = 130; n_off = 2; off_t1 = 3583; off_k = 10; off_tl = run_t1 - 207; err_lo = -343243; err_hi = 336338; report = 1; tc_event(OP1_EV_SERVICE, 0);
      CHECK(!strcmp(rep_t, "s6 j130 o2 z0.3 a5.2 k0.0 e-343243..336338 f1") && !strcmp(last_toast, rep_t), "Tim's second, keys 4 and 5 (%s)", rep_t);
      n_jumps = 99999; n_off = 999; off_t1 = 689 * 999; off_k = 689 * 9; off_tl = run_t1 - 689 * 99; err_lo = -9999999; err_hi = 9999999; fail = 5; run_rs = 1; n_wraps = 99;
      tc_lat = 3; tc_bias = -100; report = 1; tc_event(OP1_EV_SERVICE, 0);
      CHECK(strlen(rep_t) <= 47 && !strncmp(rep_t, "s6 j99999 o999 z99.0 a999.0 k9.0 e-9999999", 42), "the most: 47 characters, the far-off ones whole (%s)", rep_t);
      off_k = -1; tc_lat = 2; tc_bias = 64; n_jumps = j0; n_wraps = w0; fail = 1; run_rs = 0; }
    n_off = 0; err_lo = 0x7FFFFFFF; err_hi = -0x7FFFFFFF; rep_n = 0;
#endif
    fail = 0; last_toast[0] = 0;
    transport = OP1_TAPE_PLAYING; idle(3); CHECK(active, "tape plays again: the chops come back");
    tc_event(OP1_EV_MODE, 0); idle(3); CHECK(!active, "off the page: the engine stops at once");
    tc_event(OP1_EV_MODE, 2); idle(3); CHECK(!active, "back on tape: still off till a key");
    CHECK(key(K_S6, 1) == 1 && S()->on, "s6: on again"); idle(3); CHECK(active, "and the engine with it");
    kx(2, 1); kx(2, 0); key(K_S6, 0); idle(3); CHECK(!S()->on && !active, "a key between: let go on release");
    { op1_input in = { OP1_IN_KEY, K_S6, 1, 0, 0, 0, 0 }; CHECK(tc_input(&in) == 0, "synth mode: stock s6"); in.pressed = 0; tc_input(&in); }
    /* 0.24 (Tim): Latch, high E in place of 16T. Let go, the chops stay; one pressed with none down starts a new set;
     * tapped again, off (the chops still down stay till let go). Mine: it stays on over Shift and key 6 till tapped */
    key(K_S6, 1); key(K_S6, 0);
    CHECK(kx(J_LATCH, 1) == 1 && lat_on && S()->nchop == 0 && S()->len == LEN_16, "high E: latch on, no length"); kx(J_LATCH, 0);
    CHECK(lat_on, "its up: still on");
    kx(2, 1); kx(5, 1); kx(2, 0); kx(5, 0);
    CHECK(S()->nchop == 2 && S()->chop[0] == 2 && S()->chop[1] == 5, "latched: chops 3 6 stay when let go (%d)", S()->nchop);
    kx(9, 1); CHECK(S()->nchop == 1 && S()->chop[0] == 9, "a chop with none down: a new set");
    kx(11, 1); CHECK(S()->nchop == 2 && S()->chop[1] == 11, "another while one is down: added");
    kx(9, 0); kx(11, 0); CHECK(S()->nchop == 2, "let go: both stay");
    kx(J_L8, 1); kx(J_L8, 0); kx(J_BACK, 1); CHECK(S()->len == LEN_8 && S()->back && S()->nchop == 2, "a length and Back: the chops stay");
    kx(J_BACK, 0); CHECK(!S()->back && S()->nchop == 2, "Back let go: off, the chops stay");
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 1 && S()->nchop == 2, "fx: the chops play on");
    kx(J_LATCH, 1); CHECK(lat_on && S()->tracks == 8, "fx: high E is track 4, not latch"); kx(J_LATCH, 0);
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 0 && S()->nchop == 2, "back in the juggler: still latched (0.23 let them go)");
    kx(4, 1); CHECK(S()->nchop == 1 && S()->chop[0] == 4, "and a new set");
    kx(J_LATCH, 1); kx(J_LATCH, 0); CHECK(!lat_on && S()->nchop == 1, "latch off: the chop still down stays");
    kx(4, 0); CHECK(S()->nchop == 0, "and goes when let go");
    kx(J_LATCH, 1); kx(J_LATCH, 0); kx(3, 1); kx(3, 0); CHECK(lat_on && S()->nchop == 1, "latched: chop 4");
    kx(J_LATCH, 1); kx(J_LATCH, 0); CHECK(!lat_on && S()->nchop == 0, "latch off: the latched chops up let go (%d)", S()->nchop);
    kx(J_LATCH, 1); kx(J_LATCH, 0); kx(7, 1); kx(7, 0);
    CHECK(key(K_S6, 1) == 1 && !S()->on && S()->nchop == 0 && lat_on, "key 6 off: nothing plays, latch kept"); key(K_S6, 0);
    key(K_S6, 1); key(K_S6, 0); CHECK(S()->on && S()->nchop == 1 && S()->chop[0] == 7 && lat_on, "key 6 again: chop 8 back at once (0.29, Tim: \"not release latched chops\")");
    kx(5, 1); CHECK(S()->nchop == 1 && S()->chop[0] == 5, "and a new set as before"); key(K_S6, 1); key(K_S6, 0); kx(5, 0);
    key(K_S6, 1); key(K_S6, 0); CHECK(S()->on && S()->nchop == 1 && S()->chop[0] == 5, "held as key 6 went off, Latch on: kept too");
    tc_event(OP1_EV_MODE, 0); { op1_input in = { OP1_IN_KEY, (uint8_t)code_of(9), 1, 0, 0, 0, 0 }; tc_input(&in); in.pressed = 0; tc_input(&in); }
    CHECK(!S()->on, "off the page: off"); tc_event(OP1_EV_MODE, 2);
    key(K_S6, 1); key(K_S6, 0); CHECK(S()->on && S()->nchop == 1 && S()->chop[0] == 5, "back: still latched");
    CHECK(S()->len == LEN_8, "and the 1/8 from before, kept"); kx(J_L8, 1); kx(J_L8, 0); CHECK(S()->len == LEN_16, "1/8 again: 1/16");
    kx(J_LATCH, 1); kx(J_LATCH, 0); CHECK(!lat_on && S()->nchop == 0, "latch off: the chops go"); key(K_S6, 1); key(K_S6, 0);
    /* 0.24 (Tim): the order latches as the lengths do; key 6 off clears it. 0.27 (Tim): Up and Down are one Order key
     * (high C#), a tap the next: as played, forward (up), backward (down); 2x on high D#, latched */
    key(K_S6, 1); key(K_S6, 0);
    kx(J_ORDER, 1); CHECK(S()->order == 1, "order: forward"); kx(J_ORDER, 0); CHECK(S()->order == 1, "order let go: still forward");
    idle(3); draw(); CHECK(tc_view.arrow == 1 && strcmp(tc_label, "chop 1/16 up") == 0, "forward: the arrow right (%s)", tc_label);
    kx(J_ORDER, 1); kx(J_ORDER, 0); CHECK(S()->order == 2, "order again: backward");
    idle(3); draw(); CHECK(tc_view.arrow == -1, "backward: the arrow left");
    kx(J_ORDER, 1); CHECK(S()->order == 0, "and again: as played"); kx(J_ORDER, 0); CHECK(S()->order == 0, "let go: as played");
    idle(3); draw(); CHECK(tc_view.arrow == 0, "the arrow down");
    kx(J_DBL, 1); CHECK(S()->dbl == 1 && S()->order == 0, "2x: on"); kx(J_DBL, 0); CHECK(S()->dbl == 1, "2x let go: still on");
    idle(3); draw(); CHECK(tc_view.dbl && strcmp(tc_label, "chop 1/16  2x") == 0, "2x: shown (%s)", tc_label);
    kx(J_DBL, 1); kx(J_DBL, 0); CHECK(S()->dbl == 0, "2x again: off");
    idle(3); draw(); CHECK(!tc_view.dbl && strcmp(tc_label, "chop 1/16") == 0, "2x off: gone (%s)", tc_label);
    kx(J_ORDER, 1); kx(J_ORDER, 0); kx(J_ORDER, 1); kx(J_ORDER, 0); kx(J_DBL, 1); kx(J_DBL, 0); kx(J_L8, 1); kx(J_L8, 0); kx(4, 1); kx(4, 0);
    CHECK(S()->order == 2 && S()->dbl && S()->len == LEN_8 && S()->nchop == 0, "backward, 2x, a length, a chop let go: they stay");
    key(K_SHIFT, 1); key(K_SHIFT, 0); kx(J_ORDER, 1); kx(J_DBL, 1);
    CHECK(S()->mode == 1 && S()->order == 2 && S()->dbl && (S()->tracks & 5) == 5, "fx: high C# and D# are tracks 1 and 3, not Order and 2x; both kept");
    kx(J_ORDER, 0); kx(J_DBL, 0);
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 0 && S()->order == 2 && S()->dbl, "back in the juggler: still backward, 2x");
    key(K_S6, 1); key(K_S6, 0); CHECK(!S()->on && S()->order == 0 && !S()->dbl && dir_sel == 2 && dbl_sel && len_sel == LEN_8, "key 6 off: nothing plays, backward, 2x and 1/8 wait (0.29)");
    key(K_S6, 1); CHECK(S()->on && S()->order == 2 && S()->dbl && S()->len == LEN_8, "key 6 held: backward, 2x, 1/8 again");
    kx(J_ORDER, 1); kx(J_ORDER, 0); kx(J_DBL, 1); kx(J_DBL, 0); CHECK(S()->on && S()->order == 0 && !S()->dbl, "as played, 2x off");
    key(K_S6, 0); CHECK(!S()->on, "key 6 let go");
    key(K_S6, 1); key(K_S6, 0); CHECK(S()->order == 0 && !S()->dbl && S()->len == LEN_8, "on again: as left, 1/8");
    kx(J_L8, 1); kx(J_L8, 0); CHECK(S()->len == LEN_16, "1/8 again: 1/16"); key(K_S6, 1); key(K_S6, 0);
    printf("keys: %s\n", fails > f0 ? "FAILED" : "s6 juggler and its latch, Shift fx, latching, lengths, leaving the page, Tim's walk-through, Latch, Order and 2x latched, kept over key 6 and the page (0.29), the report 4 times");

    /* ---- the effects: a test tone through each, tape stopped (FX need no tape) ---- */
    f0 = fails;
    transport = OP1_TAPE_STOPPED;
    { op1_beat_t *bt = host_beat(); bt->len = 22050 << 14; bt->next = 0; }
    static int16_t echo_mem[120 * 1024]; tc_echo.ptr = echo_mem; tc_echo.size = sizeof echo_mem;
    for (int f = 0; f < FX_N; f++) {
        if (!fx_keyed(f)) continue;
        idle(20);
        key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(f, 1);
        double diff = 0, energy = 0; int ph = 0;
        for (int blk = 0; blk < 1200; blk++) {
            int16_t in_l[64], in_r[64];
            for (int i = 0; i < 64; i++, ph++) {
                in_l[i] = (int16_t)(12000 * sin(ph * 2 * M_PI * 220 / 44100) + 4000 * sin(ph * 2 * M_PI * 3100 / 44100));
                in_r[i] = (int16_t)(12000 * sin(ph * 2 * M_PI * 330 / 44100));
                host_out_l[i] = in_l[i]; host_out_r[i] = in_r[i];
            }
            host_pos_q6 += 64 << 6; tc_block();
            for (int i = 0; i < 64; i++) { diff += fabs((double)host_out_l[i] - in_l[i]) + fabs((double)host_out_r[i] - in_r[i]); energy += fabs((double)host_out_l[i]) + fabs((double)host_out_r[i]); }
            if (blk == 600) { fxk(f, 0); fxk(f, 1); }                 /* again: a restart mid-way is clean too */
        }
        const double rel = diff / (energy + 1);
        if (getenv("TC_VERBOSE")) printf("  %-7s change %.2f  level %.2f of the input\n", FX_NAME[f], rel, energy / (1200.0 * 64 * (12000 * 0.637 * 2 + 4000 * 0.637)));
        CHECK(rel > 0.05, "%s changes the sound (%.3f)", FX_NAME[f], rel);
        CHECK(energy > 1e6 || f == FX_FADE, "%s isn't silent", FX_NAME[f]);
        fxk(f, 0); key(K_S6, 0);
        for (int blk = 0; blk < 40; blk++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i * 100); host_pos_q6 += 64 << 6; tc_block(); }
        int dry = 1; for (int i = 0; i < 64; i++) if (host_out_l[i] != i * 100 || host_out_r[i] != i * 100) dry = 0;
        CHECK(dry, "%s: dry again after s6", FX_NAME[f]);
    }
    /* wobble: a 1 kHz tone's pitch, period by period, swings about 3 % (wow + flutter) with no dropout */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_WOBBLE, 1);
      double lo = 1e9, hi = 0, last_x = -1, quiet_min = 1e9; int16_t prev_s = 0; long n = 0; int ph = 0;
      for (int blk = 0; blk < 1400; blk++) {
          for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(16000 * sin(ph * 2 * M_PI * 1000 / 44100));
          host_pos_q6 += 64 << 6; tc_block();
          int pk = 0;
          for (int i = 0; i < 64; i++, n++) {
              const int16_t v = host_out_l[i];
              if (abs(v) > pk) pk = abs(v);
              if (prev_s < 0 && v >= 0) {                             /* a rising zero crossing, to the sub-sample */
                  const double xc = (double)(n - 1) + (double)-prev_s / (double)(v - prev_s);
                  if (last_x >= 0 && n > 2000) { const double f = 44100 / (xc - last_x); if (f < lo) lo = f; if (f > hi) hi = f; }
                  last_x = xc;
              }
              prev_s = v;
          }
          if (blk > 22 && pk < quiet_min) quiet_min = pk;   /* after its crossfade in (dry against delayed) */
      }
      CHECK(hi > 1020 && hi < 1045 && lo > 955 && lo < 980, "wobble: %.0f .. %.0f Hz", lo, hi);   /* (0.9: held 14 blocks, in by 18) */
      CHECK(quiet_min > 0.75 * 16000, "wobble: no dropout once in (a block's peak %.0f)", quiet_min);
      if (getenv("TC_VERBOSE")) printf("  wobble: 1 kHz swings %.0f .. %.0f Hz, lowest block peak %.0f of 16000\n", lo, hi, quiet_min);
      fxk(FX_WOBBLE, 0); key(K_S6, 0); idle(20); }
    /* grit: held 6 samples, every value one of its companded levels (or 0); 32-bit maths, every input */
    { int bad = 0, runs = 0, last = 99999, len = 0; fx_reset(); hold_n = 0;
      for (int i = 0; i < 44100; i++) {
          int32_t l = (int32_t)(20000 * sin(i * 2 * M_PI * 440 / 44100)), r = l; fx_sample(FX_GRIT, &l, &r, 0, GRIT_H[KN_D[FX_GRIT]]);
          int ok = l == 0; for (int k = 0; k < 16; k++) if (l == (GRIT_LV[k] * GRIT_OUT) >> 15 || l == (-GRIT_LV[k] * GRIT_OUT) >> 15) ok = 1;
          if (!ok) bad++;
          if (l == last) len++; else { if (len % 6 && i > 12) runs++; len = 1; last = l; }
      }
      for (int32_t v = -32768; v <= 32767; v += 7) { int32_t l = v, r = v; fx_sample(FX_GRIT, &l, &r, 0, GRIT_H[KN_D[FX_GRIT]]); if (l < -32768 || l > 32767) bad++; }
      CHECK(bad == 0 && runs == 0, "grit: %d values off its levels, %d holds not a multiple of 6", bad, runs); }
    /* filter: 4 poles; low pass at 500 Hz keeps 80 Hz and takes 4 kHz, high pass the other way round; flat is dry */
    { double db[3][2];
      for (int mode = 1; mode <= 2; mode++) for (int pass = 0; pass < 2; pass++) {
          fx_reset(); const double fr = pass ? 4000 : 80; double ein = 0, eout = 0;
          for (int i = 0; i < 44100; i++) {
              int32_t v = (int32_t)(20000 * sin(i * 2 * M_PI * fr / 44100)), l = v, r = v;
              fx_sample(FX_FILTER, &l, &r, svf_f(500), mode);
              if (i > 4410) { ein += (double)v * v; eout += (double)l * l; }
          }
          db[mode][pass] = 10 * log10(eout / ein + 1e-12);
      }
      int flat = 1; for (int32_t v = -32768; v < 32768; v += 101) { int32_t l = v, r = -v; fx_sample(FX_FILTER, &l, &r, 0, 0); if (l != v || r != -v) flat = 0; }
      CHECK(fabs(db[1][0]) < 1 && db[1][1] < -50 && db[2][0] < -50 && fabs(db[2][1]) < 1 && flat,
            "filter: low pass 80 Hz %.1f, 4 kHz %.1f dB; high pass %.1f, %.1f dB; flat %d", db[1][0], db[1][1], db[2][0], db[2][1], flat);
      if (getenv("TC_VERBOSE")) printf("  filter at 500 Hz: low pass 80 Hz %.1f, 4 kHz %.1f dB; high pass %.1f, %.1f dB\n", db[1][0], db[1][1], db[2][0], db[2][1]); }
    /* 0.28 (Tim: "increase the resonance on the DJ filter a little so it's more pronounced"; A of three sweeps): a peak of
     * about 4 dB at the cutoff, low and high pass (1 kHz); 0.27's was flat (Butterworth: -0.3 and +1.2) */
    { double pk[3] = { 0, -99, -99 };
      for (int mode = 1; mode <= 2; mode++) for (int s = -6; s <= 6; s++) {
          fx_reset(); const double fr = 1000 * pow(2, s / 12.0); double ein = 0, eout = 0;
          for (int i = 0; i < 22050; i++) {
              int32_t v = (int32_t)(8000 * sin(i * 2 * M_PI * fr / 44100)), l = v, r = v;
              fx_sample(FX_FILTER, &l, &r, svf_f(fl_hz(KN_D[FX_FILTER])), mode);
              if (i > 4410) { ein += (double)v * v; eout += (double)l * l; }
          }
          const double d = 10 * log10(eout / ein + 1e-12); if (d > pk[mode]) pk[mode] = d;
      }
      CHECK(pk[1] > 3.3 && pk[1] < 4.5 && pk[2] > 3.5 && pk[2] < 5.5, "filter: its peak at 1 kHz, low pass %+.1f dB, high pass %+.1f dB", pk[1], pk[2]); }
    /* pitch: -12 halves a 1 kHz tone, +12 doubles it */
    { double r[2];
      for (int pass = 0; pass < 2; pass++) {
          fx_reset(); static double y[44100]; const int k = pass ? 23 : 0;
          for (int i = 0; i < 2 * 44100; i++) {
              int32_t l = (int32_t)(16000 * sin(i * 2 * M_PI * 1000 / 44100)), rr = l; fx_sample(FX_PITCH, &l, &rr, 0, PITCH_INC[k]);
              if (i >= 44100) y[i - 44100] = l;
          }
          double e[3] = { 0 }; const double fz[3] = { 500, 1000, 2000 };
          for (int j = 0; j < 3; j++) { const double w = 2 * M_PI * fz[j] / 44100, c = 2 * cos(w); double a = 0, bb = 0;
              for (int i = 0; i < 44100; i++) { const double t = y[i] + c * a - bb; bb = a; a = t; } e[j] = a * a + bb * bb - c * a * bb; }
          r[pass] = 10 * log10((pass ? e[2] : e[0]) / (e[1] + 1));
      }
      CHECK(r[0] > 20 && r[1] > 20, "pitch: -12 puts 500 Hz %.0f dB over 1 kHz, +12 2 kHz %.0f dB over", r[0], r[1]); }
    /* bounce, 1 bar: the hit comes back a beat on, each gap 3/4 of the last and quieter, rings on after the key, done in a bar */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_BOUNCE, 1);
      long n = 0, at[32]; int amp[32], nb = 0;
      for (int blk = 0; blk < 6 * 22050 / 64; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (blk == 1 && i == 36) ? 20000 : 0;   /* sample 100 */
          if (blk == 4) fxk(FX_BOUNCE, 0);
          host_pos_q6 += 64 << 6; tc_block();
          for (int i = 0; i < 64; i++, n++) if (abs(host_out_l[i]) > 300 && n > 200 && nb < 32) { at[nb] = n; amp[nb] = abs(host_out_l[i]); nb++; }
      }
      int ok = nb >= 8 && at[0] == 22150 && at[1] == 22150 + 16538, falling = 1, end = nb ? (int)at[nb - 1] : 0;
      for (int k = 1; k < nb; k++) if (amp[k] >= amp[k - 1] || at[k] - at[k - 1] >= (k > 1 ? at[k - 1] - at[k - 2] : 99999)) falling = 0;
      CHECK(ok && falling && end < 4 * 22050 + 200 && !bo_live, "bounce: %d bounces, first at %ld, %ld, last %d, falling %d", nb, nb ? at[0] : -1L, nb > 1 ? at[1] : -1L, end, falling);
      if (getenv("TC_VERBOSE")) { printf("  bounce:"); for (int k = 0; k < nb; k++) printf(" %ld(%d)", at[k], amp[k]); printf("\n"); }
      fxk(FX_BOUNCE, 1); idle(2); fxk(FX_BOUNCE, 0);                  /* again, then s6 up mid-way: it fades out */
      for (int blk = 0; blk < 400; blk++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 8000; host_pos_q6 += 64 << 6; tc_block(); }
      key(K_S6, 0); idle(20); CHECK(!bo_live, "bounce: s6 up ends it"); }
    /* 0.12: held on, it bounces back (the drop backwards: each rising bounce mirrors a falling one about 2 bars), the hit
     * again at 2 bars, then it drops again; let go in that drop, it rests */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_BOUNCE, 1);
      long n = 0, at[64]; int amp[64], nb = 0; const long P2 = 2 * 4 * 22050;
      for (int blk = 0; blk < 4 * 4 * 22050 / 64; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (blk == 1 && i == 36) ? 20000 : 0;
          if (n >= P2 + 4 * 22050 / 2 && n < P2 + 4 * 22050 / 2 + 64) fxk(FX_BOUNCE, 0);   /* let go half a bar into the second drop */
          host_pos_q6 += 64 << 6; tc_block();
          for (int i = 0; i < 64; i++, n++) if (abs(host_out_l[i]) > 300 && n > 200 && nb < 64) { at[nb] = n; amp[nb] = abs(host_out_l[i]); nb++; }
      }
      int mirror = nb >= 27, rising = 1, again = 0, rest = 1;
      for (int k = 0; mirror && k < 13; k++) if (at[13 + k] + at[12 - k] != P2 + 200 || amp[13 + k] != amp[12 - k]) mirror = 0;
      for (int k = 14; k < 26 && k < nb; k++) if (amp[k] <= amp[k - 1] || (k > 14 && at[k] - at[k - 1] <= at[k - 1] - at[k - 2])) rising = 0;   /* 13 to 14: the rest at the bottom */
      if (nb > 27) again = at[26] == P2 + 100 && amp[26] >= 19990 && at[27] == P2 + 22150 && amp[27] == amp[0];
      for (int k = 27; k < nb; k++) if (at[k] > P2 + 4 * 22050 + 200) rest = 0;
      CHECK(mirror && rising && again && rest && nb == 27 + 13 && !bo_live, "bounce back: %d bounces, mirror %d rising %d again %d rest %d", nb, mirror, rising, again, rest);
      key(K_S6, 0); idle(20); }
    /* 0.13 (Tim: "it should just rise if you let go while rising"): let go half way up, it rises to the hit and stops */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_BOUNCE, 1);
      long n = 0, at[64]; int amp[64], nb = 0; const long P2 = 2 * 4 * 22050;
      for (int blk = 0; blk < 4 * 4 * 22050 / 64; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (blk == 1 && i == 36) ? 20000 : 0;
          if (n >= P2 * 3 / 4 && n < P2 * 3 / 4 + 64) fxk(FX_BOUNCE, 0);   /* let go half way up */
          host_pos_q6 += 64 << 6; tc_block();
          for (int i = 0; i < 64; i++, n++) if (abs(host_out_l[i]) > 300 && n > 200 && nb < 64) { at[nb] = n; amp[nb] = abs(host_out_l[i]); nb++; }
      }
      int mirror = nb >= 27;
      for (int k = 0; mirror && k < 13; k++) if (at[13 + k] + at[12 - k] != P2 + 200 || amp[13 + k] != amp[12 - k]) mirror = 0;
      const int top = nb == 27 && at[26] == P2 + 100 && amp[26] >= 19990;
      CHECK(mirror && top && !bo_live, "bounce let go rising: %d bounces (want 27), mirror %d, the hit at the top %d, last at %ld", nb, mirror, top, nb ? at[nb - 1] : -1L);
      key(K_S6, 0); idle(20); }
    /* 0.12: fade held on: out over its bar, out a bar, back up over a bar (the same curve backwards), up a bar, again */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_FADE, 1);
      const long D = 4 * 22050; long n = 0; double at[5] = { 0 }; const long when[5] = { D / 2, 3 * D / 2, 5 * D / 2, 7 * D / 2, 9 * D / 2 };
      for (int blk = 0; blk < 5 * D / 64; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 8000;
          host_pos_q6 += 64 << 6; tc_block();
          for (int k = 0; k < 5; k++) if (n <= when[k] && when[k] < n + 64) at[k] = host_out_l[when[k] - n];
          n += 64;
      }
      const double want[5] = { 2000, 0, 2000, 8000, 2000 }; int ok = 1;
      for (int k = 0; k < 5; k++) if (fabs(at[k] - want[k]) > 8000 * 0.02) ok = 0;
      CHECK(ok, "fade held: %.0f %.0f %.0f %.0f %.0f (want 2000 0 2000 8000 2000)", at[0], at[1], at[2], at[3], at[4]);
      fxk(FX_FADE, 0); key(K_S6, 0); idle(20); }
    /* close and thin: there over a bar, back over the next, again and again */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_CLOSE, 1);       /* a 5 kHz tone: gone at a bar, back at two */
      const int B = 4 * 22050 / 64; double e[4] = { 0 }; int ph = 0;
      for (int blk = 0; blk < 3 * B + 10; blk++) {
          for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(16000 * sin(ph * 2 * M_PI * 5000 / 44100));
          host_pos_q6 += 64 << 6; tc_block();
          const int at = blk == 20 ? 0 : blk == B ? 1 : blk == 2 * B ? 2 : blk == 3 * B ? 3 : -1;
          if (at >= 0) for (int i = 0; i < 64; i++) e[at] += (double)host_out_l[i] * host_out_l[i];
      }
      const double d1 = 10 * log10(e[1] / e[0] + 1e-12), d2 = 10 * log10(e[2] / e[0] + 1e-12), d3 = 10 * log10(e[3] / e[0] + 1e-12);
      CHECK(d1 < -30 && fabs(d2) < 3 && d3 < -30, "close: 5 kHz at 1, 2, 3 bars %.0f %.1f %.0f dB", d1, d2, d3);
      if (getenv("TC_VERBOSE")) printf("  close: a 5 kHz tone at 1, 2, 3 bars %.0f, %.1f, %.0f dB\n", d1, d2, d3);
      fxk(FX_CLOSE, 0); key(K_S6, 0); idle(20); }
    /* ring: the base a beat / 2^k in 700..1400 Hz, loud lifts it half an octave; the envelope falls back over ~120 ms */
    { const double f0 = ring_step(22050, 0, 36) * 44100.0 / 4294967296.0, f1 = ring_step(22050, 32767, 36) * 44100.0 / 4294967296.0;
      const double fm = ring_step(22050, 2048, 36) * 44100.0 / 4294967296.0;
      CHECK(f0 > 1000 && f0 < 1050 && f1 / f0 > 1.38 && f1 / f0 < 1.45 && fm / f0 > 1.12 && fm / f0 < 1.2,
            "ring: base %.0f Hz, -24 dBFS %.0f, full %.0f", f0, fm, f1);
      int lo_ok = 1; for (int32_t L = 512; L < 200000; L += 997) { const double f = ring_step(L, 0, 36) * 44100.0 / 4294967296.0; if (f < 690 || f > 1420) lo_ok = 0; }
      CHECK(lo_ok, "ring: the base stays in 700..1400 Hz at every tempo");
      if (getenv("TC_VERBOSE")) printf("  ring: %.0f Hz quiet, %.0f at -24 dBFS, %.0f at full level\n", f0, fm, f1);
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_RING, 1);
      for (int blk = 0; blk < 20; blk++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i & 1 ? 30000 : -30000); host_pos_q6 += 64 << 6; tc_block(); }
      const int32_t e0 = ring_env; int fall = 0;
      for (int blk = 0; blk < 200 && ring_env > e0 * 0.368; blk++, fall++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 0; host_pos_q6 += 64 << 6; tc_block(); }
      CHECK(e0 == 30000 && fall > 70 && fall < 100, "ring: the envelope caught %d, fell to 1/e in %d blocks", (int)e0, fall);
      fxk(FX_RING, 0); key(K_S6, 0); idle(20); }
    /* ghost: rings on after the key (s6 held), dies away (about 4 s to -60 dB); 0.23: its memory its own, not the pool's */
    { CHECK(lp_mem() && bo_mem() && (uint8_t *)lp_mem() >= (uint8_t *)tc_echo.ptr + 4 * echo_cap() && (uint8_t *)lp_mem() + 4 * LP_ROWS <= (uint8_t *)bo_mem()
            && (uint8_t *)bo_mem() + 4 * BX_N <= (uint8_t *)tc_echo.ptr + tc_echo.size && sizeof gh_buf == GH_BYTES && GH_BYTES >= GH_LEN * 2
            && !((uintptr_t)gh_buf & 31) && !((uintptr_t)gh.ws & 31) && GH_APO[1] == GH_AP[0] && GH_APO[2] == GH_APO[1] + GH_AP[1]
            && GH_LNO[0] == GH_APO[2] + GH_AP[2] && GH_LNO[1] == GH_LNO[0] + GH_N[0] + GH_MOD && GH_LNO[2] == GH_LNO[1] + GH_N[1] + GH_MOD
            && GH_LNO[3] == GH_LNO[2] + GH_N[2] + GH_MOD && GH_LNO[3] + GH_N[3] + GH_MOD == GH_LEN,
            "throw, then Record's loop (0.24, 6/8's before), then bounce at the pool's end; ghost's own %u bytes, its rows on cache lines", (unsigned)sizeof gh_buf);
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GHOST, 1);
      double e[3] = { 0 }; int ph = 0;
      for (int blk = 0; blk < 1400; blk++) {
          for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = blk < 140 ? (int16_t)(12000 * sin(ph * 2 * M_PI * 700 / 44100)) : 0;
          if (blk == 140) fxk(FX_GHOST, 0);
          host_pos_q6 += 64 << 6; tc_block();
          const int at = blk >= 480 && blk < 520 ? 0 : blk >= 820 && blk < 860 ? 1 : blk >= 1160 && blk < 1200 ? 2 : -1;
          if (at >= 0) for (int i = 0; i < 64; i++) e[at] += (double)host_out_l[i] * host_out_l[i] + (double)host_out_r[i] * host_out_r[i];
      }
      const double r0 = 10 * log10(e[0] / (80 * 64) / (32768.0 * 32768)), r1 = 10 * log10(e[1] / (80 * 64) / (32768.0 * 32768) + 1e-12),
                   r2 = 10 * log10(e[2] / (80 * 64) / (32768.0 * 32768) + 1e-12);
      CHECK(r0 > -40 && r1 < r0 - 5 && r2 < r1 - 5 && (r0 - r2) > 12 && (r0 - r2) < 25, "ghost: tail %.0f, %.0f, %.0f dBFS at 0.5, 1, 1.5 s after", r0, r1, r2);
      if (getenv("TC_VERBOSE")) printf("  ghost: its tail %.0f, %.0f, %.0f dBFS, 0.5, 1, 1.5 s after the key\n", r0, r1, r2);
      key(K_S6, 0); idle(20); CHECK(gh_live == 0, "ghost: s6 up ends the tail"); }
    /* 0.21: ghost's wipe, spread (barcpu: 211k in its one block): at most GH_WIPE words a block, all clear in 16 blocks;
     * ghost held meanwhile waits for it, then rings */
    { uint32_t *w = (uint32_t *)gh_buf; for (int i = 0; i < (int)GH_WORDS; i++) w[i] = 0x01000100u;   /* a ring left in it */
      gh_clear(); key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GHOST, 1);
      uint32_t left = GH_WORDS, most = 0; int blocks = 0, waited = 1, ph = 0;
      while (gh_wipe && blocks < 40) {
          for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(12000 * sin(ph * 2 * M_PI * 700 / 44100));
          host_pos_q6 += 64 << 6; tc_block(); blocks++;
          uint32_t nz = 0; for (int i = 0; i < (int)GH_WORDS; i++) nz += w[i] != 0;
          if (left - nz > most) most = left - nz;
          left = nz; waited &= gh_live == 0;
      }
      CHECK(blocks == 16 && left == 0 && most <= GH_WIPE && waited, "ghost's wipe: %d blocks, at most %u words a block (of %d), %u left, ghost waited %d",
            blocks, most, GH_WORDS, left, waited);
      for (int b = 0; b < 4; b++) { for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(12000 * sin(ph * 2 * M_PI * 700 / 44100));
                                    host_pos_q6 += 64 << 6; tc_block(); }
      CHECK(gh_live > 0, "ghost after its wipe: rings again"); fxk(FX_GHOST, 0); key(K_S6, 0); idle(40); }
    /* phase in 32 bits against 0.2's 64-bit allpasses, a test tone over a sweep of the coefficient */
    { int worst = 0; int64_t o[4][2] = { { 0 } }; fx_reset();
      for (int i = 0; i < 44100; i++) {
          const int32_t aux = 6553 + (int32_t)((int64_t)i * 22938 / 44100);
          const int32_t in = (int32_t)(20000 * sin(i * 2 * M_PI * 440 / 44100) + 9000 * sin(i * 2 * M_PI * 3000 / 44100));
          int64_t v = in;
          for (int k = 0; k < 4; k++) {
              const int64_t y = (-(int64_t)aux * v + o[k][0] * 32768 + (int64_t)aux * o[k][1]) >> 15;
              o[k][0] = v; o[k][1] = y > 65535 ? 65535 : y < -65535 ? -65535 : y; v = o[k][1];
          }
          int32_t l = in, r = in; fx_sample(FX_PHASE, &l, &r, 0, aux);
          const int32_t want = (int32_t)((in + v) >> 1);
          if (abs(l - want) > worst) worst = abs(l - want);
      }
      CHECK(worst <= 12, "phase: off 0.2's by %d (of 32768)", worst);
      if (getenv("TC_VERBOSE")) printf("  phase: at most %d off 0.2's\n", worst); }
    /* too slow: only that effect stops, at once; the others still work; letting go of s6 clears it */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GRIT, 1);
      host_cycles = 200000;
      for (int blk = 0; blk < 30; blk++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i * 300); host_pos_q6 += 64 << 6; tc_block(); }
      host_cycles = 0; draw();
      CHECK(strcmp(tc_label, "fx grit  too slow") == 0, "label %s", tc_label);
      int dry = 1; for (int i = 0; i < 64; i++) if (host_out_l[i] != i * 300) dry = 0;
      CHECK(dry && sl[0].f < 0 && sl[1].f < 0, "too slow: dry at once");
      fxk(FX_GRIT, 0); fxk(FX_RING, 1); idle(10); draw();
      CHECK(fx_running(FX_RING) && strcmp(tc_label, "fx ring  1.0 khz") == 0, "another effect still runs (%s)", tc_label);
      fxk(FX_RING, 0); fxk(FX_GRIT, 1); idle(10); draw();
      CHECK(sl[0].f < 0 && sl[1].f < 0 && strcmp(tc_label, "fx grit  too slow") == 0, "grit stays off this hold (%s)", tc_label);
      fxk(FX_GRIT, 0); key(K_S6, 0); idle(5);
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GRIT, 1); idle(10); draw();
      CHECK(fx_running(FX_GRIT) && strcmp(tc_label, "fx grit  7.4 khz") == 0, "s6 again: grit runs (%s)", tc_label);
      fxk(FX_GRIT, 0); key(K_S6, 0); idle(10); }
    /* 0.11: short of CPU, an earlier effect's tail fades first (ghost here), then the count starts again; only then is
     * the held effect too slow */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GHOST, 1);
      for (int blk = 0; blk < 40; blk++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)((i & 7) * 3000 - 10000); host_pos_q6 += 64 << 6; tc_block(); }
      fxk(FX_GHOST, 0); fxk(FX_CRUNCH, 1);
      host_cycles = 200000;
      int b_cut = -1, b_gone = -1, b_slow = -1;
      for (int blk = 0; blk < 80; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)((i & 7) * 3000 - 10000);
          host_pos_q6 += 64 << 6; tc_block();
          if (b_cut < 0 && (tail_cut & 4)) b_cut = blk;
          if (b_gone < 0 && gh_live <= 0) b_gone = blk;
          if (b_slow < 0 && (fx_slow >> FX_CRUNCH & 1)) b_slow = blk;
      }
      host_cycles = 0; draw();
      CHECK(b_cut >= 15 && b_cut < 25 && b_gone > b_cut && b_gone <= b_cut + 17 && b_slow >= b_gone + 15,
            "tails first: ghost cut at %d, gone at %d, crunch too slow at %d", b_cut, b_gone, b_slow);
      CHECK(strcmp(tc_label, "fx crunch  too slow") == 0, "label %s", tc_label);
      if (getenv("TC_VERBOSE")) printf("  cpu: ghost's tail cut at block %d, gone at %d, crunch too slow at %d\n", b_cut, b_gone, b_slow);
      fxk(FX_CRUNCH, 0); key(K_S6, 0); idle(20); }
    /* per track: the level effects move the track volumes, leave the master alone, and give them back exactly */
    host_vol[0] = 20000; host_vol[1] = 31000; host_vol[2] = 123; host_vol[3] = 32767;
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); kx(20, 1); kx(22, 1); fxk(FX_GATE, 1);   /* tracks 1, 3 */
    int moved = 0, master_dry = 1;
    for (int blk = 0; blk < 300; blk++) {
        for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 1000;
        host_pos_q6 += 64 << 6; tc_block();
        if (host_vol[0] != 20000 || host_vol[2] != 123) moved = 1;
        for (int i = 0; i < 64; i++) if (host_out_l[i] != 1000) master_dry = 0;
        CHECK(host_vol[1] == 31000 && host_vol[3] == 32767, "other tracks untouched");
        if (blk == 150) host_vol[0] = 9999;                          /* the knob turned meanwhile */
    }
    CHECK(moved && master_dry, "gate on tracks 1 3: volumes move (%d), master dry (%d)", moved, master_dry);
    kx(20, 0); kx(22, 0); fxk(FX_GATE, 0); key(K_S6, 0); idle(10);
    CHECK(host_vol[2] == 123, "track 3 given back: %d", host_vol[2]);
    CHECK(host_vol[0] != 20000, "track 1: the knob's turn is kept, not overwritten (%d)", host_vol[0]);
    /* 0.24 (Tim): gate's manual, a mute while held (the slot's fade its edge): the whole mix, or the tracks held */
    { const int16_t keep[4] = { host_vol[0], host_vol[1], host_vol[2], host_vol[3] };
      for (int t = 0; t < 4; t++) host_vol[t] = 20000;
      kv[FX_GATE] = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GATE, 1);
      int mute_n = 0, first = 0, dry = 1, vols = 1;
      for (int blk = 0; blk < 60; blk++) {
          if (blk == 40) fxk(FX_GATE, 0);
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 1000;
          host_pos_q6 += 64 << 6; tc_block();
          int z = 1, d = 1; for (int i = 0; i < 64; i++) { if (host_out_l[i] || host_out_r[i]) z = 0; if (host_out_l[i] != 1000) d = 0; }
          if (blk >= 1 && blk <= 3) first += host_out_l[0] > 0 && host_out_l[0] < 1000 && host_out_l[0] == 1000 - 250 * blk;   /* faded over */
                                                       /* 4 blocks, the slot's fade (every effect's since 0.23), not cut */
          if (blk >= 5 && blk < 40) mute_n += z;
          if (blk >= 46) dry &= d;
          for (int t = 0; t < 4; t++) if (host_vol[t] != 20000) vols = 0;
      }
      CHECK(first == 3 && mute_n == 35 && dry && vols, "gate manual: faded out over 4 blocks (%d of 3), silent while held (%d of 35), dry after (%d), the tracks left alone (%d)", first, mute_n, dry, vols);
      kx(20, 1); kx(22, 1); fxk(FX_GATE, 1); int master = 1;
      for (int blk = 0; blk < 40; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 1000;
          host_pos_q6 += 64 << 6; tc_block();
          for (int i = 0; i < 64; i++) if (host_out_l[i] != 1000) master = 0;
      }
      CHECK(master && host_vol[0] == 0 && host_vol[2] == 0 && host_vol[1] == 20000 && host_vol[3] == 20000,
            "gate manual on tracks 1 3: muted (%d %d), 2 and 4 untouched, master dry %d", host_vol[0], host_vol[2], master);
      fxk(FX_GATE, 0); kx(20, 0); kx(22, 0); idle(10);
      CHECK(host_vol[0] == 20000 && host_vol[2] == 20000 && !vol_ours, "gate manual let go: the tracks back (%d %d)", host_vol[0], host_vol[2]);
      key(K_S6, 0); idle(10); kv[FX_GATE] = KN_D[FX_GATE];
      for (int t = 0; t < 4; t++) host_vol[t] = keep[t]; }
    /* a non-level effect with track keys: on the master, said so */
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); kx(21, 1); fxk(FX_RING, 1); draw();
    CHECK(strcmp(tc_label, "fx ring  1.0 khz") == 0 && tc_view.trk == 0, "label %s, the bar (a master effect) %d", tc_label, tc_view.trk);
    kx(21, 0); fxk(FX_RING, 0); key(K_S6, 0); idle(10);
    /* 0.14, sway per track (Tim: "run independently"): tracks 1 and 2, held before Sway, start together; track 3 pressed 86
     * blocks (a quarter beat) on runs that far behind; lifted, it glides back; pressed again, it starts over. The master
     * stays dry, track 4 isn't touched, a pan turned meanwhile is swung from, and letting go gives every pan back */
    { host_pan[0] = 0; host_pan[1] = 0; host_pan[2] = 0; host_pan[3] = -3000;
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); kx(20, 1); kx(21, 1); fxk(FX_SWAY, 1);
      static int16_t p1[1100]; int sync = 1, lag = 1, back = 1, again = 1, dry = 1, t4 = 1, lo = 0, hi = 0, from = 1; char lab[64] = "";
      for (int blk = 0; blk < 1000; blk++) {
          if (blk == 86 || blk == 700) kx(22, 1);
          if (blk == 600) kx(22, 0);
          if (blk == 900) host_pan[1] = 1234;                          /* the mixer's pan turned meanwhile */
          for (int i = 0; i < 64; i++) { host_out_l[i] = 1000; host_out_r[i] = -500; }
          host_pos_q6 += 64 << 6; tc_block();
          if (blk == 100) { draw(); snprintf(lab, sizeof lab, "%s", tc_label); }
          p1[blk] = host_pan[0];
          for (int i = 0; i < 64; i++) if (host_out_l[i] != 1000 || host_out_r[i] != -500) dry = 0;
          if (host_pan[3] != -3000) t4 = 0;
          if (blk < 900 && host_pan[1] != host_pan[0]) sync = 0;
          if (blk > 900 && host_pan[1] != (host_pan[0] + 1234 > 0x4000 ? 0x4000 : host_pan[0] + 1234)) from = 0;
          if (blk >= 90 && blk < 600 && host_pan[2] != p1[blk - 86]) lag = 0;
          if (blk >= 604 && blk < 700 && host_pan[2] != 0) back = 0;
          if (blk >= 704 && host_pan[2] != p1[blk - 700]) again = 0;
          if (host_pan[0] < lo) lo = host_pan[0]; if (host_pan[0] > hi) hi = host_pan[0];
      }
      CHECK(sync && lag && back && again && from && dry && t4 && hi > 0x4000 - 40 && lo < -0x4000 + 40,
            "sway per track: sync %d, a quarter behind %d, glides back %d, starts over %d, from a turned pan %d, master dry %d, track 4 %d, %d..%d",
            sync, lag, back, again, from, dry, t4, lo, hi);
      CHECK(strcmp(lab, "fx sway  1/4  trk 1 2 3") == 0 && tc_view.trk == 1, "label %s", lab);
      kx(20, 0); kx(21, 0); kx(22, 0); fxk(FX_SWAY, 0); idle(10);
      CHECK(host_pan[0] == 0 && host_pan[1] == 1234 && host_pan[2] == 0 && host_pan[3] == -3000 && !pan_ours,
            "sway per track: pans given back %d %d %d %d", host_pan[0], host_pan[1], host_pan[2], host_pan[3]);
      key(K_S6, 0); idle(10); }
    /* 0.14, fade per track (Tim: "I'd do the same with fade"), at 1/2 bar: tracks 1 and 2 fade together, track 3 pressed 300
     * blocks on fades 300 behind; lifted, it glides back; pressed again, it starts over; the master stays dry */
    { host_vol[0] = host_vol[1] = host_vol[2] = 20000; host_vol[3] = 9000; kv[FX_FADE] = 4;   /* 0.26: 1/2 bar is step 4 */
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); kx(20, 1); kx(21, 1); fxk(FX_FADE, 1);
      static int16_t v1[2000]; int sync = 1, lag = 1, back = 1, again = 1, dry = 1, t4 = 1, lo = 32767, hi = 0;
      for (int blk = 0; blk < 2000; blk++) {
          if (blk == 300 || blk == 1300) kx(22, 1);
          if (blk == 1000) kx(22, 0);
          for (int i = 0; i < 64; i++) { host_out_l[i] = 1000; host_out_r[i] = -500; }
          host_pos_q6 += 64 << 6; tc_block();
          v1[blk] = host_vol[0];
          for (int i = 0; i < 64; i++) if (host_out_l[i] != 1000 || host_out_r[i] != -500) dry = 0;
          if (host_vol[3] != 9000) t4 = 0;
          if (host_vol[1] != host_vol[0]) sync = 0;
          if (blk >= 304 && blk < 1000 && host_vol[2] != v1[blk - 300]) lag = 0;
          if (blk >= 1004 && blk < 1300 && host_vol[2] != 20000) back = 0;
          if (blk >= 1304 && host_vol[2] != v1[blk - 1300]) again = 0;
          if (host_vol[0] < lo) lo = host_vol[0]; if (host_vol[0] > hi) hi = host_vol[0];
      }
      CHECK(sync && lag && back && again && dry && t4 && lo == 0 && hi >= 19999,
            "fade per track: sync %d, behind %d, glides back %d, starts over %d, master dry %d, track 4 %d, %d..%d", sync, lag, back, again, dry, t4, lo, hi);
      kx(20, 0); kx(21, 0); kx(22, 0); fxk(FX_FADE, 0); idle(10); kv[FX_FADE] = KN_D[FX_FADE];
      CHECK(host_vol[0] == 20000 && host_vol[1] == 20000 && host_vol[2] == 20000 && host_vol[3] == 9000 && !vol_ours,
            "fade per track: volumes given back %d %d %d %d", host_vol[0], host_vol[1], host_vol[2], host_vol[3]);
      key(K_S6, 0); idle(10); }
    /* 96 KB: throw, but no room for Record's loop and bounce; then no buffer at all: nothing breaks, the label says so,
     * and ghost (its own memory, 0.23) still rings */
    tc_echo.size = 96 * 1024; gh_init = 0;
    { const int f = FX_BOUNCE;
        key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(f, 1); draw();
        char want[32]; snprintf(want, sizeof want, "fx %s  no memory", FX_NAME[f]);
        CHECK(strcmp(tc_label, want) == 0 && !lp_mem() && !bo_mem(), "label %s", tc_label);
        for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 5000;
        idle(50); CHECK(host_out_l[0] == 5000, "%s without memory: dry", FX_NAME[f]); fxk(f, 0);
        fxk(FX_REC, 1); idle(4); draw();                            /* 0.24: Record without memory: no loop, the fist as it was */
        CHECK(strcmp(tc_label, "fx  no memory") == 0 && !tc_view.inv && !tc_view.bars && !lp_keys, "record, no memory: %s", tc_label);
        fxk(FX_REC, 0); key(K_S6, 0); idle(10);
    }
    tc_echo.ptr = 0; tc_echo.size = 0;
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GHOST, 1); draw();
    CHECK(!strncmp(tc_label, "fx ghost  ", 10) && !strstr(tc_label, "no memory"), "no pool: ghost has its own memory (0.23), label %s", tc_label);
    idle(50); CHECK(gh_live > 0, "no pool: ghost rings"); fxk(FX_GHOST, 0); key(K_S6, 0); idle(10);
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_THROW, 1); draw();
    CHECK(strcmp(tc_label, "fx echo  no memory") == 0, "label %s", tc_label);
    for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 5000;
    idle(50); fxk(FX_THROW, 0); key(K_S6, 0); idle(10);
    printf("effects: %s\n", fails > f0 ? "FAILED" : "all 19 effects change the sound (pump has none), dry after s6, grit, filter, pitch, bounce, close and back, ring follows, ghost rings on, tracks given back, sway and fade per track, too slow clears, no memory (ghost has its own)");

    /* ---- the orange knob (FX mode): each effect's own setting ---- */
    f0 = fails; transport = OP1_TAPE_STOPPED;
    { op1_beat_t *bt = host_beat(); bt->len = 22050 << 14; bt->next = 0; }
    static int16_t echo2[216 * 1024]; tc_echo.ptr = echo2; tc_echo.size = sizeof echo2; gh_init = 0;   /* a new pool: ghost finds its slice again */
    for (int f = 0; f < FX_N; f++) { CHECK(kv[f] == KN_D[f] && KN_D[f] < KN_N[f], "%s: starts at its default", FX_NAME[f]); }
    CHECK(knob(3, 1024) == 0, "s6 off: orange is the tape's");
    key(K_S6, 1); CHECK(knob(3, 1024) == 0 && key(K_ORANGE_PUSH, 1) == 0 && key(K_ORANGE_PUSH, 0) == 0, "juggler mode: orange is the tape's");
    key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(knob(0, 1024) == 0 && knob(1, 1024) == 0 && knob(2, 1024) == 0, "fx mode: blue, green, white are the tape's");
    fxk(FX_RING, 1);
    CHECK(knob(3, 1024) == 1 && kv[FX_RING] == 37, "a detent: a step (%d)", kv[FX_RING]);
    knob(3, 500); CHECK(kv[FX_RING] == 37, "half a detent: not yet"); knob(3, 600); CHECK(kv[FX_RING] == 38, "and the rest: a step");
    knob(3, -10 * 1024); CHECK(kv[FX_RING] == 28, "10 back: %d", kv[FX_RING]);
    for (int i = 0; i < 5; i++) knob(3, 30 * 1024);
    CHECK(kv[FX_RING] == 72, "the top: it stops there (%d)", kv[FX_RING]);
    knob(3, -24 * 1024); idle(2); draw(); CHECK(strcmp(tc_label, "fx ring  2.1 khz") == 0, "an octave up: label %s", tc_label);
    CHECK(key(K_ORANGE_PUSH, 1) == 1 && kv[FX_RING] == 36 && key(K_ORANGE_PUSH, 0) == 1, "push orange: back to the default");
    draw(); CHECK(strcmp(tc_label, "fx ring  1.0 khz") == 0, "just pushed: the value shows (%s)", tc_label);
    idle(1039); draw(); CHECK(strcmp(tc_label, "fx ring  1.0 khz") == 0, "at the default, a while on: the value still shows (0.18) (%s)", tc_label);
    { int pushed = key(K_ORANGE_PUSH, 1); pushed &= knob(3, 1024); pushed &= key(K_ORANGE_PUSH, 0);
      CHECK(pushed && kv[FX_RING] == 37 && kv[FX_REC] == KN_D[FX_REC], "ring held, pushed and turned: ring's, from its default (%d, %d)", kv[FX_RING], kv[FX_REC]);
      knob(3, -1024); }
    fxk(FX_RING, 0); CHECK(knob(3, 3 * 1024) == 1, "nothing held, a turn: taken"); draw();   /* 0.27 (Tim): the loop's length only pushed and turned */
    CHECK(kv[FX_RING] == 36 && kv[FX_REC] == KN_D[FX_REC] && strcmp(tc_label, "fx") == 0, "nothing held, a turn alone: nothing, not ring either (%d, %s)", kv[FX_REC], tc_label);
    CHECK(key(K_ORANGE_PUSH, 1) == 1 && kv[FX_REC] == KN_D[FX_REC], "nothing held, pushed: nothing yet");
    n_lines = n_texts = 0; draw(); CHECK(strcmp(tc_label, "fx loop  2 bars") == 0, "pushed: the length in words (Tim) (%s)", tc_label);
    CHECK(loop_sign() == 1 && !txt("loop"), "the loop sign in the name's place, not the word (Tim) (%d)", loop_sign());
    CHECK(knob(3, 1024) == 1 && kv[FX_REC] == 3 && kv[FX_RING] == 36, "pushed and turned: the length, 3 bars (%d)", kv[FX_REC]);
    draw(); CHECK(strcmp(tc_label, "fx loop  3 bars") == 0, "pushed and turned: 3 bars (%s)", tc_label);
    idle(1500); draw(); CHECK(strcmp(tc_label, "fx loop  3 bars") == 0, "held down a while: still shown (%s)", tc_label);
    CHECK(key(K_ORANGE_PUSH, 0) == 1 && kv[FX_REC] == 3, "let go: it stays 3");
    idle(1000); draw(); CHECK(strcmp(tc_label, "fx loop  3 bars") == 0, "let go, under 1.5 s: still shown (%s)", tc_label);
    idle(40); n_lines = n_texts = 0; draw(); CHECK(strcmp(tc_label, "fx") == 0 && loop_sign() == 0, "1.5 s on: gone, the sign too (%s)", tc_label);
    knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx") == 0, "a turn alone: no label (%s)", tc_label);
    lenk(-3 * 1024); n_lines = n_texts = 0; draw(); CHECK(kv[FX_REC] == 0 && strcmp(tc_label, "fx loop  off") == 0 && loop_sign() == 1, "off: the label says so, with the sign (%s)", tc_label);
    lenk(1024); n_texts = 0; draw(); CHECK(kv[FX_REC] == 1 && strcmp(tc_label, "fx loop  1 bar") == 0, "1 bar (%s)", tc_label);
    { const tx_t *n1 = txt("1"), *b1 = txt("bar"); const tx_t N1 = n1 ? *n1 : (tx_t){ 0 }, B1 = b1 ? *b1 : (tx_t){ 0 };
      lenk(3 * 1024); n_texts = 0; draw(); CHECK(kv[FX_REC] == 4 && strcmp(tc_label, "fx loop  4 bars") == 0, "4 bars (%s)", tc_label);
      const tx_t *n4 = txt("4"), *b4 = txt("bars");   /* Tim: "keep the BAR consistently placed, so when it's 1 BAR the S goes away" */
      CHECK(n1 && b1 && n4 && b4 && B1.align == 0 && b4->align == 0 && B1.x == b4->x && B1.y == b4->y,
            "bar from the same left edge, 1 or 4 (%d %d)", B1.x, b4 ? b4->x : -1);
      CHECK(n1 && n4 && N1.align == 2 && n4->align == 2 && N1.x == n4->x && N1.x < B1.x,
            "the number right up to it, a space before bar (%d, %d)", N1.x, B1.x);
      CHECK(b4 && b4->x + LPB_AT[1] * 16 == OP1_Q10(VAL_X), "bars ends where the value does (%d)", b4 ? b4->x : -1); }
    lenk(-1024); idle(1040); draw(); CHECK(kv[FX_REC] == 3 && strcmp(tc_label, "fx") == 0, "and gone (%s)", tc_label);
    key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); CHECK(kv[FX_REC] == 3, "nothing held, a push alone: nothing (not 2 bars) (%d)", kv[FX_REC]);
    knob(3, -3 * 1024); CHECK(kv[FX_REC] == 3, "let go, a turn: nothing (%d)", kv[FX_REC]);
    knob(3, 600); key(K_ORANGE_PUSH, 1); knob(3, 600); CHECK(kv[FX_REC] == 3, "a part detent before the push doesn't count");
    knob(3, 500); CHECK(kv[FX_REC] == 4, "the rest of a detent pushed: 4 (%d)", kv[FX_REC]); key(K_ORANGE_PUSH, 0);
    lenk(-2 * 1024); CHECK(kv[FX_REC] == KN_D[FX_REC], "pushed back to 2 (%d)", kv[FX_REC]);
    idle(1039); draw(); CHECK(strcmp(tc_label, "fx") == 0, "nothing held, a while on: fx (%s)", tc_label);
    fxk(FX_RING, 1); knob(3, 1024); draw(); CHECK(kv[FX_RING] == 37 && strcmp(tc_label, "fx ring  1.1 khz") == 0, "held again: orange its own (%s)", tc_label);
    fx_slow = 1u << FX_RING; slow_kc = 131; draw(); CHECK(strcmp(tc_label, "fx ring  too slow") == 0, "a warning takes the value's place (%s)", tc_label); fx_slow = 0;
    fxk(FX_RING, 0); fxk(FX_FILTER, 1); knob(3, -9 * 1024); draw();
    CHECK(kv[FX_FILTER] == 0 && kv[FX_RING] == 37 && strcmp(tc_label, "fx filter  lp 44 hz") == 0, "another effect: its own (%s)", tc_label);
    knob(3, 15 * 1024); draw(); CHECK(strcmp(tc_label, "fx filter  flat") == 0, "filter: the middle is flat (%s)", tc_label);
    knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx filter  hp 44 hz") == 0, "filter: right of it, high pass (%s)", tc_label);
    knob(3, 30 * 1024); draw(); CHECK(kv[FX_FILTER] == 30 && strcmp(tc_label, "fx filter  hp 5.7 khz") == 0, "filter: the top (%s)", tc_label);
    knob(3, -30 * 1024);                                          /* back to low pass 44 Hz (0), for the next check */
    fxk(FX_FILTER, 0); fxk(FX_PITCH, 1); knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx pitch  -11") == 0, "pitch: clockwise is up (%s)", tc_label);
    knob(3, 11 * 1024); draw(); CHECK(strcmp(tc_label, "fx pitch  +1") == 0, "pitch: no 0, -1 then +1 (%s)", tc_label);
    key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); draw(); CHECK(kv[FX_PITCH] == 0 && strcmp(tc_label, "fx pitch  -12") == 0, "pitch: push, -12 (%s)", tc_label);
    fxk(FX_PITCH, 0); fxk(FX_GATE, 1); knob(3, -5 * 1024); draw();   /* 0.24 (Tim): gate's manual, left of 1/32 */
    CHECK(kv[FX_GATE] == 0 && strcmp(tc_label, "fx gate  manual") == 0, "gate: manual at the left (%s)", tc_label);
    knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx gate  1/32") == 0, "gate: then 1/32 (%s)", tc_label);
    knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx gate  16t") == 0, "gate: then 16t (0.26) (%s)", tc_label);
    knob(3, 1024); draw(); CHECK(kv[FX_GATE] == KN_D[FX_GATE] && strcmp(tc_label, "fx gate  1/16") == 0, "gate: 1/16 the default still (%s)", tc_label);
    fxk(FX_REC, 1); knob(3, 5 * 1024); draw();                    /* Record pressed after gate: orange is gate's (Tim: Record has none) */
    CHECK(kv[FX_REC] == KN_D[FX_REC] && kv[FX_GATE] == 8 && strcmp(tc_label, "fx gate  2t") == 0, "record pressed after gate: orange still gate's (%d, %s)", kv[FX_REC], tc_label);
    fxk(FX_GATE, 0); knob(3, 1024); draw();
    CHECK(kv[FX_REC] == KN_D[FX_REC] && kn_fx < 0 && strcmp(tc_label, "fx") == 0, "gate let go, record held alone: orange does nothing, nothing named (%s)", tc_label);
    CHECK(key(K_ORANGE_PUSH, 1) == 1 && key(K_ORANGE_PUSH, 0) == 1 && kv[FX_REC] == KN_D[FX_REC], "record alone, a push: nothing");
    { key(K_ORANGE_PUSH, 1); knob(3, 1024); draw(); key(K_ORANGE_PUSH, 0);
      CHECK(kv[FX_REC] == KN_D[FX_REC] && strcmp(tc_label, "fx") == 0, "record alone, pushed and turned: nothing, no label (%d, %s)", kv[FX_REC], tc_label); }
    fxk(FX_REC, 0); lenk(-9 * 1024); CHECK(kv[FX_REC] == 0, "record let go: pushed and turned, the length, off at the bottom (%d)", kv[FX_REC]);
    key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); CHECK(kv[FX_REC] == 0, "a push alone: still off");
    lenk(9 * 1024); CHECK(kv[FX_REC] == 4, "pushed and turned up: 4 bars at the top (%d)", kv[FX_REC]);
    lenk(-2 * 1024); CHECK(kv[FX_REC] == KN_D[FX_REC] && KN_D[FX_REC] == 2 && KN_N[FX_REC] == 5, "and 2 bars");
    fxk(FX_BOUNCE, 1); knob(3, 2 * 1024); draw(); CHECK(strcmp(tc_label, "fx bounce  4 bars") == 0, "bounce: 4 bars (%s)", tc_label);
    fxk(FX_BOUNCE, 0); fxk(FX_CRUNCH, 1); knob(3, 1024); draw(); CHECK(strcmp(tc_label, "fx crunch  +18 db") == 0, "crunch: how hard (%s)", tc_label);
    fxk(FX_CRUNCH, 0); kv[FX_GATE] = KN_D[FX_GATE]; kv[FX_BOUNCE] = KN_D[FX_BOUNCE]; kv[FX_CRUNCH] = KN_D[FX_CRUNCH]; kv[FX_FILTER] = 0;
    key(K_S6, 0); idle(5);
    key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
    CHECK(kv[FX_RING] == 37 && kv[FX_FILTER] == 0, "s6 again: the settings are kept");
    key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(knob(3, 1024) == 0, "back in the juggler: orange is the tape's");
    key(K_S6, 0); idle(5);
    for (int f = 0; f < FX_N; f++) kv[f] = KN_D[f];
    /* every step of every effect: bounded (the sanitizers), not silent, dry after s6 */
    { int ph = 0, worst_f = -1, worst_k = -1;
      for (int f = 0; f < FX_N; f++) for (int k = 0; k < KN_N[f]; k++) {
          if (!fx_keyed(f)) continue;
          kv[f] = (uint8_t)k; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(f, 1);
          double e = 0, er = 0;
          int nb = fx_level(f) ? 420 : 90;            /* a gate at 1/4 is off for a beat: measure past it */
          if (f == FX_GATE && k && 60 + kn_rate(22050, k - 1) / 64 > nb) nb = 60 + kn_rate(22050, k - 1) / 64;   /* 0.26: to 4 bars, 2 off: a turn */
          for (int b = 0; b < nb; b++) {                /* 35 Hz, 330 Hz and 4 kHz: some of it passes every filter setting */
              for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(7000 * sin(ph * 2 * M_PI * 330 / 44100) + 6000 * sin(ph * 2 * M_PI * 4000 / 44100) + 7000 * sin(ph * 2 * M_PI * 35 / 44100));
              host_pos_q6 += 64 << 6; tc_block();
              if (b >= 30) for (int i = 0; i < 64; i++) { e += fabs((double)host_out_l[i]); er += fabs((double)host_out_r[i]); }
          }
          if (er > e) e = er;                         /* 0.28: the louder side (a slow Sway can sit on the right) */
          if (f == FX_GATE && !k) CHECK(e < (nb - 30) * 64, "gate manual: a mute while held (%.0f: under an LSB a sample)", e);   /* 0.24 */
          else if (e < 1e5 && worst_f < 0) { worst_f = f; worst_k = k; }
          if (getenv("TC_VERBOSE") && e < 1e6) printf("  %s step %d: %.0f\n", FX_NAME[f], k, e);
          fxk(f, 0); key(K_S6, 0);
          for (int b = 0; b < 40; b++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i * 100); host_pos_q6 += 64 << 6; tc_block(); }
          int dry = 1; for (int i = 0; i < 64; i++) if (host_out_l[i] != i * 100) dry = 0;
          CHECK(dry, "%s step %d: dry after s6", FX_NAME[f], k);
          kv[f] = KN_D[f];
      }
      CHECK(worst_f < 0, "%s step %d: silent", worst_f >= 0 ? FX_NAME[worst_f] : "", worst_k); }
    /* the settings do what the label says */
    CHECK(fl_hz(KN_D[FX_FILTER]) == 1000 && KN_D[FX_FILTER] < FL_FLAT, "filter: low pass 1 kHz by default");
    CHECK(abs(fl_hz(0) - 44) <= 1 && abs(fl_hz(14) - 5657) <= 30 && abs(fl_hz(16) - 44) <= 1 && abs(fl_hz(30) - 5657) <= 30 && svf_f(fl_hz(30)) < 14300,
          "filter: 44 Hz .. 5.7 kHz each side (%d %d %d %d), stable", (int)fl_hz(0), (int)fl_hz(14), (int)fl_hz(16), (int)fl_hz(30));
    { int ok = 1; for (int k = 1; k < FL_FLAT; k++) { const double r = (double)fl_hz(k) / fl_hz(k - 1); if (fabs(r - 1.4142) > 0.03) ok = 0; } CHECK(ok, "filter: half an octave a step"); }
    { int ok = 1; for (int32_t L = 512; L < 200000; L += 997) { int32_t D = L; while (D > 200) D >>= 1;
          if (comb_dq8(L, 24) != D * 256 || comb_dq8(L, 0) != D * 1024 || comb_dq8(L, 48) != D * 64) ok = 0; }
      CHECK(ok, "comb: the tempo's pitch by default, 2 octaves either way"); }
    { const double r12 = (double)ring_step(22050, 0, 48) / ring_step(22050, 0, 36), r36 = (double)ring_step(22050, 0, 0) / ring_step(22050, 0, 36);
      CHECK(fabs(r12 - 2) < 0.01 && fabs(r36 - 0.125) < 0.001, "ring: +12 x%.3f, -36 x%.4f", r12, r36); }
    /* close with a 1/4-bar leg: a 5 kHz tone gone at 1/4 bar, back at 1/2 */
    { kv[FX_CLOSE] = 6;                                           /* 0.26: 1/4 (a beat), step 6 of 1/32 .. 4 bars */ key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_CLOSE, 1);
      const int Q = 22050 / 64; double e[3] = { 0 }; int ph = 0;
      for (int blk = 0; blk < 2 * Q + 4; blk++) {
          tone_blocks(1, 5000, 16000, &ph);
          const int at = blk == 8 ? 0 : blk == Q ? 1 : blk == 2 * Q ? 2 : -1;
          if (at >= 0) for (int i = 0; i < 64; i++) e[at] += (double)host_out_l[i] * host_out_l[i];
      }
      const double d1 = 10 * log10(e[1] / e[0] + 1e-12), d2 = 10 * log10(e[2] / e[0] + 1e-12);
      CHECK(d1 < -30 && fabs(d2) < 3, "close at 1/4 bar: 5 kHz at 1/4, 1/2 bar %.0f %.1f dB", d1, d2);
      fxk(FX_CLOSE, 0); key(K_S6, 0); idle(20); kv[FX_CLOSE] = KN_D[FX_CLOSE]; }
    /* 0.26 (Tim: "all time-based fx settings should go from 1/32 to 4 bars"; "we should add triplets where typical"): the
     * modulation rates, 12 steps with triplets; fade and bounce 1/32 .. 4 bars straight; echo with triplets. 0.25's steps
     * exactly (the renders are 0.25's), the defaults where they were */
    { static const int RF[10] = { FX_GATE, FX_TREM, FX_WAH, FX_SWAY, FX_CLOSE, FX_THIN, FX_PHASE, FX_FADE, FX_BOUNCE, FX_THROW };
      static const char *const RL[12] = { "1/32", "16t", "1/16", "8t", "1/8", "4t", "1/4", "2t", "1/2", "1 bar", "2 bars", "4 bars" };
      static const char *const SL[8] = { "1/32", "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" };
      static const char *const EL[9] = { "16t", "1/16", "8t", "1/8", "4t", "1/8 dotted", "1/4", "1/4 dotted", "1/2" };
      int ok = 1; char want[40];
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      for (int j = 0; j < 10; j++) {
          const int f = RF[j], g = f == FX_GATE, st = f == FX_FADE || f == FX_BOUNCE, ec = f == FX_THROW, n = st ? 8 : ec ? 9 : 12;
          if (KN_N[f] != n + g) ok = 0;
          fxk(f, 1); knob(3, -14 * 1024);
          for (int k = 0; k < n; k++) {
              if (g || k) knob(3, 1024);
              draw(); snprintf(want, sizeof want, "fx %s  %s", FX_NAME[f], st ? SL[k] : ec ? EL[k] : RL[k]);
              if (strcmp(tc_label, want)) { ok = 0; printf("  rates: %s, want %s\n", tc_label, want); }
          }
          knob(3, 1024); draw(); if (strcmp(tc_label, want)) ok = 0;   /* the top stays */
          key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); if (kv[f] != KN_D[f]) ok = 0;
          fxk(f, 0);
      }
      key(K_S6, 0); idle(5);
      CHECK(ok, "rates: gate (after manual), trem, wah, sway, thick, thin, phase 1/32 .. 4 bars with triplets; fade, bounce straight; echo; a push, the default");
      static const uint8_t S12[8] = { 0, 2, 4, 6, 8, 9, 10, 11 }, E9[6] = { 1, 3, 5, 6, 7, 8 }, OQ[6] = { 1, 2, 3, 4, 6, 8 };
      int same = 1;
      for (int32_t L = 512; L < 200000; L += 641) {
          for (int k = 0; k < 5; k++) {                /* 0.25: thick, thin, phase k (1/4 bar ..); sway k (1/4 beat ..) */
              const int32_t b4 = 4 * L, o_bar = k <= 2 ? b4 >> (2 - k) : b4 << (k - 2), o_beat = k <= 2 ? L >> (2 - k) : L << (k - 2);
              if (kn_rate(L, S12[k + 3]) != o_bar || kn_rate(L, S12[k + 1]) != o_beat) same = 0;
          }
          for (int k = 0; k < 6; k++) if (kn_rate(L, S12[k]) != ((L << k) >> 3)) same = 0;   /* wah, trem, gate */
          for (int k = 0; k < 4; k++) if (kn_str(L, k + 4) != (L << (k + 1)) || (kn_str(L, k + 4) >> 2) != ((L << k) >> 1)) same = 0;   /* fade, bounce */
          for (int k = 0; k < 6; k++) if ((L * THROW_Q[E9[k]]) / 12 != (L * OQ[k]) >> 2) same = 0;   /* echo */
          for (int k = 0; k < 12; k++) {               /* the triplets: a third of the straight one above them */
              const int64_t want3 = ((int64_t)L * (1 << RT_S[k])) / 12;
              if ((RT_TRIP >> k & 1u) && (kn_rate(L, k) != want3 || 3 * kn_rate(L, k) > kn_rate(L, k + 1) * 2 + 2)) same = 0;
          }
      }
      CHECK(same && kn_rate(22050, KN_D[FX_CLOSE]) == 88200 && kn_rate(22050, KN_D[FX_THIN]) == 88200 && kn_rate(22050, KN_D[FX_PHASE]) == 88200
            && kn_rate(22050, KN_D[FX_SWAY]) == 22050 && kn_rate(22050, KN_D[FX_WAH]) == 11025 && kn_rate(22050, KN_D[FX_TREM]) == 11025
            && kn_rate(22050, KN_D[FX_GATE] - 1) == 5512 && kn_str(22050, KN_D[FX_FADE]) == 88200 && kn_str(22050, KN_D[FX_BOUNCE]) == 88200
            && THROW_Q[KN_D[FX_THROW]] == 9 && kn_rate(22050, 11) == 352800 && kn_rate(22050, 0) == 2756 && kn_rate(22050, 1) == 3675
            && kn_rate(22050, 7) == 29400 && kn_str(22050, 0) == 2756 && kn_str(22050, 7) == 352800,
            "rates: 0.25's steps exactly, the defaults the same, 1/32 .. 4 bars, 16t a sixth of a beat, 2t 4/3"); }
    /* 0.26 (Tim: "I'd save that even after a power cycle"): yours saved half a second after the last change; a boot
     * reads them back; Record's length isn't saved; a row that doesn't parse is left alone */
    { hs_row[0] = 0; hs_writes = 0; sv_read = 0; sv_dirty = 0;
      for (int f = 0; f < FX_N; f++) kv[f] = kv_own[f] = kv_mine[f] = KN_D[f]; cw = 0;
      tc_event(OP1_EV_BOOT_DONE, 0); CHECK(sv_read && kv[FX_WAH] == KN_D[FX_WAH] && !hs_writes, "boot, no row: the defaults, nothing written");
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_WAH, 1); knob(3, 3 * 1024); fxk(FX_WAH, 0);
      fxk(FX_RING, 1); knob(3, -5 * 1024); fxk(FX_RING, 0);
      lenk(-1024);                                             /* nothing held: the loop's length */
      key(K_SHIFT, 1); key(K_SHIFT, 0); kx(3, 1); knob(3, -7000); kx(3, 0);   /* the juggler, a chop held: the width */
      const int32_t cw1 = cw; const int wah1 = kv[FX_WAH], ring1 = kv[FX_RING], len1 = kv[FX_REC];
      idle(200); tc_event(OP1_EV_SERVICE, 0); const int w0 = hs_writes;
      idle(200); tc_event(OP1_EV_SERVICE, 0); const int w1 = hs_writes; tc_event(OP1_EV_SERVICE, 0);
      CHECK(w0 == 0 && w1 == 1 && hs_writes == 1 && hs_row[0] == '2' && hs_row[1] == ':', "saved half a second on, once (%d %d %d): %s", w0, w1, hs_writes, hs_row);
      key(K_S6, 0); idle(5);
      for (int f = 0; f < FX_N; f++) kv[f] = kv_own[f] = kv_mine[f] = KN_D[f]; cw = 0; sv_read = 0; sv_dirty = 0;   /* a power cycle */
      tc_event(OP1_EV_BOOT_DONE, 0);
      CHECK(kv[FX_WAH] == wah1 && wah1 == KN_D[FX_WAH] + 3 && kv[FX_RING] == ring1 && ring1 == KN_D[FX_RING] - 5 && cw == cw1 && cw1 < 0
            && kv_own[FX_WAH] == wah1 && kv_mine[FX_RING] == ring1 && len1 == KN_D[FX_REC] - 1 && kv[FX_REC] == KN_D[FX_REC],
            "a power cycle: wah %d, ring %d, width %d back; Record's length the default (%d)", kv[FX_WAH], kv[FX_RING], (int)cw, kv[FX_REC]);
      tc_event(OP1_EV_SERVICE, 0); idle(400); tc_event(OP1_EV_SERVICE, 0); CHECK(hs_writes == 1, "read back: nothing written");
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_WAH, 1); key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); fxk(FX_WAH, 0);
      idle(400); tc_event(OP1_EV_SERVICE, 0); key(K_S6, 0); idle(5);
      for (int f = 0; f < FX_N; f++) kv[f] = kv_mine[f] = KN_D[f]; sv_read = 0; kv[FX_WAH] = 0; tc_event(OP1_EV_BOOT_DONE, 0);
      CHECK(hs_writes == 2 && kv[FX_WAH] == KN_D[FX_WAH] && kv[FX_RING] == ring1, "a push saves the default (%d)", kv[FX_WAH]);
      key(K_S6, 1); kx(3, 1); knob(3, 5000); kx(3, 0); const int32_t cw2 = cw; idle(400); tc_event(OP1_EV_SERVICE, 0); key(K_S6, 0); idle(5);
      cw = 0; sv_read = 0; tc_event(OP1_EV_BOOT_DONE, 0);
      CHECK(hs_writes == 3 && cw == cw2 && cw2 != cw1, "the width alone saved too (%d)", (int)cw);
      key(K_S6, 1); kx(3, 1); key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); kx(3, 0); idle(400); tc_event(OP1_EV_SERVICE, 0); key(K_S6, 0); idle(5);
      cw = 77; sv_read = 0; tc_event(OP1_EV_BOOT_DONE, 0);
      CHECK(hs_writes == 4 && cw == 0, "a push: whole chops, saved (%d)", (int)cw);
      static const char *const bad[] = { "1:9,9,4,9,9,2,3,8,4,4,5,4,3,30,24,6,3,0,5,5,16,0", "2:5,5", "2:",
          "2:5,5,2,5,9,2,2,8,2,4,1,4,3,30,24,3,3,0,1,2,16,0,7", "2:5,5,2,5,9,2,2,8,2,4,1,4,3,30,24,3,3,0,1,2,16,x",
          "2:5,5,2,5,9,2,2,8,2,4,1,4,3,30,24,3,3,0,1,2,16,", "2:5,5,2,5,9,2,2,8,2,4,1,4,3,30,24,3,3,0,1,2,,16,0", 0 };
      int left = 1;
      for (int b = 0; bad[b]; b++) {
          for (int f = 0; f < FX_N; f++) kv[f] = kv_mine[f] = KN_D[f]; cw = 0; sv_read = 0; strcpy(hs_row, bad[b]);
          tc_event(OP1_EV_BOOT_DONE, 0);
          if (kv[FX_RING] != KN_D[FX_RING] || cw) { left = 0; printf("  read: %s\n", bad[b]); }
      }
      CHECK(left, "rows that don't parse: left alone");
      for (int f = 0; f < FX_N; f++) kv[f] = kv_mine[f] = KN_D[f]; cw = 0; sv_read = 0;
      strcpy(hs_row, "2:12,5,2,5,9,4,2,8,2,4,1,4,3,30,24,3,3,0,1,2,16,99999");
      tc_event(OP1_EV_BOOT_DONE, 0);
      CHECK(kv[FX_CLOSE] == KN_D[FX_CLOSE] && kv[FX_RING] == 30 && kv[FX_REC] == KN_D[FX_REC] && cw == 0,
            "a value out of range keeps its default, the rest read (thick %d, ring %d, length %d, width %d)", kv[FX_CLOSE], kv[FX_RING], kv[FX_REC], (int)cw);
      for (int f = 0; f < FX_N; f++) kv[f] = kv_own[f] = kv_mine[f] = KN_D[f]; cw = 0; hs_row[0] = 0; sv_dirty = 0; }
    /* 0.26: the tape stopped, the beat clock running: a rate over a beat runs on (trem at 4 bars rises over 2 bars; it
     * went back each beat) */
    { const int ts = transport; transport = OP1_TAPE_STOPPED;
      op1_beat_t *bt = host_beat(); const int32_t l0 = bt->len, n0 = bt->next; bt->len = 22050 << 14; bt->next = bt->len;
      kv[FX_TREM] = 11; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_TREM, 1);
      int g[10], n = 0;
      for (int blk = 0; blk < 4000 && n < 10; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 16000;
          host_pos_q6 += 64 << 6; tc_block();
          bt->next -= 64 << 14; if (bt->next <= 0) { bt->next += bt->len; g[n++] = host_out_l[32]; }
      }
      int lo = 99999, hi = -99999, flat = 0;         /* beats 1 .. 8, half its turn: it moves every beat, a long way (where
                                                       * in its turn it starts is the earlier tests' beats: any; at its top
                                                       * or bottom one beat may barely move, and half a turn round its top
                                                       * or bottom spans only its depth, about 6,500) */
      for (int k = 1; k < 9; k++) { if (k < 8 && abs(g[k + 1] - g[k]) < 300) flat++; if (g[k] < lo) lo = g[k]; if (g[k] > hi) hi = g[k]; }
      const int up = n == 10 && flat <= 1;
      CHECK(!active && up && hi - lo > 5000, "tape stopped, the clock running: trem at 4 bars moves beat after beat (%d %d %d %d %d %d %d %d)", g[1], g[2], g[3], g[4], g[5], g[6], g[7], g[8]);
      fxk(FX_TREM, 0); key(K_S6, 0); idle(20); kv[FX_TREM] = KN_D[FX_TREM]; transport = ts; bt->len = l0; bt->next = n0; }
    /* throw at 1/2: an impulse comes back 2 beats on; ghost at 10 s rings on longer than at 1 s */
    { kv[FX_THROW] = 8; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_THROW, 1);
      for (int b = 0; b < 8; b++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 0; host_pos_q6 += 64 << 6; tc_block(); }
      long n = 0, first = -1;
      for (int blk = 0; blk < 800 && first < 0; blk++) {
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (blk == 0 && i == 0) ? 20000 : 0;
          if (blk == 4) fxk(FX_THROW, 0);
          host_pos_q6 += 64 << 6; tc_block();
          for (int i = 0; i < 64; i++, n++) if (n > 100 && abs(host_out_l[i]) > 1000 && first < 0) first = n;
      }
      CHECK(first == 2 * 22050, "throw 1/2: back after %ld samples", first);
      key(K_S6, 0); idle(20); kv[FX_THROW] = KN_D[FX_THROW]; }
    { double tail[2] = { 0 };
      for (int pass = 0; pass < 2; pass++) {
          kv[FX_GHOST] = pass ? 9 : 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GHOST, 1);
          int ph = 0; tone_blocks(140, 700, 12000, &ph); fxk(FX_GHOST, 0);
          for (int blk = 0; blk < 1100; blk++) {
              for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 0;
              host_pos_q6 += 64 << 6; tc_block();
              if (blk >= 1000) for (int i = 0; i < 64; i++) tail[pass] += (double)host_out_l[i] * host_out_l[i];
          }
          key(K_S6, 0); idle(20);
      }
      CHECK(tail[1] > 1000 * (tail[0] + 1), "ghost: 10 s rings on past 1.5 s, 1 s doesn't (%.0f, %.0f)", tail[1], tail[0]);
      kv[FX_GHOST] = KN_D[FX_GHOST]; }
    /* mouth's filter (0.17; in orange's order since 0.20: oo oh ah eh ee), formant_run itself with the shift fixed:
     * 730 Hz (ah's first formant) is louder through ah than ee, 2.3 kHz (ee's second) the other way, and shifted an
     * octave up ah's first formant is at 1460 Hz */
    { double e[3][3] = { { 0 } }; const int hz[3] = { 730, 2290, 1460 };
      for (int v = 0; v < 3; v++) for (int t = 0; t < 3; t++) {
          const int w = v == 1 ? 4 : 2; const int32_t sh = v == 2 ? 65536 : 0; int32_t to[3], tc[3]; int ph = 0;
          for (int j = 0; j < 3; j++) { to[j] = FM_O[w][j] + sh; tc[j] = FM_C[w][j]; }
          for (int c = 0; c < 2; c++) for (int j = 0; j < 3; j++) fm[c][j].lo = fm[c][j].bd = 0;
          fm_snap = 1;
          for (int blk = 0; blk < 60; blk++) {
              for (int i = 0; i < 64; i++, ph++) host_out_l[i] = host_out_r[i] = (int16_t)(8000 * sin(ph * 2 * M_PI * hz[t] / 44100));
              formant_run(to, tc, 32767);
              if (blk >= 40) for (int i = 0; i < 64; i++) e[v][t] += (double)host_out_l[i] * host_out_l[i];
          }
      }
      const double a = 10 * log10(e[0][0] / e[1][0]), i = 10 * log10(e[1][1] / e[0][1]), u = 10 * log10(e[2][2] / e[0][2]);
      CHECK(a > 6 && i > 6 && u > 6, "mouth: 730 Hz %.1f dB louder through ah, 2.3 kHz %.1f dB through ee, 1460 Hz %.1f dB through ah an octave up", a, i, u);
      fx_reset(); }
    /* mouth in fx mode (0.20, Tim: "B"): ah the default; it starts where it goes, no glide in; orange 8 steps from a
     * vowel to the next, the label the nearest one; it glides a quarter of the way a block; a push: ah again */
    { CHECK(KN_D[FX_FORMANT] == 16 && kv[FX_FORMANT] == 16 && KN_N[FX_FORMANT] == 33, "mouth: ah the default, 33 steps");
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_FORMANT, 1); idle(1); draw();
      int32_t sh = (fm_rv - FM_SH / 2) * 16384;
      CHECK(fm_o[0] == FM_O[2][0] + sh && fm_o[2] == FM_O[2][2] + sh && strcmp(tc_label, "fx mouth  ah") == 0, "mouth: on ah at its shift from the start (%s)", tc_label);
      for (int d = 0; d < 3; d++) knob(3, 1024);
      idle(1); draw(); CHECK(kv[FX_FORMANT] == 19 && strcmp(tc_label, "fx mouth  ah") == 0, "mouth: 3 detents, still nearest ah (%s)", tc_label);
      knob(3, 1024); draw(); CHECK(kv[FX_FORMANT] == 20 && strcmp(tc_label, "fx mouth  eh") == 0, "mouth: 4 detents, halfway: eh (%s)", tc_label);
      int glid = 0, tries = 0;
      for (; tries < 20 && !glid; tries++) {          /* a block with no new step: exactly a quarter of the way */
          const int32_t o0 = fm_o[1]; const int64_t st0 = fm_step; idle(1);
          const int32_t to1 = FM_O[2][1] + (FM_O[3][1] - FM_O[2][1]) * 4 / 8 + (fm_rv - FM_SH / 2) * 16384;
          if (fm_step == st0) glid = 1 + (fm_o[1] == o0 + ((to1 - o0) >> 2));
      }
      CHECK(glid == 2, "mouth: glides a quarter of the way a block (%d)", glid);
      for (int d = 0; d < 20; d++) knob(3, 1024);
      draw(); CHECK(kv[FX_FORMANT] == 32 && strcmp(tc_label, "fx mouth  ee") == 0, "mouth: turned all the way, ee (%s)", tc_label);
      for (int d = 0; d < 40; d++) knob(3, -1024);
      draw(); CHECK(kv[FX_FORMANT] == 0 && strcmp(tc_label, "fx mouth  oo") == 0, "mouth: the other way, oo (%s)", tc_label);
      key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); idle(1); draw();
      CHECK(kv[FX_FORMANT] == 16 && strcmp(tc_label, "fx mouth  ah") == 0, "mouth: a push, ah again (%s)", tc_label);
      kx(20, 1); draw(); CHECK(strcmp(tc_label, "fx mouth  ah") == 0 && tc_view.trk == 0 && !tc_view.held, "mouth on tracks: the bar, none lit (%s)", tc_label);
      kx(20, 0); fxk(FX_FORMANT, 0); key(K_S6, 0); idle(20); }
    /* mouth's sample and hold (0.19, Tim; the shift since 0.20): each chop step (1/16, or the latched length) another of
     * the 9 places, held between, and it gets there (within 64, a 1/1000 octave, 30 blocks in) */
    { const int tr0 = transport;
      for (int lk = 0; lk < 3; lk++) {                /* 1/16; 1/8 latched; the tape stopped (the beat clock), 1/16 */
          transport = lk == 2 ? OP1_TAPE_STOPPED : OP1_TAPE_PLAYING;
          key(K_S6, 1); idle(2); if (lk == 1) { kx(J_L8, 1); kx(J_L8, 0); }   /* the juggler's bars start (as a real press) */
          key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_FORMANT, 1); idle(1); draw();
          const int step = lk == 1 ? lb_now / 2 : lb_now / 4;   /* 1/8, 1/16 */
          int n = 0, same = 0, stuck = 0, far = 0, prev = fm_rv, seen = 1 << fm_rv; int64_t pst = fm_step; int32_t since = 64;
          for (int b = 0; b < 4000; b++) {
              idle(1);
              if (fm_step != pst) { n++; if (fm_rv == prev) same++; if (since < step - 64 || since > step + 64) stuck++; since = 0; }
              else if (fm_rv != prev) same += 100;     /* changed inside a step */
              if (since >= 30 * 64 && abs(fm_o[0] - (FM_O[2][0] + (fm_rv - FM_SH / 2) * 16384)) > 64) far++;
              since += 64; prev = fm_rv; pst = fm_step; seen |= 1 << fm_rv;
          }
          const int want = (4000 * 64 + step / 2) / step;
          CHECK(n >= want - 1 && n <= want + 1 && !same && stuck <= 1 && !far && seen == 511 && strcmp(tc_label, "fx mouth  ah") == 0
                && active == (lk < 2) && anchored == (lk < 2), "mouth's shift at %s%s: %d changes in 4000 blocks (%d), each a step apart and another place, there each time; all 9 seen (%s; same %d stuck %d far %d seen %d)",
                lk == 1 ? "1/8" : "1/16", lk == 2 ? ", tape stopped" : "", n, want, tc_label, same, stuck, far, seen);
          fxk(FX_FORMANT, 0);
          if (lk == 1) { key(K_SHIFT, 1); key(K_SHIFT, 0); kx(J_L8, 1); kx(J_L8, 0); CHECK(S()->len == LEN_16, "1/8 off again (0.29: kept over key 6)"); }
          key(K_S6, 0); idle(20);
      }
      transport = tr0; }
    printf("knob: %s\n", fails > f0 ? "FAILED" : "orange in fx mode only, a step a detent, clamped, push resets, kept, nothing held the length pushed and turned only, every step bounded and dry after, the label shows it, mouth: orange the vowel, it glides, a new shift each chop step");
    /* ---- 0.22: two effects at once. Tim's rules: orange is the last pressed's; a third drops the first. Mine: let go of
     * the newest and orange goes back to the other; the track keys go with the newest, the older keeps its own (and, the
     * newest let go, the other too, till a track key moves); in series in press order, the older first ---- */
    f0 = fails; transport = OP1_TAPE_STOPPED;
    for (int f = 0; f < FX_N; f++) kv[f] = KN_D[f];
    for (int t = 0; t < 4; t++) host_vol[t] = 20000;
    tc_echo.ptr = echo2; tc_echo.size = sizeof echo2; gh_init = 0;
    /* every pair, both orders: both run, the older first; s6 up: dry, both slots free, tracks, pans, tails, wipes done */
    { int ph = 0, bad = 0, pairs = 0; char what[128] = "";
      for (int a = 0; a < FX_N; a++) for (int b = 0; b < FX_N; b++) {
          if (a == b || !fx_keyed(a) || !fx_keyed(b)) continue;
          key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(a, 1);
          mix_blocks(20, &ph); fxk(b, 1); mix_blocks(60, &ph);
          const int both = S()->fx == b && S()->fx2 == a && fx_running(a) && fx_running(b) && sl[sl_first].f == a && sl[sl_first ^ 1].f == b;
          fxk(b, 0); fxk(a, 0); key(K_S6, 0);
          for (int k = 0; k < 40; k++) { for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = (int16_t)(i * 100); host_pos_q6 += 64 << 6; tc_block(); }
          int dry = 1; for (int i = 0; i < 64; i++) if (host_out_l[i] != i * 100 || host_out_r[i] != i * 100) dry = 0;
          int vols = !vol_ours && !pan_ours; for (int t = 0; t < 4; t++) if (host_vol[t] != 20000) vols = 0;
          const int ok = both && dry && vols && sl[0].f < 0 && sl[1].f < 0 && !echo_live && !bo_live && !gh_live && !wp_left[0] && !wp_left[1] && !wp_left[2];
          if (!ok && !bad) snprintf(what, sizeof what, "%s then %s: both %d dry %d vols %d slots %d %d", FX_NAME[a], FX_NAME[b], both, dry, vols, sl[0].f, sl[1].f);
          bad += !ok; pairs++;
      }
      CHECK(!bad && pairs == 342, "every pair: %d of %d wrong (first: %s)", bad, pairs, what); }
    /* in series, the older first: crunch then a low filter is not the filter then crunch */
    { static int16_t o[2][64 * 40]; kv[FX_FILTER] = 8;
      for (int r = 0; r < 2; r++) {
          const int f1 = r ? FX_FILTER : FX_CRUNCH, f2 = r ? FX_CRUNCH : FX_FILTER; int ph = 0;
          fx_reset(); key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(f1, 1); mix_blocks(10, &ph); fxk(f2, 1); mix_blocks(100, &ph);
          for (int k = 0; k < 40; k++) { mix_blocks(1, &ph); memcpy(o[r] + 64 * k, host_out_l, sizeof host_out_l); }
          fxk(f2, 0); fxk(f1, 0); key(K_S6, 0); idle(40);
      }
      double d = 0, e = 0, hf[2] = { 0 }, lv[2] = { 0 };
      for (int i = 0; i < 64 * 40; i++) { d += fabs((double)o[0][i] - o[1][i]); e += fabs((double)o[0][i]); }
      for (int r = 0; r < 2; r++) for (int i = 1; i < 64 * 40; i++) { const double x = o[r][i], dx = x - o[r][i - 1]; hf[r] += dx * dx; lv[r] += x * x; }
      const double h0 = hf[0] / lv[0], h1 = hf[1] / lv[1];   /* the top: low after the filter last, crunch's fuzz when it's last */
      CHECK(e > 1e5 && d > 0.1 * e && h0 < 0.8 * h1, "in series, the older first: crunch then filter is duller than filter then crunch (top %.4f, %.4f; %.0f of %.0f apart)",
            h0, h1, d, e);
      kv[FX_FILTER] = KN_D[FX_FILTER]; }
    /* a third drops the first: it waits for the first's fade (4 blocks), then the older is first; let go of the third
     * and the first, still held, comes back as the older */
    { int ph = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_RING, 1); mix_blocks(10, &ph); fxk(FX_GRIT, 1); mix_blocks(10, &ph); fxk(FX_CLOSE, 1); mix_blocks(1, &ph);
      const int waiting = S()->fx == FX_CLOSE && S()->fx2 == FX_GRIT && fx_running(FX_RING) && !fx_running(FX_CLOSE) && sl[sl_first].f == FX_RING;
      int b_in = -1; for (int b = 1; b < 10; b++) { mix_blocks(1, &ph); if (b_in < 0 && fx_running(FX_CLOSE)) b_in = b; }
      draw();
      CHECK(waiting && b_in == 3 && !fx_running(FX_RING) && fx_running(FX_GRIT) && sl[sl_first].f == FX_GRIT && !strncmp(tc_label, "fx thick  ", 10)
            && strstr(tc_label, "  with grit"), "a third: the first fades, the third starts %d blocks on, the older first (%d; %s)", b_in, waiting, tc_label);
      fxk(FX_CLOSE, 0); mix_blocks(10, &ph);
      CHECK(S()->fx == FX_GRIT && S()->fx2 == FX_RING && fx_running(FX_RING) && fx_running(FX_GRIT) && !fx_running(FX_CLOSE) && sl[sl_first].f == FX_RING,
            "the third let go: the first, still held, is back as the older");
      fxk(FX_GRIT, 0); fxk(FX_RING, 0); key(K_S6, 0); idle(40); }
    /* orange: the newest's; the newest let go, the other's; the older let go, still the newest's */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_RING, 1); fxk(FX_FILTER, 1); idle(2);
      knob(3, 1024); draw();
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] + 1 && kv[FX_RING] == KN_D[FX_RING] && !strncmp(tc_label, "fx filter  ", 11) && strstr(tc_label, "  with ring"),
            "two held: orange the newest's (%s)", tc_label);
      fxk(FX_FILTER, 0); knob(3, 1024); draw();
      CHECK(kv[FX_RING] == KN_D[FX_RING] + 1 && kv[FX_FILTER] == KN_D[FX_FILTER] + 1 && strcmp(tc_label, "fx ring  1.1 khz") == 0,
            "the newest let go: orange the other's (%s)", tc_label);
      fxk(FX_FILTER, 1); idle(2); fxk(FX_RING, 0); knob(3, -1024); idle(10); draw();
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] && kv[FX_RING] == KN_D[FX_RING] + 1 && !strncmp(tc_label, "fx filter  ", 11) && !strstr(tc_label, "with") && !fx_running(FX_RING),
            "the older let go: orange stays the newest's (%s)", tc_label);
      fxk(FX_FILTER, 0); key(K_S6, 0); idle(40); kv[FX_RING] = KN_D[FX_RING]; }
    /* tracks: gate on 1 and 2, then trem (2 and 3 held): track 2 has both, their gains multiplied; the newest let go, the
     * gate keeps 1 and 2 till a track key moves; all given back exactly */
    { int ph = 0; for (int t = 0; t < 4; t++) host_vol[t] = 20000;
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_GATE, 1); kx(20, 1); kx(21, 1); idle(2);
      const int t1 = S()->tracks;
      fxk(FX_TREM, 1); kx(20, 0); kx(22, 1); idle(2);
      CHECK(t1 == 3 && S()->fx == FX_TREM && S()->tracks == 6 && S()->tracks2 == 3, "tracks: the newest the keys held (2, 3), the older its own (1, 2): %d %d %d",
            t1, S()->tracks, S()->tracks2);
      int prod = 1, worst = 0, lo1 = 99999, lo3 = 99999, t4 = 1;
      for (int blk = 0; blk < 800; blk++) {
          mix_blocks(1, &ph);
          if (blk < 10) continue;
          const int want = (int)(((int64_t)host_vol[0] * host_vol[2] + 10000) / 20000), off = abs(host_vol[1] - want);
          if (off > worst) worst = off;
          if (off > 3) prod = 0;
          if (host_vol[3] != 20000) t4 = 0;
          if (host_vol[0] < lo1) lo1 = host_vol[0]; if (host_vol[2] < lo3) lo3 = host_vol[2];
      }
      CHECK(prod && t4 && lo1 < 10000 && lo3 < 16000, "track 2: gate x trem (at most %d off), track 1 gate's (%d), track 3 trem's (%d), track 4 untouched %d",
            worst, lo1, lo3, t4);
      fxk(FX_TREM, 0); idle(10);
      CHECK(S()->fx == FX_GATE && S()->tracks == 3 && host_vol[2] == 20000, "the newest let go: the gate keeps 1 and 2 (%d), track 3 back (%d)", S()->tracks, host_vol[2]);
      kx(22, 0); idle(10);
      CHECK(S()->tracks == 2 && host_vol[0] == 20000, "a track key moves: the keys held again (%d), track 1 back (%d)", S()->tracks, host_vol[0]);
      fxk(FX_GATE, 0); kx(21, 0); idle(10);
      CHECK(host_vol[0] == 20000 && host_vol[1] == 20000 && host_vol[2] == 20000 && host_vol[3] == 20000 && !vol_ours,
            "two on tracks: given back exactly %d %d %d %d", host_vol[0], host_vol[1], host_vol[2], host_vol[3]);
      key(K_S6, 0); idle(10); }
    /* too slow with two: the newest stops first, the older runs on; still too slow, the older too; neither comes back
     * this hold; s6 again: both run */
    { int ph = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_GRIT, 1); mix_blocks(10, &ph); fxk(FX_RING, 1); mix_blocks(10, &ph);
      host_cycles = 200000; int b_new = -1, b_old = -1;
      for (int blk = 0; blk < 60; blk++) { mix_blocks(1, &ph); if (b_new < 0 && !fx_running(FX_RING)) b_new = blk; if (b_old < 0 && !fx_running(FX_GRIT)) b_old = blk; }
      draw();
      CHECK(b_new >= 14 && b_new <= 16 && b_old == b_new + 16 && strcmp(tc_label, "fx ring  too slow  with grit") == 0,
            "too slow with two: the newest at %d, the older at %d (%s)", b_new, b_old, tc_label);
      host_cycles = 0; fxk(FX_RING, 0); fxk(FX_RING, 1); mix_blocks(10, &ph);
      CHECK(sl[0].f < 0 && sl[1].f < 0, "neither comes back this hold");
      fxk(FX_RING, 0); fxk(FX_GRIT, 0); key(K_S6, 0); idle(10);
      key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_GRIT, 1); fxk(FX_RING, 1); mix_blocks(10, &ph);
      CHECK(fx_running(FX_GRIT) && fx_running(FX_RING), "s6 again: both run");
      fxk(FX_RING, 0); fxk(FX_GRIT, 0); key(K_S6, 0); idle(40); }
    /* too slow with two and a tail: ghost's tail fades first, then the newest stops */
    { int ph = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_GHOST, 1); mix_blocks(40, &ph); fxk(FX_GHOST, 0); fxk(FX_CRUNCH, 1); fxk(FX_COMB, 1); mix_blocks(8, &ph);
      const int rang = gh_live > 0;
      host_cycles = 200000; int b_tail = -1, b_new = -1, old_on = 0;
      for (int blk = 0; blk < 80; blk++) {
          mix_blocks(1, &ph);
          if (b_tail < 0 && gh_live == 0) b_tail = blk;
          if (b_new < 0 && !fx_running(FX_COMB)) { b_new = blk; old_on = fx_running(FX_CRUNCH); }
      }
      host_cycles = 0;
      CHECK(rang && b_tail >= 0 && b_new > b_tail && old_on, "a tail and two: the tail gone at %d, then the newest at %d, the older still on %d", b_tail, b_new, old_on);
      fxk(FX_COMB, 0); fxk(FX_CRUNCH, 0); key(K_S6, 0); idle(40); }
    /* the wipes: comb let go and pressed again waits for its buffer (1024 words, 4 blocks), dry meanwhile; pitch 16;
     * wobble has its own and starts at once */
    { const int F[2] = { FX_COMB, FX_PITCH }, W[2] = { 4, 16 };
      for (int j = 0; j < 2; j++) {
          int ph = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
          fxk(F[j], 1); mix_blocks(40, &ph); fxk(F[j], 0);
          while (fx_running(F[j])) mix_blocks(1, &ph);
          const int marked = wp_busy(F[j]);
          fxk(F[j], 1); int waited = 0, dry = 1;
          for (int b = 0; b < 30 && wp_busy(F[j]); b++) {
              int16_t in[64]; ph += 0;
              for (int i = 0; i < 64; i++, ph++) in[i] = host_out_l[i] = host_out_r[i] = (int16_t)(7000 * sin(ph * 2 * M_PI * 330 / 44100));
              host_pos_q6 += 64 << 6; tc_block(); waited++;
              for (int i = 0; i < 64; i++) if (wp_busy(F[j]) && host_out_l[i] != in[i]) dry = 0;
          }
          mix_blocks(4, &ph);
          CHECK(marked && waited >= W[j] - 1 && waited <= W[j] && dry && fx_running(F[j]), "%s again: waited %d blocks for its wipe, dry meanwhile %d, then runs",
                FX_NAME[F[j]], waited, dry);
          fxk(F[j], 0); key(K_S6, 0); idle(40);
      }
      int ph = 0; key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0);
      fxk(FX_COMB, 1); mix_blocks(40, &ph); fxk(FX_COMB, 0); while (fx_running(FX_COMB)) mix_blocks(1, &ph);
      fxk(FX_WOBBLE, 1); mix_blocks(1, &ph);
      CHECK(wp_busy(FX_COMB) && !wp_busy(FX_WOBBLE) && fx_running(FX_WOBBLE), "comb let go, wobble pressed: wobble doesn't wait");
      fxk(FX_WOBBLE, 0); key(K_S6, 0); idle(40); }
    /* the pop-up, Tim's B: the newest a little higher, the older's name small and grey under it */
    { key(K_S6, 1); key(K_SHIFT, 1); key(K_SHIFT, 0); fxk(FX_TREM, 1); fxk(FX_RING, 1); idle(2); n_lines = n_texts = 0; draw();
      CHECK(strcmp(tc_label, "fx ring  1.0 khz  with trem") == 0, "label %s", tc_label);
      CHECK(n_texts == 3 && !strcmp(texts[0].s, "ring") && texts[0].y == NAME_Y2 && texts[0].size == 16 && texts[0].align == 0 && texts[0].c == c_fx
            && texts[0].x == OP1_Q10(IX1 + 8) && !strcmp(texts[1].s, "1.0 khz") && texts[1].y == NAME_Y2 && texts[1].size == 16 && texts[1].align == 2
            && texts[1].x == OP1_Q10(VAL_X) && !strcmp(texts[2].s, "trem") && texts[2].y == OLD_Y && texts[2].size == 11 && texts[2].align == 0
            && texts[2].c == c_lit && texts[2].x == OP1_Q10(IX1 + 8) && tc_view.trk == 0 && lines[n_lines - 1].c == c_fx,
            "B: ring at %d size 16, trem under it at %d size 11 grey, ring's bar (%d texts)", NAME_Y2, OLD_Y, n_texts);
      fxk(FX_RING, 0); fxk(FX_TREM, 0); idle(10);
      fxk(FX_RING, 1); fxk(FX_TREM, 1); kx(20, 1); idle(2); n_lines = n_texts = 0; draw();
      CHECK(strcmp(tc_label, "fx trem  1/8  trk 1  with ring") == 0 && n_texts == 3 && tc_view.trk == 1 && lines[n_lines - 4].c == c_blue,
            "B: trem's squares, track 1 blue (%s)", tc_label);
      fxk(FX_TREM, 0); idle(2); n_texts = 0; draw();
      CHECK(n_texts == 2 && texts[0].y == NAME_Y && !strcmp(texts[0].s, "ring"), "one again: as before (%d texts)", n_texts);
      fxk(FX_RING, 0); kx(20, 0); key(K_S6, 0); idle(20); }
    printf("two: %s\n", fails > f0 ? "FAILED" : "every pair both ways (342), in series in press order, a third drops the first, orange the newest's, tracks with the newest and multiplied, given back, too slow newest first, the wipes, Tim's B");

    /* ---- 0.15: chop width (Tim: "width it is"), orange in the juggler while chops are held: 32 ticks back, first 50 %; 88
     * on, last 13 %; each step gated in its own time (shut outside, untouched inside past the 1 ms edges). 0.16 (Tim: "width
     * shouldn't be quantized to anything"): a part of a tick counts, the ends hold at 1/64 of the chop. A push, whole; the
     * chops let go, the sound untouched again. No chops: orange stays the tape's */
    f0 = fails; transport = OP1_TAPE_PLAYING; int was_active = 0;
    { int64_t hd = 900000; int bad = 0, n_shut = 0, n_open = 0, notaken = 0, after = 0, fine = 0, ends = 0; char l1[64] = "", l2[64] = "", l3[64] = "", l4[64] = "", l5[64] = "";
      for (int blk = 0; blk < 900; blk++) {
          if (blk == 10) { key(K_S6, 1); notaken = knob(3, 1024) == 0 && cw == 0; }
          if (blk == 12) { kx(0, 1); kx(5, 1); }
          if (blk == 20) for (int t = 0; t < 32; t++) knob(3, -1024);
          const int tog = blk == 150 || blk == 233 || blk == 290 || blk == 541;   /* 0.27: 2x, each half its step (the block it */
          if (tog) { kx(J_DBL, 1); kx(J_DBL, 0); }   /* comes in, the 1 ms edge as it shuts) */
          if (blk == 30) { draw(); snprintf(l1, sizeof l1, "%s", tc_label); }
          if (blk == 400) for (int t = 0; t < 88; t++) knob(3, 1024);
          if (blk == 410) { draw(); snprintf(l2, sizeof l2, "%s", tc_label); }
          if (blk == 700) { key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); draw(); snprintf(l3, sizeof l3, "%s", tc_label); }
          if (blk == 702) { knob(3, 300); fine = cw == 300; draw(); snprintf(l4, sizeof l4, "%s", tc_label); }
          if (blk == 704) { for (int t = 0; t < 100; t++) knob(3, -1024); ends = cw == -CW_MAX; draw(); snprintf(l5, sizeof l5, "%s", tc_label); }
          if (blk == 706) { key(K_ORANGE_PUSH, 1); key(K_ORANGE_PUSH, 0); }
          if (blk == 750) { kx(0, 0); kx(5, 0); }
          if (blk == 850) key(K_S6, 0);
          host_pos_q6 = (int32_t)((hd + 64) << 6);
          op1_beat_t *bt = host_beat(); const int64_t into = (64LL * blk) % 22050;
          bt->len = 22050 << 14; bt->next = (int32_t)((into == 0 ? 0 : 22050 - into) << 14);
          for (int i = 0; i < 64; i++) host_out_l[i] = host_out_r[i] = 10000;
          tc_block(); if (blk == 300) was_active = active;
          const int32_t k = (blk >= 24 && blk < 400) ? -32768 : (blk >= 404 && blk < 700) ? 57344 : 0;
          for (int i = 0; i < 64; i++) {
              const int v = host_out_l[i];
              if (v != host_out_r[i]) bad++;
              if (k) {
                  int32_t b0, b1; step_at(bk_x + i, &b0, &b1);
                  const int32_t L = b1 - b0, cut = (int32_t)(((int64_t)L * (k < 0 ? -k : k)) >> 16), a = k > 0 ? cut : 0, e = k < 0 ? L - cut : L, u = bk_x + i - b0;
                  if (u < a || u >= e) { if (v) { if (!tog || i >= 48) bad++; } else n_shut++; }
                  else if (u >= a + 44 && u < e - 44) { if (v != 10000) { if (!tog || i >= 48) bad++; } else n_open++; }
              } else if (blk >= 760 && blk < 850) { if (v == 10000) after++; else bad++; }
          }
          hd += 64; if (pending && --pending == 0) hd = pend_target;
      }
      CHECK(fine && ends, "width: a part of a tick counts (%d), the ends hold (%d)", fine, ends);
      CHECK(strcmp(l4, "chop 1/16  last 99 %") == 0 && strcmp(l5, "chop 1/16  first 2 %") == 0, "width labels: %s / %s", l4, l5);
      CHECK(was_active && notaken && bad == 0 && n_shut > 10000 && n_open > 10000 && after == 90 * 64 && !active,
            "width: no chops, orange not ours %d; %d wrong, %d shut, %d open, %d untouched after", notaken, bad, n_shut, n_open, after);
      CHECK(strcmp(l1, "chop 1/16  first 50 %") == 0 && strcmp(l2, "chop 1/16  2x  last 13 %") == 0 && strcmp(l3, "chop 1/16") == 0,
            "width labels: %s / %s / %s", l1, l2, l3);
      CHECK(cw == 0, "width: a push, whole (%d)", (int)cw); idle(1044); }
    printf("width: %s\n", fails > f0 ? "FAILED" : "orange while chops are held, not stepped, first and last parts in each step's time, whole on a push, untouched without chops");

    /* ---- 0.24: Record (Tim). Held, the FX keys, track keys and orange's steps go into a loop of 1 to 4 bars (orange,
     * Record pressed last; 2 to start); it plays them back as if held, yours on top (mine: overdubbed, the two-at-a-time
     * rule over both). Key 6 starts it empty; it plays on in the juggler and back in FX; key 6 let go clears it ---- */
    f0 = fails; transport = OP1_TAPE_PLAYING;
    for (int f = 0; f < FX_N; f++) kv[f] = KN_D[f];
    for (int t = 0; t < 4; t++) host_vol[t] = 20000;
    { op1_beat_t *bt = host_beat(); bt->len = 22050 << 14; bt->next = 0; bt->step = 0x100000; bt->follows_tape = 0; }
    tc_echo.ptr = echo2; tc_echo.size = sizeof echo2; gh_init = 0;
    { int ph = 0; const int P1 = 4 * 22050 / 64 + 2, P2 = 2 * P1, P3 = 3 * P1;   /* a pass of a 1, 2, 3 bar loop, in blocks */
      const int FILL = 1, IC = segs(IC_PUNCH);   /* 0.30: the background (and Record's orange) one line each (0.29: 22 rows) */
      key(K_S6, 1); key(K_S6, 0); key(K_SHIFT, 1); key(K_SHIFT, 0);
      for (int b = 0; b < 20; b++) lblk(&ph);
      CHECK(S()->on && S()->mode == 1 && active && lp_anch && !lp_wipe && lp_n == 2 && lp_bars == 2 && !lp_keys && lb_dry(),
            "key 6: the loop runs at once, 2 bars, empty (anch %d n %d bars %d)", lp_anch, lp_n, lp_bars);
      CHECK(lp_x0 == beat_floor(lp_x0) && lp_pos > 0 && lp_pos < LP_TPB, "it starts on the beat key 6 came on (%d)", lp_pos);
      /* writing: the fist turned over, the edge in 2 bars, filled red to where it is */
      lw_n = 0; lp_to(600, &ph); fxk(FX_REC, 1); fxk(FX_GATE, 1);
      lw_t *w = &lw[lw_n++]; w->fx = FX_GATE; w->tr = 0;
      lblk(&ph); w->a = lb_a; n_lines = n_texts = 0; draw();
      { const int q = 2 * FILL + IC + 2; const int32_t G = OP1_Q10(EDGE_GAP), seg = (OP1_Q10(PX1 - IX1) - G) / 2;
        CHECK(tc_view.inv && tc_view.wr && tc_view.bars == 2 && strcmp(tc_label, "fx gate  1/16") == 0 && lines[FILL].c == c_fx && lines[2 * FILL].c == c_bg
              && lines[q - 1].x0 == OP1_Q10(PX0) && lines[q - 1].x1 == OP1_Q10(IX1) && lines[q - 1].y0 == OP1_Q10(PY1),
              "record held: the window orange, the fist black, gate named, the little window's edge (%s)", tc_label);
        ln_t e[16]; const int ne = edge(e, 16), rs = lp_pos + 1 - lp_wn;
        CHECK(n_lines == q + 4 + 3 + 4 && ne == 4 && lp_wn > 0 && lp_wn == lp_pos - lb_a + 1 && e[0].c == c_head && e[0].x0 == OP1_Q10(IX1) && e[0].x1 == ex(0, 2, rs)
              && e[1].c == c_rec && e[1].x0 == ex(0, 2, rs) && e[1].x1 == ex(0, 2, lp_pos + 1) && e[2].c == c_tick && e[2].x1 == OP1_Q10(IX1) + seg
              && e[3].c == c_tick && e[3].x0 == OP1_Q10(IX1) + seg + G && e[3].x1 == OP1_Q10(IX1) + 2 * seg + G,
              "the edge: white, then red where this press writes to tick %d, the rest grey (%d lines)", lp_pos, n_lines); }
      for (int b = 0; b < 200; b++) lblk(&ph);
      CHECK(lp_wn == lp_pos - w->a + 1, "red: every tick since the press, once (%d, %d)", (int)lp_wn, lp_pos - w->a + 1);
      w->e = lp_pos; fxk(FX_GATE, 0); lblk(&ph); lblk(&ph); draw();   /* (the next block may share gate's last tick) */
      CHECK(tc_view.inv && strcmp(tc_label, "fx") == 0 && tc_view.wr, "record alone: nothing named, the fist still turned over (%s)", tc_label);
      fxk(FX_REC, 0); lblk(&ph); n_lines = 0; draw();
      { ln_t e[16]; const int ne = edge(e, 16);
        CHECK(!tc_view.inv && !tc_view.wr && tc_view.bars == 2 && lines[FILL].c == c_fx && ne >= 3 && e[0].c == c_head && e[1].c == c_fx
              && e[1].x0 == ex(0, 2, w->a / LP_CELL * LP_CELL) && e[1].x1 >= ex(0, 2, w->e - 2 * LP_CELL) && e[1].x1 <= ex(0, 2, w->e + LP_CELL),
              "let go: the fist again, the edge white, orange where gate is (%d .. %d)", w->a, w->e);
        lp_to(300, &ph); n_lines = 0; draw(); const int n2 = edge(e, 16);
        CHECK(n2 == 5 && e[0].c == c_head && e[1].c == c_tick && e[2].c == c_fxd && e[2].x0 == ex(0, 2, w->a / LP_CELL * LP_CELL)
              && e[2].x1 >= ex(0, 2, w->e - LP_CELL) && e[3].c == c_tick && e[4].c == c_tick, "the next pass: gate ahead, dim orange (%d runs)", n2); }
      lw_rec(FX_TREM, 2, 3500, 150, &ph);            /* trem on track 2 */
      lp_to(5800, &ph); CHECK(lw_pass(P2, &ph) == 0, "record: gate, and trem on track 2, play back where they were written; dry elsewhere");
      CHECK(host_vol[0] == 20000 && host_vol[1] == 20000 && !vol_ours, "trem's track given back between (%d)", host_vol[1]);
      lw_rec(FX_RING, 0, 2000, 100, &ph);            /* overdub */
      lp_to(5800, &ph); CHECK(lw_pass(P2, &ph) == 0, "overdub: ring added, gate and trem kept");
      /* yours override the loop's (Tim): only what you hold plays and shows; let go, the loop's again */
      lp_to(800, &ph); fxk(FX_WOBBLE, 1); lblk(&ph);
      CHECK(cur.fx == FX_WOBBLE && cur.fx2 == -1 && fx_running(FX_WOBBLE), "held over the loop's gate: wobble alone (%d %d)", cur.fx, cur.fx2);
      draw(); CHECK(!strncmp(tc_label, "fx wobble  ", 11) && !strstr(tc_label, "with"), "the screen: wobble only (%s)", tc_label);
      for (int b = 0; b < 6; b++) lblk(&ph); CHECK(!fx_running(FX_GATE), "the loop's gate faded out");
      lp_to(1300, &ph); CHECK(cur.fx == FX_WOBBLE && cur.fx2 == -1, "the loop's gate over: wobble alone (%d %d)", cur.fx, cur.fx2);
      fxk(FX_WOBBLE, 0);
      lp_to(3600, &ph); fxk(FX_RING, 1); fxk(FX_CRUNCH, 1); lblk(&ph);
      CHECK(cur.fx == FX_CRUNCH && cur.fx2 == FX_RING, "two held over the loop's trem: those two (%d %d)", cur.fx, cur.fx2);
      fxk(FX_CRUNCH, 0); fxk(FX_RING, 0); lblk(&ph);
      CHECK(cur.fx == FX_TREM && cur.fx2 == -1 && cur.tracks == 2, "let go: the loop's trem again, on track 2 (%d, %d)", cur.fx, cur.tracks);
      /* orange's steps: written while Record is held, played back at their tick */
      lp_to(4500, &ph); fxk(FX_REC, 1); fxk(FX_FILTER, 1); w = &lw[lw_n++]; w->fx = FX_FILTER; w->tr = 0;
      for (int b = 0; b < 60; b++) { lblk(&ph); if (!b) w->a = lb_a; }
      knob(3, -6 * 1024); lblk(&ph); const int32_t tk = lp_pos;
      for (int b = 0; b < 60; b++) lblk(&ph);
      w->e = lp_pos; fxk(FX_FILTER, 0);
      CHECK(kn_fx < 0, "filter let go, Record still held: orange does nothing (Record has none)");
      fxk(FX_REC, 0);
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] - 6 && ke_cnt(FX_FILTER, 0, 99999) == 2, "orange turned under Record: a step written, after filter's own as it came in (%d, %d)", kv[FX_FILTER], ke_cnt(FX_FILTER, 0, 99999));
      lp_to(5600, &ph); fxk(FX_FILTER, 1); knob(3, 6 * 1024); lblk(&ph); fxk(FX_FILTER, 0);
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] && ke_cnt(FX_FILTER, 0, 99999) == 2 && kv[FX_REC] == 2, "turned back, Record let go: not written (%d)", ke_cnt(FX_FILTER, 0, 99999));
      lp_to(5800, &ph); CHECK(lw_pass(P2, &ph) == 0 && kv[FX_FILTER] == KN_D[FX_FILTER] - 6, "filter added, its step played (%d)", kv[FX_FILTER]);
      fxk(FX_FILTER, 1); knob(3, 6 * 1024); lblk(&ph); fxk(FX_FILTER, 0); lp_to(tk - 30, &ph); CHECK(kv[FX_FILTER] == KN_D[FX_FILTER], "before its step: as you left it (%d)", kv[FX_FILTER]);
      lp_to(tk + 3, &ph); CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] - 6, "at its step: orange's turn again (%d)", kv[FX_FILTER]);
      lp_to(tk - 30, &ph); CHECK(kv[FX_FILTER] == KN_D[FX_FILTER], "round again: the loop's first step"); fxk(FX_FILTER, 1); lp_to(tk + 3, &ph);
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] && cur.fx == FX_FILTER && cur.fx2 == -1, "filter held across its step: yours, the loop's step passes it by (%d)", kv[FX_FILTER]);
      fxk(FX_FILTER, 0);
      /* lengths (orange pushed and turned, nothing held: 0.27): longer keeps its place; shorter plays the bars before its
       * end and keeps the rest, back when it's longer (0.28, Tim) */
      lp_to(5000, &ph);                               /* (Tim) nothing held: orange is the length */
      { const int32_t p0 = lp_pos; lenk(1024); lblk(&ph);
        CHECK(kv[FX_REC] == 3 && lp_n == 3 && lp_bars == 3 && lp_pos > p0 && lp_pos <= p0 + 3 && !lp_wr, "nothing held, orange: 3 bars, in its place (%d to %d)", p0, lp_pos); }
      kv[FX_FILTER] = KN_D[FX_FILTER];
      lp_to(6200, &ph); CHECK(lw_pass(P3, &ph) == 0 && kv[FX_FILTER] == KN_D[FX_FILTER] - 6, "3 bars: the third empty, the rest as it was");
      n_lines = 0; draw();
      { ln_t e[64]; const int ne = edge(e, 64); int ok = ne >= 4, orange = 0;
        for (int k = 0; k < ne - 2; k++) { ok &= e[k].c == c_fx || e[k].c == c_head; orange += e[k].c == c_fx; }
        CHECK(tc_view.bars == 3 && ok && orange >= 2 && e[ne - 2].c == c_head && e[ne - 2].x0 == ex(2, 3, 2 * LP_BAR) && e[ne - 2].x1 == ex(2, 3, lp_pos + 1)
              && e[ne - 1].c == c_tick, "the edge in 3: bars 1 and 2 played, orange where they hold effects; the third white to %d, then grey (%d runs)", lp_pos, ne); }
      { const int k0 = (int)ke_n; knob(3, -5 * 1024); lblk(&ph);   /* 0.27 (Tim): a turn alone with nothing held */
        CHECK(lp_n == 3 && kv[FX_REC] == 3 && (int)ke_n == k0 && lw_pass(P3, &ph) == 0, "nothing held, a turn alone: the loop as it was (3 bars, %d steps)", (int)ke_n); }
      lp_to(5500, &ph); const int kn3 = (int)ke_n; lenk(-2 * 1024); lblk(&ph);
      CHECK(lp_n == 1 && lp_pos < LP_BAR && (int)ke_n == kn3 && ke_cnt(FX_FILTER, LP_BAR, 99999) == 2 && !ke_cnt(FX_FILTER, 0, LP_BAR - 1)
            && !ke_cnt(FX_GATE, LP_BAR, 99999) && ke_cnt(FX_TREM, LP_BAR, 99999) >= 1,
            "1 bar: bars 2 and 3 kept, the filter's and trem's steps with them (%d, %d)", lp_pos, (int)ke_n);
      { lw_t all[8]; const int na = lw_n; for (int k = 0; k < na; k++) all[k] = lw[k];
        lw_n = 2; lw[1] = lw[2];                     /* gate and ring were in bar 1; trem and filter in bar 2 */
        const uint8_t fl = kv[FX_FILTER];
        CHECK(lw_pass(P1 + 10, &ph) == 0 && kv[FX_FILTER] == fl, "1 bar: gate and ring every bar, not bar 2's trem and filter");
        lenk(1024); lblk(&ph);
        for (int k = 0; k < na; k++) lw[k] = all[k];
        lw_n = na; lp_to(10, &ph); CHECK(lp_n == 2 && lw_pass(P2, &ph) == 0 && kv[FX_FILTER] == KN_D[FX_FILTER] - 6,
                                         "2 again: bar 2 back as it was, trem and filter, the filter's step (%d)", kv[FX_FILTER]); }
      lenk(-5 * 1024); lblk(&ph); lblk(&ph); n_lines = 0; draw();
      CHECK(kv[FX_REC] == 0 && !lp_n && !tc_view.bars && tc_view.lic && n_lines == FILL + IC + 5 + segs(IC_LOOP), "off: no loop, the plain edge, the sign (just turned) (%d lines)", n_lines);
      lw_n = 0; CHECK(lw_pass(P2, &ph) == 0, "off: nothing plays");
      lenk(2 * 1024); lblk(&ph); lblk(&ph);
      CHECK(lp_n == 2 && lp_bars == 2 && lp_pos < 2 * LP_BAR, "on again, 2 bars (%d)", lp_pos);
      CHECK(lw_pass(P2, &ph) == 0, "on again: empty");
      /* orange's steps in tick order: the same effect at a tick replaced in place, the first at a tick found */
      ke_n = 0; ke_i = 0; ke_put(5, 3, 1); ke_put(5, 3, 2); ke_put(5, 4, 7); ke_put(2, 1, 1); ke_put(9, 3, 3);
      CHECK(ke_n == 4 && (ke[1] & 127) == 2 && ke_from(0) == 0 && ke_from(3) == 1 && ke_from(5) == 1 && ke_from(6) == 3 && ke_from(10) == 4,
            "steps: in order, replaced in place, found (%d)", (int)ke_n);
      ke_cut(5, 9, 100); CHECK(ke_n == 1 && (ke[0] >> 12) == 2, "cut 5 .. 9: both ends go, 2 stays (%d)", (int)ke_n);
      ke_n = 0; for (int t = 0; t < 100; t += 10) ke_put(t, 3, 1); ke_put(99, 3, 1);
      ke_cut(90, 110, 100); CHECK(ke_n == 7 && (ke[0] >> 12) == 20 && (ke[6] >> 12) == 80, "cut past the end: 90, 99 and 0 .. 10 go (%d)", (int)ke_n);
      ke_n = 0; ke_i = 0;
      /* a step at the loop's first tick: played every pass, also by a block that wraps round (the end and the start) */
      { int got = 0; const uint8_t mine0 = kv_mine[FX_FILTER]; ke_n = 0; ke_i = 0; ke_put(0, FX_FILTER, KN_D[FX_FILTER] - 4);
        for (int p = 0; p < 6; p++) { lp_to(3000, &ph); kv[FX_FILTER] = KN_D[FX_FILTER]; lp_to(100, &ph); got += kv[FX_FILTER] == KN_D[FX_FILTER] - 4; }
        CHECK(got == 6 && ke_n == 1, "a step at tick 0: played every pass (%d of 6)", got);
        CHECK(kv_mine[FX_FILTER] == mine0, "the loop's turns: not yours, not saved (0.26)");
        ke_n = 0; ke_i = 0; kv[FX_FILTER] = KN_D[FX_FILTER]; }
      /* the juggler: the loop plays on; back in FX it's still there */
      lw_rec(FX_GATE, 1, 1000, 150, &ph);
      key(K_SHIFT, 1); key(K_SHIFT, 0);
      CHECK(S()->mode == 0 && lw_pass(P2, &ph) == 0, "in the juggler: the loop's gate on track 1 plays on");
      key(K_SHIFT, 1); key(K_SHIFT, 0); CHECK(S()->mode == 1 && lw_pass(P2, &ph) == 0 && lp_n == 2, "back in FX: still there");
      /* the tape stopped: it waits; played again, bar 1 from that beat */
      transport = OP1_TAPE_STOPPED; for (int b = 0; b < 50; b++) lblk(&ph);
      CHECK(!active && !lp_keys && cur.fx < 0, "tape stopped: the loop waits");
      transport = OP1_TAPE_PLAYING; for (int b = 0; b < 3; b++) lblk(&ph);
      CHECK(active && lp_pos < LP_TPB + 9 && lw_pass(P2, &ph) == 0, "played again: on its beat, as it was (%d)", lp_pos);
      /* yours over the loop's: yours alone, on your track keys; let go, the loop's on its own tracks till a track key moves */
      lp_to(1100, &ph); fxk(FX_TREM, 1); kx(22, 1); lblk(&ph);
      CHECK(cur.fx == FX_TREM && cur.fx2 == -1 && cur.tracks == 4,
            "trem, then track 3, over the loop's gate on 1: trem alone on 3 (%d %d, %d)", cur.fx, cur.fx2, cur.tracks);
      fxk(FX_TREM, 0); lblk(&ph);
      CHECK(cur.fx == FX_GATE && cur.fx2 == -1 && cur.tracks == 1, "trem let go, track 3 still down: gate on its own track 1 (%d)", cur.tracks);
      kx(22, 0); lblk(&ph);
      /* Record over the loop's gate (Tim: pure overwrite): wobble alone there, gate either side */
      fxk(FX_REC, 1); fxk(FX_WOBBLE, 1); { const int32_t o0 = lp_pos + 3; for (int b = 0; b < 20; b++) lblk(&ph);
        fxk(FX_WOBBLE, 0); fxk(FX_REC, 0); lp_to(o0 + 10, &ph);
        CHECK(!(lp_keys >> key_of(FX_GATE) & 1u) && (lp_keys >> key_of(FX_WOBBLE) & 1u) && !(lp_keys >> 20 & 15u),
              "punched in: wobble alone there, gate and its track gone (%x)", (unsigned)lp_keys);
        lp_to(1300, &ph); CHECK((lp_keys >> key_of(FX_GATE) & 1u) && (lp_keys >> 20 & 15u) == 1 && !(lp_keys >> key_of(FX_WOBBLE) & 1u),
              "after it: the loop's gate on track 1 (%x)", (unsigned)lp_keys); }
      lp_to(3000, &ph);                               /* away from them: key 6 lets go with nothing fading */
      /* the tape stopped: orange (pushed) still sets the length; off and on again there clears it, 3 to 1 to 3 cuts the bars */
      transport = OP1_TAPE_STOPPED; for (int b = 0; b < 20; b++) lblk(&ph);
      lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph);
      transport = OP1_TAPE_PLAYING; for (int b = 0; b < 3; b++) lblk(&ph);
      lw_n = 0; CHECK(lp_n == 2 && lw_pass(P2, &ph) == 0, "stopped, off and on again: empty when it plays");
      lenk(1024); lblk(&ph); lw_rec(FX_RING, 0, 7000, 60, &ph); const lw_t rg = lw[lw_n - 1]; lw_n = 0;
      transport = OP1_TAPE_STOPPED; for (int b = 0; b < 20; b++) lblk(&ph);
      lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph);
      transport = OP1_TAPE_PLAYING; for (int b = 0; b < 3; b++) lblk(&ph);
      lw[0] = rg; lw_n = 1; CHECK(lp_n == 3 && lw_pass(P3, &ph) == 0, "stopped, 3 to 1 to 3 bars: bar 3's ring back when it plays");
      lw_n = 0;
      lenk(-1024); lblk(&ph);
      /* a block the tape runs backwards in, at the loop's start, a turn under Record: a stop, no step written */
      lp_to(2 * LP_BAR - 8, &ph); fxk(FX_REC, 1); fxk(FX_FILTER, 1); lp_to(0, &ph); knob(3, 1024);
      host_speed = -(64 << 21); lblk(&ph); host_speed = 64 << 21;
      fxk(FX_FILTER, 0); fxk(FX_REC, 0); for (int b = 0; b < 3; b++) lblk(&ph);
      { const int bad = ke_cnt(FX_FILTER, 2 * LP_BAR, 99999);   /* 0.28: bar 3's ring is kept past the end, hidden */
        CHECK(lp_n == 2 && !bad && ke_cnt(FX_RING, 2 * LP_BAR, 99999) == 1 && active, "backwards a block: no filter step past the loop's end, played again (%d, %d)", (int)ke_n, bad); }
      ke_n = 0; ke_i = 0; lp_clear(); kv[FX_FILTER] = KN_D[FX_FILTER];
      /* your turn wins the block it lands in, over a step the loop plays there */
      { int done = 0, ok = 0; ke_put(3000, FX_FILTER, KN_D[FX_FILTER] - 5);
        for (int p = 0; p < 8 && !done; p++) {
            lp_to(2997, &ph); fxk(FX_FILTER, 1); kv[FX_FILTER] = KN_D[FX_FILTER]; knob(3, 1024); lblk(&ph);
            if (lb_a <= 3000 && lp_pos >= 3000 && lp_pos < 3010) { done = 1; ok = kv[FX_FILTER] == KN_D[FX_FILTER] + 1; }
            fxk(FX_FILTER, 0);
        }
        CHECK(done && ok, "a live turn in the block of a step: yours (%d, %d)", done, kv[FX_FILTER]);
        lp_to(3200, &ph); ke_n = 0; ke_i = 0; lp_clear(); kv[FX_FILTER] = KN_D[FX_FILTER]; }
      /* loop keys that come in the same block go in the order they went down: trem, then gate on track 1 */
      lp_to(2000, &ph); fxk(FX_TREM, 1); lblk(&ph); fxk(FX_GATE, 1); kx(20, 1); lblk(&ph); fxk(FX_REC, 1);
      { for (int b = 0; b < 40; b++) lblk(&ph);
        fxk(FX_REC, 0); kx(20, 0); fxk(FX_GATE, 0); fxk(FX_TREM, 0); lp_to(2400, &ph);
        CHECK(cur.fx == -1, "after: nothing");
        lp_to(1900, &ph); for (int b = 0; b < 200 && !lp_keys; b++) lblk(&ph);
        CHECK(cur.fx == FX_GATE && cur.fx2 == FX_TREM && cur.tracks == 1 && cur.tracks2 == 0,
              "all three at once: gate the newest on track 1, trem on the master, as held (%d %d, %d %d)", cur.fx, cur.fx2, cur.tracks, cur.tracks2);
        for (int b = 0; b < 10; b++) lblk(&ph); fxk(FX_TREM, 1); lblk(&ph);
        CHECK(cur.fx == FX_TREM && cur.fx2 == -1, "trem pressed over the loop's gate and trem: yours alone (%d %d)", cur.fx, cur.fx2);
        fxk(FX_TREM, 0); lp_to(3000, &ph); }
      /* three recorded together (gate, fade, then trem): the loop plays the last two that went down, as they did */
      lp_to(2600, &ph); fxk(FX_REC, 1); fxk(FX_GATE, 1); lblk(&ph); fxk(FX_FADE, 1); lblk(&ph); fxk(FX_TREM, 1);
      for (int b = 0; b < 30; b++) lblk(&ph);
      CHECK(cur.fx == FX_TREM && cur.fx2 == FX_FADE, "held: trem and fade (%d %d)", cur.fx, cur.fx2);
      fxk(FX_TREM, 0); fxk(FX_FADE, 0); fxk(FX_GATE, 0); fxk(FX_REC, 0); lblk(&ph);
      lp_to(2640, &ph); CHECK(cur.fx == FX_TREM && cur.fx2 == FX_FADE && vw_loop, "played back: trem the newest, fade the older (%d %d)", cur.fx, cur.fx2);
      lp_to(3000, &ph);
      /* 0.28 (Tim: "Ghost followed by gate is different from gate followed by ghost, but it seems to default to gate after
       * ghost either way"): two recorded together play back in the order they went down, the older first in the chain */
      for (int o = 0; o < 6; o++) {                   /* each order; let go together, the second first, the first first */
          const int f1 = o & 1 ? FX_GHOST : FX_GATE, f2 = o & 1 ? FX_GATE : FX_GHOST, rel = o >> 1;
          lp_to(4000, &ph); fxk(FX_REC, 1); fxk(f1, 1); for (int b = 0; b < 10; b++) lblk(&ph); fxk(f2, 1);
          for (int b = 0; b < 40; b++) lblk(&ph);
          const int hf = sl[sl_first].f, hn = cur.fx, ho = cur.fx2; const int32_t tb = lp_pos - 6;
          if (rel == 1) { fxk(f2, 0); for (int b = 0; b < 20; b++) lblk(&ph); }   /* the first written last */
          if (rel == 2) { fxk(f1, 0); for (int b = 0; b < 20; b++) lblk(&ph); }   /* the second written last */
          fxk(f2, 0); fxk(f1, 0); fxk(FX_REC, 0); lblk(&ph);
          int bad = 0, nb = 0; lp_to(3990, &ph);
          for (int b = 0; b < 400 && lp_pos < tb + 10; b++) { lblk(&ph); if (lp_pos > tb - 40 && lp_pos < tb) { nb++; bad += !(cur.fx == f2 && cur.fx2 == f1 && fx_running(f1) && fx_running(f2) && sl[sl_first].f == f1); } }
          if (getenv("TC_DEBUG")) printf("  order %s then %s, let go %d: held first %d (%d %d), played %d of %d off, now %d %d first %d\n", FX_NAME[f1], FX_NAME[f2], rel, hf, hn, ho, bad, nb, cur.fx, cur.fx2, sl[sl_first].f);
          CHECK(hf == f1 && hn == f2 && ho == f1 && nb > 5 && !bad, "%s then %s, let go %s: held and played back in that order (%d of %d blocks not)",
                FX_NAME[f1], FX_NAME[f2], rel == 0 ? "together" : rel == 1 ? "the second first" : "the first first", bad, nb);
          lp_to(5000, &ph);
      }
      /* a third held drops the first, as it plays: the word keeps the two newest */
      lp_to(4000, &ph); fxk(FX_REC, 1); fxk(FX_GATE, 1); lblk(&ph); fxk(FX_GHOST, 1); lblk(&ph); fxk(FX_FADE, 1);
      for (int b = 0; b < 30; b++) lblk(&ph);
      { const int32_t t3 = lp_pos - 4; fxk(FX_FADE, 0); fxk(FX_GHOST, 0); fxk(FX_GATE, 0); fxk(FX_REC, 0); lblk(&ph);
        const uint32_t w = lp_mem()[t3];
        CHECK((w & LP_KEYS) == (1u << key_of(FX_GHOST) | 1u << key_of(FX_FADE)) && (w & 1u) == (key_of(FX_FADE) > key_of(FX_GHOST)),
              "three held: ghost and fade written, gate dropped, fade the newest (%x)", (unsigned)w); }
      lp_to(5000, &ph);
      /* Record and the juggler (Tim): it can't record there; going there, Record stops, held or not */
      lp_to(3500, &ph); fxk(FX_REC, 1); fxk(FX_TREM, 1); lblk(&ph); CHECK(S()->rec && lp_wr, "recording trem");
      key(K_SHIFT, 1); key(K_SHIFT, 0); lblk(&ph);
      CHECK(S()->mode == 0 && !S()->rec && !lp_wr && cur.fx == FX_TREM, "the juggler: Record stops, still held; trem plays on (%d %d)", S()->rec, lp_wr);
      fxk(FX_TREM, 0); fxk(FX_REC, 0); for (int b = 0; b < 100; b++) lblk(&ph);
      CHECK(!lp_wr && !S()->rec, "let go there: not latched, nothing written");
      key(K_SHIFT, 1); key(K_SHIFT, 0); lblk(&ph); CHECK(S()->mode == 1 && !S()->rec && S()->nfk == 0, "back in FX: Record off");
      lp_to(3600, &ph); CHECK(!lp_at(3600) && !lp_at(3520), "the loop: trem only where Record was held in FX (%x)", (unsigned)lp_at(3600));
      key(K_SHIFT, 1); key(K_SHIFT, 0); key(K_SHIFT, 1); fxk(FX_REC, 1); fxk(FX_TREM, 1); lblk(&ph);
      CHECK(S()->mode == 1 && S()->rec && lp_wr, "the juggler, Shift held: FX, recording");
      key(K_SHIFT, 0); lblk(&ph); CHECK(S()->mode == 0 && !S()->rec && !lp_wr, "Shift let go: the juggler, Record stops");
      fxk(FX_TREM, 0); fxk(FX_REC, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); lblk(&ph);
      CHECK(S()->mode == 1 && !S()->rec, "FX again: Record off");
      /* pure overwrite (Tim): Record held punches in what you hold now, nothing from under it; alone, silence; the steps
       * under it go, and an effect coming in gets a step of its setting as you hear it */
      lw_n = 0; lw_rec(FX_RING, 0, 4000, 120, &ph);
      for (int32_t t = 4066; t < 4100; t++) ke_put(t, FX_RING, (int)(t & 3));   /* a step every tick under the punch */
      ke_put(4130, FX_RING, 7);                       /* and one after it */
      { const uint32_t RG = 1u << key_of(FX_RING), WB = 1u << key_of(FX_WOBBLE);
        lp_to(4060, &ph); kv[FX_RING] = KN_D[FX_RING]; fxk(FX_REC, 1); const int32_t p0 = lp_pos + 2; int qb = 0;
        for (int b = 0; b < 20; b++) { lblk(&ph); qb += !lp_keys && cur.fx < 0 && lp_wr; }
        CHECK(qb == 20 && lp_at(p0) == RG, "Record alone: the loop quiet at once, red, nothing cleared yet (%d)", qb);
        const int32_t p1 = lp_pos - 1; fxk(FX_REC, 0); lblk(&ph);
        CHECK(lp_at(lw[0].a + 5) == RG && !lp_at(p0) && !lp_at(p1) && lp_at(lw[0].e - 3) == RG && !ke_cnt(FX_RING, p0, p1) && ke_cnt(FX_RING, lw[0].a - 3, lw[0].a) == 1,
              "Record alone over ring: silence there (%d .. %d), ring either side, its steps under it gone (%d)", p0, p1, ke_cnt(FX_RING, p0, p1));
        CHECK(ke_i == ke_from(lp_nx), "punched out: the steps go on from the next tick (%d %d)", ke_i, ke_from(lp_nx));
        lp_to(4140, &ph); CHECK(kv[FX_RING] == 7, "and the loop's next step plays (%d)", kv[FX_RING]);
        lp_to(4200, &ph); fxk(FX_REC, 1); fxk(FX_WOBBLE, 1); const int32_t q0 = lp_pos + 2; for (int b = 0; b < 8; b++) lblk(&ph);
        const int32_t q1 = lp_pos - 1; fxk(FX_WOBBLE, 0); fxk(FX_REC, 0);
        CHECK(lp_at(q0) == WB && lp_at(q1) == WB && ke_cnt(FX_WOBBLE, q0 - 3, q0) == 1, "Record and wobble over ring: wobble alone, from a step of its setting");
        lp_to(4400, &ph); }
      /* the tape stopped under Record and played again: bar 1 from there, the effect's step again where it comes in */
      fxk(FX_REC, 1); fxk(FX_WOBBLE, 1); lblk(&ph); transport = OP1_TAPE_STOPPED; for (int b = 0; b < 20; b++) lblk(&ph);
      transport = OP1_TAPE_PLAYING; for (int b = 0; b < 4; b++) lblk(&ph);
      CHECK(lp_wr && lp_pos < LP_TPB + 9 && ke_cnt(FX_WOBBLE, 0, lp_pos) == 1, "stopped and played again under Record: wobble's step at bar 1 (%d)", ke_cnt(FX_WOBBLE, 0, lp_pos));
      fxk(FX_WOBBLE, 0); fxk(FX_REC, 0); lp_to(4400, &ph);
      /* Record alone, then orange: Record has no orange (Tim), it records on */
      lw_n = 0; lw_rec(FX_PHASE, 0, 4800, 60, &ph);
      { const uint32_t TK = 1u << key_of(FX_PHASE); lp_to(4790, &ph); fxk(FX_REC, 1); for (int b = 0; b < 15; b++) lblk(&ph);
        CHECK(!lp_keys && lp_wr, "Record alone over phase: quiet");
        knob(3, 1024); lblk(&ph); CHECK(lp_n == 2 && kv[FX_REC] == 2 && !lp_keys && lp_wr, "orange: nothing, still quiet, the edge red (%d)", kv[FX_REC]);
        for (int b = 0; b < 10; b++) lblk(&ph); const int32_t q = lp_pos; fxk(FX_REC, 0); lblk(&ph);
        CHECK(!lp_at(lw[0].a + 2) && !lp_at(q - 2) && !ke_cnt(FX_PHASE, lw[0].a - 3, lw[0].a) && lp_at(lw[0].e - 2) == TK, "let go: phase gone where it was held, its step too, kept after"); }
      /* tapped at random spots over a held filter (Tim): each tap drops it there */
      lw_n = 0; lw_rec(FX_FILTER, 0, 5000, 300, &ph);
      { const uint32_t FL = 1u << key_of(FX_FILTER); int32_t g[3][2];
        for (int j = 0; j < 3; j++) { lp_to(5100 + 150 * j, &ph); fxk(FX_REC, 1); g[j][0] = lp_pos + 2; for (int b = 0; b < 6; b++) lblk(&ph); g[j][1] = lp_pos - 1; fxk(FX_REC, 0); lblk(&ph); }
        int ok = 1; for (int j = 0; j < 3; j++) ok &= !lp_at(g[j][0]) && !lp_at(g[j][1]) && lp_at(g[j][1] + 20) == FL;
        CHECK(ok && lp_at(5050) == FL, "three taps: three gaps in the filter, the rest kept");
        lp_to(4990, &ph); int bad = 0;
        for (int b = 0; b < 300; b++) { lblk(&ph); const int32_t t = lp_pos; int gap = 0, edge = 0;
            for (int j = 0; j < 3; j++) { gap |= t >= g[j][0] + 3 && t <= g[j][1]; edge |= t >= g[j][0] - 4 && t <= g[j][1] + 4; }
            if (t > lw[0].a + 3 && t < lw[0].e - 3 && !edge) bad += !(lp_keys & FL);
            if (gap) bad += (lp_keys & FL) != 0; }
        CHECK(!bad, "played back: the filter off in each gap, on between (%d)", bad);
        lp_to(5900, &ph); }
      /* held alone past the loop's end: all of it goes, and nothing old plays while it's cleared */
      lw_n = 0; lw_rec(FX_WAH, 0, 100, P2 + 20, &ph);
      fxk(FX_REC, 1); for (int b = 0; b < P2 + 500; b++) lblk(&ph); fxk(FX_REC, 0);
      { int heard = 0; for (int b = 0; b < 40; b++) { lblk(&ph); heard += lp_keys != 0; }
        CHECK(!heard && !lp_ezn && !ke_n, "held alone past the loop: all of it gone, nothing old meanwhile (%d)", heard); }
      lw_n = 0; CHECK(lw_pass(P2, &ph) == 0, "and a pass: empty");
      /* a punch over orange's steps: they go with what was under it */
      { const uint8_t f0 = kv[FX_FILTER], o0 = kv_own[FX_FILTER];
        lp_to(1000, &ph); fxk(FX_REC, 1); fxk(FX_FILTER, 1); for (int b = 0; b < 40; b++) lblk(&ph);
        knob(3, -3 * 1024); lblk(&ph); const int32_t tq = lp_pos;
        for (int b = 0; b < 40; b++) lblk(&ph); fxk(FX_FILTER, 0); fxk(FX_REC, 0); lblk(&ph);
        CHECK(ke_cnt(FX_FILTER, tq - 3, tq) == 1 && ke_cnt(FX_FILTER, 0, 99999) == 2, "filter turned under Record: its step at %d", tq);
        lp_to(tq - 12, &ph); fxk(FX_REC, 1); fxk(FX_WAH, 1); for (int b = 0; b < 20; b++) lblk(&ph); fxk(FX_WAH, 0); fxk(FX_REC, 0); lblk(&ph);
        CHECK(!ke_cnt(FX_FILTER, tq - 8, tq + 8) && ke_cnt(FX_FILTER, 0, 99999) == 1 && ke_cnt(FX_WAH, tq - 14, tq - 8) == 1,
              "wah punched over it: filter's step there gone, its first kept, wah's own");
        lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph); lblk(&ph);
        CHECK(lp_n == 2 && !ke_n, "off and back: empty, 2 bars");
        kv[FX_FILTER] = f0; kv_own[FX_FILTER] = o0; }
      /* Record held, the readout is what you hold (Tim): never the loop's */
      { lw_n = 0; lw_rec(FX_GATE, 0, 2000, 120, &ph);
        lp_to(2010, &ph); fxk(FX_REC, 1); fxk(FX_FILTER, 1); int bad = 0, nb = 0;
        for (int b = 0; b < 40; b++) { lblk(&ph); draw(); nb++; bad += cur.fx != FX_FILTER || cur.fx2 != -1 || vw_loop || strncmp(tc_label, "fx filter", 9); }
        fxk(FX_WAH, 1); for (int b = 0; b < 10; b++) lblk(&ph); fxk(FX_WAH, 0);
        for (int b = 0; b < 10; b++) { lblk(&ph); draw(); nb++; bad += cur.fx != FX_FILTER || cur.fx2 != -1 || vw_loop || strncmp(tc_label, "fx filter", 9); }
        fxk(FX_FILTER, 0);
        for (int b = 0; b < 10; b++) { lblk(&ph); draw(); nb++; bad += cur.fx != -1 || vw_loop || strcmp(tc_label, "fx"); }
        fxk(FX_REC, 0); lblk(&ph);
        CHECK(!bad && nb == 60, "Record held over the loop's gate: only filter, wah gone the block it's let go, then nothing (%d)", bad);
        lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph); CHECK(lp_n == 2 && !ke_n, "off and back: empty"); }
      /* 0.28 (Tim: "the UI should only show the loop value; currently it's jumping around to any recorded FX states"):
       * orange pushed with nothing held, the loop playing its gate: the length alone shows, and the loop is untouched */
      { lw_n = 0; lw_rec(FX_GATE, 0, 2000, 120, &ph); const int kn = ke_n; const uint8_t g = kv[FX_GATE];
        lp_to(2050, &ph); draw(); CHECK(vw_loop && strncmp(tc_label, "fx gate", 7) == 0, "the loop plays gate: named (%s)", tc_label);
        key(K_ORANGE_PUSH, 1); int bad = 0; char l1[96] = "";
        for (int b = 0; b < 20; b++) { lblk(&ph); draw(); if (strcmp(tc_label, "fx loop  2 bars")) { bad++; snprintf(l1, sizeof l1, "%s", tc_label); } }
        knob(3, 1024);
        for (int b = 0; b < 20; b++) { lblk(&ph); draw(); if (strcmp(tc_label, "fx loop  3 bars")) { bad++; snprintf(l1, sizeof l1, "%s", tc_label); } }
        key(K_ORANGE_PUSH, 0);
        for (int b = 0; b < LEN_SHOW - 40; b++) { lblk(&ph); draw(); if (strcmp(tc_label, "fx loop  3 bars")) { bad++; snprintf(l1, sizeof l1, "%s", tc_label); } }
        CHECK(!bad, "pushed and turned over the loop's gate: only the length, and 1.5 s after (%d: %s)", bad, l1);
        CHECK(ke_n == kn && kv[FX_GATE] == g && lp_n == 3, "and the loop as it was, now 3 bars (%d of %d steps)", ke_n, kn);
        for (int b = 0; b < 60; b++) lblk(&ph);
        lp_to(2050, &ph); draw(); CHECK(vw_loop && strncmp(tc_label, "fx gate", 7) == 0, "after: the loop's gate named again (%s)", tc_label);
        lenk(-1024); lblk(&ph); CHECK(lp_n == 2 && ke_n == kn, "back to 2 bars: its steps kept");
        lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph); CHECK(lp_n == 2 && !ke_n, "off and back: empty"); }
      /* the edge's map (Tim): what the loop holds, a cell (48 ticks) at a time, as it plays by */
      { lw_n = 0; lw_rec(FX_WAH, 0, 1000, 200, &ph); lw_rec(FX_WAH, 0, 4000, 100, &ph);
        lp_to(1150, &ph); fxk(FX_REC, 1); for (int b = 0; b < 40; b++) lblk(&ph); const int32_t g1 = lp_pos; fxk(FX_REC, 0); lp_to(1600, &ph);
        CHECK(lp_mget(1100) && !lp_mget(1170) && lp_mget(g1 + LP_CELL) && lp_mget(1400) && !lp_mget(1600) && !lp_mget(3900) && lp_mget(4100),
              "wah written twice, Record tapped alone over the first: the map has both, a gap in the first (to %d)", g1);
        lp_to(900, &ph); lp_to(1600, &ph); CHECK(lp_mget(1100) && !lp_mget(1170) && lp_mget(1400), "a pass on: the same");
        lenk(-1024); lblk(&ph); CHECK(lp_n == 1 && lp_mget(4100) && lp_mget(1100), "1 bar: bar 2's cells kept, bar 1's too");
        n_lines = 0; draw(); { ln_t e[64]; const int ne = edge(e, 64); int past = 0;
          for (int k = 0; k < ne; k++) past += e[k].x1 > ex(0, 1, LP_BAR);
          CHECK(tc_view.bars == 1 && !past, "1 bar: the edge is one bar (%d runs)", ne); }
        lenk(1024); lblk(&ph); CHECK(lp_n == 2 && lp_mget(4100), "2 again: bar 2's cells back");
        lp_to(LP_BAR + 5, &ph); lenk(-1024); lblk(&ph); CHECK(lp_n == 1 && lp_pos < 20, "1 bar in bar 2: round to its start (%d)", lp_pos);
        fxk(FX_REC, 1); fxk(FX_WAH, 1); for (int b = 0; b < 10; b++) lblk(&ph); fxk(FX_WAH, 0); fxk(FX_REC, 0); lp_to(200, &ph);
        CHECK(lp_mget(0), "wah written there at once: its cell in the map");
        lenk(1024); lblk(&ph);
        lenk(-2 * 1024); lblk(&ph); { uint32_t any = 0; for (int k = 0; k < 8; k++) any |= lp_map[k]; CHECK(!any && !lp_n, "off: the map empty"); }
        lenk(2 * 1024); lblk(&ph); CHECK(lp_n == 2, "and 2 bars"); }
      /* the loop cleared: what it turned goes back to yours */
      fxk(FX_FILTER, 1); knob(3, -2 * 1024); fxk(FX_FILTER, 0); for (int b = 0; b < 10; b++) lblk(&ph);
      ke_put(4500, FX_FILTER, KN_D[FX_FILTER] - 7); lp_to(4600, &ph);
      CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] - 7, "the loop's step: filter turned (%d)", kv[FX_FILTER]);
      fxk(FX_FILTER, 1); knob(3, 1024); fxk(FX_FILTER, 0); for (int b = 0; b < 10; b++) lblk(&ph);   /* yours again: one up from the loop's */
      lp_to(4400, &ph); lp_to(4600, &ph); CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] - 7, "the next pass: the loop's step again (%d)", kv[FX_FILTER]);
      /* 0.29 (Tim: key 6 off "should not clear the punch recording", "the punch loop only gets cleared with a length of
       * zero or if recorded over"): key 6 let go, the loop stays, quiet; back, it plays on; the length off clears it */
      lenk(1024); lblk(&ph); CHECK(lp_n == 3, "3 bars");
      { const int kn = ke_n; const uint8_t dt = lp_dirty;
        key(K_S6, 1); key(K_S6, 0); lblk(&ph);
        CHECK(!S()->on && kv[FX_REC] == 3 && lp_n == 3 && !lp_anch && !lp_bars && !lp_keys && ke_n == kn && lp_dirty == dt,
              "key 6 let go: quiet, the loop and its 3 bars kept (%d of %d steps)", ke_n, kn);
        for (int b = 0; b < 20; b++) lblk(&ph);
        CHECK(lb_dry() && !lp_anch && ke_n == kn, "off: dry, still kept");
        kv[FX_FILTER] = KN_D[FX_FILTER] + 3;          /* (as if it moved meanwhile: back in, the loop's step there) */
        key(K_S6, 1); key(K_S6, 0); key(K_SHIFT, 1); key(K_SHIFT, 0);
        lblk(&ph); CHECK(!lp_anch && !lp_keys, "the first block: the engine starts, the loop the next (as 0.28)");
        lblk(&ph);
        CHECK(S()->on && lp_anch && lp_n == 3 && ke_n == kn && kv[FX_FILTER] == KN_D[FX_FILTER] - 7,
              "key 6 again: the loop on, filter at once as the loop left it (%d)", kv[FX_FILTER]);
        lp_to(4400, &ph); lp_to(4600, &ph); CHECK(kv[FX_FILTER] == KN_D[FX_FILTER] - 7, "and its step again on the pass (%d)", kv[FX_FILTER]);
        lenk(-3 * 1024); lblk(&ph);
        CHECK(!lp_n && !ke_n && !lp_dirty && kv[FX_FILTER] == KN_D[FX_FILTER] - 6 && !lp_kvd, "the length off: cleared, filter back to yours, the last you set (%d)", kv[FX_FILTER]);
        lenk(2 * 1024); lblk(&ph); }
      kv[FX_FILTER] = kv_own[FX_FILTER] = KN_D[FX_FILTER];
      lw_n = 0; CHECK(lw_pass(P2, &ph) == 0 && lp_n == 2 && lp_bars == 2, "2 bars again: empty");
      /* a hold of key 6 plays it the same */
      lw_rec(FX_RING, 0, 300, 40, &ph); key(K_S6, 1); key(K_S6, 0);
      CHECK(!S()->on && ke_n >= 0 && lp_n == 2, "off, ring kept"); for (int k = 0; k < 10; k++) lblk(&ph);   /* ring's fade out */
      key(K_S6, 1); lblk(&ph);
      CHECK(lw_pass(P2, &ph) == 0, "momentary key 6: ring plays where it was written"); key(K_S6, 0); lblk(&ph);
      CHECK(!S()->on && !lp_anch, "and let go");
      key(K_S6, 1); key(K_S6, 0); key(K_SHIFT, 1); key(K_SHIFT, 0); lenk(-2 * 1024); lblk(&ph); lenk(2 * 1024); lblk(&ph);
      lw_n = 0; CHECK(lw_pass(P2, &ph) == 0 && lp_n == 2, "off and back: empty"); key(K_S6, 1); key(K_S6, 0);
      for (int b = 0; b < 20; b++) lblk(&ph);
      CHECK(lb_dry() && !vol_ours && host_vol[0] == 20000 && host_vol[1] == 20000, "after: dry, the tracks back");
      /* the loop's bar 1 is the juggler's, also when a beat falls inside the block key 6 came on in */
      for (int b = 0; b < 200 && active; b++) lblk(&ph);
      { op1_beat_t *bt = host_beat(); bt->next = (uint32_t)(30 << 14); }
      key(K_S6, 1); key(K_S6, 0); for (int b = 0; b < 4; b++) lblk(&ph);
      CHECK(active && anchored && lp_anch && lp_x0 == bar_a, "a beat 30 samples in: the loop's bar 1 the juggler's (%d)", lp_x0 - bar_a);
      { op1_beat_t *bt = host_beat(); bt->next = 0; }
      key(K_S6, 1); key(K_S6, 0); for (int b = 0; b < 200 && active; b++) lblk(&ph); }
    printf("record: %s\n", fails > f0 ? "FAILED" : "writes, plays back, overdubs, yours on top (a third drops the oldest), orange's steps, longer in place, shorter keeps the rest for longer, off, in the juggler, tape stop, kept over key 6 (0.29); the fist turned over, the edge");

    /* ---- the pop-up (0.18, Tim's design) ---- */
    tc_echo.ptr = 0; tc_echo.size = 0;                /* no loop: the plain edge (0.24) */
    f0 = fails; transport = OP1_TAPE_PLAYING;
    const int FILL = 1, FRAME = 5, ARROW = 7, WBOX = 5;   /* the background (0.30: one line; 0.29: 22 rows), the frame and divider */
    n_lines = n_texts = 0; draw(); CHECK(n_lines == 0 && n_texts == 0, "nothing drawn when idle");
    key(K_S6, 1); idle(3); n_lines = n_texts = 0; draw();
    CHECK(strcmp(tc_label, "chop 1/16") == 0, "label %s", tc_label);
    CHECK(n_texts == 1 && strcmp(texts[0].s, "1/16") == 0 && texts[0].x == OP1_Q10(LEN_X) && texts[0].size == 11 && texts[0].align == 0,
          "chop: the length at size 11, left (%d texts)", n_texts);
    CHECK(n_lines == FILL + segs(IC_CHOP) + FRAME + ARROW + WBOX + 17 + 1 && lines[FILL].c == c_blue,
          "chop, no chops: the knife in blue, the arrow, the width box, 1/16's 17 ticks and the head (%d lines)", n_lines);
    kx(J_L8T, 1); kx(J_ORDER, 1); kx(J_ORDER, 0); kx(J_ORDER, 1); kx(J_ORDER, 0); kx(2, 1); idle(3); n_lines = n_texts = 0; draw();   /* 0.27: Order twice */
    CHECK(strcmp(tc_label, "chop 8t down") == 0 && tc_view.arrow == -1, "label %s", tc_label);
    CHECK(n_lines == FILL + segs(IC_CHOP) + FRAME + ARROW + WBOX + 13 + 1 + 1, "8t: 13 ticks, a chop, the head (%d)", n_lines);
    {                                                 /* the arrow: left, after the text, in the LFO's blue */
        const ln_t *sh = &lines[FILL + segs(IC_CHOP) + FRAME];
        const int32_t x0 = OP1_Q10(LEN_X + 5) + LEN_W[LEN_8T] * 16;
        CHECK(sh->c == c_leak && sh->x0 == x0 + OP1_Q10(11.5) && sh->x1 == x0 + OP1_Q10(3.5) && sh->y0 == sh->y1, "down: the arrow points left (%d .. %d)", sh->x0, sh->x1);
    }
    kx(J_LATCH, 1); idle(3); n_lines = n_texts = 0; draw();       /* 0.24: latch, small and blue, in line with the width box */
    CHECK(strcmp(tc_label, "chop 8t down") == 0 && tc_view.latch && n_texts == 2 && !strcmp(texts[1].s, "latch") && texts[1].size == 8 && texts[1].align == 2
          && texts[1].y == LAT_Y && texts[1].x == OP1_Q10(WARN_X) && texts[1].c == c_blue && n_lines == FILL + segs(IC_CHOP) + FRAME + ARROW + WBOX + 13 + 1 + 1,
          "latch: size 8, blue, right, at %d (%d texts, %d lines)", LAT_Y, n_texts, n_lines);
    kx(J_LATCH, 0); kx(J_LATCH, 1); kx(J_LATCH, 0); n_texts = 0; draw(); CHECK(!tc_view.latch && n_texts == 1 && S()->nchop == 1, "latch off: gone, the chop still down kept");
    {                                                 /* the width box: the part that plays */
        const int32_t keep_w = cw; cw = -CW_FULL / 4; n_lines = 0; draw();
        const ln_t *f = &lines[FILL + segs(IC_CHOP) + FRAME + ARROW];
        CHECK(strcmp(tc_label, "chop 8t down  first 75 %") == 0 && f->c == c_leak && f->x0 == OP1_Q10(W_X0) && f->x1 == OP1_Q10(W_X0) + OP1_Q10(W_X1 - W_X0) * 3 / 4,
              "first 75 %%: the fill from the left, 3/4 (%s)", tc_label);
        cw = CW_FULL / 2; n_lines = 0; draw(); f = &lines[FILL + segs(IC_CHOP) + FRAME + ARROW];
        CHECK(f->x1 == OP1_Q10(W_X1) && f->x0 == OP1_Q10(W_X1) - OP1_Q10(W_X1 - W_X0) / 2, "last 50 %%: the right half (%d .. %d)", f->x0, f->x1);
        cw = keep_w;
    }
    {                                                 /* Back: the main window mirrored, the length in our glyphs */
        static ln_t nrm[512]; snap_t *sp = &snaps[snap_i]; const uint8_t was = sp->back;
        sp->back = 0; n_lines = n_texts = 0; draw(); const int nn = n_lines, nt = n_texts; memcpy(nrm, lines, sizeof lines);
        bk_nomem = 0; sp->back = 1; n_lines = n_texts = 0; draw();
        const int pre = FILL + segs(IC_CHOP) + FRAME, g = segs(LEN_MIR[LEN_8T]);
        int same = 1, mirrored = 1, inside = 1;
        for (int i = 0; i < pre; i++) if (memcmp(&lines[i], &nrm[i], sizeof(ln_t))) same = 0;
        for (int i = pre; i < nn; i++) {
            const ln_t *m = &lines[i + g], *o = &nrm[i];
            if (m->x0 != OP1_Q10(MSUM) - o->x0 || m->x1 != OP1_Q10(MSUM) - o->x1 || m->y0 != o->y0 || m->y1 != o->y1 || m->w != o->w || m->c != o->c) mirrored = 0;
        }
        for (int i = pre; i < pre + g; i++) {
            const ln_t *m = &lines[i]; const int32_t lo = OP1_Q10(MSUM - LEN_X - 1) - LEN_W[LEN_8T] * 16, hi = OP1_Q10(MSUM - LEN_X + 1);
            if (m->c != c_text || m->x0 < lo || m->x0 > hi || m->x1 < lo || m->x1 > hi || m->y0 < OP1_Q10(LEN_Y) || m->y1 > OP1_Q10(LEN_Y + 11)) inside = 0;
        }
        CHECK(strcmp(tc_label, "chop 8t down  back") == 0 && tc_view.mirror && nt == 1 && n_texts == 0 && n_lines == nn + g,
              "back: mirrored, the length in lines (%s, %d texts, %d / %d lines)", tc_label, n_texts, n_lines, nn + g);
        CHECK(same && mirrored && inside, "back: the icon and frame as they were %d, the rest mirrored %d, the glyphs where the text mirrors to %d", same, mirrored, inside);
        bk_nomem = 1; n_lines = n_texts = 0; draw();
        CHECK(!tc_view.mirror && n_texts == 2 && strcmp(texts[1].s, "no memory") == 0 && texts[1].align == 2 && strcmp(tc_label, "chop 8t down  no memory") == 0,
              "back, no memory: not mirrored, the warning right-aligned (%s)", tc_label);
        bk_nomem = 0; lat_on = 1; sp->back = 0; n_lines = n_texts = 0; draw(); const int nl = n_lines, ntl = n_texts;   /* 0.25 (Tim): */
        sp->back = 1; n_lines = n_texts = 0; draw();  /* with Back, latch flips too, in our glyphs where its text mirrors to */
        const int gl = segs(LAT_MIR); int lin = 1;
        for (int i = pre + g; i < pre + g + gl; i++) {
            const ln_t *m = &lines[i]; const int32_t lo = OP1_Q10(MSUM - WARN_X - 1), hi = OP1_Q10(MSUM - WARN_X + 34);
            if (m->c != c_blue || m->x0 < lo || m->x0 > hi || m->x1 < lo || m->x1 > hi || m->w != OP1_Q10(2)
                || m->y0 < OP1_Q10(LAT_Y) || m->y1 < OP1_Q10(LAT_Y) || m->y0 > OP1_Q10(LAT_Y + 8) || m->y1 > OP1_Q10(LAT_Y + 8)) lin = 0;
        }
        CHECK(ntl == 2 && n_texts == 0 && n_lines == nl + g + gl && lin, "back, latch: flipped, in lines (%d texts, %d / %d lines, inside %d)", n_texts, n_lines, nl + g + gl, lin);
        bk_nomem = 1; n_lines = n_texts = 0; draw();
        CHECK(!tc_view.mirror && n_texts == 2 && !strcmp(texts[1].s, "no memory"), "back, latch, no memory: the warning, not latch (%d texts)", n_texts);
        bk_nomem = 0; lat_on = 0; sp->back = 0; sp->dbl = 1; n_lines = n_texts = 0; draw(); const int nd = n_lines;   /* 0.27: 2x, */
        const int32_t dx8 = OP1_Q10(LEN_X + 5) + LEN_W[LEN_8T] * 16 + DBL_AT[1] * 16;   /* after 8t's arrow left */
        CHECK(tc_view.dbl && n_texts == 2 && !strcmp(texts[1].s, "2x") && texts[1].x == dx8 && texts[1].y == DBL_Y   /* small, the arrow's blue */
              && texts[1].size == 8 && texts[1].align == 0 && texts[1].c == c_leak && n_lines == nn, "2x: size 8, the arrow's blue, left at %d, not %d (%d texts, %d lines; %s)", dx8, texts[1].x, n_texts, n_lines, tc_label);
        sp->back = 1; n_lines = n_texts = 0; draw();  /* with Back, flipped in our glyphs, after the arrow's */
        const int gd = segs(DBL_MIR); int din = 1;
        for (int i = pre + g + ARROW; i < pre + g + ARROW + gd; i++) {
            const ln_t *m = &lines[i]; const int32_t lo = OP1_Q10(MSUM - 12) - dx8, hi = OP1_Q10(MSUM - 0.5) - dx8;
            if (m->c != c_leak || m->x0 < lo || m->x0 > hi || m->x1 < lo || m->x1 > hi || m->w != OP1_Q10(2)
                || m->y0 < OP1_Q10(DBL_Y) || m->y1 < OP1_Q10(DBL_Y) || m->y0 > OP1_Q10(DBL_Y + 8) || m->y1 > OP1_Q10(DBL_Y + 8)) din = 0;
        }
        CHECK(n_texts == 0 && n_lines == nd + g + gd && din, "back, 2x: flipped, in lines (%d texts, %d / %d lines, inside %d)", n_texts, n_lines, nd + g + gd, din);
        {                                             /* Tim: "the alignment of the 2x is off": after every length's arrow,
                                                       * down or to the side, as far as the arrow is after the length; centred
                                                       * on the line as latch is; each place its own text slot */
            const uint8_t wl = sp->len, wo = sp->order; int at = 1, flip = 1;
            for (int ln = 0; ln < 6; ln++)
                for (int o = 0; o < 3; o++) {
                    sp->len = (uint8_t)ln; sp->order = (uint8_t)o; sp->back = 0; n_lines = n_texts = 0; draw();
                    const int32_t ax = OP1_Q10(LEN_X + 5) + LEN_W[ln] * 16, want = ax + DBL_AT[o != 0] * 16;
                    const tx_t *t = n_texts ? &texts[n_texts - 1] : 0;
                    if (!t || strcmp(t->s, "2x") || t->x != want || t->y != DBL_Y) at = 0;
                    int32_t amax = INT32_MIN;         /* the arrow's lines, just before: 2x starts past their right end */
                    for (int i = 0; i < n_lines; i++) if (lines[i].c == c_leak && lines[i].y0 < OP1_Q10(LEN_Y + 11)) {
                        const int32_t m = lines[i].x0 > lines[i].x1 ? lines[i].x0 : lines[i].x1; if (m > amax && m < want) amax = m; }
                    if (want - amax < OP1_Q10(3) || want - amax > OP1_Q10(4.5)) at = 0;   /* its ink 0.94 in: gap 3.9 .. 5.4 */
                    sp->back = 1; n_lines = n_texts = 0; draw();
                    int32_t lo = INT32_MAX, hi = INT32_MIN;   /* flipped: where the text mirrors to */
                    for (int i = pre + segs(LEN_MIR[ln]) + ARROW, e = i + segs(DBL_MIR); i < e; i++) {
                        const ln_t *m = &lines[i];
                        if (m->c != c_leak) flip = 0;
                        if (m->x0 < lo) lo = m->x0; if (m->x1 < lo) lo = m->x1; if (m->x0 > hi) hi = m->x0; if (m->x1 > hi) hi = m->x1;
                    }
                    if (hi > OP1_Q10(MSUM - 0.5) - want || lo < OP1_Q10(MSUM - 12) - want) flip = 0;
                }
            CHECK(at, "2x after every length's arrow, down and to the side, as far as the arrow is after the length");
            CHECK(flip, "back, 2x: flipped after every length's arrow");
            CHECK(2 * (DBL_Y + 0.2) + 0.93 * 8 > 2 * (LEN_Y + 0.2) + 0.93 * 11 - 1 && 2 * (DBL_Y + 0.2) + 0.93 * 8 < 2 * (LEN_Y + 0.2) + 0.93 * 11 + 1
                  && DBL_Y == LAT_Y, "2x: centred on the length's line, as latch is");
            CHECK(host_slot_moved == 0, "every text slot stays where it was first drawn (%d moved)", host_slot_moved);
            sp->len = wl; sp->order = wo;
        }
        sp->dbl = 0; sp->back = was;
    }
    key(K_SHIFT, 1); key(K_SHIFT, 0); n_lines = n_texts = 0; draw();
    CHECK(strcmp(tc_label, "fx") == 0 && n_texts == 0 && n_lines == FILL + segs(IC_PUNCH) + FRAME && lines[FILL].c == c_fx,
          "punch, nothing held: the fist only (%s, %d lines)", tc_label, n_lines);
    fxk(FX_TREM, 1); kx(22, 1); kx(20, 1); n_lines = n_texts = 0; draw();        /* Tim's mockup: tracks 1 and 3 */
    CHECK(strcmp(tc_label, "fx trem  1/8  trk 1 3") == 0, "label %s", tc_label);
    CHECK(n_texts == 2 && strcmp(texts[0].s, "trem") == 0 && texts[0].align == 0 && texts[0].size == 16 && texts[0].x == OP1_Q10(IX1 + 8)
          && strcmp(texts[1].s, "1/8") == 0 && texts[1].align == 2 && texts[1].x == OP1_Q10(VAL_X), "punch: the name left, the value right (%d texts)", n_texts);
    {
        const int q = FILL + segs(IC_PUNCH) + FRAME; int lit = 1;
        for (int t = 0; t < 4; t++) if (lines[q + t].c != (t == 0 || t == 2 ? c_blue : c_fx)) lit = 0;
        CHECK(n_lines == q + 4 && lit && lines[q].y0 < lines[q + 3].y0, "tracks 1 and 3: their squares blue, track 1 on top (%d lines)", n_lines);
    }
    fxk(FX_TREM, 0); fxk(FX_FORMANT, 1); n_lines = 0; draw();
    {
        const ln_t *b = &lines[n_lines - 1];
        CHECK(tc_view.trk == 0 && n_lines == FILL + segs(IC_PUNCH) + FRAME + 1 && b->c == c_fx && b->x0 == OP1_Q10(TR_X0) && b->x1 == OP1_Q10(TR_X1)
              && b->w == UPX(TR_Y1 - TR_Y0), "mouth: the orange bar, tracks held or not (%d lines)", n_lines);
    }
    key(K_S6, 0); fxk(FX_FORMANT, 0); kx(22, 0); kx(20, 0); kx(J_L8T, 0); kx(2, 0); idle(10);
    n_lines = 0; draw(); CHECK(n_lines == 0, "gone on release");
    printf("screen: %s\n", fails > f0 ? "FAILED" : "the pop-up follows the keys: icons, arrow, width box, Back's mirror, the punch value right, squares and bar");
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
