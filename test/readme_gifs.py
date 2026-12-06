# The GitHub page's media (from design/templates/readme/readme_gifs.py and Bitsy's banner montage), every frame drawn by
# Chop And Punch's own screen code (test/render_ui.c's chop: / punch: states, through test/render_ui.py) in the OP-1's font:
#   juggle.gif  three chops in the order pressed, then Up, then Down: the arrow turns, the chop bar plays
#   width.gif   orange turned while the chops play: the box shrinks to the first part, then the last
#   back.gif    Back held, then let go: the window flips, the head runs back through each chop
#   punch.gif   Gate's track squares lighting, then Phase turned on orange, then Echo held over it (two at once, Phase's
#               name under Echo's) and turned, then nothing held (Tim, 0.23: "showcase gate, phase, and echo", "one of
#               them should show double effects"); the banner's clip is a shorter cut of the same
#   record.gif  0.24's Record (Tim): Record + Filter written (the fist turned over, the edge red where it writes), played
#               back (orange where the loop holds an effect, dim orange ahead), Record + Gate added, Record tapped alone
#               over Filter's end (white there after); the banner's cut leaves the tap out
#   latch.gif   0.24's Latch: chops let go keep playing ("latch" by the length), a new set when one is pressed
#   banner.png  the card (test/readme_banner.py) with the juggler's screen; banner.gif: the card cutting through
#               the four clips, each captioned by the dots
# Run from tapetricks/ (after building test/render_ui): python3 test/readme_gifs.py <opfont.svg> <media dir> [names]
# (the font is read from your firmware, never copied here; names: only those files, e.g. punch.gif)
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw
import opfont_render as R
import render_ui as U
import readme_banner as RB

TITLE, TAGLINE = 'Chop And Punch', 'Tape chops and punch-in effects'
CW = 65536; CW_MAX = CW - 1024                          # chopunch.c CW_FULL, CW_MAX
STEP = 5                                                # frames a chop step
MS = 50                                                 # ms a frame: a step is 250 ms, a 1/16 at 60 bpm

def chop(length, order, width, n, held, play, head, back=0, nomem=0):
    return 'chop:%d,%d,%d,%d,%d,%d,%d,%d,%d' % (length, order, int(width), n, sum(1 << c for c in held), play, int(head), back, nomem)

def steps(seq, n, frames=STEP, back=False):              # each chop of seq in turn: (chop, head 0..1024 in the bar)
    for c in seq:
        for f in range(frames):
            u = (f + 0.5) / frames
            yield c, (c + (1 - u if back else u)) / n * 1024

def juggle():                                            # chops 7, 2, 12 pressed in that order
    held, out = [6, 1, 11], []
    for order, seq in ((0, [6, 1, 11]), (1, [1, 6, 11]), (2, [11, 6, 1])):
        out += [chop(0, order, 0, 16, held, c, h) for c, h in steps(seq * 2, 16)]
    return out

def width():                                             # a slow turn: whole, the first 1/8, whole, the last 1/8, whole
    seq = [2, 5, 9] * 7; st = list(steps(seq, 16)); N = len(st)
    return [chop(0, 0, -0.875 * CW * math.sin(2 * math.pi * k / N), 16, [2, 5, 9], c, h) for k, (c, h) in enumerate(st)]

def back():                                              # forward, Back held (mirrored, each chop backwards), forward
    held = [2, 5, 9]
    return ([chop(0, 0, 0, 16, held, c, h) for c, h in steps([2, 5, 9, 2, 5, 9], 16)] +
            [chop(0, 0, 0, 16, held, c, h, 1) for c, h in steps([2, 5, 9] * 3, 16, back=True)] +
            [chop(0, 0, 0, 16, held, c, h) for c, h in steps([2, 5, 9], 16)])

GATE, PHASE, ECHO = 6, 3, 19                             # chopunch.c FX_GATE, FX_PHASE, FX_THROW (Echo)

