#!/bin/sh
"exec" "python3" "-I" "-B" "$0" "$@"
# tools/check_no_rom_in_image.sh - R0592 (ADR-0097 D8; spec KS-11): shows that a built board image holds NO VERBATIM, NON-UNIFORM 4,096-byte WINDOW of the
# Kickstart ROM, at any alignment. (A POSIX-sh / python3 polyglot: the first line's shell `exec` runs this very file under `python3 -I -B`.)
#
#   tools/check_no_rom_in_image.sh <kernel8-....img> [ROM-path]      exit 0: none found; 1: a window found (offsets reported; NEVER deliver); 2: bad input
#   tools/check_no_rom_in_image.sh --selftest                        synthetic data only; the seven mutants of the script must each be KILLED
#
# The ROM path defaults to $AMINDS_R0521_ROM, else /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom. The ROM is read IN PLACE; the tool never
# writes, copies, prints or stores a ROM byte and holds none (only the pinned size and sha256, a digest). Output carries offsets, counts, lengths and digests,
# never a byte value.
#
# THE RULE (KS-11.2): no 4,096-byte window that (a) occurs contiguously in the ROM and (b) is NOT UNIFORM (not all one repeated value). Why (b): a uniform window
# carries no information of the ROM, and an image full of zero padding would otherwise be RED for a reason that is not a ROM. A window straddling the edge
# of a uniform run and data is NOT uniform and is counted. Method: the ROM's 8,192 aligned 32-byte chunks are indexed (the non-uniform ones); every image
# offset is looked up (a verbatim 4,096-byte window contains 127 whole aligned chunks, so one is found at ANY image alignment); a hit is extended byte-wise to
# the maximal verbatim run on its diagonal; the run is a finding iff it is at least 4,096 bytes long and not uniform. A window whose 127 whole chunks are
# all uniform (a long uniform run plus a few bytes of data at its edge) has no non-uniform chunk to anchor on: the edge of every uniform run of 32+ bytes of
# the ROM is therefore also tried against the edges of the image's uniform runs of the same value (the second anchor kind below).
# THE CLAIM: "the image holds no verbatim, non-uniform 4,096-byte window of the ROM, at any alignment". It does NOT prove the absence of a transformed copy -
# compressed, XORed, byte-swapped, even/odd split (16-bit EPROM halves), interleaved, or altered every few thousand bytes - and the last output line says
# "verbatim only". The stronger evidence is the SOURCE: no code path embeds a ROM (ADR-0097 KS-4.1).
# --synthetic: used by --selftest only; it skips the pinned sha256 of the ROM argument (the size is still required), so synthetic "ROMs" can be used.
import hashlib, itertools, os, re, shutil, subprocess, sys, tempfile

PIN_SIZE = 262144
PIN_SHA256 = "ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53"
DEFAULT_ROM = "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"
RUNLEN = 4096
STRIDE = 1
EXCL = True
CHUNK = 32
LASTLINE = ("verbatim only: the image holds no verbatim, non-uniform 4,096-byte window of the ROM, at any alignment; "
            "a transformed copy (compressed, XORed, byte-swapped, even/odd split, interleaved) is not excluded by this tool.")


def is_uniform(b):
    return b.count(b[:1]) == len(b)


def longest_run(data):
    best = (0, 0)
    pos = 0
    for _, g in itertools.groupby(data):
        n = sum(1 for _ in g)
        if n > best[0]:
            best = (n, pos)
        pos += n
    return best


def uniform_runs(data):
    return [(m.start(), m.end(), m.group(1)) for m in re.finditer(rb"(.)\1{31,}", data, re.S)]


def extend(img, rom, i, ro):
    """Maximal verbatim run on the diagonal through (image i, rom ro): (image start, image end)."""
    n, rn = len(img), len(rom)
    e = i
    while e < n and ro + (e - i) < rn:
        step = 256
        if e + step <= n and ro + (e - i) + step <= rn and img[e:e + step] == rom[ro + (e - i):ro + (e - i) + step]:
            e += step
            continue
        if img[e] != rom[ro + (e - i)]:
            break
        e += 1
    s = i
    while s > 0 and ro - (i - s) > 0:
        if img[s - 1] != rom[ro - (i - s) - 1]:
            break
        s -= 1
    return s, e


