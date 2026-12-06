# persample.py OLD.o NEW.o [...]: each effect's per-sample loop (its outermost loop), weighted 1 an instruction line, 3 a
# 32-bit multiply; an inner loop counted twice (the two channels). Static, a guide only
import re, subprocess, sys
def funcs(o):
    dis = subprocess.run(['bfin-elf-objdump', '-d', o], capture_output=True, text=True).stdout; F = {}; fn = None
    for line in dis.splitlines():
        m = re.match(r'^([0-9a-f]+) <(\S+)>:', line)
        if m: fn = m.group(2); F[fn] = []; continue
        m = re.match(r'^\s+([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(.*)$', line)
        if m and fn and m.group(2).strip(): F[fn].append((int(m.group(1), 16), m.group(2)))
    return F
def w(t): return 3 if re.search(r'R\d \*= R\d', t) else 1
def cost(L):
    loops = []
    for a, t in L:
        m = re.search(r'LSETUP\s*\(0x([0-9a-f]+)[^,]*, 0x([0-9a-f]+)', t)
        if m: loops.append((int(m.group(1), 16), int(m.group(2), 16)))
        m = re.search(r'JUMP(?:\.[SL])? 0x([0-9a-f]+)', t)
        if m and int(m.group(1), 16) <= a: loops.append((int(m.group(1), 16), a))
    if not loops: return None
    big = max(loops, key=lambda l: l[1] - l[0])          # the sample loop: the widest
    inner = [l for l in loops if l != big and big[0] <= l[0] and l[1] <= big[1]]
    c = 0
    for a, t in L:
        if not (big[0] <= a <= big[1]): continue
        c += w(t) * (2 if any(s <= a <= e for s, e in inner) else 1)
    return c
NAME = {'CLOSE': 'thick', 'THIN': 'thin', 'WAH': 'wah', 'PHASE': 'phase', 'FILTER': 'filter', 'SIX': '6/8', 'GATE': 'gate', 'TREM': 'trem', 'FADE': 'fade',
        'WOBBLE': 'wobble', 'GRIT': 'grit', 'RING': 'ring', 'COMB': 'comb', 'SWAY': 'sway', 'PITCH': 'pitch', 'crunch_run': 'crunch',
        'formant_run': 'mouth', 'echo_run': 'echo', 'ghost_run': 'ghost', 'bounce_run': 'bounce', 'back_run': 'back', 'width_run': 'width'}
objs = sys.argv[1:]; Fs = [funcs(o) for o in objs]
print('%-8s' % '' + ''.join('%10s' % o.replace('.o', '') for o in objs))
for key, nm in NAME.items():
    row = []
    for F in Fs:
        f = [k for k in F if k in ('_fxl_FX_%s' % key, '_fxl_FX_%s.isra.0' % key, '_' + key)]
        row.append(cost(F[f[0]]) if f else None)
    print('%-8s' % nm + ''.join('%10s' % ('-' if v is None else v) for v in row))
