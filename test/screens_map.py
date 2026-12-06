# The loop edge with the loop's contents (Tim's B, 2026-12-06) as the plugin's own code draws it (test/render_ui with
# LOOP and MAP), next to the mockup he picked (test/mockup_map.py), to check the build before it goes on the OP-1.
#   python3 test/screens_map.py <opfont.svg> <mockup dir> <out dir>    (from tapetricks/, after building test/render_ui)
import os, sys
from PIL import Image, ImageChops, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import mockup_ui18 as M
import mockup_rec as MR

BAR = 3072                                     # ticks a bar (chopunch.c: LP_BAR)
def T(x): return int(round(x * BAR))
def spans(sp): return ','.join('%d-%d' % (T(a), T(b)) for a, b in sp)
LOOP = [(0.10, 0.45), (0.70, 1.00), (1.20, 1.50), (1.75, 1.92)]
SCENES = [   # the mockup's name, caption, render_ui scene, LOOP (bars, tick, writing, rec, red ticks), MAP spans in bars
    ('map-b', 'Playing, nothing held', 'punch:-1,0,0,1', (2, T(1.35), 0, 0, 0), LOOP),
    ('map-rec', 'Record + Filter: red where it writes', 'punch:4,9,0,1', (2, T(1.35), 1, 1, T(0.30)),
     [(0.10, 0.45), (0.70, 1.00), (1.05, 1.50), (1.75, 1.92)]),
    ('map-tap', 'Record tapped alone over the gate', 'punch:-1,0,0,1', (2, T(0.90), 1, 1, T(0.10)), LOOP),
    ('map-gap', 'Let go: white where it cleared', 'punch:-1,0,0,1', (2, T(1.10), 0, 0, 0),
     [(0.10, 0.45), (0.70, 0.80), (0.90, 1.00), (1.20, 1.50), (1.75, 1.92)]),
    ('map-4', '4 bars', 'punch:-1,0,0,1', (4, T(2.6), 0, 0, 0), [(0.2, 0.9), (1.5, 2.1), (2.4, 2.45), (3.0, 3.8)]),
]

def frame(font, scene, loop, sp, S):
    old = dict(os.environ)
    os.environ['LOOP'] = '%d,%d,%d,%d,%d' % loop; os.environ['MAP'] = spans(sp); os.environ.pop('LATCH', None)
    try: return MR.base(font, scene, S)
    finally: os.environ.clear(); os.environ.update(old)

def main():
    font = R.load_font(sys.argv[1]); mock, out = sys.argv[2], sys.argv[3]; os.makedirs(out, exist_ok=True); S = 5
    C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
    sheet = Image.new('RGB', (2 * cw + 60, 70 + len(SCENES) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
    R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, 'MOCKUP  /  0.24 CODE', M.WHITE, 3)
    for k, (name, cap, scene, loop, sp) in enumerate(SCENES):
        f = frame(font, scene, loop, sp, S); f.im.resize((752, 376), Image.LANCZOS).save(os.path.join(out, 'code-%s.png' % name))
        y = 70 + k * (ch + 70); R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
        mp = os.path.join(mock, '%s.png' % name)
        if os.path.exists(mp):
            mi = Image.open(mp).convert('RGB').resize(f.im.size, Image.LANCZOS)
            sheet.paste(mi.crop(tuple(c * S for c in C)), (20, y + 50))
            diff = ImageChops.difference(mi, f.im.convert('RGB')).convert('L').point(lambda v: 255 if v > 60 else 0)
            print('%-8s %5.2f %% of the pixels apart from the mockup' % (name, 100 * sum(diff.histogram()[255:]) / (diff.width * diff.height)))
        sheet.paste(f.im.crop(tuple(c * S for c in C)), (40 + cw, y + 50))
    sheet.save(os.path.join(out, 'screens-map.png')); print(os.path.join(out, 'screens-map.png'))

if __name__ == '__main__': main()
