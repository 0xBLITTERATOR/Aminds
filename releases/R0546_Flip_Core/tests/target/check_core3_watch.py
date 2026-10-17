#!/usr/bin/env python3
"""check_core3_watch.py - R0546 Gate 4 finding B1-HANG, option A, the last round (Francesco, 2026-10-17: "a"): THE SCAN OF CORE 3's CODE AND OF
CORE 0's RECORDER in the linked ELF of the DIAGNOSTIC kernel D7 (docs/gate4_diag3_kernels.md; src/hal/rpi4/flip_diag_watch.[ch]). Core 3's use
departs from ADR-0084 D1.1 ("core 3 idle") for this diagnosis only; the promise that makes it a pure observer is "core 3 never writes anything
core 0, 1 or 2 reads", and these rules check it on the machine code, not on the source:

  C1 THE CHAIN IS CLOSED: the code reachable from am_fdw_core3 over direct branches is am_fdw_core3, am_fdw_watch_main and the fdw_* helpers,
     and nothing else (no driver, no uart0_*, no machine code).
  C2 ITS STORES: every store in the chain has sp as its base register, except ONE: in fdw_putc, a 32-bit store whose base register fdw_putc
     builds with `movk xN, #0xfe20, lsl #16` (the PL011, uart0.c's UART0_BASE 0xFE201000) - the transmit data register.
  C3 NO FORBIDDEN INSTRUCTION in the chain: no msr, wfe, wfi, sev, sevl, dc, ic, tlbi, svc, hvc, smc, eret, br, blr, exclusive or atomic
     (ld*xr, st*xr, cas*, ldadd*, swp*, stlr*, ldar*).
  C4 NO DATA ADDRESS: every adrp in the chain targets .text.boot's first page (its strings); no .rodata, .data or .bss symbol is addressed.
  C5 CORE 3 ALONE ENTERS IT: the image has exactly one branch to am_fdw_core3, a b.eq in smp_idle right after `cmp x21, #0x3`.
  C6 CORE 3's STACK IS THE AREA's PAGE 1: am_fdw_core3 sets sp to 0x1000000 + 0x2000 (FDW_BASE + FDW_STACK_TOP) before its one bl.
  C7 THE RECORDER (core 0): am_fdw_crumb's and am_fdw_crumb_step's stores are exactly the two saves on sp, `stp x0, x1, [x3]` (the table),
     `stp x0, x1, [x2, #256]` (the ring) and `str x3, [x17, #128]` (the count), with x17 = `mov x17, #0x1000000` (FDW_BASE), and the entries
     am_fdw_crumb_1..14 are each `mov x16, #<n>; b <recorder>` (1-12 to am_fdw_crumb, 13-14 to am_fdw_crumb_step); no other code branches into
     the recorder except through an entry.

  [The fifth round (Francesco, 2026-10-17: "R0546: D10."; docs/gate4_diag5_kernels.md): with --d10, the kernels D10 and D10r (the values DA and
   DR: D7 plus pc breadcrumbs through the wait hook's path, core 3's dump and its probes). C1-C7 hold as written, and two rules are added:
  C8 THE PC RECORDER (core 0): am_fdw_pc's and am_fdw_pcv's stores are exactly the two saves on sp, am_fdw_pcv builds x17 = 0x1000000, their
     only branches go into am_fdw_crumb (its magic test, its exit, its record), and nothing else branches to them but `bl` call sites; the call
     sites are listed by function (the site table that decodes a dump's p= words).
  C9 CORE 3's PERIPHERAL READS: fdw_probe holds exactly one load whose base is not sp, a 32-bit ldr, and a dsb sy before it (the label is on
     the wire before the read); fdw_probe is called from am_fdw_watch_main only. (Which addresses it is handed - the PL011's FR, PWM_STA, CTL,
     DMAC and the chain's channel's CS, CONBLK_AD, TXFR_LEN, DEBUG, the channel range-checked - is read in the source and in the record.)]

Usage:  python3 -I -B check_core3_watch.py [--selftest] [--d10] <objdump -d --no-show-raw-insn listing> <nm -n -S listing>
Exit 1 on any failure; --selftest plants one mutant per rule in a copy of the listing and requires that rule AND NO OTHER to fail.
"""
import re
import sys

