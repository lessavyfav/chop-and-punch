# Tim's icon SVGs (test/icons/: chop.svg the butcher's knife, punch.svg the fist; Illustrator exports, strokes only) as
# polylines for the pop-up's little window: the mockup draws them, and Chop And Punch draws the same points with
# op1_raster_line. Paths (M L H V C S Z, either case), lines and circles; curves flattened, then thinned to what a
# device pixel can show.
#   import svgicon; polys = svgicon.fit(svgicon.load(path), cx, cy, size)    # screen units
import math, re
import xml.etree.ElementTree as ET

NUM = re.compile(r'[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?')
TOK = re.compile(r'[MmLlHhVvCcSsZz]|[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?')

def _cubic(p0, p1, p2, p3, step):
    L = math.dist(p0, p1) + math.dist(p1, p2) + math.dist(p2, p3)
    n = max(2, math.ceil(L / step))
    out = []
    for i in range(1, n + 1):
        t = i / n; u = 1 - t
        out.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                    u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))
    return out

def path(d, step):
    toks = TOK.findall(d); i = 0; polys = []; cur = None; start = None; pt = (0.0, 0.0); last_c2 = None; cmd = None
    def nums(k):
        nonlocal i
        v = [float(t) for t in toks[i:i + k]]; i += k; return v
    while i < len(toks):
        if re.match(r'[A-Za-z]', toks[i]): cmd = toks[i]; i += 1
        rel = cmd.islower(); c = cmd.upper(); ox, oy = pt if rel else (0.0, 0.0)
        if c == 'Z':
            if cur: cur.append(start); polys.append(cur)
            cur = None; pt = start; last_c2 = None; continue
        if c == 'M':
            x, y = nums(2); pt = (ox + x, oy + y)
            if cur: polys.append(cur)
            cur = [pt]; start = pt; last_c2 = None; cmd = 'l' if rel else 'L'; continue
        if c == 'L': x, y = nums(2); pt = (ox + x, oy + y); cur.append(pt); last_c2 = None
        elif c == 'H': (x,) = nums(1); pt = ((ox if rel else 0) + x, pt[1]); cur.append(pt); last_c2 = None
        elif c == 'V': (y,) = nums(1); pt = (pt[0], (oy if rel else 0) + y); cur.append(pt); last_c2 = None
        elif c in 'CS':
            if c == 'C': x1, y1, x2, y2, x, y = nums(6); c1 = (ox + x1, oy + y1)
            else:
                x2, y2, x, y = nums(4)
                c1 = (2 * pt[0] - last_c2[0], 2 * pt[1] - last_c2[1]) if last_c2 else pt
            c2 = (ox + x2, oy + y2); end = (ox + x, oy + y)
            cur += _cubic(pt, c1, c2, end, step); pt = end; last_c2 = c2
    if cur: polys.append(cur)
    return polys

def load(svg, step=4.0):
    """the SVG's strokes as polylines, in its own units"""
    polys = []
    for el in ET.parse(svg).getroot().iter():
        tag = el.tag.split('}')[-1]; a = el.attrib
        if tag == 'path': polys += path(a['d'], step)
        elif tag == 'line': polys.append([(float(a['x1']), float(a['y1'])), (float(a['x2']), float(a['y2']))])
        elif tag == 'circle':
            cx, cy, r = float(a['cx']), float(a['cy']), float(a['r'])
            n = max(8, math.ceil(2 * math.pi * r / step))
            polys.append([(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n)) for k in range(n + 1)])
    return polys

def _dp(pts, tol):                                   # Douglas-Peucker
    if len(pts) < 3: return pts
    a, b = pts[0], pts[-1]; L = math.dist(a, b); best, k = -1, 0
    for j in range(1, len(pts) - 1):
        p = pts[j]
        d = abs((b[0] - a[0]) * (a[1] - p[1]) - (a[0] - p[0]) * (b[1] - a[1])) / L if L > 1e-9 else math.dist(a, p)
        if d > best: best, k = d, j
    if best <= tol: return [a, b]
    return _dp(pts[:k + 1], tol)[:-1] + _dp(pts[k:], tol)

def fit(polys, cx, cy, size, tol=0.25, mirror=False):
    """scaled so the longer side is `size` screen units, centred on (cx, cy); thinned to `tol` units"""
    xs = [p[0] for q in polys for p in q]; ys = [p[1] for q in polys for p in q]
    k = size / max(max(xs) - min(xs), max(ys) - min(ys)); mx, my = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    out = []
    for q in polys:
        pts = [(cx + (-1 if mirror else 1) * (x - mx) * k, cy + (y - my) * k) for x, y in q]
        out.append(_dp(pts, tol))
    return out
