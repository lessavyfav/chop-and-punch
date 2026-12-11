# Writes chopunch/tc_ui.h, the pop-up's drawn shapes (0.18, Tim's design):
#   - IC_CHOP, IC_PUNCH: Tim's icons (test/icons/chop.svg the knife, punch.svg the fist) as polylines in the little
#     window, 30 units on their long side, centred on (50, 78);
#   - LEN_W: each chop length's width in the OP-1's font at size 11 (the text model), for the arrow after it;
#   - LEN_MIR: each length written with lines, for Back's mirror (R246's text can't be mirrored). The glyphs (1 / 4 6
#     8 T) are our own construction, lines and arcs in the font's ink boxes, placed by the text model; tc_draw
#     mirrors them about the main window's middle.
#   - LAT_MIR (0.25, Tim: "latch needs to reverse as well, it should be like the whole pallet thing flips"): "latch"
#     the same way (L A T C H), at its own place (size 8, right-aligned at chopunch.c's WARN_X, LAT_Y).
#   - DBL_MIR (0.27): "2x" the same way (2 X), size 8 at chopunch.c's DBL_Y, its x from 0 (tc_draw adds its place);
#   - IC_LOOP (0.27, Tim: "this green arrow is part of the stock UI, maybe we use it in the orange like this comp"): the
#     tape screen's loop sign in our own lines, in the name's place (size 16 caps' height), for the loop's length;
#   - DBL_AT (0.27): where "2x" starts after the arrow's left edge, down or to the side: as far after the arrow's ink as the
#     arrow is after the length's (Tim: "the alignment of the 2x is off").
# Numbers: screen units x 64 (int16). A polyline is its point count, then x y pairs; 0 ends the list.
# The font (opfont.svg) is only read here for the model's widths, never copied:
#   python3 test/gen_ui.py <opfont.svg>             (from tapetricks/; writes chopunch/tc_ui.h)
#   python3 test/gen_ui.py <opfont.svg> --check DIR (also an overlay of our glyphs on the font's)
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import svgicon

HERE = os.path.dirname(os.path.abspath(__file__))
LENS = ['1/16', '1/8', '1/4', '8t', '4t', '16t']          # chopunch.c LEN_NAME
TX, TY, SIZE = 80, 62, 11                                  # the length's text: x, y, size (chopunch.c LEN_X, LEN_Y)
LAT = ('latch', 245, 63, 8)                                # 0.25: "latch": right-aligned at x (WARN_X), y (LAT_Y), size
DBL = ('2x', 0, 63, 8)                                     # 0.27: "2x": left at x (0: tc_draw adds DBL_AT), y (DBL_Y), size
ARROW_INK = (6.8, 11.5)                                    # chopunch.c tc_arrow: its ink's right end after its left edge, down / side
ICON_C, ICON_S = (50, 78), 30
NAME = (80, 70, 16)                                        # chopunch.c: the name's x (IX1 + 8), NAME_Y, size

def loop_icon():
    """0.27: the stock tape screen's loop sign (a rounded box open on top, an arrowhead pointing left at the gap), our own
    lines, proportions from Tim's photo of it; its box from the name's first stroke, as tall as the caps. A pill, its ends
    half circles (Tim: "too square. Please check the reference where it's got more of a pill shape")"""
    x, y, size = NAME; x0 = x + R.TXT_DX(size); yt = y + R.TXT_DY; H = 0.93 * size; yb = yt + H
    W = 2.75 * H; x1 = x0 + W; r = 0.5 * H                 # the photo: 2.75 wide as tall; the ends round
    gap, tip, back, hh = x0 + 0.26 * W, x0 + 0.36 * W, x0 + 0.56 * W, 0.29 * H
    box = [(gap, yt)] + arc(x0 + r, yt + r, r, r, 270, 90, 16) + arc(x1 - r, yt + r, r, r, 90, -90, 16) + [(back, yt)]
    head, k = [], 0                                        # the head filled in upright strokes, its tip a stroke's half in
    a = tip + 0.5 * R.TXT_W; n = 12
    for i in range(n + 1):
        u = a + (back - a) * i / n; h = hh * (u - tip) / (back - tip) - 0.5 * R.TXT_W
        if h > 0.05: head.append([(u, yt - h), (u, yt + h)])
    return [box] + head

def arc(cx, cy, rx, ry, a0, a1, n):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

