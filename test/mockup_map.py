# 0.24's loop edge with the loop's contents (Tim, 2026-12-06: "could the bar have orange bits to indicate places where
# the loop has an effect recorded?"): orange where an effect is recorded, white where nothing is (never recorded, or
# cleared by Record held alone). Two ways to show the part ahead of the play position: A grey (as now), B dim orange
# where recorded. Record held: the stretch this press writes is red, the rest of the edge keeps showing the loop.
# Each frame is the pop-up as the 0.24 code draws it (test/render_ui via mockup_rec.base), with the new edge on top.
#   python3 test/mockup_map.py <opfont.svg> <out dir>      (from tapetricks/, after building test/render_ui)
import os, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
import mockup_ui18 as M
import mockup_rec as MR

PX1, PY1, IX1 = M.PX1, M.PY1, M.IX1
ORANGE, WHITE, TICK, RED = M.ORANGE, M.WHITE, M.TICK, MR.RED
DIM_OR = M.dim(ORANGE, 0.45)                   # B: recorded, ahead of the play position
CELLS = 64                                     # a bar's cells (the code would keep one bit each: 48 ticks)
FILTER = 4                                     # chopunch.c's FX_FILTER

def map_edge(f, n, pos, spans, ahead='grey', red=None):
    """n bars on the bottom edge; pos: the play position in bars; spans: recorded [a, b) in bars; ahead: 'grey' (A) or
    'dim' (B); red: the stretch Record writes in this press [a, b), red"""
    W = PX1 - IX1; seg = (W - MR.GAP * (n - 1)) / n; y0, y1 = PY1 - MR.EDGE / 2, PY1 + MR.EDGE / 2
    for i in range(n):
        x0 = IX1 + i * (seg + MR.GAP); cw = seg / CELLS
        for c in range(CELLS):
            t = i + (c + 0.5) / CELLS                  # the cell's middle, in bars
            rec = any(a <= t < b for a, b in spans); played = t <= pos
            if red and red[0] <= t < red[1] and played: col = RED
            elif played: col = ORANGE if rec else WHITE
            else: col = (DIM_OR if rec else TICK) if ahead == 'dim' else TICK
            f.rect(x0 + c * cw, y0, x0 + (c + 1) * cw, y1, fill=col)

LOOP = [(0.10, 0.45), (0.70, 1.00), (1.20, 1.50), (1.75, 1.92)]   # filter, then gate in three places
def scenes(font, S):
    out = []
    f = MR.base(font, 'punch:-1,0,0,1', S, drop_edge=True); map_edge(f, 2, 1.35, LOOP, 'grey')
    out.append(('map-a', 'A: orange recorded, white empty, ahead grey', f))
    f = MR.base(font, 'punch:-1,0,0,1', S, drop_edge=True); map_edge(f, 2, 1.35, LOOP, 'dim')
    out.append(('map-b', 'B: the same, ahead dim orange if recorded', f))
    f = MR.base(font, 'punch:%d,9,0,1' % FILTER, S, drop_edge=True, invert=True)
    map_edge(f, 2, 1.35, [(0.10, 0.45), (0.70, 1.00), (1.05, 1.50), (1.75, 1.92)], 'dim', red=(1.05, 1.35))
    out.append(('map-rec', 'B, Record + Filter: red where it writes', f))
    f = MR.base(font, 'punch:-1,0,0,1', S, drop_edge=True, invert=True); map_edge(f, 2, 0.90, LOOP, 'dim', red=(0.80, 0.90))
    out.append(('map-tap', 'B, Record tapped alone over the gate', f))
    f = MR.base(font, 'punch:-1,0,0,1', S, drop_edge=True)
    map_edge(f, 2, 1.10, [(0.10, 0.45), (0.70, 0.80), (0.90, 1.00), (1.20, 1.50), (1.75, 1.92)], 'dim')
    out.append(('map-gap', 'Let go: white where it cleared', f))
    f = MR.base(font, 'punch:-1,0,0,1', S, drop_edge=True)
    map_edge(f, 4, 2.6, [(0.2, 0.9), (1.5, 2.1), (2.4, 2.45), (3.0, 3.8)], 'dim')
    out.append(('map-4', 'B, 4 bars', f))
    return out

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True); S = 5
    tiles = scenes(font, S)
    C = M.CROP; cw, ch = (C[2] - C[0]) * S, (C[3] - C[1]) * S
    sheet = Image.new('RGB', (cw + 40, 70 + len(tiles) * (ch + 70)), (0x10, 0x10, 0x12)); d = ImageDraw.Draw(sheet)
    R.draw_text(d, font, 20 / 3, 18 / 3, 14, 0, 'THE LOOP EDGE: WHAT IT HOLDS', M.WHITE, 3)
    for k, (name, cap, f) in enumerate(tiles):
        f.im.resize((752, 376), Image.LANCZOS).save(os.path.join(out, '%s.png' % name))
        y = 70 + k * (ch + 70); R.draw_text(d, font, 20 / 3, (y + 8) / 3, 11, 0, cap, M.LGREY, 3)
        sheet.paste(f.im.crop(tuple(c * S for c in C)), (20, y + 50))
    sheet.save(os.path.join(out, 'mockup-map.png')); print(os.path.join(out, 'mockup-map.png'))

if __name__ == '__main__': main()