def scan(img, rom):
    """The windows found: a list of (image offset, length, rom offset); plus statistics."""
    idx = {}
    nonuni = 0
    for c in range(len(rom) // CHUNK):
        ch = rom[c * CHUNK:(c + 1) * CHUNK]
        if not is_uniform(ch):
            idx.setdefault(ch, []).append(c * CHUNK)
            nonuni += 1
    anchors = []
    hits = 0
    for i in range(0, len(img) - CHUNK + 1, STRIDE):
        lst = idx.get(img[i:i + CHUNK])
        if lst:
            hits += 1
            for ro in lst:
                anchors.append((i, ro))
    byval = {}
    for s, e, v in uniform_runs(img):
        byval.setdefault(v, []).append((s, e))
    for s, e, v in uniform_runs(rom):
        for s2, e2 in byval.get(v, ()):
            if e2 < len(img) and e < len(rom):
                anchors.append((e2, e))
            if s2 >= 1 and s >= 1:
                anchors.append((s2 - 1, s - 1))
            anchors.append((s2, s))
            anchors.append((e2 - 1, e - 1))
    covered = {}
    found = []
    for i, ro in anchors:
        if img[i] != rom[ro]:
            continue
        d = i - ro
        if any(a <= i < b for a, b in covered.get(d, ())):
            continue
        a0, a1 = extend(img, rom, i, ro)
        covered.setdefault(d, []).append((a0, a1))
        ext_ok = (a1 - a0) >= RUNLEN
        if ext_ok and not (EXCL and is_uniform(img[a0:a1])):
            found.append((a0, a1 - a0, a0 - d))
    return sorted(found), nonuni, hits, len(anchors)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def run(argv):
    synthetic = "--synthetic" in argv
    args = [a for a in argv if a != "--synthetic"]
    if not args or len(args) > 2:
        sys.stderr.write("usage: check_no_rom_in_image.sh <image> [ROM-path] | --selftest\n")
        return 2
    imgp = args[0]
    romp = args[1] if len(args) > 1 else os.environ.get("AMINDS_R0521_ROM") or DEFAULT_ROM
    try:
        with open(romp, "rb") as f:
            rom = f.read()
    except OSError as e:
        print("check_no_rom_in_image: cannot read the ROM argument %s: %s" % (romp, e.strerror))
        return 2
    if len(rom) != PIN_SIZE:
        print("check_no_rom_in_image: the ROM argument is %d bytes, not %d: a wrong file would give false assurance" % (len(rom), PIN_SIZE))
        return 2
    if not synthetic and sha(rom) != PIN_SHA256:
        print("check_no_rom_in_image: the ROM argument's sha256 %s is not the pinned %s" % (sha(rom), PIN_SHA256))
        return 2
    try:
        with open(imgp, "rb") as f:
            img = f.read()
    except OSError as e:
        print("check_no_rom_in_image: cannot read the image %s: %s" % (imgp, e.strerror))
        return 2
    if not img:
        print("check_no_rom_in_image: the image %s is empty" % imgp)
        return 2
    n, o = longest_run(rom)
    print("rom: size=%d sha256=%s%s" % (len(rom), sha(rom), " (pinned)" if not synthetic else " (synthetic)"))
    print("rom longest uniform run: length=%d at offset=%d" % (n, o))
    n2, o2 = longest_run(img)
    print("image: size=%d sha256=%s" % (len(img), sha(img)))
    print("image longest uniform run: length=%d at offset=%d" % (n2, o2))
    found, nonuni, hits, nanch = scan(img, rom)
    print("rom aligned %d-byte chunks indexed: %d non-uniform of %d; image offsets with a chunk hit: %d; anchors tried: %d" % (CHUNK, nonuni, len(rom) // CHUNK, hits, nanch))
    if found:
        for a, l, r in found[:20]:
            print("FOUND verbatim non-uniform window: image offset=%d length=%d rom offset=%d" % (a, l, r))
        print("RESULT: %d verbatim run(s) of 4,096 bytes or more found - NEVER deliver this image" % len(found))
        rc = 1
    else:
        print("RESULT: no verbatim non-uniform 4,096-byte window of the ROM found")
        rc = 0
    print(LASTLINE)
    return rc


# ---------------------------------------------------------------- selftest (synthetic data only)
def battery(script, d, stop_first):
    import random
    r = random.Random(592)
    rom = r.randbytes(PIN_SIZE)
    romb = bytearray(r.randbytes(PIN_SIZE))
    romb[40000:48192] = bytes(8192)          # a ROM that holds an 8,192-byte zero run
    romb = bytes(romb)
    pad = lambda n: r.randbytes(n)
    wr = lambda name, b: (open(os.path.join(d, name), "wb").write(b), os.path.join(d, name))[1]
    romp, rombp = wr("rom.bin", rom), wr("romb.bin", romb)
    results = []

    def case(name, img, rp, want, extra=(), text=None, flags=("--synthetic",)):
        ip = wr("img.bin", img) if img is not None else os.path.join(d, "no_such_image.bin")
        p = subprocess.run([sys.executable, "-I", "-B", script] + list(flags) + [ip, rp], capture_output=True, text=True)
        ok = (p.returncode == want) and (text is None or text in p.stdout)
        results.append((name, ok, p.returncode, want))
        return ok or not stop_first

    cont = True
    cont = cont and case("S1 the whole ROM inside junk", pad(5000) + rom + pad(777), romp, 1)
    for r_off, p_off in ((0, 0), (0, 1), (1, 0), (1, 33), (100000, 777), (PIN_SIZE - RUNLEN, 4001), (5, 5 + 32 * 9)):
        cont = cont and case("S2 a 4,096-byte window rom@%d placed at image@%d" % (r_off, p_off), pad(p_off) + rom[r_off:r_off + RUNLEN] + pad(3001), romp, 1)
    cont = cont and case("S3 a 4,095-byte window passes", pad(901) + rom[70001:70001 + 4095] + pad(901), romp, 0)
    w = bytearray(rom[90000:90000 + RUNLEN]); w[2048] ^= 1
    cont = cont and case("S3b a 4,096-byte copy with one byte changed in the middle chunk passes", pad(901) + bytes(w) + pad(901), romp, 0)
    cont = cont and case("S4 an image with no ROM bytes passes", pad(300000), romp, 0)
    cont = cont and case("S5a an empty image is exit 2", b"", romp, 2)
    cont = cont and case("S5b a missing image is exit 2", None, romp, 2)
    wr("short.bin", rom[:-1])
    cont = cont and case("S6 a wrong-size ROM argument is exit 2", pad(5000), os.path.join(d, "short.bin"), 2)
    cont = cont and case("S6b a ROM argument that is not the pinned one (no --synthetic) is exit 2", pad(5000), romp, 2, flags=())
    cont = cont and case("S7a 16,384 zero bytes pass (the uniform exclusion)", bytes(16384), rombp, 0)
    cont = cont and case("S7b a non-uniform window of the ROM that holds the zero run's neighbour is caught", pad(11) + romb[100000:100000 + RUNLEN] + pad(9), rombp, 1)
    cont = cont and case("S7c a window straddling the zero run's left edge (10 data bytes) is caught", pad(13) + romb[40000 - 10:40000 - 10 + RUNLEN] + pad(1000), rombp, 1)
    cont = cont and case("S7d a window straddling the zero run's right edge (10 data bytes) is caught", pad(1001) + romb[48192 - (RUNLEN - 10):48192 + 10] + pad(1000), rombp, 1)
    sw = bytearray(rom)
    sw[0::2], sw[1::2] = rom[1::2], rom[0::2]
    cont = cont and case("S8 the ROM byte-swapped passes, and the tool says 'verbatim only'", pad(100) + bytes(sw), romp, 0, text="verbatim only")
    return results


MUTANTS = [
    ("M1 always exit 0", "    return rc\n\n\n# ---", "    return 0\n\n\n# ---"),
    ("M2 a stride that skips odd offsets", "STRIDE = 1\n", "STRIDE = 2\n"),
    ("M3 the run length raised to 8,192", "RUNLEN = 4096\n", "RUNLEN = 8192\n"),
    ("M4 an index of only image offsets that are multiples of 32", "STRIDE = 1\n", "STRIDE = 32\n"),
    ("M5 a hit compared on its first chunk only", "ext_ok = (a1 - a0) >= RUNLEN\n        if ext_ok", "ext_ok = True\n        if ext_ok"),
    ("M6 the uniform exclusion removed", "EXCL = True\n", "EXCL = False\n"),
    ("M7 the exclusion applied to every window", "    return b.count(b[:1]) == len(b)\n", "    return True\n"),
]


def selftest():
    tmp = os.environ.get("TMPDIR") or "/tmp"
    d = tempfile.mkdtemp(prefix="norom_selftest.", dir=tmp)
    me = os.path.abspath(__file__)
    fails = 0
    try:
        with open(me) as f:
            text = f.read()
        res = battery(me, d, False)
        for name, ok, got, want in res:
            print("  [%s] %s (exit %d, want %d)" % ("PASS" if ok else "FAIL", name, got, want))
            fails += 0 if ok else 1
        for name, a, b in MUTANTS:
            if text.count(a) != 1:
                print("  [FAIL] mutant %s: its anchor is not found exactly once in the script" % name)
                fails += 1
                continue
            mp = os.path.join(d, "mutant.py")
            with open(mp, "w") as f:
                f.write(text.replace(a, b))
            md = os.path.join(d, "m")
            os.mkdir(md)
            res = battery(mp, md, True)
            shutil.rmtree(md)
            killed = [x for x in res if not x[1]]
            if killed:
                print("  [PASS] mutant %s KILLED by: %s" % (name, killed[0][0]))
            else:
                print("  [FAIL] mutant %s SURVIVED every control" % name)
                fails += 1
    finally:
        shutil.rmtree(d, ignore_errors=True)
    print("check_no_rom_in_image --selftest: %s (%d failure(s))" % ("ALL CHECKS PASS" if not fails else "FAIL", fails))
    return 1 if fails else 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest())
    sys.exit(run(sys.argv[1:]))
