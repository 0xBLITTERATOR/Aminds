#!/usr/bin/env python3
"""R0534 T1/T2/T3/T4 - the golden output and the golden event order, written from specs/substrate_probe.md 2.3 and 3.1 and NOT from
substrate_probe.c (so a formatting or ordering defect in the C cannot be copied into its own reference).

Run with `python3 -I gen_golden.py <output-dir>`.  It writes, for the unit test's synthetic register file (distinct values, none of
them section 3.2's predictions), at entry EL 2 and entry EL 1 and under each skip token and all eight:

  golden_probe_output.txt / golden_event_order.txt      default build, entry EL=2
  golden_el1_output.txt   / golden_el1_events.txt       default build, entry EL=1
  golden_skip_<token>_output.txt / _events.txt          one skip token (entry EL=2); also golden_skip_all_*

An event is one line: INIT, FLUSH, "R <REG>" (a system-register read), "W CSSELR 0x<16>", "M32 0x<8>" / "M64 0x<8>" (a memory read),
"L <text>" (one completed output line, without its newline).  The fake clock advances 400000 ticks a read.
"""
import os
import sys

NAME = "r0534-unit"
CFG = "layout=default kickstart=no music=on stages=off disk=Wb13_1.adf substrate-probe=on"
CLOCK_STEP = 400000

REG = {
    "MIDR": 0x000000004A5B6C7D, "MPIDR": 0x000000008E9FA0B1, "CNTFRQ": 62500000,
    "SCTLR_EL2": 0x0000000011D2E3F4, "HCR_EL2": 0x80000000A1B2C3D5, "ACTLR_EL2": 0x0000000000C0DE77,
    "CPTR_EL2": 0x13572468, "CPACR_EL1": 0x24681357, "CLIDR": 0x00000000089A0B1C,
    "CBAR": 0x0000000FEDCBA980, "CSSELR": 3,
    "CPUECTLR": 0x0000000000001F2E, "CPUACTLR": 0x00000000400A0B1D, "L2CTLR": 0x07654321,
}
CCSIDR = {0: 0x701FE00A, 1: 0x201FE012, 2: 0x707FE07A}   # Table 4-37 encodings (T10)
GIC = {0xFF841000: 0x0000AA01, 0xFF841004: 0x0000BB02, 0xFF841008: 0x0000CC03,
       0xFF842000: 0x0000DD04, 0xFF842004: 0x0000EE05, 0xFF8420FC: 0x0000FF06}
TOKENS = ["cpuectlr", "cpuactlr", "l2ctlr", "cbar", "gicd", "gicc", "cptr", "cpacr"]
SKIPNAME = {"cpuectlr": "CPUECTLR_EL1", "cpuactlr": "CPUACTLR_EL1", "l2ctlr": "L2CTLR_EL1", "cbar": "CBAR_EL1",
            "gicd": "GICD", "gicc": "GICC", "cptr": "CPTR_EL2", "cpacr": "CPACR_EL1"}
BASIS, PRIME, MASK = 0xCBF29CE484222325, 0x100000001B3, (1 << 64) - 1


def fnv(data):
    h = BASIS
    for b in data:
        h = ((h ^ b) * PRIME) & MASK
    return h


def mem32(a):
    return (0xA5000000 | a) if a < 0x200 else 0


def mem64(a):
    return mem32(a) | (mem32(a + 4) << 32)


def hx(v, d):
    return "0x%0*X" % (d, v)


def kib(c):
    return ((c >> 13) & 0x7FFF) + 1, ((c >> 3) & 0x3FF) + 1


