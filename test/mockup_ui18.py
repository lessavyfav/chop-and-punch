# The pop-up's new look (Tim, after 0.17, from his mockups), for his OK before it's built: a little window on the left
# with an icon (his SVGs: the butcher's knife for chop, the fist for punch, i.e. FX), the main window on the right.
#   Punch: the effect's name and its orange value (right-aligned, Tim), nothing else written. Far right, an orange bar (a master effect) or
#   4 orange squares (one with track options), top to bottom tracks 1 to 4; a held track's square turns blue.
#   Chop: the knife in the UI blue; the length, then an arrow in the LFO's darker blue (down: the press order, right: Up, left: Down); top right
#   a box for the width (light grey outline = the whole chop, dark blue = the part that plays); the chop bar below.
#   With Back held, the main window is drawn mirrored.
# Renames: formant = mouth, close = thick, throw = echo. Text in the OP-1's own font (opfont_render.py; the
# firmware's opfont.svg read at render time, never copied here).
#   python3 mockup_ui18.py <opfont.svg> <out dir>
import os, sys
from PIL import Image, ImageDraw, ImageOps
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import svgicon

HERE = os.path.dirname(os.path.abspath(__file__))
WHITE, LGREY, GREY = (255, 255, 255), (0xB0, 0xB0, 0xBC), (0x73, 0x74, 0x7F)
BLUE, GREEN, ORANGE = (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xFF, 0x5B, 0x37)
LEAK = (0x36, 0x4B, 0x92)                      # the darker blue inside Heaven's Gates' LFO (hl_screen.c C_LEAK)
TICK, DIMC = (0x4B, 0x4B, 0x53), (0x60, 0x60, 0x68)   # chopunch.c's c_tick, c_dim
def dim(c, k=0.65): return tuple(round(v * k) for v in c)
SKETCH = dim(GREY, 0.45)

# the pop-up, screen units (chopunch.c: PX0 PX1 PY0 PY1)
PX0, PX1, PY0, PY1 = 28, 292, 56, 100
IX1 = PX0 + (PY1 - PY0)                        # the little window is square: 28 .. 72
MX0, MX1 = IX1, PX1                            # the main window: 72 .. 292, mirrored about 182
ICON_C, ICON_S = ((PX0 + IX1) / 2, (PY0 + PY1) / 2), 30
# punch
P_SIZE = 16; P_Y = (PY0 + PY1) / 2 - 0.93 * P_SIZE / 2; P_NX = MX0 + 8
TR_X0, TR_X1, TR_Y0, TR_Y1 = 279, 285, 63, 93  # the bar / the 4 squares
P_VR = TR_X0 - 6                               # the value: right-aligned here (Tim)
# chop
C_SIZE, C_Y = 11, 62
W_X0, W_X1, W_Y0, W_Y1 = 251, 285, 62, 72      # the width box
BAR_X0, BAR_X1, BAR_Y = MX0 + 8, MX1 - 8, 89