def punch(short=False):                                  # (scene, frames): Gate's squares, Phase turned, Echo over Phase
    two = lambda k: 'two:%d,3,%d,%d,0' % (PHASE, ECHO, k)   # Phase held (at 2 bars), then Echo: both play, orange turns Echo
    if short:                                            # the banner's cut: 96 frames, about 5 s
        out = [('punch:%d,1,%d,1' % (GATE, t), 8) for t in (0, 1, 1 | 4, 1 | 4 | 8)]
        out += [('punch:%d,%d,0,1' % (PHASE, k), 8) for k in (2, 3)] + [('punch:%d,3,0,1' % PHASE, 8)]
        out += [(two(k), 8) for k in (2, 3, 4)] + [(two(2), 16)]
    else:
        out = [('punch:%d,1,%d,1' % (GATE, t), 10) for t in (0, 1, 1 | 4, 1 | 4 | 8, 4 | 8, 8, 2 | 8)]
        out += [('punch:%d,%d,0,1' % (PHASE, k), 6) for k in (2, 1, 0, 1, 2, 3)] + [('punch:%d,3,0,1' % PHASE, 10)]
        out += [(two(k), 8) for k in (2, 1, 0, 1, 2, 3, 4, 5)] + [(two(2), 16)]
        out += [('punch:-1,0,0,1', 16)]
    return [sc for sc, n in out for _ in range(n)]

FILTER = 4                                               # chopunch.c FX_FILTER (orange 9: low pass 1 kHz)
BAR = 3072                                               # ticks a bar (chopunch.c LP_BAR)

def record(n=60, tap=True):                              # a 2-bar loop, n frames a pass
    L = 2 * BAR; T = lambda b: int(b * BAR)
    def at(k): return int((k % n + 0.5) * L / n)
    def sc(fx, k, pos, wr, wn, spans):
        mp = ','.join('%d-%d' % (a, b) for a, b in spans if b > a)
        return 'LOOP=2,%d,%d,%d,%d;MAP=%s|punch:%d,%d,0,1' % (pos, wr, wr, wn, mp, fx, k)
    fl, gt, cut = (T(0.30), T(0.80)), (T(1.20), T(1.60)), T(0.55)
    out = []
    for p in range(4 if tap else 3):
        for k in range(n):
            pos = at(k); spans = []; fx, kk, wr, wn = -1, 0, 0, 0
            f_end = fl[1] if p or pos >= fl[1] else max(fl[0], pos + 1)
            if p == 0 and pos >= fl[0] or p: spans.append((fl[0], f_end))
            if p >= 1 and (p >= 2 or pos >= gt[0]): spans.append((gt[0], gt[1] if p >= 2 or pos >= gt[1] else pos + 1))
            if p == 3 and pos >= cut: spans[0] = (fl[0], cut)
            if p == 0 and fl[0] <= pos < fl[1]: fx, kk, wr, wn = FILTER, 9, 1, pos - fl[0] + 1        # Record + Filter
            elif p == 1 and gt[0] <= pos < gt[1]: fx, kk, wr, wn = GATE, 2, 1, pos - gt[0] + 1        # Record + Gate
            elif p == 3 and cut <= pos < fl[1]: fx, kk, wr, wn = -1, 0, 1, pos - cut + 1             # Record alone: quiet
            elif any(a <= pos < b for a, b in spans[:1]): fx, kk = FILTER, 9                          # the loop's Filter
            elif p >= 2 and gt[0] <= pos < gt[1]: fx, kk = GATE, 2                                    # the loop's Gate
            out.append(sc(fx, kk, pos, wr, wn, spans))
    return out

def latch():                                             # Latch on: three chops let go play on, then a new set of two
    st = 'LATCH=1|'
    return ([st + chop(0, 0, 0, 16, [2, 5, 9], c, h) for c, h in steps([2, 5, 9] * 3, 16)] +
            [st + chop(0, 0, 0, 16, [1, 11], c, h) for c, h in steps([1, 11] * 4, 16)])

CLIPS = [('juggle', juggle, 'JUGGLE THE BAR'), ('width', width, 'TURN THE WIDTH'), ('back', back, 'PLAY IT BACKWARDS'),
         ('punch', punch, 'PUNCH IN'), ('record', record, 'RECORD A LOOP'), ('latch', latch, 'LATCH THE CHOPS')]
BANNER_CUT = {'punch': lambda: punch(short=True), 'record': lambda: record(32, tap=False)}   # a clip's own cut for the
NOT_IN_BANNER = {'latch'}                                # banner (else its first 96 frames)

