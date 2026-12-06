# A small Markdown to HTML converter, enough for MANUAL.md (manual/make_page.py builds the manual's pages from it) and
# for the GitHub page's preview (test/readme_preview.py): headings, paragraphs, - and 1. lists, | tables, **bold**,
# *italic*, `code`, [links](url), ![images](src) and raw HTML blocks (a line starting with <, up to a blank line).
import html, re

def inline(s):
    s = html.escape(s, quote=False)
    s = re.sub(r'`([^`]+)`', r'<code>\1</code>', s)
    s = re.sub(r'!\[([^\]]*)\]\(([^)\s]+)\)', r'<img src="\2" alt="\1">', s)
    s = re.sub(r'\[([^\]]+)\]\(([^)\s]+)\)', r'<a href="\2">\1</a>', s)
    s = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', s)
    s = re.sub(r'(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])', r'<em>\1</em>', s)
    return s

def cells(row): return [c.strip() for c in row.strip().strip('|').split('|')]

def blocks(md):
    """the document as blocks: ('h', level, text), ('p', text), ('ul' / 'ol', [items]), ('table', head, rows),
    ('img', alt, src), ('html', text)"""
    out, lines, i = [], md.splitlines(), 0
    while i < len(lines):
        ln = lines[i]
        if not ln.strip(): i += 1; continue
        m = re.match(r'(#{1,6}) (.*)', ln)
        if m: out.append(('h', len(m.group(1)), m.group(2).strip())); i += 1; continue
        if ln.lstrip().startswith('<'):
            j = i
            while j < len(lines) and lines[j].strip(): j += 1
            out.append(('html', '\n'.join(lines[i:j]))); i = j; continue
        m = re.match(r'!\[([^\]]*)\]\(([^)\s]+)\)\s*$', ln.strip())
        if m: out.append(('img', m.group(1), m.group(2))); i += 1; continue
        if ln.startswith('|'):
            rows = []
            while i < len(lines) and lines[i].startswith('|'): rows.append(cells(lines[i])); i += 1
            out.append(('table', rows[0], [r for r in rows[1:] if not all(re.fullmatch(r':?-+:?', c) for c in r)])); continue
        m = re.match(r'(\s*)(- |\d+\. )', ln)
        if m:
            kind = 'ol' if m.group(2)[0].isdigit() else 'ul'; items = []
            while i < len(lines) and lines[i].strip():
                m2 = re.match(r'\s*(- |\d+\. )(.*)', lines[i])
                if m2: items.append(m2.group(2))
                else: items[-1] += ' ' + lines[i].strip()
                i += 1
            out.append((kind, items)); continue
        j = i
        while j < len(lines) and lines[j].strip() and not lines[j].startswith(('|', '#', '- ')) and not re.match(r'\d+\. ', lines[j]): j += 1
        out.append(('p', ' '.join(l.strip() for l in lines[i:j]))); i = j
    return out

def render(bl, cls_ul='', inl=inline):
    h = []
    for b in bl:
        k = b[0]
        if k == 'h': h.append('<h%d>%s</h%d>' % (b[1], inl(b[2]), b[1]))
        elif k == 'p': h.append('<p>%s</p>' % inl(b[1]))
        elif k in ('ul', 'ol'): h.append('<%s%s>%s</%s>' % (k, ' class="%s"' % cls_ul if cls_ul else '', ''.join('<li>%s</li>' % inl(x) for x in b[1]), k))
        elif k == 'table':
            h.append('<table><thead><tr>%s</tr></thead><tbody>%s</tbody></table>' % (
                ''.join('<th>%s</th>' % inl(c) for c in b[1]),
                ''.join('<tr>%s</tr>' % ''.join('<td>%s</td>' % inl(c) for c in r) for r in b[2])))
        elif k == 'img': h.append('<p><img src="%s" alt="%s"></p>' % (b[2], html.escape(b[1])))
        elif k == 'html': h.append(b[1])
    return '\n'.join(h)

def to_html(md): return render(blocks(md))
