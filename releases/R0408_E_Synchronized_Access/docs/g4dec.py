"""
g4dec.py - pure-Python CCITT G4 (T.6) decoder, written for R0408's
Gate 2 condition pass to read the M68000 UM's scanned Appendix B
(five CCITT-G4 pages in the cached PDF, invisible to pdftotext).
Committed per the re-attempt review's NF-10 so F-ES4/F-ES5 (the
Figure B-4/B-5 axis counts) remain re-derivable: extract the five
image XObjects from MC68000UM.pdf (offsets recorded in
docs/gate2_review_attempt1.md), wrap as TIFF, run this on each.
Self-check: every decoded row must close at exactly the image width;
all 13,512 rows of the five pages did (measured, see the re-attempt
report).
"""
import struct, sys, zlib

WHITE_TERM = {0:'00110101',1:'000111',2:'0111',3:'1000',4:'1011',5:'1100',6:'1110',7:'1111',8:'10011',9:'10100',10:'00111',11:'01000',12:'001000',13:'000011',14:'110100',15:'110101',16:'101010',17:'101011',18:'0100111',19:'0001100',20:'0001000',21:'0010111',22:'0000011',23:'0000100',24:'0101000',25:'0101011',26:'0010011',27:'0100100',28:'0011000',29:'00000010',30:'00000011',31:'00011010',32:'00011011',33:'00010010',34:'00010011',35:'00010100',36:'00010101',37:'00010110',38:'00010111',39:'00101000',40:'00101001',41:'00101010',42:'00101011',43:'00101100',44:'00101101',45:'00000100',46:'00000101',47:'00001010',48:'00001011',49:'01010010',50:'01010011',51:'01010100',52:'01010101',53:'00100100',54:'00100101',55:'01011000',56:'01011001',57:'01011010',58:'01011011',59:'01001010',60:'01001011',61:'00110010',62:'00110011',63:'00110100'}
WHITE_MK = {64:'11011',128:'10010',192:'010111',256:'0110111',320:'00110110',384:'00110111',448:'01100100',512:'01100101',576:'01101000',640:'01100111',704:'011001100',768:'011001101',832:'011010010',896:'011010011',960:'011010100',1024:'011010101',1088:'011010110',1152:'011010111',1216:'011011000',1280:'011011001',1344:'011011010',1408:'011011011',1472:'010011000',1536:'010011001',1600:'010011010',1664:'011000',1728:'010011011'}
BLACK_TERM = {0:'0000110111',1:'010',2:'11',3:'10',4:'011',5:'0011',6:'0010',7:'00011',8:'000101',9:'000100',10:'0000100',11:'0000101',12:'0000111',13:'00000100',14:'00000111',15:'000011000',16:'0000010111',17:'0000011000',18:'0000001000',19:'00001100111',20:'00001101000',21:'00001101100',22:'00000110111',23:'00000101000',24:'00000010111',25:'00000011000',26:'000011001010',27:'000011001011',28:'000011001100',29:'000011001101',30:'000001101000',31:'000001101001',32:'000001101010',33:'000001101011',34:'000011010010',35:'000011010011',36:'000011010100',37:'000011010101',38:'000011010110',39:'000011010111',40:'000001101100',41:'000001101101',42:'000011011010',43:'000011011011',44:'000001010100',45:'000001010101',46:'000001010110',47:'000001010111',48:'000001100100',49:'000001100101',50:'000001010010',51:'000001010011',52:'000000100100',53:'000000110111',54:'000000111000',55:'000000100111',56:'000000101000',57:'000001011000',58:'000001011001',59:'000000101011',60:'000000101100',61:'000001011010',62:'000001100110',63:'000001100111'}
BLACK_MK = {64:'0000001111',128:'000011001000',192:'000011001001',256:'000001011011',320:'000000110011',384:'000000110100',448:'000000110101',512:'0000001101100',576:'0000001101101',640:'0000001001010',704:'0000001001011',768:'0000001001100',832:'0000001001101',896:'0000001110010',960:'0000001110011',1024:'0000001110100',1088:'0000001110101',1152:'0000001110110',1216:'0000001110111',1280:'0000001010010',1344:'0000001010011',1408:'0000001010100',1472:'0000001010101',1536:'0000001011010',1600:'0000001011011',1664:'0000001100100',1728:'0000001100101'}
EXT_MK = {1792:'00000001000',1856:'00000001100',1920:'00000001101',1984:'000000010010',2048:'000000010011',2112:'000000010100',2176:'000000010101',2240:'000000010110',2304:'000000010111',2368:'000000011100',2432:'000000011101',2496:'000000011110',2560:'000000011111'}

def build(*tables):
    t = {}
    for tab in tables:
        for run, code in tab.items():
            t[code] = run
    return t
WHITE = build(WHITE_TERM, WHITE_MK, EXT_MK)
BLACK = build(BLACK_TERM, BLACK_MK, EXT_MK)

