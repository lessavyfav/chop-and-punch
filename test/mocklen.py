# 0.27 (Tim: "When changing the FX loop length we need some user feedback other than the line. On screen it should say
# OFF (zero bars) 1 BAR, 2 BAR, etc"; then "keep the BAR consistently placed, so when it's 1 BAR the S goes away but
# the type doesnt re-rag"; then "this green arrow is part of the stock UI, maybe we use it in the orange like this comp"):
# the loop sign in the name's place. FX mode, nothing held, orange pushed and turned, as the code draws it
#   python3 test/mocklen.py <opfont.svg> <out.png>      (from tapetricks/, after building test/render_ui)
import sys
sys.path.insert(0, 'test')
from PIL import Image, ImageDraw
import opfont_render as R, mockup_ui18 as M
from render_ui import frame
font = R.load_font(sys.argv[1]); S = 4
rows = [('now: the bars on the edge only', 'LOOP=2,1500,0,0|punch-5'),
        ('pushed and turned: 1 bar', 'LOOP=1,1500,0,0;LEN=1|punch-5'),
        ('2 bars: bar stays put, the s comes and goes', 'LOOP=2,1500,0,0;LEN=2|punch-5'),
        ('4 bars', 'LOOP=4,1500,0,0;LEN=4|punch-5'),
        ('all the way down: off', 'LOOP=0,0,0,0;LEN=0|punch-5')]
C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
sheet = Image.new('RGB', (cw + 40, 20 + len(rows) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
for k, (cap, sc) in enumerate(rows):
    y = 20 + k * (ch + 70)
    R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
    sheet.paste(frame(font, sc, S).crop(tuple(c * S for c in C)), (20, y + 50))
sheet.save(sys.argv[2]); print(sys.argv[2])
