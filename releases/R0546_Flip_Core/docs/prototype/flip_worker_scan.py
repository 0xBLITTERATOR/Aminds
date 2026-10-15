#!/usr/bin/env python3
# R0546 Gate 1 revision 4 PROTOTYPE P3 (non-normative; Gate 3 writes tests/check_flip_worker.sh + tests/flip_worker_scan.py). The F1-F8 and F10 scan of the flip worker on the
# LINKED ELF, reusing the loaders of tests/den_worker_scan.py (imported by path). Rules (ADR-0084 D4):
#  F1 every mrs in the range is cntpct_el0 or cntfrq_el0; no msr
#  F2 no svc hvc smc sev sevl wfi wfe in the range or in the worker's assembly
#  F3 no br, no blr in the range
#  F4 every branch target that leaves its function is in the allow-list {smp_flip_worker_main, fw_mbox_call}
#  F5 the peripheral window: the only literals in 0xFE000000..0xFFFFFFFF are the three mailbox addresses (0xFE00B880, 0xFE00B898, 0xFE00B8A0) or their page
#     (adrp 0xFE00B000), only in fw_mbox_call (the compiler builds ONE of them and derives the others by offset: the linked code builds 0xFE00B898 twice)
#  F6 cache maintenance: `dc civac` only, only in fw_mbox_call; no ic, tlbi, at, no other dc
#  F7 no exclusive-pair and no LSE instruction in the range or in the worker's assembly
#  F8 the assembly's form: one bl, to smp_flip_worker_main; no wfe; the wait loop RELOADS the descriptor word and tests it for zero before using it (Gate 2 C2):
#     ldr x19,[x9]; cbz x19,pause; add; ldar; cbnz run; yield; b fw_wait
#  F10 (Gate 2 N4) data addresses: every address the range forms with adrp (+ add, or as the base of a load or store) lies inside an allow-listed data symbol
#     {fw_mbox, fw_hist}; the shared block is reached only through the argument pointer, never through a literal address.  Revision 4 (Gate 2 attempt 3, N1): fw_mbox is also required to start on a
#     64-byte line and to be a whole number of lines long (dc civac covers whole lines that other cores may write), read from `nm -S`
import sys, re, importlib.util, collections
spec = importlib.util.spec_from_file_location("dws", sys.argv[1]); dws = importlib.util.module_from_spec(spec); spec.loader.exec_module(dws)
dis_p, nm_p, elf_p = sys.argv[2:5]
SYMS = []
for l in open(nm_p):
    p = l.split()
    if len(p) == 4:
        try: SYMS.append((int(p[0], 16), int(p[1], 16), p[3]))
        except ValueError: pass
def data_ok(a, syms=None):
    return any(lo <= a <= lo + sz and n in DATA_ALLOW for lo, sz, n in (SYMS if syms is None else syms))      # one past the end is a valid pointer (a loop bound)
