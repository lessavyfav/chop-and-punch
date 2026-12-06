# s6 rev 3 (Tim, 2026-12-05): s6 is the chop juggler, Shift flips to FX mode. 0.19 (Tim): Mouth a new vowel each chop step. 0.20 (Tim): orange the vowel, a new shift each step. This draws the FX key map and the
# mode diagram with Tim's walk-through. 0.18 (Tim): Close is Thick, Formant is Mouth, Throw is Echo. 0.17 (Tim): his key order in four groups, Formant new, Pump off the keys. 0.14: sway on tracks. 0.13 (Tim): a short line under the keys saying what each effect does. 0.10 (Tim): Filter (No lo and No hi in one), 6/8, Pitch (Lift and Drop in one), Bounce. 0.7 (Tim): Ghost, a dark reverb that rings on, takes Narrow's key. 0.6 (Tim): back to that, and s6 latches on a tap. 0.5 (Tim): s6 alone is FX, Shift the juggler. 0.4: Wobble (a worn tape's wow and flutter) takes Tilt's key, D (Tim). Same renderer as mockup_s6.py (the font read from --font, never copied).
#   python3 mockup_fx.py <opfont.svg> <out dir>
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from mockup_s6 import Frame, dim, WHITE, LGREY, GREY, BLUE, GREEN, ORANGE

BLACK_PC = {1, 3, 5, 8, 10}
# 20 effects (F .. C) in Tim's groups (0.17; 0.18 names: Close is Thick, Formant is Mouth, Throw is Echo): per track, filters, weird, time; the top 4 keys pick tracks
FX = ['gate', 'trem', 'fade', 'sway',
      'filter', 'thick', 'thin', 'wah', 'mouth', 'phase', 'comb',
      'wobble', 'ring', 'pitch', 'crunch', 'grit',
      '6/8', 'bounce', 'ghost', 'echo',
      'trk 1', 'trk 2', 'trk 3', 'trk 4']
GROUP = [0] * 4 + [1] * 7 + [2] * 5 + [3] * 4 + [5] * 4
GCOL = [GREEN, BLUE, ORANGE, (0xC0, 0x80, 0xFF), None, WHITE]
GNAME = ['per track', 'filter', 'weird', 'time', '', 'tracks']

def fx_keys(font, S):
    KW, KH, BW, BH, X0, Y0 = 50, 100, 40, 58, 12, 46
    whites = [i for i in range(24) if i % 12 not in BLACK_PC]
    f = Frame(font, len(whites) * KW + 2 * X0, Y0 + KH + 32, S, bg=(0x10, 0x10, 0x12))
    f.text(X0, 8, 12, 's6  shift  fx          s6 alone  chop juggler', WHITE)
    wx = {i: X0 + n * KW for n, i in enumerate(whites)}
    def kx(i): return wx[i] if i in wx else wx[i - 1] + KW - BW / 2
    runs = []                                  # each group is named over its first run of 2 keys or more
    for i, g in enumerate(GROUP):
        if runs and runs[-1][0] == g: runs[-1][2] += 1
        else: runs.append([g, i, 1])
    first = {}
    for g, i, n in runs:
        if n >= 2: first.setdefault(g, i)
    for g, i in first.items(): f.text(kx(i) + 2, Y0 - 14, 9, GNAME[g], GCOL[g])
    for i in whites:
        x = wx[i]; trk = GROUP[i] == 5
        f.rect(x + 1, Y0, x + KW - 1, Y0 + KH, fill=(0xEC, 0xEC, 0xF0) if trk else (0xD8, 0xD8, 0xDC))
        f.text(x + KW / 2, Y0 + KH - 18, 9 if len(FX[i]) < 6 else 8, FX[i], dim(GCOL[GROUP[i]], 0.55) if GROUP[i] != 5 else (0x18, 0x18, 0x1C), align=1)
    for i in range(24):
        if i % 12 not in BLACK_PC: continue
        x = wx[i - 1] + KW - BW / 2
        f.rect(x, Y0, x + BW, Y0 + BH, fill=(0x22, 0x22, 0x26), outline=(0x55, 0x55, 0x5C), w=0.6)
        f.text(x + BW / 2, Y0 + BH - 18, 8 if len(FX[i]) < 6 else 7, FX[i], GCOL[GROUP[i]], align=1)
    f.text(X0, Y0 + KH + 12, 9, 'one effect at a time  last wins     orange sets it  push resets it     no track key  whole master', dim(LGREY))
    return f.im

