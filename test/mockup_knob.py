# Tim (2026-12-05): "Could s6 take over the orange knob? So I could change the ring mod carrier live". A proposal for
# his OK: in FX mode the orange knob sets the effect's own setting, one per effect. Same renderer as mockup_s6.py (the
# OP-1 font read from --font at render time, never copied here).
#   python3 mockup_knob.py <opfont.svg> <out dir>
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from mockup_s6 import Frame, dim, WHITE, LGREY, GREY, BLUE, GREEN, ORANGE

PURPLE = (0xC0, 0x80, 0xFF)
ROWS = [  # effect, what orange sets, range, default (as now)
    (BLUE, [('close', 'sweep length', '1/4 .. 4 bars', '1 bar'),
            ('thin', 'sweep length', '1/4 .. 4 bars', '1 bar'),
            ('wah', 'rate', '1/32 .. 1 bar', '1/8'),
            ('phase', 'sweep length', '1/4 .. 4 bars', '1 bar'),
            ('no lo', 'cutoff', '100 hz .. 2 khz', '500 hz'),
            ('no hi', 'cutoff', '150 hz .. 6 khz', '1 khz')]),
    (GREEN, [('gate', 'rate', '1/32 .. 1/4', '1/16'),
             ('pump', 'depth', '0 .. -30 db', '-16 db'),
             ('trem', 'rate', '1/32 .. 1/2', '1/8'),
             ('fade', 'length', '1/2 .. 8 bars', '1 bar')]),
    (ORANGE, [('wobble', 'depth', 'none .. twice', 'as now'),
              ('crunch', 'bits', '2 .. 8', '5'),
              ('grit', 'sample rate', '2.8 .. 22 khz', '7.4 khz'),
              ('ring', 'carrier', 'a semitone a detent  3 oct', 'from the tempo'),
              ('comb', 'pitch', 'a semitone a detent  2 oct', 'from the tempo')]),
    (LGREY, [('sway', 'rate', '1/4 .. 4 beats', '1 beat')]),
    (PURPLE, [('ghost', 'decay', '1 .. 10 s', '4 s'),
              ('lift', 'interval', '+1 .. +12 semitones', '+12'),
              ('drop', 'interval', '-1 .. -12 semitones', '-12'),
              ('throw', 'time', '1/16 .. 1/2', '1/8 dotted')]),
]

def knob(font, S):
    f = Frame(font, 720, 432, S, bg=(0x10, 0x10, 0x12))
    f.text(12, 8, 12, 's6 on  fx mode  the orange knob', WHITE)
    f.text(12, 28, 9, 'sets the effect you hold  or the last one held', LGREY)
    X = [12, 100, 250, 520]
    y = 50
    for k, h in enumerate(['effect', 'orange sets', 'range', 'default']): f.text(X[k], y, 9, h, dim(LGREY))
    y += 16
    for col, rows in ROWS:
        for name, what, rng, dflt in rows:
            f.text(X[0], y, 10, name, col); f.text(X[1], y, 10, what, WHITE)
            f.text(X[2], y, 9, rng, LGREY); f.text(X[3], y, 9, dflt, dim(LGREY))
            y += 14
        y += 5
    y += 4
    notes = [('a detent  a step      the label shows it  fx ring  880 hz', WHITE),
             ('each effect keeps its setting till power off      push orange  back to the default', LGREY),
             ('juggler mode or s6 off  orange goes back to the tape or mixer', ORANGE)]
    for t, c in notes: f.text(12, y, 9, t, c); y += 14
    return f.im

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    knob(font, 3).save(os.path.join(out, 'orange-knob.png'))

if __name__ == '__main__': main()
