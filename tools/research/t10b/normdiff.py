import re, sys
def load(p):
    funcs = {}; cur = None
    for line in open(p):
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', line)
        if m: cur = m.group(1); funcs[cur] = []; continue
        if cur is None: continue
        m = re.match(r'^\s*[0-9a-f]+:\s+(.*)$', line)
        if not m: continue
        ins = m.group(1)
        ins = re.sub(r'//.*', '', ins)
        ins = re.sub(r'\b[0-9a-f]+ <([^>+]+)(\+0x[0-9a-f]+)?>', lambda mm: '<'+mm.group(1)+'>', ins)
        ins = re.sub(r'#0x[0-9a-f]+', '#K', ins) if ins.startswith('adrp') or ins.startswith('add') and ':lo12:' in ins else ins
        ins = re.sub(r'#0x[0-9a-f]{5,}', '#ADDR', ins); ins = re.sub(r'\b[0-9a-f]{5,}\b', 'ADDR', ins)
        funcs[cur].append(ins.strip())
    return funcs
a = load(sys.argv[1]); b = load(sys.argv[2])
for f in sorted(set(a)|set(b)):
    if f not in a or f not in b: print('ONLY', 'a' if f in a else 'b', f); continue
    if a[f] != b[f]:
        print('DIFF %-50s %5d -> %5d' % (f, len(a[f]), len(b[f])))
