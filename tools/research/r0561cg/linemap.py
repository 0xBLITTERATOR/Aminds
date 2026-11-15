#!/usr/bin/env python3
"""linemap.py <elf> : address -> (file, line) of the innermost (inlined) source line, from DWARF decoded line tables.
Prints, per source file of interest and line range, the number of instruction bytes attributed."""
import subprocess, sys, re, collections, os
TC = os.path.expanduser('~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/')
def decoded(elf):
    out = subprocess.run([TC + 'aarch64-none-elf-objdump', '--dwarf=decodedline', elf], capture_output=True, text=True).stdout
    rows = []; cur = None
    for l in out.splitlines():
        m = re.match(r'^(\S+\.[ch]):?\s*$', l) or re.match(r'^CU: (\S+):$', l) or re.match(r'^(\S+):\s*\[\+\+\]$', l)
        if m: cur = os.path.basename(m.group(1)); continue
        m = re.match(r'^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)', l)
        if m:
            rows.append((int(m.group(3), 16), os.path.basename(m.group(1)), int(m.group(2))))
    rows.sort()
    return rows
if __name__ == '__main__':
    rows = decoded(sys.argv[1])
    for a, f, ln in rows: print('%x %s %d' % (a, f, ln))
