#!/usr/bin/env python3
# rpi4_fpsimd_permit.py - R0583 (ADR-0094 D4, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", his Q3 a; specs/neon_paths.md
# revision 4, NP-6.1, NP-6.4). The PERMIT half of the image's FP/SIMD scan: an ALLOW-LIST BY ADDRESS. Called by tools/rpi4_fpsimd_filter.sh
# --permit (the scan) and by tools/check_rpi4_boot_image.sh (the leaf pass); never run on its own by a build.
#
#   scan mode  (stdin: the filter's own output, one FP/SIMD line per instruction, "<addr>:\t<mnemonic>\t<operands>"):
#       python3 -I rpi4_fpsimd_permit.py --permit FILE --symbols NMFILE
#   leaf mode  (stdin: the raw `objdump -d` text):
#       python3 -I rpi4_fpsimd_permit.py --leaf --permit FILE --symbols NMFILE
#
# PRINTS one line per offence and NOTHING for a clean input; the caller tests for output (as the filter's own contract). Every way this
# helper can fail to decide - an unreadable or empty permit file, an unreadable or empty symbol file, a listed name absent from the ELF or
# defined twice, a malformed row, an unparseable address, an exception - PRINTS a line beginning "PERMIT:", so a broken helper can never
# pass an image (fail closed; the check's embedded controls (4)-(13) also prove it bites before the image is read).
#
# THE RULE (NP-6.1). An FP/SIMD line is NOT an offence iff (a) its ADDRESS lies in [st_value, st_value + st_size) of a defined, sized symbol
# whose name equals a listed name, or a listed name plus compiler clone suffixes (?:\.[A-Za-z_]+(?:\.[0-9]+)?)+ (Gate 2 M-1), and (b) its
# mnemonic AND its operand SHAPE are a row of that name's block (Gate 2 M-2: the permit is per FORM, because DDI 0487's pages are per form).
# The SHAPE is the operand text with symbol annotations removed, whitespace removed, every immediate replaced by "#", every lane index by
# "[]" and every register number dropped (v16.8h -> v.8h, q3 -> q, x9 -> x): "ldr q1, [x0, #16]" has shape "q,[x,#]".
# LEAF MODE prints every bl / blr / blraa / blrab (and their z forms) whose address lies inside a permitted symbol (Gate 2 M-3, N-9: a call
# has no FP/SIMD operand, so the scan proper never sees it).
#
# THE PERMIT FILE (tools/rpi4_fpsimd_permitted.txt): "#" comments; "symbol <name>" opens a block; each row is
# "<mnemonic> TAB <shape> TAB <DDI 0487 M.d section(s)> TAB <pages>". A block with no row, a name that is not a C identifier (a wildcard, a
# prefix pattern, a dot), or a duplicate block is refused (MS3, MS4).
import re
import sys

CLONE = r'(?:\.[A-Za-z_]+(?:\.[0-9]+)?)+'
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*\Z')
CALLS = {"bl", "blr", "blraa", "blrab", "blraaz", "blrabz"}


def shape(ops):
    s = re.sub(r'<[^>]*>', '', ops)
    s = re.sub(r'\s+', '', s)
    s = re.sub(r'#-?(?:0x[0-9a-fA-F]+|[0-9]+)', '#', s)
    s = re.sub(r'\[[0-9]+\]', '[]', s)
    s = re.sub(r'(?<![A-Za-z0-9_.])([vqdshbxw])[0-9]+(?![0-9A-Za-z_])', r'\1', s)
    return s


