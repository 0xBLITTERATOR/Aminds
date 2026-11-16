# crop an 8-bit grayscale PNG (as written by pdfdraw.py) : pngcrop.py in x0 y0 x1 y1 out
import sys, zlib, struct
fn, x0, y0, x1, y1, out = sys.argv[1], *map(int, sys.argv[2:6]), sys.argv[6]
d = open(fn,'rb').read(); i = 8; idat = b''
while i < len(d):
    n = struct.unpack('>I', d[i:i+4])[0]; t = d[i+4:i+8]; c = d[i+8:i+8+n]
    if t == b'IHDR': W, H = struct.unpack('>II', c[:8])
    if t == b'IDAT': idat += c
    i += 12 + n
raw = zlib.decompress(idat); rows = []
prev = bytearray(W)
for y in range(H):
    f = raw[y*(W+1)]; r = bytearray(raw[y*(W+1)+1:(y+1)*(W+1)])
    assert f == 0, f
    rows.append(r)
o = bytearray()
for y in range(y0, y1):
    o.append(0); o += rows[y][x0:x1]
def chunk(tag, data):
    c = struct.pack('>I', len(data)) + tag + data
    return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
open(out,'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', x1-x0, y1-y0, 8, 0, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(bytes(o), 6)) + chunk(b'IEND', b''))
