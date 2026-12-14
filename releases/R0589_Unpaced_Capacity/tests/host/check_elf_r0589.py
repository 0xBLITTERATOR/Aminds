#!/usr/bin/env python3
"""R0589 Gate 3 - AT-2 (the ELF half) and AT-2b (ADR-0095 D3; specs/unpaced_capacity.md revision 2, AU-3, F3, F20). Model in force: Opus 5.5.

AT-2  In the ON ELF (AMINDS_UNPACED=ON) the governor's wait has no deadline compare feeding its exit, while the OFF ELF (the same recipe without the option) keeps it.
      The loop is located by a property that SURVIVES LTO inlining (gov_field_at is inlined into ks_field; F20), not by its symbol:
        the functions that CALL am_audio_rpi4_drain* (the wait's body) are the candidates;
        a COMPARE WINDOW is `mrs Xa, cntpct_el0`, then within the next three instructions `cmp Xa, Xb` (or `cmp Xb, Xa`) immediately followed by a conditional branch `b.<cond>`:
        a fresh counter value compared and branched on - the exit test `(int64_t)(now - deadline) >= 0`.
      OFF: at least one compare window in the candidates, all of them in ONE function (on main 2c89f06c's F recipe: ks_field.lto_priv.0, two windows - the loop compiled
           with two exits); ON: ZERO compare windows in the candidates, and that same function still calls am_audio_rpi4_drain* and still reads cntpct_el0 (the body runs
           once and the read is kept, AU-3). A mutant that keeps the compare (check_r0589_structure.py's mutant, built) reads as a window and FAILS.
AT-2b The ON and OFF ELFs disassembled, each function's body normalised (addresses, branch and adrp targets, `<sym+0x..>` offsets and hex immediates replaced), the functions
      whose bodies differ LISTED (expected: only the one holding the wait); any other function that differs is REPORTED, not failed, and stated in the reading (F3).

  python3 -I -B check_elf_r0589.py --on ON.elf --off OFF.elf [--objdump PATH]     exit 0 iff AT-2 holds (AT-2b's list is printed)
  python3 -I -B check_elf_r0589.py --selftest                                       text fixtures: the locator, the windows, the normaliser, and two mutants of the rule
"""
import os, re, subprocess, sys

OBJDUMP = os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-objdump")
DRAIN = re.compile(r"\bbl\s+[0-9a-f]+ <am_audio_rpi4_drain[^>]*>")
CNT = re.compile(r"^mrs\s+(x\d+), cntpct_el0$")


def parse(text):
    """objdump -d text -> {function: [instruction text without address]}"""
    funcs, fn = {}, None
    for l in text.split("\n"):
        m = re.match(r"^[0-9a-f]+ <(.+)>:$", l)
        if m:
            fn = m.group(1)
            funcs[fn] = []
            continue
        m = re.match(r"^\s+[0-9a-f]+:\s+(.*?)\s*$", l)
        if m and fn is not None:
            funcs[fn].append(m.group(1))
    return funcs


def windows(ins):
    n = 0
    for k, i in enumerate(ins):
        m = CNT.match(i)
        if not m:
            continue
        r = m.group(1)
        for j in range(k + 1, min(k + 4, len(ins))):
            if re.match(r"^cmp\s+(%s, x\d+|x\d+, %s)$" % (r, r), ins[j]):
                if j + 1 < len(ins) and re.match(r"^b\.\w+\s", ins[j + 1]):
                    n += 1
                break
    return n


def candidates(funcs):
    return {f: ins for f, ins in funcs.items() if any(DRAIN.search(i) for i in ins)}