def load_permit(path):
    blocks, errs, cur = {}, [], None
    try:
        text = open(path, encoding="utf-8").read()
    except OSError as e:
        return {}, ["PERMIT: the permit file %r is unreadable (%s)" % (path, e.strerror)]
    for n, line in enumerate(text.split("\n"), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if line.startswith("symbol "):
            name = line[len("symbol "):].strip()
            if not IDENT.match(name):
                errs.append("PERMIT: line %d: %r is not a symbol name (no wildcard, prefix or pattern is a permit)" % (n, name))
                cur = None
                continue
            if name in blocks:
                errs.append("PERMIT: line %d: a second block for %s" % (n, name))
            blocks[name] = set()
            cur = name
            continue
        f = line.split("\t")
        if cur is None or len(f) < 3 or not f[0] or not f[1] or not f[2].startswith("C7."):
            errs.append("PERMIT: line %d: a malformed row %r" % (n, line))
            continue
        blocks[cur].add((f[0], f[1]))
    if not blocks:
        errs.append("PERMIT: the permit file %r lists no symbol" % path)
    for name, rows in blocks.items():
        if not rows:
            errs.append("PERMIT: the block of %s lists no instruction" % name)
    return blocks, errs


def load_ranges(path, blocks):
    ranges, errs, seen = [], [], {}
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
    except OSError as e:
        return [], ["PERMIT: the symbol file %r is unreadable (%s)" % (path, e.strerror)]
    if not any(l.strip() for l in lines):
        return [], ["PERMIT: the symbol file %r is empty (nm -S --defined-only printed nothing)" % path]
    pats = {name: re.compile(re.escape(name) + "(?:" + CLONE + ")?\\Z") for name in blocks}
    for l in lines:
        f = l.split()
        if len(f) != 4:
            continue
        try:
            addr, size = int(f[0], 16), int(f[1], 16)
        except ValueError:
            continue
        sym = f[3]
        for name, p in pats.items():
            if p.match(sym):
                ranges.append((addr, addr + size, name, sym))
                seen[sym] = seen.get(sym, 0) + 1
                if size == 0:
                    errs.append("PERMIT: %s has size 0 (no .size?): no range can be permitted" % sym)
    for name in blocks:
        if not any(r[2] == name for r in ranges):
            errs.append("PERMIT: the listed symbol %s is not defined in the ELF (the kernels are missing, or the list names a symbol that is not there)" % name)
    for sym, k in seen.items():
        if k > 1:
            errs.append("PERMIT: %s is defined %d times (one definition per permitted name)" % (sym, k))
    return ranges, errs


def inside(ranges, addr):
    for lo, hi, name, sym in ranges:
        if lo <= addr < hi:
            return name
    return None


def main(argv):
    leaf = False
    permit = symbols = None
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--leaf":
            leaf = True
            i += 1
        elif a in ("--permit", "--symbols") and i + 1 < len(argv):
            if a == "--permit":
                permit = argv[i + 1]
            else:
                symbols = argv[i + 1]
            i += 2
        else:
            print("PERMIT: usage: rpi4_fpsimd_permit.py [--leaf] --permit FILE --symbols NMFILE (got %r)" % a)
            return 0
    if permit is None or symbols is None:
        print("PERMIT: usage: --permit FILE and --symbols NMFILE are both required")
        return 0
    blocks, errs = load_permit(permit)
    ranges, errs2 = load_ranges(symbols, blocks) if blocks else ([], [])
    for e in errs + errs2:
        print(e)
    data = sys.stdin.read()
    for line in data.split("\n"):
        if not line.strip():
            continue
        f = line.split("\t")
        if leaf:
            if len(f) < 3:
                continue
            mn = f[2].strip()
            if mn not in CALLS:
                continue
            try:
                addr = int(f[0].strip().rstrip(":"), 16)
            except ValueError:
                continue
            name = inside(ranges, addr)
            if name is not None:
                print("%s\t%s\t(a call inside the permitted %s: the kernels are leaves)" % (mn, f[3].strip() if len(f) > 3 else "", name))
            continue
        if len(f) < 2:
            print("PERMIT: an unparseable scan line %r" % line)
            continue
        try:
            addr = int(f[0].strip().rstrip(":"), 16)
        except ValueError:
            print("PERMIT: an unparseable address in %r" % line)
            continue
        mn = f[1].strip()
        ops = f[2] if len(f) > 2 else ""
        shown = "\t".join(f[1:])
        name = inside(ranges, addr)
        if name is None:
            print(shown)
        elif (mn, shape(ops)) not in blocks.get(name, set()):
            print("%s\t(inside %s, but (%s, %s) is not on its list)" % (shown, name, mn, shape(ops)))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except Exception as e:   # fail closed: an exception is an offence line, never silence
        print("PERMIT: the permit helper failed: %s: %s" % (type(e).__name__, e))
        sys.exit(0)
