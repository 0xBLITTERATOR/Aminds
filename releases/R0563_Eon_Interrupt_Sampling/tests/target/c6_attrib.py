#!/usr/bin/env python3
# c6_attrib.py - R0563 Gate 3 on ADR-0023 Amendment A3 (spec_delta 5.1, G2 C-6): the board compiler's instruction counts on one image, by
# DWARF attribution (the investigation's attrib.py method, /home/francesco/aminds-build/t10-stack-invest/evidence/attrib.py: instructions
# per containing symbol, source file and source function, the innermost decoded line), plus the poll's fast path read off the disassembly.
#   usage: c6_attrib.py <objdump -d file> <objdump --dwarf=decodedline file> <source tree> <offsets file> <label>
# The offsets file holds "name value" lines (offsetof within am_machine_t, measured by c6_static_count.sh on the tree's own headers).
import sys, re, bisect, collections, os, glob
dis_p, lines_p, tree, offs_p, label = sys.argv[1:6]
off = {l.split()[0]: int(l.split()[1]) for l in open(offs_p) if l.strip()}
# The image addresses g_machine's chipset and bus fields from one base register holding g_machine + (chipset's offset rounded down to
# 4 KiB): the shipped image reads `initialized` at [x19, #168] and `external_ipl` at [x19, #764] (the investigation's
# shipped_poll_disasm.txt), i.e. base g_machine + 0x140000. Every machine offset below is rebased the same way (a field before the base is
# marked -1 and not matched).
BASE = off["chipset"] & ~0xFFF
off = {k: (v - BASE if v >= BASE else -1) if k != "chipset" else v for k, v in off.items()}
off["chipset"] = off["chipset"] - BASE
rows = []
for l in open(lines_p, errors='replace'):
    m = re.match(r'^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)', l)
    if m: rows.append((int(m.group(3), 16), os.path.basename(m.group(1)), int(m.group(2))))
