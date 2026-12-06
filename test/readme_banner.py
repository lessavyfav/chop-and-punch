# The GitHub page's banner (from design/templates/readme/readme_banner.py, as Bitsy's): a dark card, the name, a
# tagline, the four encoder colours, and the plugin's real screen. Chop And Punch's eyebrow says what it is on the OP-1, a
# tape trick, not a plugin page; the glow is the fist's orange. test/readme_gifs.py makes the animated one from it.
#   python3 test/readme_banner.py "<title>" "<line 1|line 2>" <screen.png> <out.png>
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HN = '/System/Library/Fonts/HelveticaNeue.ttc'
def font(i, s): return ImageFont.truetype(HN, s, index=i)
W, H, R, SW = 1600, 520, 34, 760
GLOW = (0xFF, 0x5B, 0x37)
EYEBROW = 'O P - 1   T A P E   T R I C K   ·   H U N D E K R A F T'
DOTS = [(0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)]

def card(title, tagline, dots=True):
    """the card without its screen, and where the screen goes"""
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    bg = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(bg)
    for x in range(W):                                    # a quiet left-to-right gradient
        t = x / W; d.line([(x, 0), (x, H)], fill=(int(14 + 9 * t), int(14 + 9 * t), int(18 + 11 * t), 255))
    g = Image.new('RGBA', (W, H), (0, 0, 0, 0))            # a soft glow behind the screen
    ImageDraw.Draw(g).ellipse([980, 40, 1560, 500], fill=GLOW + (60,))
    bg = Image.alpha_composite(bg, g.filter(ImageFilter.GaussianBlur(90)))
    mask = Image.new('L', (W, H), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, W - 1, H - 1], R, fill=255)
    out.paste(bg, (0, 0), mask); d = ImageDraw.Draw(out)
    sh = SW // 2; sx, sy = W - SW - 80, (H - sh) // 2
    d.rounded_rectangle([sx - 16, sy - 16, sx + SW + 16, sy + sh + 16], 24, fill=(6, 6, 8, 255), outline=(48, 48, 58, 255), width=2)
    x0 = 88; maxw = sx - 16 - x0 - 50
    d.text((x0, 92), EYEBROW, font=font(0, 21), fill=(138, 138, 150, 255))
    size = 112
    while font(1, size).getlength(title) > maxw: size -= 2
    d.text((x0, 128), title, font=font(1, size), fill=(255, 255, 255, 255))
    ty = 128 + size + 26; lines = tagline.split('|')       # | breaks the line where it reads best
    for i, l in enumerate(lines): d.text((x0, ty + i * 40), l, font=font(7, 30), fill=(200, 200, 210, 255))
    dy = ty + len(lines) * 40 + 34; card.dots_y = dy        # the animated banner draws its own dots there
    if dots:
        for i, c in enumerate(DOTS): cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=c + (255,))
    return out, (sx, sy, SW, sh)

def place(base, box, screen):
    sx, sy, sw, sh = box
    im = base.copy(); sc = screen.convert('RGB').resize((sw, sh), Image.LANCZOS)
    m = Image.new('L', (sw, sh), 0); ImageDraw.Draw(m).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
    im.paste(sc, (sx, sy), m); return im

if __name__ == '__main__':
    base, box = card(sys.argv[1], sys.argv[2])
    place(base, box, Image.open(sys.argv[3])).save(sys.argv[4]); print(sys.argv[4])
