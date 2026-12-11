# Chop And Punch's two key maps as SVG: the chop juggler (key 6, s6 in the firmware, alone) and FX mode (6 + Shift), on the OP-1's 24 keys, low F
# to the second E. The manual draws them inline (manual/make_page.py); MANUAL.md and the GitHub page show them as PNGs:
#   python3 test/keymap.py <out dir>      (from tapetricks/: keys-chop.png and keys-fx.png, with headless Chrome)
import os, subprocess, sys

NOTE = ['F', 'F#', 'G', 'G#', 'A', 'A#', 'B', 'C', 'C#', 'D', 'D#', 'E']
BLACK_PC = {1, 3, 5, 8, 10}
# kinds: (dark ink on a white key, light ink on a black key)
INK = {'chop': ('#4f72e8', '#8fa9ff'), 'len': ('#1d1d1b', '#f0f0ec'), 'hold': ('#364b92', '#9fb3f0'),
       'trk': ('#3d8a3a', '#7fe07b'), 'filt': ('#4f72e8', '#8fa9ff'), 'weird': ('#d9482b', '#ff8a6c'),
       'time': ('#8656cc', '#c9a3ff'), 'track': ('#1d1d1b', '#f0f0ec'), 'rec': ('#e0203c', '#ff6b80')}
CHOP = [(str(i + 1), 'chop') for i in range(16)] + [('1/8', 'len'), ('Back', 'hold'), ('1/4', 'len'), ('8T', 'len'),
        ('Order', 'len'), ('4T', 'len'), ('2x', 'len'), ('Latch', 'len')]           # 0.24 (Tim): Latch in place of 16T; 0.27: Order, 2x
CHOP_GROUPS = [(0, 'CHOPS 1–16', 'chop'), (16, 'LENGTHS · BACK · ORDER · 2X · LATCH', 'len')]
FX = ([('Record', 'rec')] + [(n, 'trk') for n in ('Gate', 'Trem', 'Fade', 'Sway')] +     # 0.24 (Tim): Record on low F, 6/8 gone
      [(n, 'filt') for n in ('Filter', 'Thick', 'Thin', 'Wah', 'Mouth', 'Phase', 'Comb')] +
      [(n, 'weird') for n in ('Wobble', 'Ring', 'Pitch', 'Crunch', 'Grit')] +
      [(n, 'time') for n in ('Bounce', 'Ghost', 'Echo')] + [('Track %d' % t, 'track') for t in (1, 2, 3, 4)])
FX_GROUPS = [(0, 'REC', 'rec'), (1, 'VOLUME / PAN', 'trk'), (5, 'FILTER', 'filt'), (12, 'WEIRD', 'weird'), (17, 'TIME', 'time'),
             (20, 'TRACKS', 'track')]

def svg(kind, label=None):
    keys, groups = (CHOP, CHOP_GROUPS) if kind == 'chop' else (FX, FX_GROUPS)
    WW, KH, GAP, BW, X0, TOP = 50, 52, 4, 40, 10, 24
    whites = [i for i in range(24) if i % 12 not in BLACK_PC]
    wx = {i: X0 + n * (WW + GAP) for n, i in enumerate(whites)}
    W = X0 * 2 + len(whites) * (WW + GAP) - GAP; H = TOP + 2 * KH + 6 + 10
    def kx(i): return wx[i] if i in wx else wx[i - 1] + WW + GAP / 2 - BW / 2
    g = ['<rect x="0" y="0" width="%d" height="%d" rx="8" fill="#f4f4ef"/>' % (W, H)]
    for i, (name, k) in enumerate(keys):
        black = i % 12 in BLACK_PC
        x, y, w = kx(i), TOP if black else TOP + KH + 6, BW if black else WW
        g.append('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="%s" stroke="%s" stroke-width="1"/>'
                 % (x, y, w, KH, '#2b2b2e' if black else '#ffffff', '#2b2b2e' if black else '#c9cbc2'))
        g.append('<text x="%g" y="%g" class="nt" fill="%s">%s</text>' % (x + 5, y + 11, '#8a8c84', NOTE[i % 12]))
        size = 13 if kind == 'chop' and k == 'chop' else 11 if len(name) <= 5 else 10
        g.append('<text x="%g" y="%g" class="nm" font-size="%d" text-anchor="middle" fill="%s">%s</text>'
                 % (x + w / 2, y + KH - 13, size, INK[k][1 if black else 0], name))
    ends = [i for i, _, _ in groups[1:]] + [len(keys)]
    for (i, name, k), e in zip(groups, ends):        # each name centred over its keys (Tim, 0.23: "this tagging will look better")
        last = e - 1; right = kx(last) + (BW if last % 12 in BLACK_PC else WW)
        g.append('<text x="%g" y="15" class="gp" text-anchor="middle" fill="%s">%s</text>' % ((kx(i) + right) / 2, INK[k][0], name))
    return ('<svg class="keymap" viewBox="0 0 %d %d" role="img" aria-label="%s"><style>.nt{font:600 8px -apple-system,Helvetica,sans-serif}'
            '.nm{font-family:-apple-system,Helvetica,Arial,sans-serif;font-weight:600}.gp{font:700 9px -apple-system,Helvetica,sans-serif;letter-spacing:.08em}'
            '</style>%s</svg>' % (W, H, label or kind, ''.join(g))), (W, H)

def png(kind, out, scale=2):
    s, (W, H) = svg(kind)
    s = s.replace('<svg ', '<svg width="%d" height="%d" ' % (W * scale, H * scale), 1)
    page = os.path.join(os.path.dirname(os.path.abspath(out)), '.keymap-%s.html' % kind)
    open(page, 'w').write('<!doctype html><html><body style="margin:0;background:transparent">%s</body></html>' % s)
    chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
    subprocess.run([chrome, '--headless', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
                    '--window-size=%d,%d' % (W * scale, H * scale), '--screenshot=' + os.path.abspath(out), 'file://' + page],
                   check=True, capture_output=True)
    os.remove(page); print(out)

if __name__ == '__main__':
    d = sys.argv[1]; os.makedirs(d, exist_ok=True)
    for k in ('chop', 'fx'): png(k, os.path.join(d, 'keys-%s.png' % k))
