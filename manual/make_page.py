# Chop And Punch's manual in the hundekraft manual's format (its manual.css, figures and key images, GPL-3.0 from
# hundekraft.github.io/op1-workshop), laid out as Heaven's Gates' and Bitsy's pages (landscape A4, a section a page,
# text left, screens right). Copied from design/templates/manual/make_page.py; unlike Bitsy's, the text isn't kept
# twice: every page is built from ../MANUAL.md (test/mdlite.py), and each section's images say where its figures go:
# a screen (img/tapechop-*.png) on the right, a key map (img/keys-*.png) across the foot, drawn here as SVG
# (test/keymap.py). Key 6 beside the title is keys/key6.svg (test/key6.py, 0.24: Tim). In MANUAL.md, <!-- right --> sends what follows to the right column.
# The screens come from Chop And Punch's own screen code (test/render_ui.c, printed by test/render_ui.py).
# Run from manual/: python3 make_page.py [--font <opfont.svg>] [--pdf] [--version 0.19] [--rev r1]
#   --font renders the screens into img/ first (after building test/render_ui; needs the firmware's opfont.svg,
#          which is read, never copied), and the key maps' PNGs (for MANUAL.md and the GitHub page)
#   --pdf  prints index.html to "Chop And Punch <version> manual[ <rev>].pdf" with Chrome
#   --version: plugin.json's by default
import argparse, html, json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, 'test'))
import mdlite, keymap
VERSION = json.load(open(os.path.join(ROOT, 'chopunch', 'plugin.json')))['version']
NAME = 'Chop And Punch'

def key(name, alt=None): return '<img class="okey" src="keys/%s.png" alt="%s" title="%s">' % (name, alt or name, alt or name)
def chipkey(name): return '<span class="okey okey-text" title="%s">%s</span>' % (name, name)
def enc(c, name): return '<span class="enc enc-%s">%s</span>' % (c, name)
DASH = '<span class="none">–</span>'

def deco(h, chips=False):
    """orange the knob as an encoder label (not "an orange bar" or "orange squares"); in the quick start, Shift and T1
    as keys. Only text between tags is touched."""
    def fix(t):
        t = re.sub(r'(?<!dim )\b([Oo]range)\b(?! (?:bar|squares|where|is))', lambda m: enc('o', m.group(1)), t)   # (0.24: the loop edge's colours)
        if chips: t = re.sub(r'\bShift\b', chipkey('Shift'), t); t = re.sub(r'\bT1\b', key('T1'), t)
        return t
    return ''.join(p if p.startswith('<') else fix(p) for p in re.split(r'(<[^>]+>)', h))
def inl(s, chips=False): return deco(mdlite.inline(s), chips)

FIG = [0]
def fig(img, cap):
    FIG[0] += 1
    return ('<figure class="screen"><img src="img/%s" width="752" height="376" alt="%s"><figcaption><b>Fig. %d</b> %s'
            '</figcaption></figure>' % (img, html.escape(re.sub(r'[*`]', '', cap)), FIG[0], inl(cap)))
def keyfig(kind, cap):
    FIG[0] += 1
    s, _ = keymap.svg(kind, re.sub(r'[*`]', '', cap))
    return '<figure class="screen diagram keys">%s<figcaption><b>Fig. %d</b> %s</figcaption></figure>' % (s, FIG[0], inl(cap))

def table(head, rows, cls='', cols=None):
    h = '<div class="table"><table class="%s">' % cls
    if cols: h += '<colgroup>%s</colgroup>' % ''.join('<col style="width:%s">' % w for w in cols)
    h += '<thead><tr>%s</tr></thead><tbody>' % ''.join('<th>%s</th>' % inl(x) for x in head)
    for r in rows: h += '<tr>%s</tr>' % ''.join('<td>%s</td>' % (inl(c) if c else DASH) for c in r)
    return h + '</tbody></table></div>'

def text(bl, first=False):
    """a column's blocks as HTML; the first paragraph of the first page is the lede"""
    out = []
    for b in bl:
        if b[0] == 'p':
            lede = first and not out
            out.append('<p%s>%s</p>' % (' class="lede"' if lede else '', inl(b[1])))
        elif b[0] in ('ul', 'ol'): out.append('<%s class="tight">%s</%s>' % (b[0], ''.join('<li>%s</li>' % inl(x) for x in b[1]), b[0]))
        elif b[0] == 'table': out.append(table(b[1], b[2], 'walk' if b[1][0] == '' else ''))
    return ''.join(out)

def sheet(title, left, right, below='', anchor='', cls=''):
    return ('<section class="sheet %s"><h4%s>%s</h4><div class="cols"><div class="l">%s</div><div class="r">%s</div></div>%s</section>'
            % (cls, ' id="%s"' % anchor if anchor else '', title, left, right, below))

def anchor(title): return re.sub(r'[^a-z0-9]+', '-', title.lower()).strip('-')