selftest = "--selftest" in sys.argv
ALLOW = {"smp_flip_worker_main", "fw_mbox_call"}
DATA_ALLOW = {"fw_mbox", "fw_hist"}
ADD = re.compile(r"^(x\d+),\s*(x\d+),\s*#(0x[0-9a-f]+|\d+)$")
MEM = re.compile(r"^[xw]\d+(?:,\s*[xw]\d+)?,\s*\[(x\d+)(?:,\s*#(-?0x[0-9a-f]+|-?\d+))?\]")
MBOX = {0xFE00B880, 0xFE00B898, 0xFE00B8A0}
FORBID2 = {"svc", "hvc", "smc", "sev", "sevl", "wfi", "wfe"}
def scan(dis_text, elf, syms=None):
    funcs, order = dws.load_dis(dis_text)
    v = collections.defaultdict(list)
    for lo, sz, n in (SYMS if syms is None else syms):
        if n == "fw_mbox" and (lo % 64 or sz % 64): v["10"].append("fw_mbox is at 0x%x, %d bytes: not whole 64-byte lines" % (lo, sz))
    root = "smp_flip_worker_main"
    seen, todo = set(), [root]
    if root not in funcs: v["4"].append("the entry is not in the image")
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs: continue
        seen.add(f); bf = dws.base(f); regs = {}; pg = {}
        for addr, op, args, word in funcs[f]:
            if op in ("mrs", "msr"):
                reg = (args.split(",")[1] if op == "mrs" else args.split(",")[0]).strip().lower()
                if not (op == "mrs" and reg in ("cntpct_el0", "cntfrq_el0")): v["1"].append("%s: %s %s" % (f, op, args))
            if op in FORBID2: v["2"].append("%s: %s" % (f, op))
            if op in dws.FORBID3: v["3"].append("%s: %s" % (f, op))
            if dws.EXCL.match(op) or dws.LSE.match(op): v["7"].append("%s: %s" % (f, op))
            if op == "dc" and not (args.startswith("civac") and bf == "fw_mbox_call"): v["6"].append("%s: dc %s" % (f, args))
            if op in ("ic", "tlbi", "at"): v["6"].append("%s: %s" % (f, op))
            if op == "adrp":
                m = dws.TGT.search(args)
                if m: pg[args.split(",")[0].strip()] = int(m.group(1), 16)
            elif op == "add":
                m = ADD.match(args)
                if m and m.group(2) in pg:
                    ea = pg[m.group(2)] + int(m.group(3), 0)
                    if not data_ok(ea, syms): v["10"].append("%s: forms 0x%x outside the allow-listed data" % (f, ea))
                    pg[m.group(1)] = ea
            elif op in ("ldr", "str", "ldp", "stp", "ldrb", "strb", "ldrh", "strh", "ldrsw", "ldar", "stlr"):
                m = MEM.match(args)
                if m and m.group(1) in pg:
                    ea = pg[m.group(1)] + (int(m.group(2), 0) if m.group(2) else 0)
                    if not data_ok(ea, syms) and not (dws.WIN_LO <= ea <= dws.WIN_HI): v["10"].append("%s: %s at 0x%x outside the allow-listed data" % (f, op, ea))
            if op not in ("adrp", "str", "stp", "strb", "strh", "stlr", "cmp", "cmn", "tst", "b", "bl", "cbz", "cbnz", "tbz", "tbnz", "dc", "ic", "msr", "isb", "dsb", "dmb", "yield", "ret", "nop"):
                rd0 = args.split(",")[0].strip() if args else ""
                if re.match(r"^x\d+$", rd0) and not (op == "add" and rd0 in pg and ADD.match(args) and ADD.match(args).group(2) in pg): pg.pop(rd0, None)
            top = (word >> 23) & 0xFF
            if top in (0xA5, 0xE5):
                rn, sf, hw, imm = word & 31, word >> 31, (word >> 21) & 3, (word >> 5) & 0xFFFF
                key = ("x" if sf else "w") + str(rn)
                if top == 0xA5: regs[key] = imm << (16 * hw)
                elif key in regs: regs[key] = (regs[key] & ~(0xFFFF << (16 * hw))) | (imm << (16 * hw))
                if key in regs and dws.WIN_LO <= regs[key] <= dws.WIN_HI:
                    if not (regs[key] in MBOX and bf == "fw_mbox_call") and regs[key] != (regs[key] & 0xFFFF0000):
                        pass
                    # a partial build (movz alone) is judged when the final value is reached; a complete value outside MBOX/fw_mbox_call fails
                    if (regs[key] & 0xFFFF) or sf == 0 or hw == 0:
                        if not (regs[key] in MBOX and bf == "fw_mbox_call"): v["5"].append("%s: builds 0x%x" % (f, regs[key]))
            else:
                if op == "adrp":
                    m = dws.TGT.search(args)
                    if m and dws.WIN_LO <= int(m.group(1), 16) <= dws.WIN_HI and not (int(m.group(1), 16) == 0xFE00B000 and bf == "fw_mbox_call"):
                        v["5"].append("%s: adrp 0x%s" % (f, m.group(1)))
                elif op in ("ldr", "ldrsw") and re.match(r"^[xw]\d+,\s*[0-9a-f]+ <", args):
                    m = dws.TGT.search(args)
                    w = elf.word(int(m.group(1), 16), 8 if args.startswith("x") else 4) if m else None
                    if w is not None and dws.WIN_LO <= w <= dws.WIN_HI and not (w in MBOX and bf == "fw_mbox_call"): v["5"].append("%s: literal 0x%x" % (f, w))
                rd = args.split(",")[0].strip() if args else ""
                if re.match(r"^[xw]\d+$", rd): regs.pop("x" + rd[1:], None); regs.pop("w" + rd[1:], None)
            if op in ("bl", "b") or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
                m = dws.TGT.search(args)
                if m:
                    t, off = m.group(2), m.group(3)
                    if t == f: continue
                    if dws.base(t) in ALLOW and not off: todo.append(t)
                    else: v["4"].append("%s: %s to %s%s outside the allow-list" % (f, op, t, off or ""))
    asm = [f for f in ("smp_flip_worker", "fw_paint", "fw_ctx", "fw_wait", "fw_run", "fw_idle") if f in funcs]
    for f in asm:
        for a, op, args, w in funcs[f]:
            if op in FORBID2: v["2"].append("%s (assembly): %s" % (f, op))
            if dws.EXCL.match(op) or dws.LSE.match(op): v["7"].append("%s (assembly): %s" % (f, op))
    bls = [(f, a) for f in asm for _, op, a, _w in funcs[f] if op == "bl"]
    if len(bls) != 1 or "<smp_flip_worker_main>" not in bls[0][1]: v["8"].append("the assembly holds %d bl: %s" % (len(bls), bls))
    if "fw_wait" in funcs:
        ops = [op for _, op, _a, _w in funcs["fw_wait"]]
        if ops != ["ldr", "cbz", "add", "ldar", "cbnz", "yield", "b"]: v["8"].append("fw_wait is not ldr; cbz; add; ldar; cbnz; yield; b: %s" % ops)
    else: v["8"].append("fw_wait is not in the image")
    return v, seen