def shots(font, scenes, sizes):
    """each scene once (the same state repeats in a clip), at each size: {size: [frames]}"""
    cache, out = {}, {s: [] for s in sizes}
    for sc in scenes:
        if sc not in cache:
            big = U.frame(font, sc, 6)
            cache[sc] = {s: big.resize(s, Image.LANCZOS) for s in sizes}
        for s in sizes: out[s].append(cache[sc][s])
    return out

def palette(frames, n):
    pick = frames[::max(1, len(frames) // 12)]
    w, h = pick[0].size; sample = Image.new('RGB', (w, h * len(pick)))
    for i, f in enumerate(pick): sample.paste(f, (0, h * i))
    return sample.quantize(colors=n, method=Image.Quantize.MEDIANCUT)

def save_gif(out, frames, durs, pal=None, **kw):
    pal = pal or palette(frames, 96)
    q = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    q[0].save(out, save_all=True, append_images=q[1:], duration=durs, loop=0, optimize=True, **kw)
    print(out, len(q), 'frames', os.path.getsize(out) // 1024, 'KB')

def main():
    font = R.load_font(sys.argv[1]); media = sys.argv[2]; only = sys.argv[3:]; os.makedirs(media, exist_ok=True)
    want = lambda n: not only or n in only
    G, B = (640, 320), (RB.SW, RB.SW // 2)
    banner = want('banner.gif') or want('banner.png'); clips = []
    for name, fn, cap in CLIPS:
        if not (want(name + '.gif') or (banner and name not in NOT_IN_BANNER)): continue
        if name in NOT_IN_BANNER:
            save_gif(os.path.join(media, name + '.gif'), shots(font, fn(), [G])[G], MS); continue
        if banner and name in BANNER_CUT:
            fr = shots(font, fn(), [G]) if want(name + '.gif') else {G: []}
            fr[B] = shots(font, BANNER_CUT[name](), [B])[B]
        else: fr = shots(font, fn(), [G, B] if banner else [G])
        clips.append((name, cap, fr))
        if want(name + '.gif'): save_gif(os.path.join(media, name + '.gif'), fr[G], MS)
    if not banner: return
    base, box = RB.card(TITLE, TAGLINE, dots=False)
    if want('banner.png'):                                # the still: the juggler mid-step, three chops held
        b = RB.card(TITLE, TAGLINE)[0]
        still = U.frame(font, chop(0, 0, -CW // 4, 16, [2, 5, 9], 5, 358), 6)
        RB.place(b, box, still).save(os.path.join(media, 'banner.png')); print(os.path.join(media, 'banner.png'))
    if not want('banner.gif'): return
    x0, dy = 88, RB.card.dots_y; cap = RB.font(0, 21)
    corner = base.split()[3].point(lambda a: 255 if a < 128 else 0)
    flat = Image.alpha_composite(Image.new('RGBA', (RB.W, RB.H), (14, 14, 18, 255)), base).convert('RGB')
    sx, sy, sw, sh = box; sm = Image.new('L', (sw, sh), 0); ImageDraw.Draw(sm).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
    frames = []
    for name, text, fr in clips:
        for sc in fr[B][:96]:                             # at most ~5 s a clip
            f = flat.copy(); f.paste(sc, (sx, sy), sm); d = ImageDraw.Draw(f)
            for i, c in enumerate(RB.DOTS): cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=c)
            d.text((x0 + 14 + 4 * 46 - 4, dy - 12), ' '.join(text), font=cap, fill=(200, 200, 210))
            frames.append(f)
    pal = palette(frames, 127)                            # one palette (no flicker); entry 127: the corners, clear
    colours = pal.getpalette()[:127 * 3] + [255, 0, 255]
    ref = Image.new('P', (1, 1)); ref.putpalette(colours + [0] * (768 - len(colours)))
    q = []
    for f in frames:
        im = f.quantize(palette=ref, dither=Image.Dither.NONE); im.paste(127, mask=corner); q.append(im)
    out = os.path.join(media, 'banner.gif')
    q[0].save(out, save_all=True, append_images=q[1:], duration=MS, loop=0, optimize=True, disposal=1, transparency=127)
    print(out, len(q), 'frames', len(q) * MS / 1000, 's', os.path.getsize(out) // 1024, 'KB')

if __name__ == '__main__': main()
