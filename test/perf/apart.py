# apart.py SRC OUT [old]: an analysis copy, each effect's loop in its own noinline function (fxl_FX_*), the run functions
# noinline. "old": the 0.18 source, given 0.19's per-effect loops first (with 0.18's maths), so the two compare loop by loop
import sys, re
s = open(sys.argv[1]).read(); old = len(sys.argv) > 3
if old:
    s = s.replace('static void fx_sample(int f,', 'static inline __attribute__((always_inline)) void fx_sample(const int f,')
    loop = '''static inline __attribute__((always_inline)) void fx_loop(const int f, int32_t fq, int32_t aux, int32_t a0, int32_t a1, int32_t b0, int32_t b1, int32_t w0)
{
    for (int i = 0; i < 64; i++) {
        int32_t l = OUT_L[i], r = OUT_R[i];
        if (fx_level(f) || f == FX_SWAY || f == FX_WOBBLE) { aux = a0 + (((a1 - a0) * i) >> 6); fq = b0 + (((b1 - b0) * i) >> 6); }
        fx_sample(f, &l, &r, fq, aux);
        const int32_t dl = OUT_L[i], dr = OUT_R[i];
        OUT_L[i] = (int16_t)(dl + (((sat16(l) - dl) * w0) >> 15));
        OUT_R[i] = (int16_t)(dr + (((sat16(r) - dr) * w0) >> 15));
    }
}
static void fx_block(int32_t adv)
{'''
    s = s.replace('static void fx_block(int32_t adv)\n{', loop, 1)
    a = s.index('    const int32_t w0 = wet;\n    for (int i = 0; i < 64; i++) {'); b = s.index('    fx_t += 64;\n}', a)
    s = s[:a] + '''    switch (fx_cur) {
#define FXL(F) case F: fx_loop(F, fq, aux, a0, a1, b0, b1, wet); break;
    FXL(FX_CLOSE) FXL(FX_THIN) FXL(FX_FILTER) FXL(FX_SIX) FXL(FX_WAH) FXL(FX_PHASE) FXL(FX_GATE) FXL(FX_PUMP)
    FXL(FX_TREM) FXL(FX_FADE) FXL(FX_GRIT) FXL(FX_RING) FXL(FX_COMB) FXL(FX_SWAY) FXL(FX_WOBBLE) FXL(FX_PITCH)
#undef FXL
    }
''' + s[b:]
FX = 'FX_CLOSE FX_THIN FX_FILTER FX_SIX FX_WAH FX_PHASE FX_GATE FX_PUMP FX_TREM FX_FADE FX_GRIT FX_RING FX_COMB FX_SWAY FX_WOBBLE FX_PITCH'.split()
wr = ''.join('static __attribute__((noinline)) void fxl_%s(int32_t fq, int32_t aux, int32_t a0, int32_t a1, int32_t b0, int32_t b1, int32_t w0) { fx_loop(%s, fq, aux, a0, a1, b0, b1, w0); }\n' % (f, f) for f in FX)
s = s.replace('static void fx_block(int32_t adv)\n{', wr + 'static void fx_block(int32_t adv)\n{', 1)
s = s.replace('#define FXL(F) case F: fx_loop(F, fq, aux, a0, a1, b0, b1, wet); break;', '#define FXL(F) case F: fxl_##F(fq, aux, a0, a1, b0, b1, wet); break;')
for fn in ('crunch_run', 'formant_run', 'echo_run', 'ghost_run', 'bounce_run', 'back_run', 'width_run', 'chop_block'):
    s, n = re.subn(r'static void %s\(' % fn, 'static __attribute__((noinline)) void %s(' % fn, s); assert n == 1, fn
open(sys.argv[2], 'w').write(s)