def glyph(ch, x, y, W, H):
    """our own strokes for ch in the ink box x .. x + W, y .. y + H (screen units, y down)"""
    P = lambda pts: [(x + u * W, y + v * H) for u, v in pts]
    if ch == '1': return [P([(0, 0), (0, 1)])]
    if ch == '/': return [P([(1, 0), (0, 1)])]
    if ch == '4': return [P([(0.78, 1), (0.78, 0), (0, 0.69), (1, 0.69)])]
    if ch == 't': return [P([(0, 0), (1, 0)]), P([(0.5, 0), (0.5, 1)])]
    if ch == 'l': return [P([(0, 0), (0, 1), (1, 1)])]                       # 0.25: latch's
    if ch == 'a': return [P([(0, 1), (0.46, 0), (0.54, 0), (1, 1)]), P([(0.17, 0.65), (0.83, 0.65)])]
    if ch == 'h': return [P([(0, 0), (0, 1)]), P([(1, 0), (1, 1)]), P([(0, 0.5), (1, 0.5)])]
    if ch == 'x': return [P([(0, 0), (1, 1)]), P([(1, 0), (0, 1)])]           # 0.27: 2x's
    if ch == '2':                                                            # a half-oval cap, on round into the diagonal
        return [arc(x + W / 2, y + 0.25 * H, W / 2, 0.25 * H, 180, 400, 12) + P([(0, 1), (1, 1)])]
    r = W / 2
    if ch == 'c':                                                            # a stadium open on the right
        return [arc(x + r, y + r, r, r, 345, 180, 8) + arc(x + r, y + H - r, r, r, 180, 15, 8)]
    if ch == '6':
        bowl = arc(x + r, y + H - r, r, r, 0, 360, 16)
        hook = arc(x + r, y + r, r, r, 365, 180, 9) + [(x, y + H - r)]
        return [bowl, hook]
    if ch == '8':
        t = 0.46 * H
        return [arc(x + r, y + t / 2, 0.44 * W, t / 2, 0, 360, 14), arc(x + r, y + t + (H - t) / 2, r, (H - t) / 2, 0, 360, 16)]
    raise ValueError(ch)

def layout(font, s, tx=TX, ty=TY, size=SIZE, align=0):
    """our glyphs for s where the OP-1 draws its text at (tx, ty) (align 2: right of it), as the text model places them"""
    k = size / R.EM; H = 0.93 * size; y = ty + R.TXT_DY; out = []
    pen = tx + R.TXT_DX(size) - (R.text_width(font, s, size) if align == 2 else 0)
    for j, ch in enumerate(s):
        if j: pen += R.kern(s[j - 1], ch)
        out += glyph(ch, pen, y, font[ch][1] * k, H)
        pen += R.advance(font, ch, size)
    return out

def ink_right(font, s, tx=TX, size=SIZE):
    """where the text model's last stroke of s ends, drawn left at tx"""
    k = size / R.EM; pen = tx + R.TXT_DX(size); r = pen
    for j, ch in enumerate(s):
        if j: pen += R.kern(s[j - 1], ch)
        r = pen + font[ch][1] * k; pen += R.advance(font, ch, size)
    return r

def dbl_at(font):
    """0.27: "2x"'s x after the arrow's left edge, down and to the side (screen units)"""
    gap = TX + 5 + q6(R.text_width(font, LENS[0], SIZE)) / 64 - ink_right(font, LENS[0])   # the length's ink to the arrow
    return [a + gap - R.TXT_DX(DBL[3]) for a in ARROW_INK]

def q6(v): return int(round(v * 64))
def emit(name, polys):
    vals = []
    for p in polys: vals += [len(p)] + [q6(c) for pt in p for c in pt]
    vals.append(0)
    rows = [', '.join(str(v) for v in vals[i:i + 16]) for i in range(0, len(vals), 16)]
    return 'static const int16_t %s[%d] = {\n    %s };\n' % (name, len(vals), ',\n    '.join(rows)), sum(len(p) - 1 for p in polys)

