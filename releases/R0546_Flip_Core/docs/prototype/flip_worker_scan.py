#!/usr/bin/env python3
# R0546 Gate 1 PROTOTYPE P3 (non-normative; Gate 3 writes tests/check_flip_worker.sh + tests/flip_worker_scan.py). The F1-F8 scan of the flip worker on the
# LINKED ELF, reusing the loaders of tests/den_worker_scan.py (imported by path). Rules (ADR-0084 D4):
#  F1 every mrs in the range is cntpct_el0 or cntfrq_el0; no msr
#  F2 no svc hvc smc sev sevl wfi wfe in the range or in the worker's assembly
#  F3 no br, no blr in the range
#  F4 every branch target that leaves its function is in the allow-list {smp_flip_worker_main, fw_mbox_call}
#  F5 the peripheral window: the only literals in 0xFE000000..0xFFFFFFFF are the three mailbox addresses (0xFE00B880, 0xFE00B898, 0xFE00B8A0) or their page
#     (adrp 0xFE00B000), only in fw_mbox_call (the compiler builds ONE of them and derives the others by offset: the linked code builds 0xFE00B898 twice)
#  F6 cache maintenance: `dc civac` only, only in fw_mbox_call; no ic, tlbi, at, no other dc
#  F7 no exclusive-pair and no LSE instruction in the range or in the worker's assembly
#  F8 the assembly's form: one bl, to smp_flip_worker_main; no wfe; the wait loop is ldar; cbnz; yield; b
import sys, re, importlib.util, collections
spec = importlib.util.spec_from_file_location("dws", sys.argv[1]); dws = importlib.util.module_from_spec(spec); spec.loader.exec_module(dws)
dis_p, nm_p, elf_p = sys.argv[2:5]
selftest = "--selftest" in sys.argv
ALLOW = {"smp_flip_worker_main", "fw_mbox_call"}
MBOX = {0xFE00B880, 0xFE00B898, 0xFE00B8A0}
FORBID2 = {"svc", "hvc", "smc", "sev", "sevl", "wfi", "wfe"}
def scan(dis_text, elf):
    funcs, order = dws.load_dis(dis_text)
    v = collections.defaultdict(list)
    root = "smp_flip_worker_main"
    seen, todo = set(), [root]
    if root not in funcs: v["4"].append("the entry is not in the image")
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs: continue
        seen.add(f); bf = dws.base(f); regs = {}
        for addr, op, args, word in funcs[f]:
            if op in ("mrs", "msr"):
                reg = (args.split(",")[1] if op == "mrs" else args.split(",")[0]).strip().lower()
                if not (op == "mrs" and reg in ("cntpct_el0", "cntfrq_el0")): v["1"].append("%s: %s %s" % (f, op, args))
            if op in FORBID2: v["2"].append("%s: %s" % (f, op))
            if op in dws.FORBID3: v["3"].append("%s: %s" % (f, op))
            if dws.EXCL.match(op) or dws.LSE.match(op): v["7"].append("%s: %s" % (f, op))
            if op == "dc" and not (args.startswith("civac") and bf == "fw_mbox_call"): v["6"].append("%s: dc %s" % (f, args))
            if op in ("ic", "tlbi", "at"): v["6"].append("%s: %s" % (f, op))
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
        if ops[:2] != ["add", "ldar"] or "cbnz" not in ops or "yield" not in ops: v["8"].append("fw_wait is not add; ldar; cbnz; yield; b: %s" % ops)
    else: v["8"].append("fw_wait is not in the image")
    return v, seen
TITLE = {"1": "system registers: cntpct_el0, cntfrq_el0 reads only", "2": "no svc hvc smc sev sevl wfi wfe", "3": "no br, no blr", "4": "branch targets in {smp_flip_worker_main, fw_mbox_call}",
         "5": "peripheral window: only the three mailbox addresses, only in fw_mbox_call", "6": "cache maintenance: dc civac only, only in fw_mbox_call", "7": "no exclusive pair, no LSE", "8": "the assembly's form"}
dis = open(dis_p).read(); elf = dws.Elf(elf_p)
v, seen = scan(dis, elf)
print("== flip worker: %d functions reachable from smp_flip_worker_main: %s" % (len(seen), ", ".join(sorted(seen))))
bad = 0
for r in "12345678":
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
         ("a wfe in the assembly's idle tail", "2", lambda d: inject(d, "fw_idle", ["wfe"]))]
    for name, rule, mut in M:
        try: vv, _ = scan(mut(dis), elf)
        except AssertionError as e: print("  [FAIL] selftest cannot plant:", name, e); bad += 1; continue
        failed = sorted(r for r in "12345678" if vv.get(r))
        ok = failed == [rule]
        print("  [%s] selftest: mutant '%s' fails F%s alone%s" % ("PASS" if ok else "FAIL", name, rule, "" if ok else " (got %s)" % failed)); bad += not ok
sys.exit(1 if bad else 0)
