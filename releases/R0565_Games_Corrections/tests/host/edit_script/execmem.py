# Walks exec's memory list in a chip+slow dump (RKM exec/memory.h, exec/execbase.h: ExecBase at $4; MemList at ExecBase+$142;
# MemHeader: mh_First +16, mh_Lower +20, mh_Upper +24, mh_Free +28; MemChunk: mc_Next +0, mc_Bytes +4). Prints each header's
# free total and every free chunk.
import sys, struct
def load(base):
    return open(base + ".chip", "rb").read(), open(base + ".slow", "rb").read()
def rd(mem, a, n):
    chip, slow = mem
    if a < 0x80000: return chip[a:a + n]
    if 0xC00000 <= a < 0xC80000: return slow[a - 0xC00000:a - 0xC00000 + n]
    return b"\0" * n
def l32(m, a): return struct.unpack(">I", rd(m, a, 4))[0]
def walk(base):
    m = load(base); eb = l32(m, 4); out = []
    node = l32(m, eb + 0x142)
    while node and l32(m, node):
        first, lower, upper, free = l32(m, node + 16), l32(m, node + 20), l32(m, node + 24), l32(m, node + 28)
        chunks = []; c = first
        while c and len(chunks) < 10000:
            chunks.append((c, l32(m, c + 4))); c = l32(m, c)
        out.append((node, lower, upper, free, chunks)); node = l32(m, node)
    return eb, out
for b in sys.argv[1:]:
    eb, hs = walk(b)
    print("%s: ExecBase %06x" % (b, eb))
    for node, lo, up, free, ch in hs:
        print("  header %06x %06x-%06x free %d, %d chunks, sum %d" % (node, lo, up, free, len(ch), sum(x[1] for x in ch)))