CHAIN_OK = re.compile(r"^(am_fdw_core3|am_fdw_watch_main|fdw_[a-z_]+(\.constprop\.\d+|\.part\.\d+|\.isra\.\d+)*)$")
FORBID = re.compile(r"^(msr|wfe|wfi|sev|sevl|dc|ic|tlbi|svc|hvc|smc|eret|br|blr|ld[a-z]*xr[bh]?|st[a-z]*xr[bh]?|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|stlr[bh]?|ldar[bh]?)$")
STORE = re.compile(r"^st(r|ur|p|np|lr|xr|lxr)[bh]?$")


def parse(dis):
    """{function: [(addr, mnemonic, operands)]} from an objdump listing"""
    F, cur = {}, None
    for line in dis.split("\n"):
        m = re.match(r"^([0-9a-f]+) <([^>]+)>:$", line)
        if m:
            cur = m.group(2); F.setdefault(cur, [])
            continue
        m = re.match(r"^\s+([0-9a-f]+):\t(\S+)\s*(.*)$", line)
        if m and cur is not None:
            F[cur].append((int(m.group(1), 16), m.group(2), m.group(3).split("//")[0].strip()))
    return F


def base(fn):
    return fn


def targets(ins):
    out = []
    for a, mn, op in ins:
        if mn in ("b", "bl") or mn.startswith("b.") or mn in ("cbz", "cbnz", "tbz", "tbnz"):
            m = re.search(r"<([^>+]+)(\+0x[0-9a-f]+)?>", op)
            if m:
                out.append((mn, m.group(1)))
    return out