rows.sort(); addrs = [r[0] for r in rows]
d = re.compile(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+|unsigned\s+|enum\s+)?[A-Za-z_]\w*[\s\*]+\**([A-Za-z_]\w*)\s*\(')
spans = {}; src = {}
for p in glob.glob(tree + '/src/**/*.[ch]', recursive=True) + glob.glob(tree + '/include/**/*.h', recursive=True):
    L = open(p, encoding='utf-8', errors='replace').read().split('\n'); sp = []; i = 0
    src[os.path.basename(p)] = L
    while i < len(L):
        m = d.match(L[i])
        if not m: i += 1; continue
        j = i
        while j < len(L) and not (L[j].rstrip().endswith(';') or L[j].rstrip().endswith('{') or L[j].strip() == '{'): j += 1
        if j >= len(L) or L[j].rstrip().endswith(';'): i = j + 1; continue
        k = j + 1
        while k < len(L) and not re.match(r'^}\s*$', L[k]): k += 1
        sp.append((i + 1, k + 1, m.group(1))); i = k + 1
    spans[os.path.basename(p)] = sp
def fn_of(f, n):
    sp = spans.get(f)
    if not sp: return '?'
    k = bisect.bisect_right([a for a, _, _ in sp], n) - 1
    return sp[k][2] if k >= 0 and sp[k][0] <= n <= sp[k][1] else '?'
ins = []   # (addr, sym, text, file, line, fn)
sym = None
for l in open(dis_p, errors='replace'):
    m = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
    if m: sym = m.group(2); continue
    m = re.match(r'^\s*([0-9a-f]+):\s+(?:[0-9a-f]{8}\s+)?(.*)$', l)
    if not m or sym is None: continue
    a = int(m.group(1), 16); k = bisect.bisect_right(addrs, a) - 1
    f, n = (rows[k][1], rows[k][2]) if k >= 0 else ('?', 0)
    ins.append((a, sym, m.group(2).strip(), f, n, fn_of(f, n)))
bysym = collections.Counter(s for _, s, _, _, _, _ in ins)
def total(prefix):
    return sum(v for s, v in bysym.items() if s == prefix)
print("== %s" % label)
for s in ("enter_one_cck.part.0", "am_bus_cpu_cycle", "guest_run_kickstart.constprop.0"):
    print("  symbol %-34s %5d instructions" % (s, bysym.get(s, 0)))
eoc = [x for x in ins if x[1] == "enter_one_cck.part.0"]
# the WINDOW's functions (A2's, kept by A3): ipl_note_write (a register write's note), am_chipset_ipl_at, am_chipset_ipl_polled, and A3's
# am_chipset_attach_clock. ipl_level_of is NOT one of them: it is ADR-0023 D3's derivation, which A2 factored out of derive_ipl (the base's
# derive_ipl holds the same loop), so it is reported with derive_ipl, as the derivation.
# [D-A3.8 (A3.3), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"): in the new machine derive_ipl holds the loop again, written
#  out as main's text, and ipl_level_of serves only the windowed path (am_chipset_ipl_at); the two are still reported together, as the
#  derivation. This comment said only that A2 had factored the loop out, true of A3 as sat, not of the release from D-A3.8 on. Comment only;
#  this tool is registered in neither ctest nor verify. Fixed, not worked around.]
WINF = ("ipl_note_write", "am_chipset_ipl_at", "am_chipset_ipl_polled", "am_chipset_attach_clock")
ipl_fns = [x for x in eoc if x[5] in WINF]
der = [x for x in eoc if x[5] in ("derive_ipl", "ipl_level_of")]
print("  enter_one_cck.part.0: %d instructions attributed to the window's functions (ipl_note_write, am_chipset_ipl_at, am_chipset_ipl_polled, am_chipset_attach_clock)" % len(ipl_fns))
print("  enter_one_cck.part.0: the derivation (derive_ipl with ipl_level_of): %d instructions" % len(der))
win = [off[k] for k in ("hold", "rqm", "rqo", "enm", "eno") if k in off and off[k] >= 0]
chip0 = off.get("chipset", 0)   # rebased: the chipset's own offset from the base register
def stores_to(xs, cands):
    out = []
    for a, s, t, f, n, fn in xs:
        m = re.match(r'^(str[bh]?|stp|stur[bh]?)\s.*\[x\d+(?:, #(\d+))?\]', t)
        if m:
            o = int(m.group(2) or 0)
            if o in cands: out.append((a, t, f, n, fn))
    return out
# window-field stores in enter_one_cck: at the machine-relative and the chipset-relative offsets
cand = set(win) | set(w - chip0 for w in win if w - chip0 >= 0)
allws = stores_to(eoc, cand)
ws = [x for x in allws if x[4] in WINF or x[4] == "am_chipset_tick" or x[4] == "ipl_level_of"]
print("  enter_one_cck.part.0: stores at a window field's offset attributed to the tick or an ipl_ function: %d" % len(ws))
for x in ws: print("     %x: %-40s ; %s:%d %s" % x)
print("  enter_one_cck.part.0: stores at those offsets by ANY function (other structures can share an offset; listed for reading): %d" % len(allws))
for x in allws: print("     %x: %-40s ; %s:%d %s" % x)
# the poll's fast path: in the symbol holding machine_step, from the first load of the poll's test field to the load of
# bus.external_ipl (the composition), on the fall-through path; the zeroing of cpu_word_cycles interleaved there is the step's, not the poll's
g = [x for x in ins if x[1] == "guest_run_kickstart.constprop.0"]
test_off = off["hold"] if off.get("hold", -1) >= 0 else off["initialized"]
def ld(t, o): return re.match(r'^ldr[bh]?\s+[wx]\d+, \[x\d+, #%d\]$' % o, t) is not None
starts = [i for i, x in enumerate(g) if ld(x[2], test_off) and x[3] in ("am_machine.c", "am_chipset.c") and (x[5] in ("machine_step", "am_chipset_ipl"))]
print("  poll candidates (loads of offset %d in machine_step/am_chipset_ipl): %d" % (test_off, len(starts)))
for i0 in starts[:1]:
    seq = []
    for x in g[i0:i0 + 24]:
        seq.append(x)
        if ld(x[2], off["external_ipl"]): break
    poll = [x for x in seq if not re.match(r'^str[bh]?\s+wzr, \[x\d+, #%d\]$' % off["cpu_word_cycles"], x[2]) and not ld(x[2], off["external_ipl"])]
    print("  THE POLL'S FAST PATH: %d instructions (from the test's load to the composition's external_ipl load, the cpu_word_cycles zeroing excluded):" % len(poll))
    for a, s, t, f, n, fn in seq:
        tag = "" if (a, s, t, f, n, fn) in poll else "   (not the poll's)"
        print("     %x: %-44s ; %s:%d %s%s" % (a, t[:44], f, n, fn, tag))
# per (file, function) counts inside the two hot symbols, for the comparison table
for s in ("enter_one_cck.part.0", "am_bus_cpu_cycle"):
    c = collections.Counter((f, fn) for a, ss, t, f, n, fn in ins if ss == s)
    print("  -- %s by (file, function):" % s)
    for (f, fn), v in sorted(c.items()):
        print("     %-22s %-36s %5d" % (f, fn, v))
