#!/usr/bin/env bash
#
# nm_layout_r0592.sh - R0592 Gate 3 (ADR-0097 KS-5.7, KS-7.5; register row R-KS-LAYOUT): the addresses of g_machine and of every data/bss symbol of 4,096 bytes or more, in a BEFORE ELF
# (R0591's shipped image) and an AFTER ELF (R0592's), side by side, with the move and whether it is a multiple of 64 KiB (the spec's line: a move by anything else is brought to Francesco
# with the Spooky rule-L evidence). Prints addresses and sizes only. Usage: bash nm_layout_r0592.sh <before.elf> <after.elf>
set -u
NM="${NM:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-nm}"
exec python3 -I -B - "${NM}" "$1" "$2" <<'PY'
import subprocess, sys
nm, before, after = sys.argv[1:4]
def syms(p):
    out = {}
    for l in subprocess.run([nm, "-S", "-n", p], capture_output=True, text=True).stdout.split("\n"):
        f = l.split()
        if len(f) == 4 and f[2] in "bBdD":
            out[f[3]] = (int(f[0], 16), int(f[1], 16), f[2])
    return out
b, a = syms(before), syms(after)
hot = sorted(n for n in set(b) | set(a) if n == "g_machine" or max(b.get(n, (0, 0, ""))[1], a.get(n, (0, 0, ""))[1]) >= 4096)
print("%-28s %-18s %-18s %-12s %-10s %s" % ("symbol", "before", "after", "size", "move", "move % 64 KiB"))
bad = 0
for n in sorted(hot, key=lambda n: (a.get(n) or b.get(n))[0]):
    sb, sa = b.get(n), a.get(n)
    if sb and sa:
        mv = sa[0] - sb[0]
        print("%-28s 0x%016x 0x%016x %-12d %+-10d %s" % (n, sb[0], sa[0], sa[1], mv, "multiple of 64 KiB" if mv % 65536 == 0 else "NOT a multiple (%d)" % (mv % 65536)))
        bad += mv % 65536 != 0
    else:
        print("%-28s %-18s %-18s %-12d %-10s %s" % (n, ("0x%016x" % sb[0]) if sb else "(absent)", ("0x%016x" % sa[0]) if sa else "(absent)", (sa or sb)[1], "-", "new in R0592" if sa else "gone in R0592"))
print("moved symbols not by a multiple of 64 KiB: %d" % bad)
PY