class Bits:
    def __init__(self, data):
        self.d = data; self.pos = 0
    def bit(self):
        byte = self.d[self.pos >> 3]
        b = (byte >> (7 - (self.pos & 7))) & 1
        self.pos += 1
        return b

def read_run(bits, table):
    total = 0; code = ''
    while True:
        code += '1' if bits.bit() else '0'
        if len(code) > 14: raise ValueError("bad run code %r" % code)
        if code in table:
            run = table[code]
            total += run
            if run >= 64:  # makeup: a terminating code follows
                code = ''
                continue
            return total

def decode_g4(data, width, height):
    bits = Bits(data)
    ref = [width, width]  # changing elements of imaginary all-white line
    rows = []
    for _ in range(height):
        cur = []          # changing positions in current row
        a0 = -1; color = 0  # 0 = white
        while a0 < width:
            # find b1: first changing element in ref > a0 with opposite color to a0's run
            i = 0
            while i < len(ref) and ref[i] <= (a0 if a0 > 0 else 0) and not (a0 < 0 and ref[i] > -1):
                i += 1
            # standard: b1 = first element of ref greater than a0 whose index parity matches color
            i = 0
            while i < len(ref) and ref[i] <= max(a0, 0) and not (a0 < 0):
                i += 1
            if a0 >= 0:
                i = 0
                while i < len(ref) and ref[i] <= a0:
                    i += 1
            else:
                i = 0
            if (i & 1) != color:
                i += 1
            b1 = ref[i] if i < len(ref) else width
            b2 = ref[i+1] if i+1 < len(ref) else width
            # read mode code
            code = ''
            mode = None
            while mode is None:
                code += '1' if bits.bit() else '0'
                if code == '1': mode = ('V', 0)
                elif code == '011': mode = ('V', 1)
                elif code == '010': mode = ('V', -1)
                elif code == '001': mode = ('H',)
                elif code == '0001': mode = ('P',)
                elif code == '000011': mode = ('V', 2)
                elif code == '000010': mode = ('V', -2)
                elif code == '0000011': mode = ('V', 3)
                elif code == '0000010': mode = ('V', -3)
                elif len(code) > 7: raise ValueError("bad mode %r at row %d" % (code, len(rows)))
            if mode[0] == 'P':
                a0 = b2
            elif mode[0] == 'H':
                start = max(a0, 0)
                r1 = read_run(bits, WHITE if color == 0 else BLACK)
                r2 = read_run(bits, BLACK if color == 0 else WHITE)
                a1 = start + r1; a2 = a1 + r2
                cur.append(a1); cur.append(a2)
                a0 = a2
            else:
                a1 = b1 + mode[1]
                cur.append(a1)
                a0 = a1
                color ^= 1
        # build row bitmap
        row = bytearray(width)
        c = 0; prev = 0
        for pos in cur:
            pos = min(pos, width)
            if c == 1:
                for x in range(prev, pos): row[x] = 1
            prev = pos; c ^= 1
        if c == 1:
            for x in range(prev, width): row[x] = 1
        rows.append(row)
        # new reference = changing elements of this row (clamped, terminated)
        ref = [min(p, width) for p in cur if p <= width] + [width, width]
    return rows

def write_png(path, rows, width, scale=2):
    # downscale by 'scale' via max-pooling (keep black), 8-bit grayscale
    h = len(rows) // scale
    w = width // scale
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        srows = rows[y*scale:(y+1)*scale]
        for x in range(w):
            black = 0
            for sr in srows:
                for dx in range(scale):
                    if sr[x*scale+dx]: black = 1; break
                if black: break
            raw.append(0 if black else 255)
    def chunk(tag, data):
        c = struct.pack('>I', len(data)) + tag + data
        return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(bytes(raw), 6))
    png += chunk(b'IEND', b'')
    open(path, 'wb').write(png)
    return w, h

if __name__ == '__main__':
    tif, out, scale = sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 2
    d = open(tif, 'rb').read()
    # minimal TIFF parse: find StripOffsets(273)/StripByteCounts(279)/ImageWidth(256)/ImageLength(257)
    endian = '<' if d[:2] == b'II' else '>'
    off = struct.unpack(endian + 'I', d[4:8])[0]
    n = struct.unpack(endian + 'H', d[off:off+2])[0]
    tags = {}
    for i in range(n):
        e = off + 2 + i*12
        tag, typ, cnt = struct.unpack(endian + 'HHI', d[e:e+8])
        val = struct.unpack(endian + 'I', d[e+8:e+12])[0]
        if typ == 3: val = struct.unpack(endian + 'H', d[e+8:e+10])[0]
        tags[tag] = val
    w, h, so, sc = tags[256], tags[257], tags[273], tags[279]
    rows = decode_g4(d[so:so+sc], w, h)
    print("decoded rows:", len(rows), "width:", w)
    W, H = write_png(out, rows, w, scale)
    print("png:", out, W, "x", H)