def gen(entry_el, skip):
    ev, out = ["INIT"], []

    def line(s):
        out.append(s + "\n")
        ev.append("L " + s)

    def P(s):
        line("[SUBSTRATE] " + s)

    def rd(n):
        ev.append("R " + n)
        return REG[n]

    def m32(a):
        ev.append("M32 " + hx(a, 8))
        return GIC[a] if a in GIC else mem32(a)

    def m64(a):
        ev.append("M64 " + hx(a, 8))
        return mem64(a)

    def flush():
        ev.append("FLUSH")

    line("")
    line("=== Aminds IMAGE: %s [%s] ===" % (NAME, CFG))
    P("R0534 probe: core 0, entry EL=%d, read-only" % entry_el)
    # Class A
    P("step id"); flush()
    midr, mpidr, freq = rd("MIDR"), rd("MPIDR"), rd("CNTFRQ")
    P("id: midr=%s mpidr=%s cntfrq=%d" % (hx(midr, 16), hx(mpidr, 16), freq))
    if entry_el == 2:
        P("step el2"); flush()
        s, h, a = rd("SCTLR_EL2"), rd("HCR_EL2"), rd("ACTLR_EL2")
        P("el2: sctlr=%s hcr=%s actlr=%s" % (hx(s, 16), hx(h, 16), hx(a, 16)))
    else:
        P("el2: not read (entry EL=%d)" % entry_el)
    P("step cache"); flush()
    clidr = rd("CLIDR")
    saved = rd("CSSELR")
    vals = []
    for sel in (0, 1, 2):
        ev.append("W CSSELR " + hx(sel, 16))
        ev.append("R CCSIDR")
        vals.append(CCSIDR[sel])
    ev.append("W CSSELR " + hx(saved, 16))
    ks = []
    for c in vals:
        sets, ways = kib(c)
        ks.append(sets * ways * 64 // 1024)
    P("cache: clidr=%s l1d=%s l1i=%s l2=%s kib=%d/%d/%d" % (hx(clidr, 16), hx(vals[0], 8), hx(vals[1], 8), hx(vals[2], 8), *ks))
    # memory
    P("step mem"); flush()
    spin = [m64(a) for a in (0xD8, 0xE0, 0xE8, 0xF0)]
    f8, fc = m32(0xF8), m32(0xFC)
    P("spin: d8=%s e0=%s e8=%s f0=%s" % tuple(hx(v, 16) for v in spin))
    P("fw: f8=%s fc=%s" % (hx(f8, 8), hx(fc, 8)))
    wins = [(s, 32) for s in range(0x000, 0x0C0, 0x20)] + [(0x0C0, 24)] + [(s, 32) for s in range(0x100, 0x200, 0x20)]
    for start, ln in wins:
        data = b"".join(m32(a).to_bytes(4, "little") for a in range(start, start + ln, 4))
        P("dig %03X +%d: %s" % (start, ln, hx(fnv(data), 16)))

    def skipped(tok):
        P("skipped: %s (build option)" % SKIPNAME[tok])

    # B2
    for tok, nm, base, regs, fmt in (
        ("gicd", "GICD", 0xFF841000, (0x000, 0x004, 0x008), "gicd: ctlr=%s typer=%s iidr=%s"),
        ("gicc", "GICC", 0xFF842000, (0x000, 0x004, 0x0FC), "gicc: ctlr=%s pmr=%s iidr=%s"),
    ):
        if tok in skip:
            skipped(tok)
            continue
        P("reading %s at %s - the output stops here if the window did not answer" % (nm, hx(base, 8)))
        flush()
        v = [m32(base + o) for o in regs]
        P(fmt % tuple(hx(x, 8) for x in v))
    # B3
    if entry_el != 2:
        P("cptr_el2: not read (entry EL=%d)" % entry_el)
    elif "cptr" in skip:
        skipped("cptr")
    else:
        P("reading CPTR_EL2 - the output stops here if the read trapped to EL3 (R-PROBE-TCPAC)"); flush()
        P("cptr_el2=%s" % hx(rd("CPTR_EL2"), 8))
    if "cpacr" in skip:
        skipped("cpacr")
    else:
        P("reading CPACR_EL1 - the output stops here if the read trapped to EL3 (R-PROBE-TCPAC)"); flush()
        P("cpacr_el1=%s" % hx(rd("CPACR_EL1"), 8))
    # B1
    if "cbar" in skip:
        skipped("cbar")
    else:
        P("reading CBAR_EL1 - the output stops here if the read trapped (R-PROBE-TRAP)"); flush()
        P("cbar_el1=%s" % hx(rd("CBAR"), 16))
    if entry_el != 2:
        P("cpu: not read (entry EL=%d)" % entry_el)
    else:
        for tok, nm, reg, fmt, d in (("cpuectlr", "CPUECTLR_EL1", "CPUECTLR", "cpuectlr=%s", 16),
                                     ("cpuactlr", "CPUACTLR_EL1", "CPUACTLR", "cpuactlr=%s", 16),
                                     ("l2ctlr", "L2CTLR_EL1", "L2CTLR", "l2ctlr=%s", 8)):
            if tok in skip:
                skipped(tok)
                continue
            P("reading %s - the output stops here if the read trapped (R-PROBE-TRAP)" % nm); flush()
            P(fmt % hx(rd(reg), d))
    P("done"); flush()
    ticks = freq * 1 // 50
    reads = 1 + -(-ticks // CLOCK_STEP)
    ev.extend(["R CNTPCT"] * reads)
    return "".join(out), "\n".join(ev) + "\n"


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: gen_golden.py <output-dir>")
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)

    def w(prefix_out, prefix_ev, entry, skip):
        o, e = gen(entry, skip)
        open(os.path.join(d, prefix_out), "w", newline="\n").write(o)
        open(os.path.join(d, prefix_ev), "w", newline="\n").write(e)

    w("golden_probe_output.txt", "golden_event_order.txt", 2, set())
    w("golden_el1_output.txt", "golden_el1_events.txt", 1, set())
    for t in TOKENS:
        w("golden_skip_%s_output.txt" % t, "golden_skip_%s_events.txt" % t, 2, {t})
    w("golden_skip_all_output.txt", "golden_skip_all_events.txt", 2, set(TOKENS))


if __name__ == "__main__":
    main()