def scan(dis, nm, d10=False):
    F = parse(dis)
    R = {k: [] for k in (("C1", "C2", "C3", "C4", "C5", "C6", "C7") + (("C8", "C9") if d10 else ()))}
    tb = re.search(r"^([0-9a-f]+) ([0-9a-f]+) [Tt] _start$", nm, re.M)
    # the chain
    if "am_fdw_core3" not in F:
        R["C1"].append("am_fdw_core3 is not in the image")
        return R, []
    seen, work = set(), ["am_fdw_core3"]
    while work:
        f = work.pop()
        if f in seen:
            continue
        seen.add(f)
        for mn, t in targets(F.get(f, [])):
            if t != f and t not in seen:
                work.append(t)
    chain = sorted(seen)
    bad = [f for f in chain if not CHAIN_OK.match(f)]
    if bad:
        R["C1"].append("the chain reaches %s" % ", ".join(bad))
    # C2 stores, C3 forbidden, C4 adrp - over the chain's own functions (a function C1 refuses is C1's finding, not counted again here)
    for f in [f for f in chain if CHAIN_OK.match(f)]:
        ins = F.get(f, [])
        for a, mn, op in ins:
            if FORBID.match(mn):
                R["C3"].append("%s: %s %s at %x" % (f, mn, op, a))
            if mn == "adrp":
                m = re.search(r",\s*([0-9a-f]+)\b", op)
                if not m or int(m.group(1), 16) != 0x80000:
                    R["C4"].append("%s: adrp %s at %x" % (f, op, a))
        nonsp = [(a, mn, op) for a, mn, op in ins if STORE.match(mn) and not re.search(r"\[sp\b", op)]
        if re.match(r"^fdw_putc", f):
            ok = len(nonsp) == 1
            if ok:
                a, mn, op = nonsp[0]
                b = re.search(r"\[(x\d+)", op)
                ok = mn in ("str", "stur") and op.startswith("w") and b is not None and \
                    any(m2 == "movk" and o2.startswith(b.group(1) + ",") and "#0xfe20, lsl #16" in o2 for _, m2, o2 in ins)
            if not ok:
                R["C2"].append("fdw_putc: the stores not on sp are %s (want one 32-bit store through the PL011 base, movk #0xfe20, lsl #16)" % nonsp)
        elif nonsp:
            R["C2"].append("%s: store(s) not on sp: %s" % (f, ["%x %s %s" % s for s in nonsp]))
    if not any(re.match(r"^fdw_putc", f) for f in chain):
        R["C2"].append("fdw_putc is not in the chain")
    # C5 the one way in
    ins_all = [(f, a, mn, op) for f, ins in F.items() for a, mn, op in ins]
    br = [(f, a, mn) for f, a, mn, op in ins_all if re.search(r"<am_fdw_core3>", op) and (mn in ("b", "bl") or mn.startswith("b."))]
    if len(br) != 1 or br[0][0] != "smp_idle" or br[0][2] != "b.eq":
        R["C5"].append("branches to am_fdw_core3: %s (want one b.eq in smp_idle)" % br)
    else:
        idle = F["smp_idle"]
        k = [i for i, (a, mn, op) in enumerate(idle) if a == br[0][1]][0]
        if k == 0 or idle[k - 1][1] != "cmp" or idle[k - 1][2].replace(" ", "") != "x21,#0x3":
            R["C5"].append("the b.eq to am_fdw_core3 does not follow cmp x21, #0x3 (%s)" % (idle[k - 1] if k else None,))
    # C6 the stack
    c3 = F["am_fdw_core3"]
    txt = [(mn, op.replace(" ", "")) for _, mn, op in c3]
    want = [("mov", "x0,#0x1000000"), ("add", "x0,x0,#0x2,lsl#12"), ("mov", "sp,x0"), ("bl", None)]
    okc6 = len(txt) >= 4 and all(txt[i][0] == want[i][0] and (want[i][1] is None or txt[i][1] == want[i][1]) for i in range(4))
    if not okc6:
        R["C6"].append("am_fdw_core3 begins %s" % txt[:4])
    # C7 the recorder and its entries
    rec = F.get("am_fdw_crumb", []) + F.get("am_fdw_crumb_step", [])
    st = sorted(set("%s %s" % (mn, op.replace(" ", "")) for _, mn, op in rec if STORE.match(mn)))
    want7 = sorted(["stp x0,x1,[sp,#-32]!", "stp x2,x3,[sp,#16]", "stp x0,x1,[x3]", "stp x0,x1,[x2,#256]", "str x3,[x17,#128]"])
    if st != want7:
        R["C7"].append("the recorder's stores are %s (want %s)" % (st, want7))
    if not any(mn == "mov" and op.replace(" ", "") == "x17,#0x1000000" for _, mn, op in rec):
        R["C7"].append("the recorder does not build x17 = 0x1000000")
    for n in range(1, 15):
        e = F.get("am_fdw_crumb_%d" % n, [])
        tgt = "am_fdw_crumb" if n <= 12 else "am_fdw_crumb_step"
        if len(e) < 2 or e[0][1] != "mov" or e[0][2].replace(" ", "") != "x16,#0x%x" % n or e[1][1] != "b" or not re.search(r"<%s>" % tgt, e[1][2]):
            R["C7"].append("the entry am_fdw_crumb_%d is %s" % (n, e[:2]))
    entries = {"am_fdw_crumb_%d" % n for n in range(1, 15)}
    into = [(f, a) for f, a, mn, op in ins_all if re.search(r"<am_fdw_crumb(_step)?>", op) and f not in entries and f not in ("am_fdw_crumb", "am_fdw_crumb_step")]
    if into:
        R["C7"].append("branches into the recorder not through an entry: %s" % into)
    if d10:
        # C8 the pc recorder and its call sites
        for e in ("am_fdw_pc", "am_fdw_pcv"):
            ins = F.get(e, [])
            st8 = sorted("%s %s" % (mn, op.replace(" ", "")) for _, mn, op in ins if STORE.match(mn))
            if not ins or st8 != sorted(["stp x0,x1,[sp,#-32]!", "stp x2,x3,[sp,#16]"]):
                R["C8"].append("%s's stores are %s (want the two saves)" % (e, st8))
            br8 = [t for mn, t in targets(ins)]
            if not br8 or any(t != "am_fdw_crumb" for t in br8):
                R["C8"].append("%s branches to %s (want am_fdw_crumb only)" % (e, br8))
        if not any(mn == "mov" and op.replace(" ", "") == "x17,#0x1000000" for _, mn, op in F.get("am_fdw_pcv", [])):
            R["C8"].append("am_fdw_pcv does not build x17 = 0x1000000")
        sites, bad8 = {}, []
        for f, a, mn, op in ins_all:
            m = re.search(r"<(am_fdw_pcv?)>", op)
            if m:
                if mn != "bl":
                    bad8.append("%s %x %s" % (f, a, mn))
                else:
                    sites.setdefault(f, []).append((a, m.group(1)))
        if bad8:
            R["C8"].append("branches to the pc recorder that are not bl: %s" % bad8[:4])
        if not sites:
            R["C8"].append("no call of am_fdw_pc or am_fdw_pcv")
        R["_sites"] = sites
        # C9 core 3's peripheral reads
        LOAD = re.compile(r"^ld(r|ur|p)[bh]?$|^ldrs[bhw]$")
        pr = F.get("fdw_probe", [])
        ld = [(i, a, mn, op) for i, (a, mn, op) in enumerate(pr) if LOAD.match(mn) and not re.search(r"\[sp\b", op)]
        if "fdw_probe" not in chain or len(ld) != 1 or ld[0][2] != "ldr" or not ld[0][3].startswith("w"):
            R["C9"].append("fdw_probe's loads not on sp: %s (want one 32-bit ldr)" % [(hex(a), mn, op) for _, a, mn, op in ld])
        elif not any(mn == "dsb" and op.startswith("sy") for _, mn, op in pr[:ld[0][0]]):
            R["C9"].append("fdw_probe's read has no dsb sy before it")
        callers = sorted({f for f, a, mn, op in ins_all if mn == "bl" and re.search(r"<fdw_probe>", op)})
        if callers != ["am_fdw_watch_main"]:
            R["C9"].append("fdw_probe is called from %s (want am_fdw_watch_main only)" % callers)
    return R, chain


