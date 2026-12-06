# s6's first real build, mocked up for Tim's OK before anything is built: what the tape screen shows while s6 is held,
# and the keyboard map. The stock tape screen is only sketched (dim): ours is the pop-up (op1_toast, as the probes
# show it) and the slice bar (lines from the tape `draw` hook, as hundekraft's markers draw). Text in the OP-1's own
# font (opfont_render.py, copied from design/templates/screen; the firmware's opfont.svg read at render time, never
# copied here).
#   python3 mockup_s6.py <opfont.svg> <out dir>
import os, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R

WHITE, LGREY, GREY = (255, 255, 255), (0xB0, 0xB0, 0xBC), (0x73, 0x74, 0x7F)
BLUE, GREEN, ORANGE = (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xFF, 0x5B, 0x37)
def dim(c, k=0.65): return tuple(round(v * k) for v in c)
SKETCH = dim(GREY, 0.45)                       # the stock screen, only sketched

class Frame:
    def __init__(self, font, w, h, S, bg=(0, 0, 0)):
        self.font, self.S = font, S
        self.im = Image.new('RGB', (round(w * S), round(h * S)), bg); self.d = ImageDraw.Draw(self.im)
    def text(self, x, y, size, s, col, align=0): R.draw_text(self.d, self.font, x, y, size, align, s, col, self.S)
    def width(self, s, size): return R.text_width(self.font, s, size)
    def line(self, pts, col, w=1.4): self.d.line([(x * self.S, y * self.S) for x, y in pts], fill=col, width=max(1, round(w * self.S)))
    def rect(self, x0, y0, x1, y1, fill=None, outline=None, w=1.2):
        self.d.rectangle((x0 * self.S, y0 * self.S, x1 * self.S, y1 * self.S), fill=fill,
                         outline=outline, width=max(1, round(w * self.S)) if outline else 0)
    def box(self, x0, y0, x1, y1, col, fill=None, k=2.5):
        pts = [(x0 + k, y0), (x1 - k, y0), (x1, y0 + k), (x1, y1 - k), (x1 - k, y1), (x0 + k, y1), (x0, y1 - k), (x0, y0 + k)]
        if fill: self.d.polygon([(x * self.S, y * self.S) for x, y in pts], fill=fill)
        self.line(pts + [pts[0]], col, 1.0)
    def circle(self, cx, cy, r, col, w=1.0):
        S = self.S; self.d.ellipse(((cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S), outline=col, width=max(1, round(w * S)))

def tape_sketch(f):                            # the stock tape screen, dim: two reels and four tracks
    for cx in (112, 208):
        f.circle(cx, 46, 24, SKETCH); f.circle(cx, 46, 5, SKETCH)
    for i, c in enumerate((BLUE, ORANGE, GREEN, LGREY)):
        f.line([(14, 130 + i * 4.5), (306, 130 + i * 4.5)], dim(c, 0.3), 1.0)
    f.line([(160, 122), (160, 148)], SKETCH, 1.0)     # the stock playhead

# the slice bar: one bar as 16 sixteenths, beat ticks taller; lit = what is repeating, the playhead inside it
BAR_X0, BAR_X1, BAR_Y = 24, 296, 110
def bar(f, lit, head, order=None):
    w = (BAR_X1 - BAR_X0) / 16
    for i in range(17):
        h = 5 if i % 4 == 0 else 2.5
        x = BAR_X0 + i * w; f.line([(x, BAR_Y - h), (x, BAR_Y + h)], dim(LGREY) if i % 4 == 0 else dim(GREY, 0.8), 1.2)
    a, b = lit                                  # sixteenths [a, b)
    f.rect(BAR_X0 + a * w + 1.2, BAR_Y - 2, BAR_X0 + b * w - 1.2, BAR_Y + 2, fill=LGREY)
    if order:                                   # shuffle: the beats' new order, small digits over the beat cells
        for k, n in enumerate(order):
            f.text(BAR_X0 + (k * 4 + 2) * w, BAR_Y - 15, 9, str(n), LGREY if k == order.index(order[k]) else dim(LGREY), align=1)
    x = BAR_X0 + head * w; f.line([(x, BAR_Y - 7), (x, BAR_Y + 7)], WHITE, 1.4)

def toast(f, s):                                # the pop-up as the OP-1 draws op1_toast (from Tim's photos)
    x0, y0 = 28, 60
    f.box(x0, y0, x0 + max(150, f.width(s, 11) + 20), y0 + 22, LGREY, fill=(0, 0, 0), k=0)
    f.text(x0 + 9, y0 + 6, 11, s, WHITE)

SCENES = [  # name, pop-up, lit sixteenths, playhead (sixteenths), shuffle order
    ('1-s6-held', 'repeat beat', (4, 8), 6.3, None),
    ('2-s6-16th', 'repeat 1/16', (6, 7), 6.6, None),
    ('3-s6-roll', 'roll  1/32', (6, 6.5), 6.2, None),
    ('4-s6-shuffle', 'shuffle', (8, 12), 9.5, [3, 1, 4, 2]),
]

# the keyboard: two octaves from F, 14 white and 10 black keys. Left octave: tricks (this build); right: effects (next)
WHITE_L = ['bar', '1/2', 'beat', '1/8', '1/16', '1/32', 'roll']
BLACK_L = {0: 'skip', 1: 'shuffle', 2: '8t', 4: '16t', 5: '6/8'}     # black key after white key n (F# G# A# C# D#)
WHITE_R = ['close', 'thin', 'wah', 'gate', 'pump', 'crunch', 'grit']
BLACK_R = {0: 'ring', 1: 'sway', 2: 'tilt', 4: 'lift', 5: 'throw'}

def keyboard(font, S):
    KW, KH, BW, BH, X0, Y0 = 50, 92, 40, 52, 12, 46
    f = Frame(font, 14 * KW + 2 * X0, Y0 + KH + 30, S, bg=(0x10, 0x10, 0x12))
    f.text(X0, 8, 12, 'hold s6 + a key', WHITE)
    f.text(X0, Y0 - 14, 9, 'tricks  this build', LGREY)
    f.text(X0 + 7 * KW, Y0 - 14, 9, 'effects  next build', dim(LGREY, 0.5))
    for oct_, (wl, bl) in enumerate(((WHITE_L, BLACK_L), (WHITE_R, BLACK_R))):
        lit = oct_ == 0
        for i, name in enumerate(wl):
            x = X0 + (oct_ * 7 + i) * KW
            f.rect(x + 1, Y0, x + KW - 1, Y0 + KH, fill=(0xD8, 0xD8, 0xDC) if lit else (0x5A, 0x5A, 0x60))
            f.text(x + KW / 2, Y0 + KH - 15, 9 if len(name) < 6 else 8, name, (0x18, 0x18, 0x1C), align=1)
        for n, name in bl.items():
            x = X0 + (oct_ * 7 + n + 1) * KW - BW / 2
            f.rect(x, Y0, x + BW, Y0 + BH, fill=(0x22, 0x22, 0x26) if lit else (0x2A, 0x2A, 0x2E), outline=(0x55, 0x55, 0x5C), w=0.6)
            f.text(x + BW / 2, Y0 + BH - 13, 7 if len(name) > 6 else 8, name, LGREY if lit else dim(LGREY, 0.5), align=1)
    f.text(X0, Y0 + KH + 12, 9, 's6 alone  repeat beat       let go  back in time', dim(LGREY))
    return f.im

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    S = 4
    ims = []
    for name, pop, lit, head, order in SCENES:
        f = Frame(font, 320, 160, S); tape_sketch(f); bar(f, lit, head, order); toast(f, pop)
        f.im.save(os.path.join(out, name + '.png')); ims.append(f.im)
    sheet = Image.new('RGB', (2 * 1280 + 40, 2 * 640 + 40), (0x10, 0x10, 0x12))
    for k, im in enumerate(ims): sheet.paste(im, (10 + (k % 2) * 1300, 10 + (k // 2) * 660))
    sheet.save(os.path.join(out, 's6-screens.png'))
    keyboard(font, 3).save(os.path.join(out, 's6-keys.png'))

if __name__ == '__main__': main()
