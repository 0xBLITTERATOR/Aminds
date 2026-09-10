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

import os
want = int(os.environ.get('PAGE','56'))
n = order[want-1]
c = pagecontent(n)
tx=ty=0.0; lx=ly=0.0; stack=[]; arr=None; items=[]
TL=0
for t in tok.findall(c):
    if t == b'[': arr = []; continue
    if t == b']': stack.append(arr); arr=None; continue
    if arr is not None:
        if t.startswith(b'('): arr.append(unesc(t[1:-1]))
        continue
    if t == b'Tm':
        try: tx, ty = float(stack[-2]), float(stack[-1]); lx, ly = tx, ty
        except: pass
        stack=[]
    elif t in (b'Td', b'TD'):
        try: lx += float(stack[-2]); ly += float(stack[-1]); tx, ty = lx, ly
        except: pass
        stack=[]
    elif t == b'TL':
        TL=float(stack[-1]); stack=[]
    elif t == b'T*':
        ly -= TL; tx,ty=lx,ly; stack=[]
    elif t == b'BT':
        lx=ly=tx=ty=0.0; stack=[]
    elif t == b'Tj':
        if stack and isinstance(stack[-1], bytes): items.append((ty, tx, stack[-1]))
        stack=[]
    elif t == b'TJ':
        if stack and isinstance(stack[-1], list): items.append((ty, tx, b''.join(stack[-1])))
        stack=[]
    elif t.startswith(b'('):
        stack.append(unesc(t[1:-1]))
    else:
        stack.append(t)
for y,x,s in sorted(items, key=lambda i:(-i[0], i[1])):
    print('%7.1f %7.1f %s' % (y, x, s.decode('latin-1')))
