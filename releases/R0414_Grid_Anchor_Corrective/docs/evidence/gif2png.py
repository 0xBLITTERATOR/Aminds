import struct, zlib, sys
def gif_decode(path):
    data = open(path,'rb').read()
    assert data[:6] in (b'GIF87a', b'GIF89a')
    flags = data[10]
    gct_size = 2 ** ((flags & 7) + 1) if flags & 0x80 else 0
    pos = 13
    palette = [tuple(data[pos+3*i:pos+3*i+3]) for i in range(gct_size)]
    pos += 3 * gct_size
    while data[pos] != 0x2C:
        if data[pos] == 0x21:
            pos += 2
            while data[pos]: pos += 1 + data[pos]
            pos += 1
        else: raise SystemExit(f"unexpected block {data[pos]:02x}")
    ix, iy, iw, ih = struct.unpack('<HHHH', data[pos+1:pos+9])
    lflags = data[pos+9]; pos += 10
    assert not (lflags & 0x40), 'interlaced GIF: this decoder does not de-interlace'
    if lflags & 0x80:
        lct = 2 ** ((lflags & 7) + 1)
        palette = [tuple(data[pos+3*i:pos+3*i+3]) for i in range(lct)]
        pos += 3 * lct
    min_code = data[pos]; pos += 1
    stream = bytearray()
    while data[pos]:
        n = data[pos]; stream += data[pos+1:pos+1+n]; pos += 1 + n
    clear = 1 << min_code; eoi = clear + 1
    dict_init = {i: bytes([i]) for i in range(clear)}
    table = dict(dict_init); next_code = eoi + 1; code_size = min_code + 1
    out = bytearray(); bitpos = 0; prev = None
    def getcode(bits, p):
        v = 0
        for i in range(bits):
            if stream[(p+i)//8] & (1 << ((p+i)%8)): v |= 1 << i
        return v
    while True:
        code = getcode(code_size, bitpos); bitpos += code_size
        if code == clear:
            table = dict(dict_init); next_code = eoi + 1; code_size = min_code + 1; prev = None
            continue
        if code == eoi: break
        if code in table: entry = table[code]
        elif code == next_code and prev is not None: entry = prev + prev[:1]
        else: raise SystemExit("bad code")
        out += entry
        if prev is not None:
            table[next_code] = prev + entry[:1]; next_code += 1
            if next_code == (1 << code_size) and code_size < 12: code_size += 1
        prev = entry
    return iw, ih, out, palette
def write_png(name, iw, ih, get_rgb):
    raw = bytearray()
    for y in range(ih):
        raw.append(0)
        for x in range(iw): raw += bytes(get_rgb(x,y))
    def chunk(t,d):
        c = struct.pack('>I',len(d))+t+d
        return c+struct.pack('>I', zlib.crc32(t+d)&0xFFFFFFFF)
    png = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',iw,ih,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(bytes(raw),9))+chunk(b'IEND',b'')
    open(name,'wb').write(png)
if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    iw, ih, px, pal = gif_decode(src)
    args = sys.argv[3:]
    if args:
        x0,x1,y0,y1,sc = map(int, args)
        cw, ch = (x1-x0)*sc, (y1-y0)*sc
        write_png(dst, cw, ch, lambda x,y: pal[px[(y0+y//sc)*iw + (x0+x//sc)]])
        print(dst, cw, ch)
    else:
        write_png(dst, iw, ih, lambda x,y: pal[px[y*iw+x]])
        print(dst, iw, ih)
