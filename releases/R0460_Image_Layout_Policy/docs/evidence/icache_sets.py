#!/usr/bin/env python3
"""
R0460 Gate 0 — the hot path's L1 instruction-cache set occupancy, per image.

The A72's L1I is 48 KB, 3-way set-associative, 64-byte lines, PIPT
(Cortex-A72 TRM r0p3, ARM 100095_0003_06_en, §6.1). 48 KB / 3 ways /
64 B = 256 sets, so the set index is address bits [13:6] and two lines
conflict when their addresses agree in those bits — that is, differ by a
multiple of 16 KB. A set holds three lines; a fourth evicts one (LRU).

This script takes the built ELF of an image, finds the hot path's
functions, and counts how many distinct 64-byte lines of that path land in
each set. If the layout hypothesis in its simplest form were right, the
slow images would show sets over three ways and the fast ones would not.

Usage: icache_sets.py <nm> <elf> [<elf> ...]
"""
import collections
import subprocess
import sys

# The hot path of the FROZEN R0375 GUEST (tests/execution/rulez.c), which is
# the workload every image in the sitting ran. Its inner loop is
#     1: subq.l #1,%0 ; bne 1b
# (rulez.c:63-64) executed ~28 M times, with 20 TRAP #15 print lines. So the
# handlers that matter are handle_subq_l_dn and handle_bne - NOT
# handle_move_generic, which this guest reaches only in its prints and which
# is 5,560 B, a third of the population if it is counted.
# *[Corrected 2026-09-12, R0460 Gate 2 attempt 1 C-4: the first version of
# this script counted the four functions the sitting's note happened to name
# plus handle_move_generic, which is not this guest's hot path.]*
HOT = ["am_machine_step", "am_chipset_tick", "am_bus_cpu_cycle",
       "am_bus_instruction_boundary", "am_memory_read16",
       "am_memory_storage_read16", "handle_subq_l_dn", "handle_bne"]
SETS = 256          # 48 KB / 3 ways / 64 B
LINE = 64

def analyse(nm, elf):
    out = subprocess.run([nm, "-S", "-t", "d", elf],
                         capture_output=True, text=True).stdout
    funcs = []
    for l in out.splitlines():
        p = l.split()
        if len(p) == 4 and p[2] in "Tt" and any(h in p[3] for h in HOT):
            funcs.append((p[3], int(p[0]), int(p[1])))
    sets = collections.Counter()
    for _, addr, size in funcs:
        for line in range(addr // LINE, (addr + size - 1) // LINE + 1):
            sets[line % SETS] += 1
    hist = collections.Counter(sets.values())
    over = sorted(s for s, c in sets.items() if c > 3)
    print(f"{elf}")
    print(f"  hot functions {len(funcs)}, lines {sum(sets.values())}, "
          f"sets touched {len(sets)}, max lines/set {max(sets.values())}, "
          f"sets over 3 ways {len(over)}")
    print(f"  lines-per-set histogram {dict(sorted(hist.items()))}")
    for name, addr, size in sorted(funcs, key=lambda f: f[1]):
        print(f"    {name:40s} 0x{addr:08x} {size:6d} B  "
              f"sets {(addr // LINE) % SETS}..{((addr + size - 1) // LINE) % SETS}")

if __name__ == "__main__":
    for elf in sys.argv[2:]:
        analyse(sys.argv[1], elf)
