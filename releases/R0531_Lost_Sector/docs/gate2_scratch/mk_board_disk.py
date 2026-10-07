#!/usr/bin/env python3
"""R0531 revision 2, condition C6: build the board sitting's scratch diskette from the ORIGINAL ADF, read in place.

usage: mk_board_disk.py <original.adf> <out.adf> <out-script.txt>

The original startup-sequence (806 bytes) is read from the ADF at run time and is NOT reproduced anywhere in the repository.
The scratch script is that file with (1) its comments removed (to make room: the replacement may not exceed the original's size,
gate0_scratch/mkss.py) and (2) the block ADDED below inserted immediately before its `LoadWB` line, so that `LoadWB` and the
final `endcli` are kept and Workbench starts after the makedirs. The block is guarded by an existence check so that a reboot
of the written diskette does not repeat the makedirs (no name collides, no error is printed): the second boot only runs the
rest of the script.  The original ADF is never written; the output is a new file."""
import re, struct, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
ADDED = ("if not exists df0:T10\n"
         + "".join("makedir df0:T%d\n" % i for i in range(1, 11))
         + "endif\n")
def L(b, o): return struct.unpack('>I', b[o:o+4])[0]
def read_startup(path):
    d = open(path, 'rb').read()
    blk = lambda n: d[n*512:(n+1)*512]
    name = lambda b: b[0x1B1:0x1B1+b[0x1B0]].decode('latin1')
    def h(nm):
        v = len(nm)
        for c in nm.upper(): v = (v*13 + ord(c)) & 0x7ff
        return v % 72
    def find(dirblk, nm):
        k = L(blk(dirblk), 0x18+4*h(nm))
        while k:
            if name(blk(k)).upper() == nm.upper(): return k
            k = L(blk(k), 0x1F0)
        return 0
    cur = find(find(880, 's'), 'startup-sequence'); assert cur
    e = blk(cur); size = L(e, 0x144); out = b''; hb = e
    while True:
        for j in range(L(hb, 8)):
            b = L(hb, 0x134-4*j); n = L(blk(b), 0xC); out += blk(b)[0x18:0x18+n]
        ext = L(hb, 0x1F8)
        if not ext: break
        hb = blk(ext)
    return out[:size], size
def main():
    src, dst, script_out = sys.argv[1:4]
    orig, size = read_startup(src)
    kept = []
    for ln in orig.decode('latin1').split('\n'):
        code = re.sub(r'\s*;.*$', '', ln).rstrip()      # a comment, if any, is dropped; code is kept as it is
        if code: kept.append(code)
    i = [k for k, ln in enumerate(kept) if ln.lower().startswith('loadwb')]
    assert len(i) == 1 and kept[-1].lower().startswith('endcli'), "the original's shape is not the expected one"
    new = '\n'.join(kept[:i[0]]) + '\n' + ADDED + '\n'.join(kept[i[0]:]) + '\n'
    assert len(new) <= size, (len(new), size)
    open(script_out, 'wb').write(new.encode('latin1'))
    subprocess.check_call([sys.executable, '-B', os.path.join(HERE, '..', 'gate0_scratch', 'mkss.py'), src, dst, script_out], stdout=subprocess.DEVNULL)
    print("script %d bytes (limit %d)" % (len(new), size))
main()