def at2(on, off, out=print):
    c_off, c_on = candidates(off), candidates(on)
    w_off = {f: windows(i) for f, i in c_off.items() if windows(i)}
    w_on = {f: windows(i) for f, i in c_on.items() if windows(i)}
    out("AT-2: drain-calling functions OFF %s; compare windows OFF %s, ON %s" % (sorted(c_off), w_off or "none", w_on or "none"))
    ok = True
    if not w_off:
        out("  [FAIL] the OFF ELF has no compare window in a drain-calling function: the locator finds no wait (re-aim it, do not pass)")
        return False
    if len(w_off) != 1:
        out("  [FAIL] the OFF ELF's compare windows are in %d functions (want one: the function holding the wait)" % len(w_off))
        ok = False
    holder = sorted(w_off)[0]
    out("  [%s] OFF: %d compare window(s), all in %s" % ("PASS" if len(w_off) == 1 else "FAIL", sum(w_off.values()), holder))
    if w_on:
        out("  [FAIL] ON: compare window(s) %s: a deadline compare still feeds the wait's exit" % w_on)
        ok = False
    else:
        out("  [PASS] ON: no compare window in any drain-calling function")
    h_on = on.get(holder)
    if h_on is None or not any(DRAIN.search(i) for i in h_on) or not any(CNT.match(i) for i in h_on):
        out("  [FAIL] ON: %s is absent, or no longer calls am_audio_rpi4_drain* or reads cntpct_el0 (the body must run once, the read kept: AU-3)" % holder)
        ok = False
    else:
        out("  [PASS] ON: %s still calls am_audio_rpi4_drain* and reads cntpct_el0 (%d read(s))" % (holder, sum(1 for i in h_on if CNT.match(i))))
    return ok


def norm(ins):
    o = []
    for i in ins:
        i = re.sub(r"<([^>+]+)\+0x[0-9a-f]+>", r"<\1>", i)
        i = re.sub(r"\b[0-9a-f]{4,}\b(?= <)", "A", i)
        i = re.sub(r"(adrp\s+x\d+, )[0-9a-f]+", r"\1A", i)
        i = re.sub(r"#0x[0-9a-f]+|#-?\d+", "#I", i)
        i = re.sub(r"//.*$", "", i).rstrip()
        o.append(i)
    return o


def at2b(on, off, out=print):
    names = sorted(set(on) | set(off))
    diff = [f for f in names if f in on and f in off and norm(on[f]) != norm(off[f])]
    only_on = [f for f in names if f in on and f not in off]
    only_off = [f for f in names if f in off and f not in on]
    out("AT-2b: %d functions compared (normalised); differing: %s; only in ON: %s; only in OFF: %s" % (len(names), diff or "none", only_on or "none", only_off or "none"))
    return diff, only_on, only_off


