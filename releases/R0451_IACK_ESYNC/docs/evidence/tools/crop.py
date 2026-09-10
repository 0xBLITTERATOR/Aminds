import pickle, sys, struct, zlib
pg, x0, y0, x1, y1 = sys.argv[1], *map(int, sys.argv[2:6]); out = sys.argv[6]
rows = pickle.load(open(pg,'rb'))
raw = bytearray()
for y in range(y0, y1):
    raw.append(0)
    r = rows[y]
    raw += bytes(0 if r[x] else 255 for x in range(x0, x1))
def chunk(tag, data):
    c = struct.pack('>I', len(data)) + tag + data
    return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', x1-x0, y1-y0, 8, 0, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(bytes(raw), 6)) + chunk(b'IEND', b'')
open(out,'wb').write(png)
