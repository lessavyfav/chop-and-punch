# A preview of the GitHub page (README.md) as GitHub draws it, at a phone's width, to a PNG with headless
# Chrome: Markdown by test/mdlite.py, GitHub's look in a short stylesheet. The shields badges are drawn here (no
# request goes out: the network is off), and the 2x2 grid is fitted to the width. Paths resolve from tapetricks/,
# as they will from the repo's root.
#   python3 test/readme_preview.py [README.md] [build/readme-preview.png]      (from tapetricks/)
import base64, os, re, subprocess, sys, urllib.parse
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import mdlite
WIDTH, SCALE = 412, 3                                    # CSS px (a large phone), device pixels a px

CSS = """
html,body{margin:0;background:#fff;width:WIDTHpx;overflow:hidden}
.markdown-body{box-sizing:border-box;padding:16px;font:16px/1.5 -apple-system,BlinkMacSystemFont,"Segoe UI","Noto Sans",Helvetica,Arial,sans-serif;color:#1f2328;word-wrap:break-word}
.markdown-body h2{font-size:1.5em;font-weight:600;line-height:1.25;margin:24px 0 16px;padding-bottom:.3em;border-bottom:1px solid #d1d9e0b3}
.markdown-body h3{font-size:1.25em;font-weight:600;line-height:1.25;margin:24px 0 16px}
.markdown-body p,.markdown-body ul,.markdown-body ol,.markdown-body table{margin:0 0 16px}
.markdown-body ul,.markdown-body ol{padding-left:2em}
.markdown-body li+li{margin-top:.25em}
.markdown-body a{color:#0969da;text-decoration:none}
.markdown-body img{max-width:100%;box-sizing:content-box}
.markdown-body code{font:85% ui-monospace,SFMono-Regular,Menlo,monospace;background:#818b981f;padding:.2em .4em;border-radius:6px}
.markdown-body table{border-collapse:collapse;border-spacing:0;display:block;width:max-content;max-width:100%;overflow:auto}
.markdown-body th,.markdown-body td{padding:6px 13px;border:1px solid #d1d9e0}
.markdown-body th{font-weight:600}
.markdown-body tr:nth-child(2n){background:#f6f8fa}
.markdown-body table.grid{display:table;width:100%;table-layout:fixed}
.markdown-body table.grid td{padding:6px 8px;font-size:14px}
.markdown-body table.grid p{margin:6px 0 0}
"""

def badge(url):
    """a shields.io badge drawn locally: (label, message, colour, style)"""
    u = urllib.parse.urlparse(url); q = urllib.parse.parse_qs(u.query); style = q.get('style', ['flat'])[0]
    if '/github/v/release/' in u.path: label, msg, col = q.get('label', ['release'])[0], 'v' + __import__('json').load(open(os.path.join(ROOT, 'chopunch', 'plugin.json')))['version'], q.get('color', ['blue'])[0]
    else:
        parts = re.split(r'(?<!-)-(?!-)', urllib.parse.unquote(u.path.split('/badge/', 1)[1]))
        label, msg, col = [p.replace('--', '-').replace('_', ' ') for p in parts[:2]] + [parts[2]]
    big = style == 'for-the-badge'
    if big: label, msg = label.upper(), msg.upper()
    cw = 7.2 if big else 6.4; h = 28 if big else 20; pad = 12 if big else 6
    lw, mw = len(label) * cw + 2 * pad, len(msg) * cw + 2 * pad
    fg = '#fff' if col.upper() not in ('E8E8EE', '00ED95') else '#1f2328'
    fs = 'font:%s %dpx Verdana,DejaVu Sans,sans-serif%s' % ('700' if big else '400', 10 if big else 11, ';letter-spacing:.1em' if big else '')
    svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d"><rect width="%d" height="%d" fill="#555"/>'
           '<rect x="%d" width="%d" height="%d" fill="#%s"/><g style="%s" text-anchor="middle">'
           '<text x="%g" y="%g" fill="#fff">%s</text><text x="%g" y="%g" fill="%s">%s</text></g></svg>'
           % (lw + mw, h, lw, h, lw, mw, h, col, fs, lw / 2, h * 0.68, label, lw + mw / 2, h * 0.68, fg, msg))
    return 'data:image/svg+xml;base64,' + base64.b64encode(svg.encode()).decode()

def main():
    src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'README.md')
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'build', 'readme-preview.png')
    body = mdlite.to_html(open(src).read())
    body = re.sub(r'src="(https://img\.shields\.io/[^"]+)"', lambda m: 'src="%s"' % badge(m.group(1).replace('&amp;', '&')), body)
    body = body.replace('<table>\n  <tr>\n    <td width="50%"', '<table class="grid">\n  <tr>\n    <td width="50%"', 1)
    page = ('<!doctype html><html><head><meta charset="utf-8"><base href="file://%s/"><style>%s</style></head>'
            '<body><article class="markdown-body">%s</article></body></html>' % (ROOT, CSS.replace("WIDTH", str(WIDTH)), body))
    tmp = os.path.join(os.path.dirname(os.path.abspath(out)), '.preview.html'); open(tmp, 'w').write(page)
    chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
    raw = out + '.raw.png'
    subprocess.run([chrome, '--headless', '--disable-gpu', '--hide-scrollbars', '--host-resolver-rules=MAP * ~NOTFOUND',
                    '--force-device-scale-factor=%d' % SCALE, '--window-size=%d,9000' % WIDTH, '--screenshot=' + raw,
                    'file://' + tmp], check=True, capture_output=True)
    os.remove(tmp)
    im = Image.open(raw).convert('RGB'); os.remove(raw)
    w, h = im.size; px = im.load(); y = h - 1
    while y > 0 and all(px[x, y] == (255, 255, 255) for x in range(0, w, 7)): y -= 1
    im.crop((0, 0, w, min(h, y + 16 * SCALE))).save(out); print(out, im.width, y + 16 * SCALE)

if __name__ == '__main__': main()