def main():
    font = R.load_font(sys.argv[1])
    icons = {k: svgicon.fit(svgicon.load(os.path.join(HERE, 'icons', k + '.svg')), *ICON_C, ICON_S) for k in ('chop', 'punch')}
    out = ['/* tapechop 0.18: the pop-up\'s drawn shapes, written by test/gen_ui.py (don\'t edit): Tim\'s icons, the chop lengths\'\n'
           ' * widths at size 11 (the text model) and the lengths in our own line glyphs for Back\'s mirror. Screen units x 64;\n'
           ' * a polyline is its point count, then x y pairs; 0 ends the list. */\n']
    for k, nm in (('chop', 'IC_CHOP'), ('punch', 'IC_PUNCH')):
        txt, n = emit(nm, icons[k]); out.append(txt); print('%s: %d segments' % (nm, n))
    out.append('static const int16_t LEN_W[6] = { %s };   /* %s */\n' % (', '.join(str(q6(R.text_width(font, s, SIZE))) for s in LENS), ' '.join(LENS)))
    mirs = []
    for i, s in enumerate(LENS):
        txt, n = emit('LEN_MIR_%d' % i, layout(font, s)); out.append(txt); mirs.append('LEN_MIR_%d' % i); print('%s: %d segments' % (s, n))
    out.append('static const int16_t *const LEN_MIR[6] = { %s };\n' % ', '.join(mirs))
    txt, n = emit('LAT_MIR', layout(font, LAT[0], *LAT[1:], align=2)); out.append(txt); print('latch: %d segments' % n)
    txt, n = emit('DBL_MIR', layout(font, DBL[0], *DBL[1:])); out.append(txt); print('2x: %d segments' % n)
    txt, n = emit('IC_LOOP', loop_icon()); out.append(txt); print('loop sign: %d segments' % n)
    at = dbl_at(font); out.append('static const int16_t DBL_AT[2] = { %s };   /* 2x after the arrow: down, side */\n' % ', '.join(str(q6(a)) for a in at))
    print('2x after the arrow: %.2f down, %.2f side' % tuple(at))
    # 0.27 (Tim: "keep the BAR consistently placed, so when it's 1 BAR the S goes away but the type doesnt re-rag"): the
    # loop's length as "2 bars" right-aligned at the value's x would put it; the number right-aligned that far back, "bar"
    # or "bars" from where "bars" starts (size 16)
    lp = (R.text_width(font, ' bars', 16) + R.TXT_GAP, R.text_width(font, 'bars', 16))
    out.append('static const int16_t LPB_AT[2] = { %s };   /* the loop\'s length: back from the value\'s x, the number\'s right, "bar"\'s left */\n' % ', '.join(str(q6(a)) for a in lp))
    print('the length: number to %.2f, bar from %.2f back' % lp)
    open(os.path.join(HERE, '..', 'chopunch', 'tc_ui.h'), 'w').write(''.join(out))
    print('wrote chopunch/tc_ui.h')
    if '--check' in sys.argv:                              # the font's glyphs in grey, ours in orange on top
        from PIL import Image, ImageDraw
        S = 24; d_ = sys.argv[sys.argv.index('--check') + 1]; os.makedirs(d_, exist_ok=True)
        im = Image.new('RGB', (40 * S, 8 * 14 * S), (0, 0, 0)); d = ImageDraw.Draw(im)
        for i, s in enumerate(LENS):
            oy = i * 14 - TY + 2
            R.draw_text(d, font, TX - 76, TY + oy, SIZE, 0, s, (90, 90, 96), S)
            for p in layout(font, s):
                d.line([((x - 76) * S, (y + oy) * S) for x, y in p], fill=(255, 91, 55), width=max(1, S // 4))
        t, lx, ly, ls = LAT; oy = 6 * 14 - ly + 2; ox = lx - 36    # latch's, 0.25
        R.draw_text(d, font, lx - ox, ly + oy, ls, 2, t, (90, 90, 96), S)
        for p in layout(font, t, lx, ly, ls, 2):
            d.line([((x - ox) * S, (y + oy) * S) for x, y in p], fill=(255, 91, 55), width=max(1, S // 4))
        t, lx, ly, ls = DBL; oy = 7 * 14 - ly + 2; ox = lx - 4      # 2x's, 0.27 (at x 0, so 4 in)
        R.draw_text(d, font, lx - ox, ly + oy, ls, 0, t, (90, 90, 96), S)
        for p in layout(font, t, lx, ly, ls):
            d.line([((x - ox) * S, (y + oy) * S) for x, y in p], fill=(255, 91, 55), width=max(1, S // 4))
        im.save(os.path.join(d_, 'glyph-check.png')); print(os.path.join(d_, 'glyph-check.png'))

if __name__ == '__main__': main()
