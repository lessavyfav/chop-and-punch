# 0.27's 2x screens: after the length's arrow, in its colour (Tim; --b adds the other place mocked, B, left of latch), from the plugin's own
# drawing (test/render_ui), in the OP-1's font. Second build (Tim: "the alignment of the 2x is off"): after each length's arrow,
# centred on the line; the first row is the first build's place (x 122, y 65), as on Tim's photo.
# Run from tapetricks/: python3 test/mock2x.py <opfont.svg> <out.png>
import os, subprocess, sys
from PIL import Image, ImageDraw
sys.path.insert(0, 'test')
import opfont_render as R, mockup_ui18 as M
def frame(font, scene, env, S, moveB=False):   # moveB: 'B' (the other place), 'old' (the first build's)
    e = dict(os.environ); e.update(env)
    out = subprocess.run(['test/render_ui', scene], capture_output=True, text=True, check=True, env=e).stdout.split('FRAME\n', 1)[1]
    f = M.Frame(font, S); M.tape_sketch(f); d = f.d
    for ln in out.splitlines():
        if ln.startswith('TEXT'):
            p = ln.split(' ', 8); xq, y, size, align = map(int, p[1:5])
            if moveB == 'old' and p[8] == '2x': xq, y = 122 * 1024, 65
            elif moveB and p[8] == '2x':            # B: right-aligned 6 left of latch's left edge, on latch's line
                xq = int((245 - R.text_width(font, 'latch', 8) - 6) * 1024); align = 2; y = 63
            R.draw_text(d, font, xq / 1024, y, size, align, p[8], tuple(map(int, p[5:8])), S); continue
        x0, y0, x1, y1, w, r, g, b, a = map(int, ln.split())
        hw = w / 1024 / R.PANEL * S / 2; X0, Y0, X1, Y1 = x0 / 1024 * S, y0 / 1024 * S, x1 / 1024 * S, y1 / 1024 * S
        if X0 == X1 or Y0 == Y1:
            box = (X0 - hw, min(Y0, Y1), X0 + hw, max(Y0, Y1)) if X0 == X1 else (min(X0, X1), Y0 - hw, max(X0, X1), Y0 + hw)
            d.rectangle((round(box[0]), round(box[1]), max(round(box[0]) + 1, round(box[2])) - 1, max(round(box[1]) + 1, round(box[3])) - 1), fill=(r, g, b))
        else:
            lw = max(1, round(2 * hw)); d.line([(X0, Y0), (X1, Y1)], fill=(r, g, b), width=lw)
            for X, Y in ((X0, Y0), (X1, Y1)): d.ellipse((X - lw / 2, Y - lw / 2, X + lw / 2, Y + lw / 2), fill=(r, g, b))
    return f.im
font = R.load_font(sys.argv[1]); S = 4
H16 = 1 << 0 | 1 << 3 | 1 << 6 | 1 << 10
H4 = 1 << 0 | 1 << 2
rows = [('before, your photo: 1/4', 'chop:2,0,0,4,%d,2,400,0,0' % H4, {'DBL': '1', 'LATCH': '1'}, 'old'),
        ('now: 1/4, as played', 'chop:2,0,0,4,%d,2,400,0,0' % H4, {'DBL': '1', 'LATCH': '1'}, False),
        ('1/16 forward', 'chop:0,1,0,16,%d,6,400,0,0' % H16, {'DBL': '1'}, False),
        ('8t backward, latch', 'chop:3,2,0,12,%d,7,657,0,0' % (1 << 0 | 1 << 4 | 1 << 7 | 1 << 9), {'DBL': '1', 'LATCH': '1'}, False),
        ('back held: flipped with it', 'chop:0,0,-16384,16,%d,6,400,1,0' % H16, {'DBL': '1', 'LATCH': '1'}, False)]
if '--b' in sys.argv:                               # 0.27's first sheet: B too (Tim chose A, in the arrow's colour)
    rows.append(('B, the other place: next to latch', 'chop:3,1,0,12,%d,7,657,0,0' % (1 << 0 | 1 << 4 | 1 << 7 | 1 << 9), {'DBL': '1', 'LATCH': '1'}, True))
C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
sheet = Image.new('RGB', (cw + 40, 20 + len(rows) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
for k, (cap, sc, env, mb) in enumerate(rows):
    y = 20 + k * (ch + 70)
    R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
    sheet.paste(frame(font, sc, env, S, mb).crop(tuple(c * S for c in C)), (20, y + 50))
sheet.save(sys.argv[2]); print(sys.argv[2])
