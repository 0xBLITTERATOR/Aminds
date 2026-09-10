# Decrypt a Standard-security-handler V1/R3 (40-bit RC4) PDF opened with the EMPTY user password,
# writing a new file where every stream is decrypted and Flate-decoded bytes are left as-is.
# Produces a plain concatenation "=== OBJ n ===" of decrypted streams (for text extraction).
import re, sys, hashlib, struct
d = open(sys.argv[1],'rb').read()
PAD = bytes.fromhex('28BF4E5E4E758A4164004E56FFFA01082E2E00B6D0683E802F0CA9FE6453697A')
enc_n = re.search(rb'/Encrypt\s+(\d+)\s+0\s+R', d).group(1)
enc = re.search(rb'\b'+enc_n+rb'\s+0\s+obj(.*?)endobj', d, re.S).group(1)
O = bytes.fromhex(re.search(rb'/O\s*<([0-9A-Fa-f]+)>', enc).group(1).decode())
P = int(re.search(rb'/P\s+(-?\d+)', enc).group(1))
L = int(re.search(rb'/Length\s+(\d+)', enc).group(1)) // 8
ID0 = bytes.fromhex(re.search(rb'/ID\s*\[\s*<([0-9A-Fa-f]+)>', d).group(1).decode())
h = hashlib.md5(PAD + O + struct.pack('<i', P) + ID0).digest()
for _ in range(50): h = hashlib.md5(h[:L]).digest()
key = h[:L]
def rc4(k, data):
    S = list(range(256)); j = 0
    for i in range(256):
        j = (j + S[i] + k[i % len(k)]) & 255; S[i], S[j] = S[j], S[i]
    i = j = 0; out = bytearray()
    for c in data:
        i = (i+1)&255; j = (j+S[i])&255; S[i],S[j]=S[j],S[i]; out.append(c ^ S[(S[i]+S[j])&255])
    return bytes(out)
# verify U
u = rc4(key, hashlib.md5(PAD + ID0).digest())
for i in range(1,20): u = rc4(bytes(b ^ i for b in key), u)
U = bytes.fromhex(re.search(rb'/U\s*<([0-9A-Fa-f]+)>', enc).group(1).decode())
print('user password empty OK:', u[:16] == U[:16], file=sys.stderr)
import zlib

def lzw_decode(data):
    out = bytearray(); table = [bytes([i]) for i in range(256)] + [None, None]
    bitpos = 0; nbits = 9; prev = None; n = len(data) * 8
    while bitpos + nbits <= n:
        code = 0
        for _ in range(nbits):
            code = (code << 1) | ((data[bitpos >> 3] >> (7 - (bitpos & 7))) & 1); bitpos += 1
        if code == 256:
            table = table[:258]; nbits = 9; prev = None; continue
        if code == 257: break
        if prev is None:
            entry = table[code]; out += entry; prev = entry; continue
        if code < len(table): entry = table[code]
        else: entry = prev + prev[:1]
        out += entry
        table.append(prev + entry[:1]); prev = entry
        if len(table) + 1 >= (1 << nbits) and nbits < 12: nbits += 1
    return bytes(out)
out = bytearray()
for m in re.finditer(rb'(\d+)\s+(\d+)\s+obj\b', d):
    num, gen = int(m.group(1)), int(m.group(2))
    start = m.end(); end = d.find(b'endobj', start)
    body = d[start:end]
    i = body.find(b'stream')
    if i < 0 or num == int(enc_n):
        out += b'%d %d obj' % (num, gen) + body + b'endobj\n'; continue
    j = i + 6
    if body[j:j+2] == b'\r\n': j += 2
    elif body[j:j+1] in (b'\n', b'\r'): j += 1
    k = body.rfind(b'endstream')
    ok = hashlib.md5(key + struct.pack('<i', num)[:3] + struct.pack('<i', gen)[:2]).digest()[:min(L+5,16)]
    raw = rc4(ok, body[j:k])
    dict_ = body[:i]
    if b'FlateDecode' in dict_:
        try: raw = zlib.decompress(raw); dict_ = dict_.replace(b'/FlateDecode', b'/Null')
        except Exception: pass
    if b'LZWDecode' in dict_:
        try: raw = lzw_decode(raw); dict_ = dict_.replace(b'/LZWDecode', b'/Null')
        except Exception as e: print('lzw fail', num, e, file=sys.stderr)
    out += b'%d %d obj' % (num, gen) + dict_ + b'stream\n' + raw + b'\nendstream\nendobj\n'
open(sys.argv[2],'wb').write(out)