def section(title, bl):
    if title == 'Quick start':
        ol = next(b for b in bl if b[0] == 'ol')[1]; tb = next(b for b in bl if b[0] == 'table')
        lede = ''.join('<p class="lede">%s</p>' % inl(b[1]) for b in bl if b[0] == 'p')   # what it is, before the cards
        cards = []
        for it in ol:
            m = re.match(r'\*\*(.+?)\*\*\s*(.*)', it)
            cards.append('<li><b>%s</b><p>%s</p></li>' % (m.group(1).rstrip('.'), inl(m.group(2), True)))
        g = '<div class="glance g3"><h5>At a glance</h5><table><colgroup><col class="g0"><col><col></colgroup><thead><tr><th></th>'
        g += ''.join('<th>%s</th>' % inl(x) for x in tb[1][1:]) + '</tr></thead><tbody>'
        for r in tb[2]: g += '<tr><th>%s</th>%s</tr>' % (inl(r[0]), ''.join('<td>%s</td>' % inl(c) for c in r[1:]))
        g += '</tbody></table></div>'
        return ('<section class="hg-quick"><h4 id="quick">Quick start</h4>%s<ol class="qs-steps">%s</ol>%s</section>' % (lede, ''.join(cards), g))
    if title == 'The effects':
        intro, groups, cur = [], [], None
        for b in bl:
            if b[0] == 'p' and re.fullmatch(r'\*\*(.+)\*\*', b[1]): cur = [re.fullmatch(r'\*\*(.+)\*\*', b[1]).group(1), None]; groups.append(cur)
            elif b[0] == 'table' and cur: cur[1] = b
            else: intro.append(b)
        body = ''.join('<div class="pgroup fx-%s"><h5>%s</h5>%s</div>' % (anchor(n), n, table(t[1], t[2], 'fxs', ['14%', '12%', '42%', '32%']))
                       for n, t in groups)
        return '<section class="sheet effects"><h4 id="effects">The effects</h4>%s<div class="patcols">%s</div></section>' % (text(intro), body)
    if title == 'Good to know':
        ul = next(b for b in bl if b[0] == 'ul')[1]
        return '<section class="sheet"><h4 id="good">Good to know</h4><ul class="tight good">%s</ul></section>' % ''.join('<li>%s</li>' % inl(x) for x in ul)
    left, right, below = [], [], []
    side = left
    for b in bl:
        if b[0] == 'html' and '<!-- right -->' in b[1]: side = right; continue
        if b[0] == 'img':
            f = os.path.basename(b[2])
            if f.startswith('keys-'): below.append(('key', f[5:-4], b[1]))
            else: right.append(('fig', f, b[1]))
            continue
        side.append(b)
    def col(items, first=False):
        h, run = '', []
        for it in items + [None]:
            if it is None or (isinstance(it, tuple) and it[0] in ('fig', 'key')):
                if run: h += text(run, first); run = []
                if it: h += fig(it[1], it[2])
            else: run.append(it)
        return h
    nfig = sum(1 for r in right if r[0] == 'fig')
    cls = ('first ' if title == 'What is this?' else '') + ('figs3' if nfig >= 3 else 'figs2' if nfig == 2 else '') + (' haskeys' if below else '')
    return sheet(title, col(left, title == 'What is this?'), col(right), ''.join(keyfig(k, c) for _, k, c in below), anchor(title), cls)