# what each key does, in key order (0.13); the colour is its group's
WHAT = [
    'cuts the sound on and off every 1/16',
    'volume wobbles up and down at 1/8',
    'fades out over a bar  held on  it fades back up',
    'pans left and right once a beat',
    'dj filter  orange left low pass  middle flat  right high pass',
    'low pass sweeps shut over a bar  then back open',
    'high pass sweeps up over a bar  then back down',
    'resonant filter swings 400 hz .. 2.4 khz at 1/8',
    'vowel filter  a new shift each chop step  orange the vowel',
    'phaser  one sweep a bar',
    'metallic ringing tone tuned to the tempo',
    'wow and flutter of a worn tape',
    'ring mod  metallic  bell-like  chirps up on loud hits',
    'shifts the pitch  -12 .. +12 semitones',
    'warm fuzz  orange sets how hard',
    'lo-fi crush  thin band  low sample rate  few bits',
    'each 16th lands on a triplet  a swung feel',
    'the hit repeats like a dropped ball  held on  it bounces back',
    'dark slow wide reverb  rings on after you let go',
    '1/8 dotted echo  rings on after you let go',
]

def notes(font, S, w):
    f = Frame(font, w, 20 + 16 * (len(WHAT) + 2), S, bg=(0x10, 0x10, 0x12))
    for k, t in enumerate(WHAT):
        y = 4 + 16 * k
        f.text(12, y, 10, FX[k], GCOL[GROUP[k]]); f.text(84, y, 10, t, WHITE)
    y = 4 + 16 * len(WHAT)
    f.text(12, y, 10, 'trk 1-4', WHITE); f.text(84, y, 10, 'gate  trem  fade  sway on just those  fade and sway from each key', LGREY)
    f.text(12, y + 16, 10, 'pump', GREY); f.text(84, y + 16, 10, 'off the keys for now  its code is kept', GREY)
    return f.im

def modes(font, S):
    f = Frame(font, 700, 372, S, bg=(0x10, 0x10, 0x12))
    f.text(12, 8, 12, 's6 on  two modes', WHITE)
    def node(x, y, name, sub, col):
        f.box(x, y, x + 200, y + 46, col, fill=(0, 0, 0)); f.text(x + 100, y + 9, 12, name, col, align=1)
        f.text(x + 100, y + 29, 8, sub, dim(LGREY), align=1)
    node(70, 50, 'chop juggler', 'chops  lengths  back  up  down', LGREY)
    node(430, 50, 'fx', 'one effect  tracks 1-4', ORANGE)
    f.line([(272, 64), (428, 64)], WHITE, 1.2); f.line([(420, 60), (428, 64), (420, 68)], WHITE, 1.2)
    f.line([(272, 84), (428, 84)], WHITE, 1.2); f.line([(280, 80), (272, 84), (280, 88)], WHITE, 1.2)
    f.text(350, 54, 9, 'shift', WHITE, align=1); f.text(350, 103, 8, 'tap  latch    hold  back on release', dim(LGREY), align=1)
    f.text(70, 30, 9, 's6 down  starts here', GREEN)
    rules = ['tap s6  it latches   hold it  momentary   s6 again  off',
             'a key belongs to the mode it was pressed in',
             'lift it in its own mode  it lets go',
             'lift it in the other mode  it stays latched',
             'come back to its mode  latched keys that are up let go',
             'lengths latch  tap one  another replaces it  again  1/16',
             's6 off  everything stops  keys still down stay silent',
             'leave tape or mixer  s6 lets go']
    for k, r in enumerate(rules): f.text(70, 120 + k * 13, 9, r, WHITE if k == 0 else LGREY if k < 6 else ORANGE)
    f.text(12, 232, 10, 'walk-through', WHITE)
    steps = [('tap s6', 'juggler', 'latched  tape plays on'), ('chops 2 then 1', 'juggler', '2 1'), ('shift', 'fx', '2 1  no fx'), ('lift 2 and 1', 'fx', '2 1 keeps looping'),
             ('hold gate  trk 2', 'fx', '2 1  gate on track 2'), ('shift back', 'juggler', 'gate on track 2  chops let go'),
             ('shift again', 'fx', 'gate lets go'), ('s6 again', '-', 'all stop  in time')]
    for k, (do, mode, hear) in enumerate(steps):
        y = 248 + k * 14
        f.text(12, y, 9, str(k + 1), dim(LGREY)); f.text(28, y, 9, do, WHITE)
        f.text(220, y, 9, mode, ORANGE if mode == 'fx' else LGREY); f.text(320, y, 9, hear, LGREY)
    return f.im

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    a = fx_keys(font, 3); b = notes(font, 3, a.width // 3)
    from PIL import Image
    im = Image.new('RGB', (a.width, a.height + b.height), (0x10, 0x10, 0x12)); im.paste(a, (0, 0)); im.paste(b, (0, a.height))
    im.save(os.path.join(out, 'fx-keys.png'))
    modes(font, 3).save(os.path.join(out, 'modes.png'))

if __name__ == '__main__': main()
