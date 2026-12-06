# 0.24's new screens as the plugin's own code draws them (test/render_ui with LOOP / LATCH), next to the mockup Tim
# approved (test/mockup_rec.py), to check the build against it before it goes on the OP-1.
#   python3 test/screens_rec.py <opfont.svg> <mockup dir> <out dir>    (from tapetricks/, after building test/render_ui)
import os, sys
from PIL import Image, ImageChops, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import mockup_ui18 as M
import mockup_rec as MR

BAR = 3072                                     # ticks a bar (chopunch.c: LP_BAR)
SCENES = [   # name (the mockup's), caption, render_ui scene, LOOP (bars, tick, writing, rec) or None, LATCH
    ('record-gate', 'Record held, then Gate at manual on tracks 1 and 3', 'punch:6,0,5,1', (2, int(1.3 * BAR), 1, 1), 0),
    ('record', 'Record held alone, orange to 4 bars', 'punch:-1,0,0,1', (4, int(0.6 * BAR), 1, 1), 0),
    ('playback', 'Record let go: the loop plays it back', 'punch:6,0,5,1', (4, int(2.4 * BAR), 0, 0), 0),
    ('record-off', 'Orange down to off: no loop, the plain edge', 'punch:-1,0,0,1', None, 0),
    ('latch', 'The juggler, Latch on, the loop playing on', 'chop:0,0,-16384,16,548,5,358,0,0', (2, int(0.7 * BAR), 0, 0), 1),
]

def frame(font, scene, loop, latch, S):
    env = dict(os.environ); env.pop('LOOP', None); env.pop('LATCH', None)
    if loop: env['LOOP'] = '%d,%d,%d,%d' % loop
    if latch: env['LATCH'] = '1'
    old = dict(os.environ); os.environ.clear(); os.environ.update(env)
    try: return MR.base(font, scene, S)
    finally: os.environ.clear(); os.environ.update(old)

def main():
    font = R.load_font(sys.argv[1]); mock, out = sys.argv[2], sys.argv[3]; os.makedirs(out, exist_ok=True); S = 5
    C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
    sheet = Image.new('RGB', (2 * cw + 60, 70 + len(SCENES) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
    R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, 'MOCKUP  /  0.24 CODE', M.WHITE, 3)
    for k, (name, cap, scene, loop, latch) in enumerate(SCENES):
        f = frame(font, scene, loop, latch, S); f.im.resize((752, 376), Image.LANCZOS).save(os.path.join(out, 'code-%s.png' % name))
        y = 70 + k * (ch + 70); R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
        mp = os.path.join(mock, 'rec-%s.png' % name)
        if os.path.exists(mp):                 # the mockup's tile, full frame at 752 x 376: crop it the same way
            mi = Image.open(mp).convert('RGB').resize(f.im.size, Image.LANCZOS)
            sheet.paste(mi.crop(tuple(c * S for c in C)), (20, y + 50))
            diff = ImageChops.difference(mi, f.im.convert('RGB')).convert('L').point(lambda v: 255 if v > 60 else 0)
            print('%-12s %5.2f %% of the pixels apart from the mockup' % (name, 100 * sum(diff.histogram()[255:]) / (diff.width * diff.height)))
        sheet.paste(f.im.crop(tuple(c * S for c in C)), (40 + cw, y + 50))
    sheet.save(os.path.join(out, 'screens-0.24.png')); print(os.path.join(out, 'screens-0.24.png'))

if __name__ == '__main__': main()
