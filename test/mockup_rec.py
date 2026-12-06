# 0.24's new screens, for Tim's OK before they're built (Tim, 2026-12-06): Latch in the juggler (in place of 16T),
# Gate's "manual" (a mute while held) and Record, an FX loop of 1 to 4 bars at low F (Gate's key; Gate and everything
# after it one key right, 6/8 gone). Round 2 (Tim): the word record never shows (you must see what you record); held,
# the fist turns over (orange box, black fist).
# Each frame is the pop-up as 0.23's own code draws it (test/render_ui), with the new parts drawn on top here.
# The loop: the main window's bottom edge, cut into its bars, fills as the loop plays (red while Record writes).
#   python3 test/mockup_rec.py <opfont.svg> <out dir>      (from tapetricks/, after building test/render_ui)
import os, subprocess, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import mockup_ui18 as M
import keymap as K

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(HERE, 'render_ui')
PX0, PX1, PY0, PY1, IX1 = M.PX0, M.PX1, M.PY0, M.PY1, M.IX1
FX_C, LIT, TICK, WHITE = M.ORANGE, M.LGREY, M.TICK, M.WHITE
RED = (0xFF, 0x1E, 0x3C)                       # writing: redder than the punch orange
NAME_X, NAME_Y, NAME_Y2, OLD_Y, VAL_X = IX1 + 8, 70, 60, 83, M.TR_X0 - 6
GAP, EDGE = 2.5, 2.0                           # the loop edge: the gap between its bars, its thickness

def base(font, scene, S, sub=None, drop_edge=False, invert=False):
    """the pop-up from 0.23's code; sub: text to swap; drop_edge: leave out the bottom frame line (the loop takes it);
    invert: Record held, the little window orange and the fist black"""
    out = subprocess.run([BIN, scene], capture_output=True, text=True, check=True).stdout.split('FRAME\n', 1)[1]
    f = M.Frame(font, S); M.tape_sketch(f); d = f.d; filled = False
    for ln in out.splitlines():
        if ln.startswith('TEXT'):
            p = ln.split(' ', 8); xq, y, size, align = map(int, p[1:5]); s = (sub or {}).get(p[8], p[8])
            if s: R.draw_text(d, font, xq / 1024, y, size, align, s, tuple(map(int, p[5:8])), S)
            continue
        x0, y0, x1, y1, w, r, g, b, a = map(int, ln.split())
        if drop_edge and y0 == y1 == PY1 * 1024 and x0 == PX0 * 1024: continue
        icon = (r, g, b) == FX_C and max(x0, x1) <= IX1 * 1024
        if invert and icon:
            if not filled: f.rect(PX0, PY0, IX1, PY1, fill=FX_C); filled = True
            r = g = b = 0
        hw = w / 1024 / R.PANEL * S / 2; X0, Y0, X1, Y1 = x0 / 1024 * S, y0 / 1024 * S, x1 / 1024 * S, y1 / 1024 * S
        if X0 == X1 or Y0 == Y1:
            box = (X0 - hw, min(Y0, Y1), X0 + hw, max(Y0, Y1)) if X0 == X1 else (min(X0, X1), Y0 - hw, max(X0, X1), Y0 + hw)
            d.rectangle((round(box[0]), round(box[1]), max(round(box[0]) + 1, round(box[2])) - 1, max(round(box[1]) + 1, round(box[3])) - 1), fill=(r, g, b))
        else:
            lw = max(1, round(2 * hw)); d.line([(X0, Y0), (X1, Y1)], fill=(r, g, b), width=lw)
    if drop_edge: f.rect(PX0 - 0.5, PY1 - 0.5, IX1 + 0.5, PY1 + 0.5, fill=M.LGREY)   # the little window's edge stays
    return f

def loop_edge(f, n, pos, writing=False):
    """n bars along the main window's bottom edge; pos: where the loop is, in bars (0 .. n)"""
    W = PX1 - IX1; seg = (W - GAP * (n - 1)) / n
    for i in range(n):
        a = IX1 + i * (seg + GAP); b = a + seg; y0, y1 = PY1 - EDGE / 2, PY1 + EDGE / 2
        f.rect(a, y0, b, y1, fill=TICK)
        done = min(max(pos - i, 0), 1)
        if done: f.rect(a, y0, a + seg * done, y1, fill=RED if writing else WHITE)

def rec_dot(f): f.d.ellipse(tuple(v * f.S for v in (64.2, 58.9, 69.4, 64.1)), fill=RED)   # top right of the little window

