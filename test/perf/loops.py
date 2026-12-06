# test/perf/loops.py OBJ [names]: per hardware loop (LSETUP) and per function: instructions, 32-bit multiplies (*=), 16x16 multiplies, libgcc calls
import re, subprocess, sys
dis = subprocess.run(['bfin-elf-objdump', '-dr', sys.argv[1]], capture_output=True, text=True).stdout
fn = None; F = {}; ins = []
for line in dis.splitlines():
    m = re.match(r'^([0-9a-f]+) <(\S+)>:', line)
    if m: fn = m.group(2); F[fn] = []; continue
    m = re.match(r'^\s+([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(.*)$', line)
    if m and fn: F[fn].append((int(m.group(1), 16), m.group(2))); continue
    m = re.match(r'^\s+([0-9a-f]+): R_BFIN_PCREL24\s+(\S+)', line)
    if m and fn and m.group(2).startswith('___'): F[fn].append((int(m.group(1), 16), 'CALL ' + m.group(2)))
want = sys.argv[2:] or None
for f, L in F.items():
    if want and not any(w in f for w in want): continue
    txt = [t for _, t in L if not t.startswith('CALL')]
    calls = [t[5:] for _, t in L if t.startswith('CALL')]
    m32 = sum(1 for t in txt if re.search(r'R\d \*= R\d', t)); m16 = sum(1 for t in txt if '(IS)' in t or re.search(r'\.[LH] \* R\d\.[LH]', t))
    print('%-22s %5d ins  %3d mul32  %3d mul16  calls %s' % (f, len(txt), m32, m16, ' '.join(sorted(set('%s x%d' % (c, calls.count(c)) for c in calls)))))
    for a, t in L:
        m = re.search(r'LSETUP\s*\(0x([0-9a-f]+)[^,]*, 0x([0-9a-f]+)', t)
        if not m: continue
        s, e = int(m.group(1), 16), int(m.group(2), 16)
        body = [u for b, u in L if s <= b <= e and not u.startswith('CALL')]; bc = [u for b, u in L if s <= b <= e and u.startswith('CALL')]
        print('    loop @%x: %3d ins  %2d mul32  %2d mul16  %s' % (s, len(body), sum(1 for u in body if re.search(r'R\d \*= R\d', u)),
              sum(1 for u in body if '(IS)' in u or re.search(r'\.[LH] \* R\d\.[LH]', u)), ' '.join(c[5:] for c in bc)))