TITLE = {"1": "system registers: cntpct_el0, cntfrq_el0 reads only", "2": "no svc hvc smc sev sevl wfi wfe", "3": "no br, no blr", "4": "branch targets in {smp_flip_worker_main, fw_mbox_call}",
         "5": "peripheral window: only the three mailbox addresses, only in fw_mbox_call", "6": "cache maintenance: dc civac only, only in fw_mbox_call", "7": "no exclusive pair, no LSE", "8": "the assembly's form: the descriptor is reloaded and tested before use", "10": "data addresses: only the allow-listed symbols (fw_mbox, fw_hist); fw_mbox in whole 64-byte lines"}
dis = open(dis_p).read(); elf = dws.Elf(elf_p)
v, seen = scan(dis, elf)
print("== flip worker: %d functions reachable from smp_flip_worker_main: %s" % (len(seen), ", ".join(sorted(seen))))
bad = 0
for r in ("1", "2", "3", "4", "5", "6", "7", "8", "10"):
    print("  [%s] F%s %s%s" % ("FAIL" if v.get(r) else "PASS", r, TITLE[r], (": " + "; ".join(v[r][:4])) if v.get(r) else "")); bad += bool(v.get(r))
if selftest:
    def inject(d, func, lines, words=None):
        out, inside, done = [], False, False
        for l in d.split("\n"):
            m = dws.SYM.match(l.rstrip())
            if m: inside = dws.base(m.group(2)) == func
            out.append(l)
            if inside and not done and dws.INS.match(l):
                out.extend("  ffffff%02x:\t%08x \t%s" % (i, (words[i] if words else 0xFFFFFFFF), x) for i, x in enumerate(lines)); done = True
        assert done, func
        return "\n".join(out)
    # the data symbols the F10 mutants read and write: the machine and the Denise descriptor where the image has them, otherwise (a calibration image has neither) two other symbols outside the allow-list
    GM = next((a for a, sz, n in SYMS if n.startswith("g_machine")), None) or next(a for a, sz, n in SYMS if n == "g_smp_stack")
    GD = next((a for a, sz, n in SYMS if n == "g_den_ctx"), None) or next(a for a, sz, n in SYMS if n == "g_flip_ctx")
    def dropcbz(d):
        out, inside = [], False
        for l in d.split("\n"):
            m = dws.SYM.match(l.rstrip())
            if m: inside = m.group(2) == "fw_wait"
            if inside and dws.INS.match(l) and dws.INS.match(l).group(3) == "cbz": continue
            out.append(l)
        return "\n".join(out)
    M = [("a PMU mrs in the worker", "1", lambda d: inject(d, "smp_flip_worker_main", ["mrs\tx0, pmccntr_el0"])),
         ("an msr in the worker", "1", lambda d: inject(d, "smp_flip_worker_main", ["msr\tdaifclr, #2"])),
         ("a wfe in the worker", "2", lambda d: inject(d, "smp_flip_worker_main", ["wfe"])),
         ("a blr", "3", lambda d: inject(d, "smp_flip_worker_main", ["blr\tx3"])),
         ("a call to uart0_puts", "4", lambda d: inject(d, "smp_flip_worker_main", ["bl\t80000 <uart0_puts>"])),
         ("a movz/movk of 0xFE201000 (the PL011) in the worker", "5", lambda d: inject(d, "smp_flip_worker_main", ["mov\tx5, #0x1000", "movk\tx5, #0xfe20, lsl #16"], words=[0xD2820005, 0xF2BFC405])),
         ("the mailbox write address built outside fw_mbox_call", "5", lambda d: inject(d, "smp_flip_worker_main", ["mov\tx5, #0xb8a0", "movk\tx5, #0xfe00, lsl #16"], words=[0xD2971405, 0xF2BFC005])),
         ("a dc zva in the worker", "6", lambda d: inject(d, "smp_flip_worker_main", ["dc\tzva, x0"])),
         ("a tlbi", "6", lambda d: inject(d, "smp_flip_worker_main", ["tlbi\tvmalle1"])),
         ("a ldaxr in the worker", "7", lambda d: inject(d, "smp_flip_worker_main", ["ldaxr\tx1, [x0]"])),
         ("a second bl in the assembly", "8", lambda d: inject(d, "fw_run", ["bl\t80000 <smp_flip_worker_main>"])),
         ("a wfe in the assembly's idle tail", "2", lambda d: inject(d, "fw_idle", ["wfe"])),
         ("the descriptor is loaded once, before the wait", "8", dropcbz),
         ("an extern read of data outside the allow-list (adrp + ldr; g_machine, or g_smp_stack in an image without a machine)", "10", lambda d: inject(d, "smp_flip_worker_main", ["adrp\tx5, %x <g_machine>" % (GM & ~0xfff), "ldr\tx6, [x5, #8]"])),
         ("an extern store to data outside the allow-list (adrp + add + str; g_den_ctx, or g_flip_ctx in an image without a Denise worker)", "10", lambda d: inject(d, "smp_flip_worker_main", ["adrp\tx5, %x <g_den_ctx>" % (GD & ~0xfff), "add\tx5, x5, #0x%x" % (GD & 0xfff), "str\tx6, [x5]"]))]
    SYMS16 = [(lo, 0x90 if n == "fw_mbox" else sz, n) for lo, sz, n in SYMS]                      # the old 144-byte, 16-byte-aligned message buffer
    SYMSOFF = [(lo + 16 if n == "fw_mbox" else lo, sz, n) for lo, sz, n in SYMS]                    # a buffer that starts 16 bytes into a line
    M2 = [("fw_mbox 144 bytes, not whole 64-byte lines", "10", SYMS16), ("fw_mbox starting 16 bytes into a line", "10", SYMSOFF)]
    for name, rule, sy in M2:
        vv, _ = scan(dis, elf, sy)
        failed = sorted(r for r in ("1", "2", "3", "4", "5", "6", "7", "8", "10") if vv.get(r)); ok = failed == [rule]
        print("  [%s] selftest: mutant '%s' fails F%s alone%s" % ("PASS" if ok else "FAIL", name, rule, "" if ok else " (got %s)" % failed)); bad += not ok
    for name, rule, mut in M:
        try: vv, _ = scan(mut(dis), elf)
        except AssertionError as e: print("  [FAIL] selftest cannot plant:", name, e); bad += 1; continue
        failed = sorted(r for r in ("1", "2", "3", "4", "5", "6", "7", "8", "10") if vv.get(r))
        ok = failed == [rule]
        print("  [%s] selftest: mutant '%s' fails F%s alone%s" % ("PASS" if ok else "FAIL", name, rule, "" if ok else " (got %s)" % failed)); bad += not ok
sys.exit(1 if bad else 0)