class Frame:
    def __init__(self, font, S):
        self.font, self.S = font, S
        self.im = Image.new('RGB', (320 * S, 160 * S), (0, 0, 0)); self.d = ImageDraw.Draw(self.im)
    def text(self, x, y, size, s, col, align=0): R.draw_text(self.d, self.font, x, y, size, align, s, col, self.S)
    def width(self, s, size): return R.text_width(self.font, s, size)
    def line(self, pts, col, w=1.4):
        S = self.S; self.d.line([(x * S, y * S) for x, y in pts], fill=col, width=max(1, round(w * S)), joint='curve')
        r = w * S / 2
        for x, y in (pts[0], pts[-1]): self.d.ellipse((x * S - r, y * S - r, x * S + r, y * S + r), fill=col)
    def rect(self, x0, y0, x1, y1, fill=None, outline=None, w=1.0):
        S = self.S
        if fill: self.d.rectangle((x0 * S, y0 * S, x1 * S, y1 * S), fill=fill)
        if outline: self.line([(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)], outline, w)
    def poly(self, pts, col): self.d.polygon([(x * self.S, y * self.S) for x, y in pts], fill=col)
    def circle(self, cx, cy, r, col, w=1.0):
        S = self.S; self.d.ellipse(((cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S), outline=col, width=max(1, round(w * S)))

def tape_sketch(f):                            # the stock tape screen, dim, behind the pop-up
    for cx in (112, 208):
        f.circle(cx, 46, 24, SKETCH); f.circle(cx, 46, 5, SKETCH)
    for i, c in enumerate((BLUE, ORANGE, GREEN, LGREY)):
        f.line([(14, 130 + i * 4.5), (306, 130 + i * 4.5)], dim(c, 0.3), 1.0)
    f.line([(160, 122), (160, 148)], SKETCH, 1.0)

ICONS = {k: svgicon.fit(svgicon.load(os.path.join(HERE, 'icons', k + '.svg')), *ICON_C, ICON_S) for k in ('chop', 'punch')}

def panel(f, icon, col):
    f.rect(PX0, PY0, PX1, PY1, fill=(0, 0, 0))
    for poly in ICONS[icon]: f.line(poly, col, 1.4)
    f.rect(PX0, PY0, PX1, PY1, outline=LGREY)
    f.line([(IX1, PY0), (IX1, PY1)], LGREY, 1.0)

def punch(f, name, value, tracks):             # tracks: None = a master effect; else the held ones, e.g. {1, 3}
    panel(f, 'punch', ORANGE)
    f.text(P_NX, P_Y, P_SIZE, name, ORANGE)
    f.text(P_VR, P_Y, P_SIZE, value, ORANGE, 2)
    if tracks is None: f.rect(TR_X0, TR_Y0, TR_X1, TR_Y1, fill=ORANGE)
    else:
        h = (TR_Y1 - TR_Y0 - 3 * 2.5) / 4
        for t in range(4):
            y = TR_Y0 + t * (h + 2.5); f.rect(TR_X0, y, TR_X1, y + h, fill=BLUE if t + 1 in tracks else ORANGE)

def arrow(f, x, way):                          # x: its left edge; 0 down, 1 right (Up), -1 left (Down)
    if way == 0:
        a = x + 3.5; f.line([(a, C_Y + 0.5), (a, C_Y + 6.5)], LEAK, 1.6)
        f.poly([(a - 3.6, C_Y + 5.8), (a + 3.6, C_Y + 5.8), (a, C_Y + 10.2)], LEAK)
        return
    y = C_Y + 5.1; L = 11.5
    x0, x1 = (x, x + L) if way > 0 else (x + L, x)
    f.line([(x0, y), (x1 - 3.5 * way, y)], LEAK, 1.6)
    f.poly([(x1 - 4.4 * way, y - 3.6), (x1 - 4.4 * way, y + 3.6), (x1, y)], LEAK)

def chop(f, length, way, width, n, held, play, head, back=False):
    """width: -1 .. 1, as cw: < 0 the first part plays, > 0 the last, 0 whole; fraction cut"""
    panel(f, 'chop', BLUE)              # the knife in the UI blue (Tim: "for fun")
    f.text(MX0 + 8, C_Y, C_SIZE, length, WHITE)
    arrow(f, MX0 + 8 + f.width(length, C_SIZE) + 5, way)
    keep = 1 - abs(width); w = W_X1 - W_X0
    a, b = (W_X0, W_X0 + w * keep) if width <= 0 else (W_X1 - w * keep, W_X1)
    f.rect(a, W_Y0, b, W_Y1, fill=LEAK)
    f.rect(W_X0, W_Y0, W_X1, W_Y1, outline=LGREY)
    W = BAR_X1 - BAR_X0
    for i in range(n + 1):
        x = BAR_X0 + W * i / n; f.line([(x, BAR_Y - 3), (x, BAR_Y + 3)], TICK, 1.2)
    for c in sorted(set(held) | {play}):
        xa, xb = BAR_X0 + W * c / n + 1.5, BAR_X0 + W * (c + 1) / n - 1.5
        f.line([(xa, BAR_Y), (xb, BAR_Y)], LGREY if c == play else DIMC, 4)
    x = BAR_X0 + W * head; f.line([(x, BAR_Y - 6), (x, BAR_Y + 6)], WHITE, 1.4)
    if back:                                   # the main window, mirrored about its middle
        S = f.S; box = ((MX0 + 1) * S, (PY0 + 1) * S, (MX1 - 1) * S, (PY1 - 1) * S)
        f.im.paste(ImageOps.mirror(f.im.crop(box)), box[:2])

PUNCH = [
    ('punch-1-master', 'a master effect: the orange bar', 'mouth', 'ee', None),
    ('punch-2-master', 'the widest value', 'echo', '1/8 dotted', None),
    ('punch-3-tracks', 'track options, none held: on the master', 'gate', '1/16', set()),
    ('punch-4-tracks', 'tracks 1 and 3 held', 'gate', '1/16', {1, 3}),
]
CHOP = [  # length, arrow, width, chops in the bar, held, playing, head (0 .. 1), back
    ('chop-1', 'press order, the first 75 %', '1/16', 0, -0.25, 16, [2, 5, 9], 5, 5.6 / 16, False),
    ('chop-2', 'up, whole', '1/8', 1, 0, 8, [1, 3, 6], 3, 3.4 / 8, False),
    ('chop-3', 'down, the last 50 %', '8t', -1, 0.5, 12, [2, 7, 10], 7, 7.7 / 12, False),
    ('chop-4', 'back held: mirrored', '1/16', 0, -0.25, 16, [2, 5, 9], 5, 5.6 / 16, True),
]
CROP = (16, 44, 304, 112)

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    S = 4
    names = ['gate', 'trem', 'fade', 'sway', 'filter', 'thick', 'thin', 'wah', 'mouth', 'phase', 'comb', 'wobble', 'ring',
             'pitch', 'crunch', 'grit', '6/8', 'bounce', 'ghost', 'echo']
    values = ['1/8 dotted', '1/4 dotted', 'hp 2.5 khz', 'lp 120 hz', 'hp 12 khz', '1.2 khz', '4 beats', '1/2 beat', '8 bars',
              'straight', 'x1.75', '+15 db', 'no memory', 'too slow', '1 bar']
    wn = max((R.text_width(font, s, P_SIZE), s) for s in names); wv = max((R.text_width(font, s, P_SIZE), s) for s in values)
    print('punch: widest name %.1f (%s) ends at %.1f; widest value %.1f (%s) starts at %.1f (bar at %d)' %
          (wn[0], wn[1], P_NX + wn[0], wv[0], wv[1], P_VR - wv[0], TR_X0))
    for s in ['1/16', '1/8', '1/4', '8t', '4t', '16t']: print('chop %-4s %.1f' % (s, R.text_width(font, s, C_SIZE)))
    tiles = []
    for name, cap, n, v, tr in PUNCH:
        f = Frame(font, S); tape_sketch(f); punch(f, n, v, tr); f.im.save(os.path.join(out, name + '.png')); tiles.append((cap, f.im))
    for name, cap, *a in CHOP:
        f = Frame(font, S); tape_sketch(f); chop(f, *a); f.im.save(os.path.join(out, name + '.png')); tiles.append((cap, f.im))
    cw, ch = (CROP[2] - CROP[0]) * S, (CROP[3] - CROP[1]) * S
    for title, part, fn in (('PUNCH', tiles[:4], 'ui-punch.png'), ('CHOP', tiles[4:], 'ui-chop.png')):
        sheet = Image.new('RGB', (cw + 40, 70 + len(part) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
        R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, title, WHITE, 3)
        for k, (cap, im) in enumerate(part):
            y = 70 + k * (ch + 70)
            R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, LGREY, 3)
            sheet.paste(im.crop(tuple(c * S for c in CROP)), (20, y + 50))
        sheet.save(os.path.join(out, fn)); print(os.path.join(out, fn))

if __name__ == '__main__': main()
