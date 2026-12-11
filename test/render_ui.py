# Chop And Punch's pop-up as its own code draws it (test/render_ui.c prints tc_draw's lines and texts), in the OP-1's font
# (opfont_render.py; the firmware's opfont.svg read at render time, never copied here), over a dim sketch of the tape
# screen, as test/mockup_ui18.py drew Tim's design. Line widths are device pixels (opfont_render.PANEL a unit).
#   python3 test/render_ui.py <opfont.svg> <out dir>     (from tapetricks/, after building test/render_ui)
import os, subprocess, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import mockup_ui18 as M

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.environ.get('TC_RENDER_UI', os.path.join(HERE, 'render_ui'))   # another build of render_ui.c, if set
def frame(font, scene, S):
    env = dict(os.environ)                           # 'LOOP=..;MAP=..;LATCH=1|scene': render_ui's env for the scene (0.24)
    if '|' in scene:
        pre, scene = scene.split('|', 1)
        for k in ('LOOP', 'MAP', 'LATCH', 'LEN', 'DBL'): env.pop(k, None)
        env.update(kv.split('=', 1) for kv in pre.split(';') if kv)
    out = subprocess.run([BIN, scene], capture_output=True, text=True, check=True, env=env).stdout.split('FRAME\n', 1)[1]
    f = M.Frame(font, S); M.tape_sketch(f); d = f.d
    for ln in out.splitlines():
        if ln.startswith('TEXT'):
            p = ln.split(' ', 8); xq, y, size, align = map(int, p[1:5])
            R.draw_text(d, font, xq / 1024, y, size, align, p[8], tuple(map(int, p[5:8])), S); continue
        x0, y0, x1, y1, w, r, g, b, a = map(int, ln.split())
        hw = w / 1024 / R.PANEL * S / 2; X0, Y0, X1, Y1 = x0 / 1024 * S, y0 / 1024 * S, x1 / 1024 * S, y1 / 1024 * S
        if X0 == X1 or Y0 == Y1:                     # straight: an exact rectangle
            box = (X0 - hw, min(Y0, Y1), X0 + hw, max(Y0, Y1)) if X0 == X1 else (min(X0, X1), Y0 - hw, max(X0, X1), Y0 + hw)
            d.rectangle((round(box[0]), round(box[1]), max(round(box[0]) + 1, round(box[2])) - 1, max(round(box[1]) + 1, round(box[3])) - 1), fill=(r, g, b))
        else:
            lw = max(1, round(2 * hw)); d.line([(X0, Y0), (X1, Y1)], fill=(r, g, b), width=lw)
            for X, Y in ((X0, Y0), (X1, Y1)): d.ellipse((X - lw / 2, Y - lw / 2, X + lw / 2, Y + lw / 2), fill=(r, g, b))
    return f.im

SCENES = [('punch-1', 'a master effect: the orange bar'), ('punch-2', 'the widest value'),
          ('punch-3', 'track options, none held: on the master'), ('punch-4', 'tracks 1 and 3 held'),
          ('chop-1', 'press order, the first 75 %'), ('chop-2', 'up, whole'), ('chop-3', 'down, the last 50 %'),
          ('chop-4', 'back held: mirrored')]

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True); S = 4
    tiles = [(cap, frame(font, sc, S)) for sc, cap in SCENES]
    for (sc, _), (_, im) in zip(SCENES, tiles): im.save(os.path.join(out, 'tapechop-%s.png' % sc))
    C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
    for title, part, fn in (('PUNCH 0.18', tiles[:4], 'screens-punch.png'), ('CHOP 0.18', tiles[4:], 'screens-chop.png')):
        sheet = Image.new('RGB', (cw + 40, 70 + len(part) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
        R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, title, M.WHITE, 3)
        for k, (cap, im) in enumerate(part):
            y = 70 + k * (ch + 70)
            R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
            sheet.paste(im.crop(tuple(c * S for c in C)), (20, y + 50))
        sheet.save(os.path.join(out, fn)); print(os.path.join(out, fn))

if __name__ == '__main__': main()
