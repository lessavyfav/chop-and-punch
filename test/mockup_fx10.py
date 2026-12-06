# A proposal for Tim (2026-12-05, after 0.9): "no low and no high should just get merged into a DJ style filter
# controlled by orange", Drop from -12 clockwise to zero "or drop and lift get one button", "grit and crunch are so
# similar", and ideas for the keys that frees. The FX key map with the freed keys filled, and what each new one does.
# Same renderer as mockup_s6.py (the font read from --font at render time, never copied here).
#   python3 mockup_fx10.py <opfont.svg> <out dir>
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
import opfont_render as R
from mockup_s6 import Frame, dim, WHITE, LGREY, GREY, BLUE, GREEN, ORANGE

PURPLE = (0xC0, 0x80, 0xFF)
BLACK_PC = {1, 3, 5, 8, 10}
# keys stay where they were; the freed ones (no hi, crunch, drop) take the new effects
FX = ['close', 'thin', 'wah', 'phase', 'filter', '6/8',
      'gate', 'pump', 'trem', 'wobble', 'fade',
      'crunch', 'grit', 'ring', 'comb',
      'sway', 'ghost',
      'pitch', 'bounce', 'throw',
      'trk 1', 'trk 2', 'trk 3', 'trk 4']
GROUP = [0] * 5 + [4] + [1] * 3 + [2] + [1] + [2] * 4 + [3] + [4] * 4 + [5] * 4
TAG = {4: 'merged', 5: 'new', 11: 'fuzz', 17: 'merged', 18: 'new'}
GCOL = [BLUE, GREEN, ORANGE, LGREY, PURPLE, WHITE]

def fx_keys(font, S):
    KW, KH, BW, BH, X0, Y0 = 50, 100, 40, 58, 12, 46
    whites = [i for i in range(24) if i % 12 not in BLACK_PC]
    f = Frame(font, len(whites) * KW + 2 * X0, Y0 + KH + 14, S, bg=(0x10, 0x10, 0x12))
    f.text(X0, 8, 12, 'proposal 2  fx keys after 0.9', WHITE)
    wx = {i: X0 + n * KW for n, i in enumerate(whites)}
    def kx(i): return wx[i] if i in wx else wx[i - 1] + KW - BW / 2
    for i in whites:
        x = wx[i]; trk = GROUP[i] == 5
        f.rect(x + 1, Y0, x + KW - 1, Y0 + KH, fill=(0xEC, 0xEC, 0xF0) if trk else (0xD8, 0xD8, 0xDC))
        f.text(x + KW / 2, Y0 + KH - 18, 9 if len(FX[i]) < 6 else 8, FX[i], dim(GCOL[GROUP[i]], 0.55) if not trk else (0x18, 0x18, 0x1C), align=1)
    for i in range(24):
        if i % 12 not in BLACK_PC: continue
        x = wx[i - 1] + KW - BW / 2
        f.rect(x, Y0, x + BW, Y0 + BH, fill=(0x22, 0x22, 0x26), outline=(0x55, 0x55, 0x5C), w=0.6)
        f.text(x + BW / 2, Y0 + BH - 18, 8 if len(FX[i]) < 6 else 7, FX[i], GCOL[GROUP[i]], align=1)
    for i, t in TAG.items():                    # new and merged keys: a tag on the key, over its name
        if i % 12 in BLACK_PC: f.text(kx(i) + BW / 2, Y0 + 22, 7, t, WHITE, align=1)
        else: f.text(wx[i] + KW / 2, Y0 + 64, 7, t, (0x18, 0x18, 0x1C), align=1)
    return f.im

ROWS = [  # name, colour, what it does, orange, default
    ('filter', BLUE, 'no lo and no hi in one  dj style  4 poles  40 hz .. 10 khz  half an octave a detent',
     'left  low pass   middle  flat   right  high pass', 'low pass 1 khz'),
    ('6/8', PURPLE, 'your idea  each 16th lands on a triplet', 'straight .. swing .. full 6/8', 'full 6/8'),
    ('crunch', ORANGE, 'a warm fuzz  mid-low  dark on top  even harmonics  like a fuzz box', 'how hard  +3 .. +30 db', '+15 db'),
    ('pitch', PURPLE, 'lift and drop in one key', '-12 .. +12  a semitone a detent  clockwise goes up', '-12'),
    ('bounce', PURPLE, 'a throw variation  the hit you are on repeats faster and quieter  a dropped ball',
     'how long it bounces  1/2 .. 4 bars', '1 bar'),
]

def notes(font, S, w):
    f = Frame(font, w, 236, S, bg=(0x10, 0x10, 0x12))
    y = 4
    for name, col, what, orange, dflt in ROWS:
        f.text(12, y, 10, name, col); f.text(70, y, 9, what, WHITE)
        f.text(70, y + 13, 9, 'orange  ' + orange, LGREY); f.text(w - 12, y + 13, 9, 'default  ' + dflt, dim(LGREY), align=2)
        y += 34
    y += 4
    for t, c in [('crunch stays as a fuzz  grit stays the lo-fi crush', ORANGE),
                 ('or two keys for lift and drop  drop -12 .. -1 clockwise  then bounce waits', LGREY),
                 ('other ideas  talk  a vowel filter     squash  a hard compressor', dim(LGREY)),
                 ('reverse  chunks backwards in time     wide  a stereo chorus', dim(LGREY))]:
        f.text(12, y, 9, t, c); y += 14
    return f.im

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    a = fx_keys(font, 3); b = notes(font, 3, a.width // 3)
    im = Image.new('RGB', (a.width, a.height + b.height), (0x10, 0x10, 0x12)); im.paste(a, (0, 0)); im.paste(b, (0, a.height))
    im.save(os.path.join(out, 'fx-keys-proposal.png'))

if __name__ == '__main__': main()
