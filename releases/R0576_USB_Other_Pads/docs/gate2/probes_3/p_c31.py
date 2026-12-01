# C3-1 targeted sweep (this session): every X/Y field size 1..16, Logical Maximum written in 1 or 2 bytes with the item's unsigned value 0x80..0xFFFF
# (the W8 shapes), minimum 0. For each: the Pi's projection decoded by the UNEDITED C decoder at the field's 0, mid, max and at 25 random values.
# Expected: maximum fits the field (v <= 2^size - 1) -> repaired, range 0..v, centre (v/2) decodes 0x00, a value above 3/4 of the range sets right/back;
# maximum does not fit -> NOT repaired, the walk's own (negative) maximum, EVERY value decodes sw & 0x0f == 0 (the Pico's dead axis), never a held direction.
import sys, random, subprocess
sys.dont_write_bytecode = True
sys.path.insert(0, "/home/francesco/aminds-build/r0576-resp3-scratch")
import rc3 as rc
H = rc.H
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def C(cmd, n=1):
    HP.stdin.write(cmd + "\n"); HP.stdin.flush()
    return [HP.stdout.readline().strip() for _ in range(n)]
BT2 = "05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02"
R = random.Random(31)
n = fit = nofit = held = wrong = 0
for size in range(1, 17):
    for w in (1, 2):
        for v in sorted(set([0x80, 0xFF, 0x100, 0x7FFF, 0x8000, 0xFFFF, (1 << size) - 1, 1 << size, (1 << size) + 1] + [R.randrange(0x80, 0x10000) for _ in range(6)])):
            if w == 1 and v > 0xFF or v < 0x80 or v > 0xFFFF: continue
            if w == 2 and v < 0x8000: continue            # a two-byte positive value below 0x8000 is not a W8 shape
            lm = ("25 %02X" % v) if w == 1 else ("26 %02X %02X" % (v & 0xFF, v >> 8))
            tot = 2 * size
            pad = (8 - (tot + 2) % 8) % 8
            d = H("05 01 09 05 A1 01 09 30 09 31 15 00 %s 75 %02X 95 02 81 02 %s %s C0" % (lm, size, BT2, ("75 %02X 95 01 81 01" % pad) if pad else ""))
            vv, info = rc.select(d, 0, 64)
            assert vv == "ok", (vv, lm)
            p = rc.project(info, d, info["cands"][0][0])
            nbytes = (tot + 2 + pad) // 8
            fits = v <= (1 << size) - 1
            vals = [0, (1 << size) - 1, (1 << size) // 2] + [R.randrange(1 << size) for _ in range(25)]
            for x in vals:
                y = x
                bits = x | (y << size)
                rep = bits.to_bytes(nbytes, "little").hex()
                m, sw = C("D %s %s" % (p.hex(), rep), 2)
                sv = int(sw.split("=")[1], 16)
                n += 1
                if not fits:
                    nofit += 1
                    if sv & 0x0F: held += 1
                else:
                    fit += 1
                    # truth: range 0..v, the quarter rule: below v/4 -> negative direction (set), above 3v/4 -> positive, else none
                    q = v // 4
                    xs = 0
                    if x <= q: xs = 1                      # decoder: <= min+quarter
                    elif x >= v - q: xs = 2
                    if xs == 0 and (sv & 0x0F): wrong += 1
                    if xs != 0 and not (sv & 0x0F): wrong += 1
print("sweep: %d decodes; maximum does not fit: %d decodes, %d held directions; fits: %d decodes, %d wrong against the quarter rule" % (n, nofit, held, fit, wrong))