def dis(path, objdump):
    r = subprocess.run([objdump, "-d", "--no-show-raw-insn", path], capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("objdump failed on %s: %s" % (path, r.stderr[:300]))
    return parse(r.stdout)


FIX_OFF = """
0000000000001000 <ks_field.lto_priv.0>:
    1000:	mrs	x0, cntpct_el0
    1004:	b	1018 <ks_field.lto_priv.0+0x18>
    1008:	bl	9000 <am_audio_rpi4_drain.part.0>
    100c:	mrs	x0, cntpct_el0
    1010:	cmp	x0, x23
    1014:	b.pl	1020 <ks_field.lto_priv.0+0x20>  // b.nfrst
    1018:	ldr	w1, [x19, #28]
    101c:	cbz	w1, 100c <ks_field.lto_priv.0+0xc>
    1020:	bl	5000 <kbd_input_poll>
    1024:	adrp	x20, 1d5000 <g_port.lto_priv.0+0xba00>
    1028:	ret

0000000000002000 <hal_wait_cb.lto_priv.0>:
    2000:	bl	9000 <am_audio_rpi4_drain.part.0>
    2004:	mrs	x1, cntpct_el0
    2008:	ret

0000000000003000 <uart_wait>:
    3000:	mrs	x2, cntpct_el0
    3004:	cmp	x2, x3
    3008:	b.lt	3000 <uart_wait>
    300c:	ret
"""


def selftest():
    global windows
    res = []
    chk = lambda name, got, want: res.append((name, got == want, got, want))
    off = parse(FIX_OFF)
    on_txt = FIX_OFF.replace("    100c:\tmrs\tx0, cntpct_el0\n    1010:\tcmp\tx0, x23\n    1014:\tb.pl\t1020 <ks_field.lto_priv.0+0x20>  // b.nfrst\n",
                             "    100c:\tmrs\tx0, cntpct_el0\n    1010:\tb\t1020 <ks_field.lto_priv.0+0x20>\n")
    assert on_txt != FIX_OFF
    on = parse(on_txt)
    q = lambda *a: None
    chk("the fixture's functions", sorted(off), ["hal_wait_cb.lto_priv.0", "ks_field.lto_priv.0", "uart_wait"])
    chk("drain callers (uart_wait's own cntpct compare is not a candidate)", sorted(candidates(off)), ["hal_wait_cb.lto_priv.0", "ks_field.lto_priv.0"])
    chk("OFF: one window in ks_field", windows(off["ks_field.lto_priv.0"]), 1)
    chk("ON (the compare removed): AT-2 holds", at2(on, off, out=q), True)
    chk("the mutant keeping the compare (ON = OFF): AT-2 fails", at2(off, off, out=q), False)
    no_read = parse(on_txt.replace("    100c:\tmrs\tx0, cntpct_el0\n", "    100c:\tnop\n").replace("    1000:\tmrs\tx0, cntpct_el0\n", "    1000:\tnop\n"))
    chk("ON without the cntpct read (AU-3 keeps it): AT-2 fails", at2(no_read, off, out=q), False)
    chk("an OFF with no window (the locator lost): AT-2 fails, never passes vacuously", at2(on, on, out=q), False)
    ren = parse(FIX_OFF.replace("ks_field.lto_priv.0", "guest_run_kickstart.constprop.0"))
    ren_on = parse(on_txt.replace("ks_field.lto_priv.0", "guest_run_kickstart.constprop.0"))
    chk("the wait inlined into another function (LTO): located by the drain call, AT-2 holds", at2(ren_on, ren, out=q), True)
    shift = parse(re.sub(r"^(\s+)([0-9a-f]+):", lambda m: "%s%x:" % (m.group(1), int(m.group(2), 16) + 0x40), FIX_OFF.replace("1d5000 <g_port.lto_priv.0+0xba00>", "1d6000 <g_port.lto_priv.0+0xca00>"), flags=re.M))
    chk("AT-2b: addresses and adrp pages moved only -> no function listed", at2b(shift, off, out=q), ([], [], []))
    chk("AT-2b: the wait removed -> ks_field listed", at2b(on, off, out=q)[0], ["ks_field.lto_priv.0"])
    # mutants of the RULE (the windows' definition): each must make a fixture read wrong
    w0 = windows
    try:
        windows = lambda ins: sum(1 for i in ins if CNT.match(i))     # M1: count every cntpct read, compare or not
        m1 = at2(on, off, out=q)
        windows = lambda ins: 0                                       # M2: never find a window
        m2 = at2(on, off, out=q)
    finally:
        windows = w0
    chk("rule mutant M1 (every cntpct read a window) is killed: AT-2 no longer holds on the good pair", m1, False)
    chk("rule mutant M2 (no window ever) is killed: the OFF locator fails", m2, False)
    bad = [r for r in res if not r[1]]
    for name, g, got, want in res:
        print("  [%s] %s%s" % ("PASS" if g else "FAIL", name, "" if g else ": got %r want %r" % (got, want)))
    print("check_elf_r0589 selftest: %s (%d checks)" % ("PASS" if not bad else "FAIL", len(res)))
    return 0 if not bad else 1


def main(a):
    if "--selftest" in a:
        return selftest()
    try:
        on_p, off_p = a[a.index("--on") + 1], a[a.index("--off") + 1]
    except (ValueError, IndexError):
        print(__doc__)
        return 4
    od = a[a.index("--objdump") + 1] if "--objdump" in a else OBJDUMP
    on, off = dis(on_p, od), dis(off_p, od)
    print("=== R0589 check_elf_r0589: ON %s against OFF %s ===" % (on_p, off_p))
    ok = at2(on, off)
    at2b(on, off)
    print("check_elf_r0589 AT-2: %s" % ("HOLDS" if ok else "FAILS"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