TITLES = {
    "C1": "core 3's chain is closed (am_fdw_core3, am_fdw_watch_main, fdw_* only)",
    "C2": "core 3's stores: on sp, and one 32-bit store to the PL011's data register in fdw_putc",
    "C3": "no msr/wfe/wfi/sev/cache/TLB/exception/indirect/exclusive/atomic instruction on core 3",
    "C4": "core 3 addresses no data symbol (adrp only to .text.boot's page, its strings)",
    "C5": "one way in: a b.eq in smp_idle after cmp x21, #0x3",
    "C6": "core 3's stack is the area's page 1 (sp = 0x1000000 + 0x2000)",
    "C7": "core 0's recorder writes the area and its own saves only; the 14 entries mov x16, #n; b",
    "C8": "D10: the pc recorder writes its saves only and joins am_fdw_crumb; every call of it is a bl (the sites listed)",
    "C9": "D10: core 3's one peripheral read is fdw_probe's 32-bit ldr, after a dsb sy, called from am_fdw_watch_main only",
}


def report(R, chain, quiet=False):
    ok = True
    sites = R.pop("_sites", None)
    for k in sorted(R):
        if R[k]:
            ok = False
        if not quiet:
            print("  [%s] %s %s%s" % ("FAIL" if R[k] else "PASS", k, TITLES[k], (": " + "; ".join(R[k][:3])) if R[k] else ""))
    if not quiet:
        print("  [INFO] core 3's chain: %s" % ", ".join(chain))
        if sites is not None:
            print("  [INFO] the pc crumbs' call sites: %d in %d functions" % (sum(len(v) for v in sites.values()), len(sites)))
            for f in sorted(sites):
                for a, e in sites[f]:
                    print("  [SITE] %x %s %s (return address %x)" % (a, e, f, a + 4))
    return ok


