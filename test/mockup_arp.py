# Tim's slice arp for s6 (2026-12-05), mocked up for his OK: the keyboard map and the tape screen while it plays.
# Rev 2 (his answers): a second mode on Shift + s6; the top 8 are A 1/8, A# back, B 1/4, C 8t, C# up, D 4t, D# down, E new bar.
# 0.4 (Tim): the chops refresh every bar on their own, so New bar is gone; high E is 16t.
# 0.5 (Tim): the juggler is on Shift (s6 alone is FX), and the lengths latch.
# 0.6 (Tim): the juggler is back on s6, FX on Shift; s6 latches on a tap (hold it: momentary; s6 again: off).
# Same style and renderer as mockup_s6.py (the OP-1 font read from --font at render time, never copied here).
#   python3 mockup_arp.py <opfont.svg> <out dir>
import os, sys
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from mockup_s6 import Frame, tape_sketch, toast, dim, WHITE, LGREY, GREY, BLUE, ORANGE

# 24 keys from low F: index 0..15 slices, 16..23 lengths. White / black by pitch class (F = 0).
BLACK_PC = {1, 3, 5, 8, 10}
LEN = {16: '1/8', 17: 'back', 18: '1/4', 19: '8t', 20: 'up', 21: '4t', 22: 'down', 23: '16t'}
MODS = {17, 20, 22}                            # not lengths: drawn orange

def keyboard(font, S):
    KW, KH, BW, BH, X0, Y0 = 50, 100, 40, 58, 12, 46
    whites = [i for i in range(24) if i % 12 not in BLACK_PC]
    f = Frame(font, len(whites) * KW + 2 * X0, Y0 + KH + 32, S, bg=(0x10, 0x10, 0x12))
    f.text(X0, 8, 12, 's6  chop juggler     tap  latch   hold  momentary   s6 again  off', WHITE)
    f.text(X0, Y0 - 14, 9, 'slices  big 1/16   small 1/8', LGREY)
    wx = {}
    for n, i in enumerate(whites): wx[i] = X0 + n * KW
    f.text(wx[16], Y0 - 14, 9, 'length', BLUE); f.text(wx[19] + 6, Y0 - 14, 9, 'play', ORANGE)
    def labels(cx, i, top, light):
        ink = (0x18, 0x18, 0x1C) if light else LGREY
        if i < 16:
            f.text(cx, top, 10, str(i + 1), ink, align=1)
            f.text(cx, top + 13, 8, str(i % 8 + 1), dim(ink, 0.8) if not light else (0x60, 0x60, 0x68), align=1)
        else:
            mod = i in MODS
            ink2 = ((0xB0, 0x30, 0x14) if light else ORANGE) if mod else ((0x1E, 0x3A, 0x90) if light else BLUE)
            f.text(cx, top + 6, 9 if len(LEN[i]) < 5 else 7, LEN[i], ink2, align=1)
    for i in whites:
        x = wx[i]
        f.rect(x + 1, Y0, x + KW - 1, Y0 + KH, fill=(0xD8, 0xD8, 0xDC) if i < 16 else (0xEC, 0xD0, 0xC8) if i in MODS else (0xC4, 0xCC, 0xE8))
        labels(x + KW / 2, i, Y0 + KH - 30, True)
    for i in range(24):
        if i % 12 not in BLACK_PC: continue
        x = wx[i - 1] + KW - BW / 2
        f.rect(x, Y0, x + BW, Y0 + BH, fill=(0x22, 0x22, 0x26), outline=(0x55, 0x55, 0x5C), w=0.6)
        labels(x + BW / 2, i, Y0 + BH - 30, False)
    f.text(X0, Y0 + KH + 12, 9, 'no length  1/16     lengths latch  tap again for 1/16     more keys  press order     shift  fx', dim(LGREY))
    return f.im

def slices_bar(f, n, held, playing, head, back=False):
    """the slice bar: the locked bar as n slices; held slices marked with their step numbers (a chop held twice
    shows both), the playing one lit; back = chevrons pointing left in the lit chops"""
    X0, X1, Y = 24, 296, 110
    w = (X1 - X0) / n
    for i in range(n + 1):
        x = X0 + i * w; f.line([(x, Y - 4), (x, Y + 4)], dim(LGREY), 1.2)
    steps = {}
    for order, s in enumerate(held): steps.setdefault(s, []).append(str(order + 1))
    for s, nums in steps.items():
        cx = X0 + (s + 0.5) * w
        f.text(cx, Y - 16, 9, ' '.join(nums), LGREY if s == playing else dim(LGREY), align=1)
        f.rect(X0 + s * w + 1.5, Y - 2, X0 + (s + 1) * w - 1.5, Y + 2, fill=LGREY if s == playing else dim(GREY, 0.9))
        if back:
            for k in (0.25, 0.5, 0.75):
                x = X0 + (s + k) * w
                f.line([(x + 3, Y - 6), (x - 2, Y), (x + 3, Y + 6)], LGREY, 1.2)
    x = X0 + head * w; f.line([(x, Y - 7), (x, Y + 7)], WHITE, 1.4)

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    keyboard(font, 3).save(os.path.join(out, 'arp-keys.png'))
    S = 4; ims = []
    for name, pop, n, held, playing, head, back in (
            ('arp-1', 'slice 1/16', 16, [4], 4, 4.4, False),
            ('arp-2', 'arp 1/8', 8, [0, 4, 0, 2], 4, 4.6, False),     # C# wraps to chop 1: it plays twice
            ('arp-3', 'arp up 1/8', 8, [0, 0, 2, 4], 2, 2.5, False),  # the same keys, up the bar
            ('arp-4', 'back 1/4', 4, [1], 1, 1.7, True)):
        f = Frame(font, 320, 160, S); tape_sketch(f); slices_bar(f, n, held, playing, head, back); toast(f, pop)
        f.im.save(os.path.join(out, name + '.png')); ims.append(f.im)
    sheet = Image.new('RGB', (2 * 1280 + 30, 2 * 640 + 30), (0x10, 0x10, 0x12))
    for k, im in enumerate(ims): sheet.paste(im, (10 + (k % 2) * 1290, 10 + (k // 2) * 650))
    sheet.save(os.path.join(out, 'arp-screens.png'))

if __name__ == '__main__': main()