def text(f, x, y, size, s, col, align=0): f.text(x, y, size, s, col, align)

def scenes(font, S):
    out = []
    # Tim's frame: Record held, then Gate at manual on tracks 1 and 3; the loop (2 bars) writing
    f = base(font, 'punch:6,0,5,0', S, {'1/32': 'manual'}, drop_edge=True, invert=True); loop_edge(f, 2, 1.3, True)
    out.append(('record-gate', 'Record held, then Gate: the fist turns over', f))
    # record held alone, orange turned to 4 bars: nothing named, the edge in 4
    f = base(font, 'punch:-1,0,0,0', S, drop_edge=True, invert=True); loop_edge(f, 4, 0.6, True)
    out.append(('record', 'Record held alone, orange to 4 bars', f))
    # record let go: the loop plays the gate back
    f = base(font, 'punch:6,0,5,0', S, {'1/32': 'manual'}, drop_edge=True); loop_edge(f, 4, 2.4)
    out.append(('playback', 'Record let go: the loop plays it back', f))
    # orange turned down to off: no loop, the plain edge
    f = base(font, 'punch:-1,0,0,0', S)
    out.append(('record-off', 'Orange down to off: no loop, the plain edge', f))
    return out

def keymaps(out):
    K.INK['rec'] = ('#e0203c', '#ff6b80')
    K.CHOP = K.CHOP[:23] + [('Latch', 'len')]
    K.CHOP_GROUPS = [(0, 'CHOPS 1–16', 'chop'), (16, 'LENGTHS · BACK · UP · DOWN · LATCH', 'len')]
    K.png('chop', os.path.join(out, 'keys-chop.png'))
    vol = [(n, 'trk') for n in ('Gate', 'Trem', 'Fade', 'Sway')]
    filt = [(n, 'filt') for n in ('Filter', 'Thick', 'Thin', 'Wah', 'Mouth', 'Phase', 'Comb')]
    weird = [(n, 'weird') for n in ('Wobble', 'Ring', 'Pitch', 'Crunch', 'Grit')]
    tail = [(n, 'time') for n in ('Bounce', 'Ghost', 'Echo')] + [('Track %d' % t, 'track') for t in (1, 2, 3, 4)]
    K.FX = [('Record', 'rec')] + vol + filt + weird + tail       # Tim: Record on Gate's key, the rest one right, 6/8 gone
    K.FX_GROUPS = [(0, 'REC', 'rec'), (1, 'VOLUME / PAN', 'trk'), (5, 'FILTER', 'filt'), (12, 'WEIRD', 'weird'), (17, 'TIME', 'time'),
                   (20, 'TRACKS', 'track')]
    K.png('fx', os.path.join(out, 'keys-fx.png'))

def keysheet(font, out):                     # the three maps on one image, for the phone
    parts = [('Juggler: Latch in place of 16T', 'keys-chop.png'), ('FX: Record on low F, the rest one key right', 'keys-fx.png')]
    ims = [Image.open(os.path.join(out, fn)).convert('RGB') for _, fn in parts]; W = max(i.width for i in ims) + 40
    sheet = Image.new('RGB', (W, sum(i.height + 80 for i in ims) + 20), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet); y = 20
    for (cap, _), im in zip(parts, ims):
        R.draw_text(d, font, 20 / 3, y / 3, 11, 0, cap, M.LGREY, 3); sheet.paste(im, (20, y + 50)); y += im.height + 80
    sheet.save(os.path.join(out, 'keys-0.24.png')); print(os.path.join(out, 'keys-0.24.png'))

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True); S = 5
    tiles = scenes(font, S)
    for name, _, f in tiles: f.im.resize((752, 376), Image.LANCZOS).save(os.path.join(out, 'rec-%s.png' % name))
    C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
    sheet = Image.new('RGB', (cw + 40, 70 + len(tiles) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
    R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, 'CHOP AND PUNCH 0.24 MOCKUP', M.WHITE, 3)
    for k, (_, cap, f) in enumerate(tiles):
        y = 70 + k * (ch + 70)
        R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
        sheet.paste(f.im.crop(tuple(c * S for c in C)), (20, y + 50))
    sheet.save(os.path.join(out, 'mockup-0.24.png')); print(os.path.join(out, 'mockup-0.24.png'))
    keymaps(out); keysheet(font, out)

if __name__ == '__main__': main()
