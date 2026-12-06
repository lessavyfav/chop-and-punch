# the two-effect pop-up, options A and B (a mockup: a scratch copy of Chop And Punch's own tc_draw, in the OP-1's font)
import os, sys
from PIL import Image, ImageDraw
T = sys.argv[1]; sys.path.insert(0, os.path.join(T, 'test'))
import opfont_render as R, mockup_ui18 as M, render_ui as U
font = R.load_font(sys.argv[2]); out = sys.argv[3]; S = 4
ROWS = [('1. Ghost held, then Mouth: orange turns Mouth', (16, 3, 20, 24, 0)),
        ('2. then Echo: Ghost drops out, orange turns Echo', (20, 24, 19, 2, 0)),
        ('3. Filter, then Gate on tracks 1 and 4', (4, 8, 6, 1, 9))]
COLS = [(1, 'A  two rows: the newest below, in orange'), (2, 'B  the newest as now, the older small under it')]
C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
W = 40 + len(COLS) * (cw + 30); H = 120 + len(ROWS) * (ch + 70)
sheet = Image.new('RGB', (W, H), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
R.draw_text(d, font, 20 / 3, 16 / 3, 14, 0, 'CHOP AND PUNCH  TWO EFFECTS (MOCKUP)', M.WHITE, 3)
for j, (lay, cap) in enumerate(COLS):
    x = 20 + j * (cw + 30)
    R.draw_text(d, font, x / 3, 66 / 3, 11, 0, cap, M.WHITE, 3)
    for i, (rcap, (f1, k1, f2, k2, tr)) in enumerate(ROWS):
        y = 120 + i * (ch + 70)
        if j == 0: R.draw_text(d, font, 20 / 3, (y + 4) / 3, 11, 0, rcap, M.LGREY, 3)
        im = U.frame(font, 'two:%d,%d,%d,%d,%d,%d' % (lay, f1, k1, f2, k2, tr), S)
        im.save(os.path.join(out, 'two-%s-%d.png' % ('ab'[j], i + 1)))
        sheet.paste(im.crop(tuple(c * S for c in C)), (x, y + 44))
sheet.save(os.path.join(out, 'two-effects-mockup.png')); print(os.path.join(out, 'two-effects-mockup.png'))
