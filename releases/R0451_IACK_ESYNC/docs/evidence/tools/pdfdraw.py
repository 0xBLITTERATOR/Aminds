# Rasterise the vector line-art of one page (strokes + fill outlines, no fonts) to PNG, with text
# baselines marked by short ticks, so a figure drawn as vectors can be OPENED, not inferred.
import re, sys, os, zlib, struct
exec(open(os.path.join(os.path.dirname(__file__),'pdftext.py')).read().split("for pno, n in enumerate(order, 1):")[0].replace("data = open(sys.argv[1],'rb').read()","data = open(sys.argv[1],'rb').read()"))
page = int(sys.argv[2]); out = sys.argv[3]; S = float(sys.argv[4]) if len(sys.argv) > 4 else 3.0
c = pagecontent(order[page-1])
W, H = int(612*S), int(792*S)
img = bytearray(b'\xff' * (W*H))
def mul(a, b):
    return [a[0]*b[0]+a[1]*b[2], a[0]*b[1]+a[1]*b[3], a[2]*b[0]+a[3]*b[2], a[2]*b[1]+a[3]*b[3], a[4]*b[0]+a[5]*b[2]+b[4], a[4]*b[1]+a[5]*b[3]+b[5]]
ctm = [1,0,0,1,0,0]; st = []
def dev(x, y):
    return (x*ctm[0]+y*ctm[2]+ctm[4])*S, H - (x*ctm[1]+y*ctm[3]+ctm[5])*S
def line(p, q):
    (x0,y0),(x1,y1) = p, q
    n = int(max(abs(x1-x0), abs(y1-y0))) + 1
    for i in range(n+1):
        x = int(x0 + (x1-x0)*i/n); y = int(y0 + (y1-y0)*i/n)
        if 0 <= x < W and 0 <= y < H: img[y*W+x] = 0
path = []; cur = None; start = None; ops = []; intext = False
tokens = re.findall(rb'\((?:\\.|[^\\)])*\)|\[[^\]]*\]|<<|>>|<[0-9A-Fa-f\s]*>|/[^\s/\[\]()<>]+|[-+]?\d*\.?\d+|[A-Za-z\'"*]+', c)
for t in tokens:
    if re.match(rb'^[-+]?\d*\.?\d+$', t): ops.append(float(t)); continue
    if t.startswith((b'(', b'[', b'<', b'/')): ops.append(t); continue
    o = t
    if o == b'BT': intext = True
    elif o == b'ET': intext = False
    elif o == b'q': st.append(ctm[:])
    elif o == b'Q': ctm = st.pop() if st else [1,0,0,1,0,0]
    elif o == b'cm' and not intext: ctm = mul([float(v) for v in ops[-6:]], ctm)
    elif not intext:
        if o == b'm': cur = start = dev(ops[-2], ops[-1])
        elif o == b'l': p = dev(ops[-2], ops[-1]); path.append((cur, p)); cur = p
        elif o == b'c': p = dev(ops[-2], ops[-1]); path.append((cur, p)); cur = p
        elif o in (b'v', b'y'): p = dev(ops[-2], ops[-1]); path.append((cur, p)); cur = p
        elif o == b'h':
            if cur and start: path.append((cur, start)); cur = start
        elif o == b're':
            x, y, w, h = ops[-4:]
            a, b_, c_, d = dev(x,y), dev(x+w,y), dev(x+w,y+h), dev(x,y+h)
            path += [(a,b_),(b_,c_),(c_,d),(d,a)]
        elif o in (b'S', b's', b'f', b'F', b'f*', b'B', b'B*', b'b', b'b*'):
            for p, q in path:
                if p and q: line(p, q)
            path = []
        elif o == b'n': path = []
    ops = []
raw = bytearray()
for y in range(H): raw.append(0); raw += img[y*W:(y+1)*W]
def chunk(tag, d): return struct.pack('>I', len(d)) + tag + d + struct.pack('>I', zlib.crc32(tag + d) & 0xffffffff)
open(out,'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 0, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(bytes(raw), 6)) + chunk(b'IEND', b''))
print('ok', W, H)