def page():
    FIG[0] = 0
    bl = mdlite.blocks(open(os.path.join(ROOT, 'MANUAL.md')).read())
    tagline = next(b[1] for b in bl if b[0] == 'p').strip('*')
    secs, cur = [], None
    for b in bl:
        if b[0] == 'h' and b[1] == 2: cur = (b[2], []); secs.append(cur)
        elif cur: cur[1].append(b)
    body = '<h3 id="chopandpunch" class="engine">%s</h3><p class="tagline">%s</p>%s' % (NAME, html.escape(tagline), ''.join(section(t, s) for t, s in secs))
    up = NAME.upper()
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{NAME} {VERSION} / Manual</title>
<link rel="stylesheet" href="css/style.css"><link rel="stylesheet" href="css/manual.css"><link rel="stylesheet" href="css/page.css">
</head><body class="manual-page">
<header><span class="wordmark">chop and punch <span>a tape trick for hundekraft</span></span><span class="edition">ORIGINAL OP–1 · R246 · {up} {VERSION}</span></header>
<main class="manual">
<div class="manual-grid single"><article class="manual-body"><div class="eyebrow">{up} {VERSION} / MANUAL</div><img class="k6hero" src="keys/key6.svg" alt="Key 6" title="Key 6">{body}
<aside class="about"><p><b>{NAME} {VERSION}</b> for hundekraft 3.3.1 or newer on the original OP-1 (R246). Add <code>chopunch.knl</code> under Your plugins in the hundekraft workshop, send it, and press {key('T1')} on the OP-1.</p><p>A community plugin, not part of hundekraft. This page follows the hundekraft manual&#x27;s layout. The screens are drawn from the plugin&#x27;s own screen code, with the OP-1&#x27;s font.</p></aside></article></div>
</main>
</body></html>
"""

CW = 65536                                              # chopunch.c CW_FULL
# each figure's state, for test/render_ui: chop:len,order,width,n,held,play,head,back,nomem / punch:fx,k,tracks,mem
# (len 0 1/16, 1 1/8, 3 8T; order 0 press, 1 Up, 2 Down; fx: chopunch.c's enum, 4 filter, 6 gate (0.24: k 2 is 1/16), 15 sway, 16 ghost,
# 19 echo). Mouth is left out: its orange values moved in 0.19 and 0.20.
SCENES = {
    'tapechop-chop': 'chop:0,0,%d,16,548,5,358,0,0' % (-CW // 4),     # chops 3 6 10, 6 playing, the first 75 %
    'tapechop-punch': 'punch:19,5,0,1',                                # echo, 1/8 dotted (0.26: k 5)
    'tapechop-press': 'chop:0,0,0,16,2114,6,416,0,0',                  # chops 2 7 12, 7 playing
    'tapechop-up': 'chop:1,1,0,8,74,3,435,0,0',                        # 1/8 up
    'tapechop-down': 'chop:3,2,0,12,1156,7,640,0,0',                   # 8T down
    'tapechop-back': 'chop:0,0,0,16,548,5,358,1,0',                    # back held: mirrored
    'tapechop-w-first': 'chop:0,0,%d,16,548,5,358,0,0' % (-CW * 3 // 4),
    'tapechop-w-whole': 'chop:0,0,0,16,548,5,358,0,0',
    'tapechop-w-last': 'chop:0,0,%d,16,548,5,358,0,0' % (CW // 2),
    'tapechop-filter': 'punch:4,9,0,1',                                # low pass 1 khz
    'tapechop-gate': 'punch:6,3,0,1',                                  # no tracks (0.26: k 3 is 1/16)
    'tapechop-gate-13': 'punch:6,3,5,1',                               # tracks 1 and 3
    'tapechop-sway': 'punch:15,6,10,1',                                # tracks 2 and 4, 1/4 (0.26: k 6)
    'tapechop-none': 'punch:-1,0,0,1',
    'tapechop-nomem': 'punch:19,5,0,0',                                # echo without the pool buffer
    'tapechop-back-nomem': 'chop:0,0,0,16,548,5,358,1,1',
    'tapechop-two': 'two:16,3,20,24,0',                                # 0.22: ghost held, then mouth (orange turns mouth)
    'tapechop-two-gate': 'two:4,8,6,3,9',                              # filter, then gate on tracks 1 and 4
    # 0.24: Record + Filter at 1.35 bars of 2, writing since 1.05 (red); the loop holds effects at 0.10-0.45, 0.70-1.00,
    # 1.75-1.92 bars (test/screens_map.py's map-rec; render_ui's LOOP and MAP, in ticks)
    'tapechop-record': 'LOOP=2,4147,1,1,922;MAP=307-1382,2150-3072,3226-4608,5376-5898|punch:4,9,0,1',
    'tapechop-latch': 'LATCH=1|chop:0,0,0,16,548,5,358,0,0',          # Latch on: chops 3 6 10
    'tapechop-2x': 'DBL=1|chop:0,1,0,16,548,5,358,0,0',               # 0.27: 2x on, forward, chops 3 6 10
    'tapechop-looplen': 'LOOP=2,1500,0,0;LEN=2|punch:-1,0,0,1',       # 0.27: orange pushed and turned, 2 bars
}

def render(font_path):
    import opfont_render as R, render_ui as U
    from PIL import Image
    font = R.load_font(font_path); os.makedirs(os.path.join(HERE, 'img'), exist_ok=True)
    for name, sc in SCENES.items():
        U.frame(font, sc, 5).resize((752, 376), Image.LANCZOS).save(os.path.join(HERE, 'img', name + '.png'))
    for k in ('chop', 'fx'): keymap.png(k, os.path.join(HERE, 'img', 'keys-%s.png' % k))
    print('rendered', len(SCENES), 'screens and 2 key maps into img/')

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('--font'); ap.add_argument('--pdf', action='store_true')
    ap.add_argument('--rev'); ap.add_argument('--version')
    a = ap.parse_args()
    if a.version: VERSION = a.version
    if a.font: render(a.font)
    open(os.path.join(HERE, 'index.html'), 'w').write(page()); print('wrote index.html')
    if a.pdf:
        out = os.path.join(HERE, '%s %s manual%s.pdf' % (NAME, VERSION, ' ' + a.rev if a.rev else ''))
        chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
        subprocess.run([chrome, '--headless', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=' + out,
                        'file://' + os.path.join(HERE, 'index.html')], check=True, capture_output=True)
        print('wrote', out)
