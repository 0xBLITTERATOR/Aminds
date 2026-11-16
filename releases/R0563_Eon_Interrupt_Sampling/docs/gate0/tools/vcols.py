# list x columns with long vertical black runs, and black runs along given rows (device px, S=3)
import sys, zlib, struct
fn = sys.argv[1]
d = open(fn,'rb').read(); i = 8; idat = b''
while i < len(d):
    n = struct.unpack('>I', d[i:i+4])[0]; t = d[i+4:i+8]; c = d[i+8:i+8+n]
    if t == b'IHDR': W, H = struct.unpack('>II', c[:8])
    if t == b'IDAT': idat += c
    i += 12 + n
raw = zlib.decompress(idat)
px = lambda x, y: raw[y*(W+1)+1+x] == 0
mode = sys.argv[2]
if mode == 'v':
    y0, y1, minrun = int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
    for x in range(W):
        run = best = 0; by = None
        for y in range(y0, y1):
            if px(x, y): run += 1
            else: run = 0
            if run > best: best = run; by = y
        if best >= minrun: print('x=%d (pt %.1f) run=%d ending y=%d (pt %.1f)' % (x, x/3, best, by, (H-by)/3))
else:
    y = int(sys.argv[3])
    xs = [x for x in range(W) if px(x, y)]
    segs = []
    for x in xs:
        if segs and x == segs[-1][1] + 1: segs[-1][1] = x
        else: segs.append([x, x])
    print('row y=%d (pt %.1f):' % (y, (H-y)/3), ' '.join('%.1f-%.1f' % (a/3, b/3) for a, b in segs))
