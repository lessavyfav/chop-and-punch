# Key 6, the drawing on page 1 of the manual (Tim, 2026-12-06: "some image like the knobs but for the button 6s").
# Drawn as the knob images (keys/knob-*.png) are: flat vector, cool greys, light from the top left, darker facets to the
# bottom right. From Tim's photos of the key: a square key, a raised round cap with a bevel where it meets the square,
# "6" in thin black with a straight diagonal top, and under it the orange •••• (one big dot, three small).
#   python3 test/key6.py            (from tapetricks/: writes manual/keys/key6.svg)
import math, os

INK, DOT = '#1f2120', '#f0603a'

def six():
    """the 6: a bowl and a straight stroke from the top right into it, at the bowl's left tangent"""
    cx, cy, r, P = 50.2, 46.6, 5.9, (53.6, 30.4)
    dx, dy = P[0] - cx, P[1] - cy; d = math.hypot(dx, dy)
    t = math.atan2(dy, dx) - math.acos(r / d)
    return (f'<path d="M{P[0]} {P[1]} L{cx + r * math.cos(t):.2f} {cy + r * math.sin(t):.2f}" fill="none" stroke="{INK}" stroke-width="1.6"/>'
            f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{INK}" stroke-width="1.6"/>')

def svg(px=124, u='k6'):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="{px}" height="{px}" viewBox="0 0 100 100">
<defs>
 <linearGradient id="{u}sq" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#e7e7ed"/><stop offset=".55" stop-color="#dcdce3"/><stop offset="1" stop-color="#cfd0d8"/></linearGradient>
 <linearGradient id="{u}bev" x1=".15" y1=".1" x2=".85" y2=".9"><stop offset="0" stop-color="#f4f4f7"/><stop offset=".5" stop-color="#dadae1"/><stop offset="1" stop-color="#b8bac5"/></linearGradient>
 <linearGradient id="{u}top" x1=".2" y1="0" x2=".8" y2="1"><stop offset="0" stop-color="#ececf1"/><stop offset="1" stop-color="#dedee5"/></linearGradient>
 <clipPath id="{u}clip"><rect x="2" y="2" width="96" height="96" rx="9"/></clipPath>
</defs>
<rect x="2" y="2" width="96" height="96" rx="9" fill="url(#{u}sq)"/>
<g clip-path="url(#{u}clip)" opacity=".35"><path d="M2 2 H70 L2 70 Z" fill="#ececf1"/><path d="M98 98 H40 L98 40 Z" fill="#cdced6"/></g>
<circle cx="51.3" cy="52.3" r="32.4" fill="#bfc1cb" opacity=".75"/>
<circle cx="50" cy="50" r="31.5" fill="url(#{u}bev)"/>
<path d="M27.7 72.3 A31.5 31.5 0 0 0 72.3 27.7" fill="none" stroke="#aeb0bc" stroke-width=".9" opacity=".8"/>
<path d="M30.2 30.2 A28 28 0 0 1 69.8 30.2" fill="none" stroke="#fff" stroke-width="1.1" opacity=".75"/>
<circle cx="50" cy="50" r="27.3" fill="url(#{u}top)"/>
<path d="M30.7 69.3 A27.3 27.3 0 0 0 69.3 30.7" fill="none" stroke="#d2d3da" stroke-width="1.2"/>
{six()}
<circle cx="41.6" cy="60.6" r="2.55" fill="{DOT}"/><circle cx="47.6" cy="60.6" r="1.15" fill="{DOT}"/><circle cx="52.1" cy="60.6" r="1.15" fill="{DOT}"/><circle cx="56.6" cy="60.6" r="1.15" fill="{DOT}"/>
<rect x="2.4" y="2.4" width="95.2" height="95.2" rx="8.7" fill="none" stroke="#c2c3cc" stroke-width=".8"/>
<path d="M4 18 V11 A8.5 8.5 0 0 1 11 3.2 H40" fill="none" stroke="#fff" stroke-width=".9" opacity=".7" stroke-linecap="round"/>
</svg>
'''

if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = os.path.join(root, 'manual', 'keys', 'key6.svg')
    open(out, 'w').write(svg()); print(out)
