# Minimal pure-Python text-layer extractor for MC68000UM.pdf (no pdf tools on host).
# Output: one block per physical page "=== PAGE n (obj k) ===", text from Tj/TJ/'/" operators,
# newline on Td/TD/T*/Tm with vertical movement.
import re, zlib, sys
data = open(sys.argv[1],'rb').read()
objs = {}
for m in re.finditer(rb'(\d+)\s+(\d+)\s+obj\b', data):
    num = int(m.group(1)); start = m.end()
    end = data.find(b'endobj', start)
    objs[num] = data[start:end]
def stream(num):
    b = objs[num]
    i = b.find(b'stream')
    if i < 0: return None
    j = i + 6
    if b[j:j+2] == b'\r\n': j += 2
    elif b[j:j+1] in (b'\n', b'\r'): j += 1
    k = b.rfind(b'endstream')
    raw = b[j:k]
    d = b[:i]
    if b'FlateDecode' in d:
        try: return zlib.decompress(raw)
        except Exception:
            try: return zlib.decompressobj().decompress(raw)
            except Exception: return b''
    return raw
# page tree
root = None
for k,b in objs.items():
    if re.search(rb'/Type\s*/Catalog', b[:800]):
        root = k
pages_ref = int(re.search(rb'/Pages\s+(\d+)\s+0\s+R', objs[root]).group(1))
order = []
def walk(n):
    b = objs[n]
    if re.search(rb'/Type\s*/Pages', b[:2000]):
        kids = re.search(rb'/Kids\s*\[([^\]]*)\]', b).group(1)
        for r in re.findall(rb'(\d+)\s+0\s+R', kids):
            walk(int(r))
    else:
        order.append(n)
walk(pages_ref)
def pagecontent(n):
    b = objs[n]
    m = re.search(rb'/Contents\s*(\[[^\]]*\]|\d+\s+0\s+R)', b)
    if not m: return b''
    refs = [int(x) for x in re.findall(rb'(\d+)\s+0\s+R', m.group(1))]
    out = b''
    for r in refs:
        s = stream(r)
        if s: out += s + b'\n'
    return out
def unesc(s):
    out = []; i = 0
    while i < len(s):
        c = s[i]
        if c == 0x5c:
            i += 1; c2 = s[i:i+1]
            if c2 in b'01234567':
                m = re.match(rb'[0-7]{1,3}', s[i:]); out.append(int(m.group(0),8)); i += len(m.group(0)); continue
            out.append({b'n':10,b'r':13,b't':9,b'b':8,b'f':12}.get(c2, s[i])); i += 1; continue
        out.append(c); i += 1
    return bytes(out)
tok = re.compile(rb'\((?:\\.|[^\\)])*\)|\[|\]|[-+]?\d*\.?\d+|/[^\s/\[\]()<>]+|<[0-9A-Fa-f\s]*>|[A-Za-z\'"*]+')
for pno, n in enumerate(order, 1):
    c = pagecontent(n)
    line = []; lines = []; stack = []; arr = None
    for t in tok.findall(c):
        if t == b'[': arr = []; continue
        if t == b']': stack.append(arr); arr = None; continue
        if arr is not None:
            if t.startswith(b'('): arr.append(unesc(t[1:-1]))
            else:
                try:
                    if float(t) < -200: arr.append(b' ')
                except: pass
            continue
        if t in (b'Tj', b"'", b'"'):
            if stack and isinstance(stack[-1], bytes): line.append(stack[-1])
            if t != b'Tj': lines.append(b''.join(line)); line = []
            stack = []
        elif t == b'TJ':
            if stack and isinstance(stack[-1], list): line.append(b''.join(stack[-1]))
            stack = []
        elif t in (b'Td', b'TD'):
            try:
                if float(stack[-1]) != 0: lines.append(b''.join(line)); line = []
                else: line.append(b' ')
            except: pass
            stack = []
        elif t in (b'T*', b'ET'):
            lines.append(b''.join(line)); line = []; stack = []
        elif t == b'Tm':
            lines.append(b''.join(line)); line = []; stack = []
        elif t.startswith(b'('):
            stack.append(unesc(t[1:-1]))
        else:
            stack.append(t)
    lines.append(b''.join(line))
    txt = b'\n'.join(l for l in lines if l.strip())
    sys.stdout.buffer.write(b'=== PAGE %d (obj %d) ===\n' % (pno, n) + txt + b'\n')