def selftest(dis, nm, d10=False):
    def ins_after(label, new):
        i = dis.index("<%s>:\n" % label) + len("<%s>:\n" % label)
        j = dis.index("\n", i) + 1
        return dis[:j] + new + dis[j:]
    M = [
        ("a call to uart0_putc on core 3", "C1", ins_after("fdw_dec", "  ffff0000:\tbl\t85000 <uart0_putc>\n")),
        ("a store not on sp in fdw_dec", "C2", ins_after("fdw_dec", "  ffff0000:\tstr\tx0, [x1]\n")),
        ("a wfe on core 3", "C3", ins_after("fdw_sleep", "  ffff0000:\twfe\n")),
        ("an adrp of .bss", "C4", ins_after("fdw_tag", "  ffff0000:\tadrp\tx0, 164000 <g_uart0_tx_head>\n")),
        ("a second branch to am_fdw_core3", "C5", ins_after("smp_halt", "  ffff0000:\tb\t801b4 <am_fdw_core3>\n")),
        ("core 3's stack not set", "C6", dis[:dis.index("<am_fdw_core3>:\n")] + dis[dis.index("<am_fdw_core3>:\n"):].replace("\tmov\tsp, x0\n", "\tnop\n", 1)),
        ("a recorder store elsewhere", "C7", ins_after("am_fdw_crumb", "  ffff0000:\tstr\tx0, [x0]\n")),
    ]
    if d10:
        M += [
            ("a pc-recorder store elsewhere", "C8", ins_after("am_fdw_pcv", "  ffff0000:\tstr\tx0, [x0]\n")),
            ("a branch (not bl) to the pc recorder", "C8", ins_after("kbd_input_poll", "  ffff0000:\tb\t801b4 <am_fdw_pc>\n")),
            ("a second peripheral read in fdw_probe", "C9", ins_after("fdw_probe", "  ffff0000:\tldr\tw1, [x2]\n")),
            ("the probe's dsb removed", "C9", dis[:dis.index("<fdw_probe>:\n")] + dis[dis.index("<fdw_probe>:\n"):].replace("\tdsb\tsy\n", "\tnop\n", 1)),
        ]
    ok = True
    R, chain = scan(dis, nm, d10)
    if not report(R, chain, quiet=True):
        print("  [FAIL] selftest: the identity case fails"); ok = False
    else:
        print("  [PASS] selftest: the identity case passes every rule")
    for title, rule, d2 in M:
        R, _ = scan(d2, nm, d10)
        R.pop("_sites", None)
        failed = sorted(k for k in R if R[k])
        good = failed == [rule]
        ok = ok and good
        print("  [%s] selftest: mutant '%s' fails %s" % ("PASS" if good else "FAIL", title, ",".join(failed) if failed else "nothing"))
    return ok


def main(argv):
    a = argv[1:]
    st = "--selftest" in a
    d10 = "--d10" in a
    a = [x for x in a if x not in ("--selftest", "--d10")]
    if len(a) != 2:
        print(__doc__.split("\n\n")[-1]); return 2
    dis = open(a[0], encoding="utf-8", errors="replace").read()
    nm = open(a[1], encoding="utf-8", errors="replace").read()
    if st:
        return 0 if selftest(dis, nm, d10) else 1
    R, chain = scan(dis, nm, d10)
    return 0 if report(R, chain) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
