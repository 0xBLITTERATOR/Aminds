import re, sys
data = open(sys.argv[1],'rb').read()
objs = {}; offs = {}
for m in re.finditer(rb'(\d+)\s+(\d+)\s+obj\b', data):
    num = int(m.group(1)); start = m.end(); end = data.find(b'endobj', start)
    objs[num] = data[start:end]; offs[num] = m.start()
root = [k for k,b in objs.items() if re.search(rb'/Type\s*/Catalog', b[:800])][0]
pages_ref = int(re.search(rb'/Pages\s+(\d+)\s+0\s+R', objs[root]).group(1))
order = []
def walk(n, inh):
    b = objs[n]
    r = re.search(rb'/Resources\s+(\d+)\s+0\s+R', b)
    res = r.group(1) if r else inh
    if re.search(rb'/Type\s*/Pages', b[:2000]):
        for x in re.findall(rb'(\d+)\s+0\s+R', re.search(rb'/Kids\s*\[([^\]]*)\]', b).group(1)): walk(int(x), res)
    else: order.append((n, b, res))
walk(pages_ref, None)
def resolve_xobjs(pb, res):
    txt = pb
    if res is not None: txt += objs[int(res)]
    m = re.search(rb'/XObject\s*(<<.*?>>|\d+\s+0\s+R)', txt, re.S)
    if not m: return []
    s = m.group(1)
    if not s.startswith(b'<<'): s = objs[int(s.split()[0])]
    return [int(x) for x in re.findall(rb'/\w+\s+(\d+)\s+0\s+R', s)]
for pno,(n,b,res) in enumerate(order,1):
    xs = resolve_xobjs(b,res)
    info = []
    for x in xs:
        d = objs.get(x, b'')[:500]
        if b'/Image' in d:
            w = re.search(rb'/Width\s+(\d+)', d); h = re.search(rb'/Height\s+(\d+)', d); f = re.search(rb'/Filter\s*\[?\s*(/\w+)', d)
            info.append('img%d %sx%s %s @%d' % (x, w.group(1).decode() if w else '?', h.group(1).decode() if h else '?', f.group(1).decode() if f else '', offs[x]))
    if info and (len(info) > 1 or 'CCITT' in info[0] or pno > 183 or not info[0].split()[1].startswith(('1','2','3','4','5','6','7','8','9'))):
        print(pno, info)
    elif info: last = info
print('sample page image:', last)
