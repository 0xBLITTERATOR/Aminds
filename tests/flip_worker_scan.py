#!/usr/bin/env python3
# flip_worker_scan.py - R0546 (ADR-0084 D2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
# specs/flip_core.md 8) - THE F1-F10 SCAN OF THE FLIP WORKER, ON THE LINKED ELF. The scanner of tests/check_flip_worker.sh (run with python3 -I -B;
# not meant to be run alone). It imports the loaders of tests/den_worker_scan.py BY PATH, without editing it (load_dis, base, Elf, TGT, EXCL, LSE,
# WIN_LO/WIN_HI, stack_chain, strip_c, definitions, FORBID3), and is the Gate 1 prototype's scanner (docs/prototype/flip_worker_scan.py) with F9,
# the stack bound and the image census added.
#
# The range is the code reachable from smp_flip_worker_main over direct branches (clone suffixes resolved), plus the worker's assembly
# (smp_flip_worker, fw_paint, fw_ctx, fw_wait, fw_run, fw_idle). One fixed list, one line per rule:
#   F1  every mrs in the range reads cntpct_el0 or cntfrq_el0; no msr at all
#   F2  no svc hvc smc sev sevl wfi wfe in the range or in the assembly
#   F3  no br, no blr in the range (the reachable set is closed)
#   F4  every branch target that leaves its function is in {smp_flip_worker_main, fw_mbox_call} (so no memset/memcpy)
#   F5  the peripheral window 0xFE000000-0xFFFFFFFF holds, in the range, only the mailbox's registers (0xFE00B880, 0xFE00B898, 0xFE00B8A0) or their
#       adrp page (0xFE00B000), and only inside fw_mbox_call
#   F6  cache maintenance in the range is dc civac only, only in fw_mbox_call; no ic, tlbi, at, no other dc
#   F7  no exclusive-pair and no LSE instruction in the range or the assembly; and THE WHOLE-IMAGE CENSUS BY IMAGE KIND: a cores image holds
#       exactly ADR-0081 D4 rule 7's list (the pairs of am_lock_take/am_lock_try, the one ldaxr of dw_loop), the calibration image holds none
#   F8  the assembly's form: exactly one bl, to smp_flip_worker_main; no wfe; fw_wait is ldr; cbz; add; ldar; cbnz; yield; b (the descriptor
#       reloaded and tested on every pass)
#   F9  the sources: smp_flip_worker_main.c includes only <stdint.h>, <stddef.h>, <stdatomic.h> and "smp_flip_cells.h", the header only the three
#       standard ones; neither names uart0_, am_fb_, am_audio_, am_storage_, am_sd_, mmu_, am_pmu_, am_machine, aminds/, memset or memcpy; mrs text
#       reads the two counters only and there is no msr text; every function of the unit other than smp_flip_worker_main and fw_mbox_call is
#       static inline __attribute__((always_inline)), and fw_mbox_call is noinline
#   F10 every address the range forms with adrp (plus add, or as the base of a load or store) lies inside {fw_mbox, fw_hist} (one past the end
#       allowed); fw_mbox starts on a 64-byte line and is a whole number of lines long (nm -S)
#   stack: the static stack chain from smp_flip_worker_main (den_worker_scan.stack_chain) is at most 2,048 bytes (ADR-0084 D1.4: a margin, not a
#       derivation; information beside it: the deepest path)
#
# R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md revision 3 CC-10, CC-16 B1-B8):
# AMENDED BY NAME - THE CLEAN MOVES TO CORE 2, in ONE noinline leaf of the unit, fw_clean (dsb sy; dc cvac per line; dsb sy; ret):
#   F4  the set is {smp_flip_worker_main, fw_mbox_call, fw_clean}
#   F6  dc cvac only in fw_clean; dc civac only in fw_mbox_call; no dc ivac, no other dc, no ic, tlbi, at
#   F9  fw_clean is noinline too (beside fw_mbox_call), and the unit defines it
#   F11 (new) the barrier: in fw_clean's listing a dsb sy precedes the first dc cvac and a dsb sy follows the last dc cvac before the function's one ret;
#       fw_clean holds no memory access other than dc cvac, no br/blr, no branch leaving it except ret; and, BEST EFFORT (a listing shows linear
#       order, not dominance: CC-10 [r2, N-4]), every bl to fw_clean in the range follows an ldar in the same caller in listing order
#   F10 unchanged (fw_clean forms no adrp address: its operands are registers from ctl)
#   --selftest: ADR-0084 D2's "its named rule AND NO OTHER" is amended by A-4 (row 17): a mutant whose planting necessarily trips a second rule names
#       the SET it must fail, and no rule outside that set: B1 {F11}, B2 {F11}, B3 {F11}, B4 {F6}, B5 {F6}, B6 {F6}, B7 {F6, F9, F11}, B8a {F11},
#       B8b {F4, F11}; every R0546 mutant keeps its one-rule set.
# usage: flip_worker_scan.py <den_worker_scan.py> <dis> <nm -S> <elf> <src-root> <kind cores|cal> [--selftest]
import os, re, sys, importlib.util, collections

spec = importlib.util.spec_from_file_location("dws", sys.argv[1]); dws = importlib.util.module_from_spec(spec); spec.loader.exec_module(dws)
dis_p, nm_p, elf_p, src_root, KIND = sys.argv[2:7]
SELFTEST = "--selftest" in sys.argv
if KIND not in ("cores", "cal"):
    print("usage: the kind is cores or cal"); sys.exit(2)
SYMS = []
for l in open(nm_p):
    p = l.split()
    if len(p) == 4:
        try: SYMS.append((int(p[0], 16), int(p[1], 16), p[3]))
        except ValueError: pass
ALLOW = {"smp_flip_worker_main", "fw_mbox_call", "fw_clean"}   # R0582 (A-4, CC-10 F4): fw_clean added
DATA_ALLOW = {"fw_mbox", "fw_hist"}
ADD = re.compile(r"^(x\d+),\s*(x\d+),\s*#(0x[0-9a-f]+|\d+)$")
MEM = re.compile(r"^[xw]\d+(?:,\s*[xw]\d+)?,\s*\[(x\d+)(?:,\s*#(-?0x[0-9a-f]+|-?\d+))?\]")
MBOX = {0xFE00B880, 0xFE00B898, 0xFE00B8A0}
FORBID2 = {"svc", "hvc", "smc", "sev", "sevl", "wfi", "wfe"}
ASM = ("smp_flip_worker", "fw_paint", "fw_ctx", "fw_wait", "fw_run", "fw_idle")
UNIT, HDR = "smp_flip_worker_main.c", "smp_flip_cells.h"
STACK_BOUND = 2048
RULES = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11"]   # R0582: F11 added (A-4, CC-10)
TITLE = {"1": "system registers: cntpct_el0, cntfrq_el0 reads only; no msr", "2": "no svc hvc smc sev sevl wfi wfe (range and assembly)",
         "3": "no br, no blr", "4": "branch targets in {smp_flip_worker_main, fw_mbox_call, fw_clean}",
         "5": "peripheral window: only the three mailbox addresses, only in fw_mbox_call", "6": "cache maintenance: dc cvac only in fw_clean, dc civac only in fw_mbox_call; nothing else",
         "7": "no exclusive pair, no LSE (range, assembly); the image census by kind", "8": "the assembly's form: one bl, no wfe, the descriptor reloaded and tested",
         "9": "the sources: include set, names, mrs/msr text, always_inline helpers, fw_mbox_call and fw_clean noinline",
         "10": "data addresses: only fw_mbox, fw_hist; fw_mbox in whole 64-byte lines",
         "11": "fw_clean: dsb sy before the first and after the last dc cvac, one ret, no other access, no branch out; its calls after an ldar"}


def data_ok(a, syms):
    return any(lo <= a <= lo + sz and n in DATA_ALLOW for lo, sz, n in syms)      # one past the end is a valid pointer (a loop bound)


def source_texts():
    d = os.path.join(src_root, "src/hal/rpi4")
    out = {}
    for f in (UNIT, HDR):
        p = os.path.join(d, f)
        out[f] = open(p, encoding="utf-8", errors="replace").read() if os.path.exists(p) else None
    return out


def f9(texts):
    bad = []
    for f, raw in texts.items():
        if raw is None:
            bad.append("%s does not exist" % f); continue
        code = dws.strip_c(raw)
        allowed = {"<stdint.h>", "<stddef.h>", "<stdatomic.h>"} | ({'"smp_flip_cells.h"'} if f == UNIT else set())
        for inc in re.findall(r'^\s*#\s*include\s*([<"][^>"]+[>"])', code, flags=re.M):
            if inc not in allowed:
                bad.append("%s includes %s (D1.3's set: <stdint.h>, <stddef.h>, <stdatomic.h>%s)" % (f, inc, " and its own header" if f == UNIT else ""))
        noquote = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', code)
        nb = re.findall(r"\b(uart0_\w+|am_fb_\w+|am_audio_\w+|am_storage_\w+|am_sd_\w+|mmu_\w+|MMU_\w+|am_pmu_\w+|am_machine\w*|memset|memcpy)\b", noquote)
        nb += re.findall(r"aminds/", code)
        if nb:
            bad.append("%s names %s" % (f, sorted(set(nb))))
        n_any = len(re.findall(r"\b(?:mrs|msr)\b", code))
        mrs = re.findall(r"\bmrs\s+%?\w+\s*,\s*(\w+)", code)
        msr = re.findall(r"\bmsr\s+(\w+)", code)
        if msr or n_any != len(mrs) + len(msr) or any(r not in ("cntpct_el0", "cntfrq_el0") for r in mrs):
            bad.append("%s holds mrs/msr text other than reads of cntpct_el0 and cntfrq_el0 (%s)" % (f, mrs + msr))
        if f == UNIT:
            found = set()
            for sig in dws.definitions(noquote):
                m = re.search(r"\b([A-Za-z_]\w*)\s*\([^()]*\)\s*$", sig)
                fn = m.group(1) if m else "?"
                pre = sig[:m.start()] if m else sig
                found.add(fn)
                if fn == "smp_flip_worker_main":
                    continue
                if fn in ("fw_mbox_call", "fw_clean"):                    # R0582 (A-4, CC-10 F9): fw_clean is noinline too
                    if not re.search(r"__attribute__\s*\(\(\s*noinline\s*\)\)", pre):
                        bad.append("%s defines %s without __attribute__((noinline))" % (f, fn))
                    continue
                if not (re.search(r"\bstatic\b", pre) and re.search(r"\binline\b", pre) and re.search(r"__attribute__\s*\(\(\s*always_inline\s*\)\)", pre)):
                    bad.append("%s defines %s without static inline __attribute__((always_inline))" % (f, fn))
            for need in ("smp_flip_worker_main", "fw_mbox_call", "fw_clean"):
                if need not in found:
                    bad.append("%s does not define %s" % (f, need))
    return bad


MEMOP = re.compile(r"^(ld|st|prfm|cas|swp)")


def f11(funcs, seen):
    """R0582 (A-4, CC-10 F11): fw_clean's barrier and shape, on the listing; the call sites, best effort"""
    bad = []
    fc = [f for f in funcs if dws.base(f) == "fw_clean"]
    if len(fc) != 1:
        return ["fw_clean has %d listing(s) in the image (want exactly 1: a noinline leaf)" % len(fc)]
    ins = funcs[fc[0]]
    ops = [(op, args) for _a, op, args, _w in ins]
    cv = [i for i, (op, a) in enumerate(ops) if op == "dc" and a.startswith("cvac")]
    rets = [i for i, (op, a) in enumerate(ops) if op == "ret"]
    if not cv:
        bad.append("fw_clean holds no dc cvac")
    if len(rets) != 1:
        bad.append("fw_clean holds %d ret (want 1)" % len(rets))
    if cv:
        pre = [i for i, (op, a) in enumerate(ops) if op == "dsb" and a.strip() == "sy" and i < cv[0]]
        post = [i for i, (op, a) in enumerate(ops) if op == "dsb" and a.strip() == "sy" and cv[-1] < i and (not rets or i < rets[0])]
        if not pre:
            bad.append("no dsb sy precedes fw_clean's first dc cvac")
        if not post:
            bad.append("no dsb sy follows fw_clean's last dc cvac before its ret")
    for op, a in ops:
        if MEMOP.match(op):
            bad.append("fw_clean holds a memory access: %s %s" % (op, a))
        if op in ("br", "blr", "bl", "blraa", "braa"):
            bad.append("fw_clean holds %s %s" % (op, a))
        if op == "b" or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
            m = dws.TGT.search(a)
            if m and dws.base(m.group(2)) != "fw_clean":
                bad.append("fw_clean branches out: %s %s" % (op, a))
    for f in seen:
        lst = funcs.get(f, [])
        for k, (_a, op, args, _w) in enumerate(lst):
            if op == "bl" and re.search(r"<fw_clean(\.[a-z_]+\.\d+)?>", args):
                if not any(o == "ldar" for _x, o, _y, _z in lst[:k]):
                    bad.append("%s calls fw_clean with no ldar before it in its listing" % f)
    return bad


def scan(dis_text, elf, syms, texts):
    funcs, order = dws.load_dis(dis_text)
    v = collections.defaultdict(list)
    for lo, sz, n in syms:
        if n == "fw_mbox" and (lo % 64 or sz % 64 or sz == 0):
            v["10"].append("fw_mbox is at 0x%x, %d bytes: not whole 64-byte lines" % (lo, sz))
    if not any(n == "fw_mbox" for lo, sz, n in syms):
        v["10"].append("fw_mbox is not in the symbol list")
    root = "smp_flip_worker_main"
    seen, todo, ninsn = set(), [root], 0
    if root not in funcs:
        v["4"].append("the entry smp_flip_worker_main is not in the image")
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs:
            continue
        seen.add(f); bf = dws.base(f); regs = {}; pg = {}
        for addr, op, args, word in funcs[f]:
            ninsn += 1
            if op in ("mrs", "msr"):
                reg = (args.split(",")[1] if op == "mrs" else args.split(",")[0]).strip().lower()
                if not (op == "mrs" and reg in ("cntpct_el0", "cntfrq_el0")):
                    v["1"].append("%s: %s %s" % (f, op, args))
            if op in FORBID2:
                v["2"].append("%s: %s" % (f, op))
            if op in dws.FORBID3:
                v["3"].append("%s: %s" % (f, op))
            if dws.EXCL.match(op) or dws.LSE.match(op):
                v["7"].append("%s: %s" % (f, op))
            if op == "dc" and not ((args.startswith("civac") and bf == "fw_mbox_call") or (args.startswith("cvac") and bf == "fw_clean")):   # R0582 (A-4, CC-10 F6)
                v["6"].append("%s: dc %s" % (f, args))
            if op in ("ic", "tlbi", "at"):
                v["6"].append("%s: %s" % (f, op))
            # F10: the adrp pages carried through add and into the base of a load or store
            if op == "adrp":
                m = dws.TGT.search(args)
                if m:
                    pg[args.split(",")[0].strip()] = int(m.group(1), 16)
            elif op == "add":
                m = ADD.match(args)
                if m and m.group(2) in pg:
                    ea = pg[m.group(2)] + int(m.group(3), 0)
                    if not data_ok(ea, syms) and not (dws.WIN_LO <= ea <= dws.WIN_HI):
                        v["10"].append("%s: forms 0x%x outside the allow-listed data" % (f, ea))
                    pg[m.group(1)] = ea
            elif op in ("ldr", "str", "ldp", "stp", "ldrb", "strb", "ldrh", "strh", "ldrsw", "ldar", "stlr"):
                m = MEM.match(args)
                if m and m.group(1) in pg:
                    ea = pg[m.group(1)] + (int(m.group(2), 0) if m.group(2) else 0)
                    if not data_ok(ea, syms) and not (dws.WIN_LO <= ea <= dws.WIN_HI):
                        v["10"].append("%s: %s at 0x%x outside the allow-listed data" % (f, op, ea))
            if op not in ("adrp", "str", "stp", "strb", "strh", "stlr", "cmp", "cmn", "tst", "b", "bl", "cbz", "cbnz", "tbz", "tbnz", "dc", "ic",
                          "msr", "isb", "dsb", "dmb", "yield", "ret", "nop"):
                rd0 = args.split(",")[0].strip() if args else ""
                if re.match(r"^x\d+$", rd0) and not (op == "add" and rd0 in pg and ADD.match(args) and ADD.match(args).group(2) in pg):
                    pg.pop(rd0, None)
            # F5: movz/movk sequences decoded from the word, literal-pool words, adrp pages
            top = (word >> 23) & 0xFF
            if top in (0xA5, 0xE5):
                rn, sf, hw, imm = word & 31, word >> 31, (word >> 21) & 3, (word >> 5) & 0xFFFF
                key = ("x" if sf else "w") + str(rn)
                if top == 0xA5:
                    regs[key] = imm << (16 * hw)
                elif key in regs:
                    regs[key] = (regs[key] & ~(0xFFFF << (16 * hw))) | (imm << (16 * hw))
                if key in regs and dws.WIN_LO <= regs[key] <= dws.WIN_HI:
                    if (regs[key] & 0xFFFF) or sf == 0 or hw == 0:          # a partial build (movz alone) is judged when the final value is reached
                        if not (regs[key] in MBOX and bf == "fw_mbox_call"):
                            v["5"].append("%s: builds 0x%x" % (f, regs[key]))
            else:
                if op == "adrp":
                    m = dws.TGT.search(args)
                    if m and dws.WIN_LO <= int(m.group(1), 16) <= dws.WIN_HI and not (int(m.group(1), 16) == 0xFE00B000 and bf == "fw_mbox_call"):
                        v["5"].append("%s: adrp 0x%s" % (f, m.group(1)))
                elif op in ("ldr", "ldrsw") and re.match(r"^[xw]\d+,\s*[0-9a-f]+ <", args):
                    m = dws.TGT.search(args)
                    w = elf.word(int(m.group(1), 16), 8 if args.startswith("x") else 4) if m else None
                    if w is not None and dws.WIN_LO <= w <= dws.WIN_HI and not (w in MBOX and bf == "fw_mbox_call"):
                        v["5"].append("%s: literal 0x%x" % (f, w))
                rd = args.split(",")[0].strip() if args else ""
                if re.match(r"^[xw]\d+$", rd):
                    regs.pop("x" + rd[1:], None); regs.pop("w" + rd[1:], None)
            # F4
            if op in ("bl", "b") or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
                m = dws.TGT.search(args)
                if m:
                    t, off = m.group(2), m.group(3)
                    if t == f:
                        continue
                    if dws.base(t) in ALLOW and not off:
                        todo.append(t)
                    else:
                        v["4"].append("%s: %s to %s%s outside the allow-list" % (f, op, t, off or ""))
    asm = [f for f in ASM if f in funcs]
    for f in asm:
        for a, op, args, w in funcs[f]:
            if op in FORBID2:
                v["2"].append("%s (assembly): %s" % (f, op))
            if dws.EXCL.match(op) or dws.LSE.match(op):
                v["7"].append("%s (assembly): %s" % (f, op))
    bls = [(f, a) for f in asm for _, op, a, _w in funcs[f] if op == "bl"]
    if len(bls) != 1 or "<smp_flip_worker_main>" not in bls[0][1]:
        v["8"].append("the assembly holds %d bl: %s" % (len(bls), bls))
    if "fw_wait" in funcs:
        ops = [op for _, op, _a, _w in funcs["fw_wait"]]
        if ops != ["ldr", "cbz", "add", "ldar", "cbnz", "yield", "b"]:
            v["8"].append("fw_wait is not ldr; cbz; add; ldar; cbnz; yield; b: %s" % ops)
    else:
        v["8"].append("fw_wait is not in the image")
    if len(asm) != len(ASM):
        v["8"].append("the assembly's labels %s are not all in the image" % [f for f in ASM if f not in funcs])
    # F7, the whole image, by kind
    where = collections.Counter()
    for f, ins in funcs.items():
        for addr, op, args, _w in ins:
            if dws.EXCL.match(op) or dws.LSE.match(op):
                where[(dws.base(f), op)] += 1
    if KIND == "cal":
        for (bf, op), n in sorted(where.items()):
            v["7"].append("the calibration image holds %d %s in %s (its census must be empty)" % (n, op, bf))
    else:
        for (bf, op), n in sorted(where.items()):
            if bf in ("am_lock_take", "am_lock_try"):
                continue
            if bf == "dw_loop" and op == "ldaxr" and n == 1:
                continue
            v["7"].append("the image holds %d %s in %s (ADR-0081 D4 rule 7's list: am_lock_take/am_lock_try and dw_loop's one ldaxr)" % (n, op, bf))
        if where.get(("dw_loop", "ldaxr"), 0) != 1:
            v["7"].append("dw_loop holds %d ldaxr (want exactly 1 in a cores image)" % where.get(("dw_loop", "ldaxr"), 0))
    v["9"].extend(f9(texts))
    v["11"].extend(f11(funcs, seen))
    st = dws.stack_chain(funcs, seen, root)
    return v, {"reachable": sorted(seen), "insns": ninsn, "census": dict(where), "stack": st}


def report(v, info, tag=""):
    bad = 0
    print("== flip worker%s: %d functions reachable from smp_flip_worker_main (%d instructions): %s" % (tag, len(info["reachable"]), info["insns"], ", ".join(info["reachable"])))
    for r in RULES:
        print("  [%s] F%s %s%s" % ("FAIL" if v.get(r) else "PASS", r, TITLE[r], (": " + "; ".join(v[r][:4])) if v.get(r) else ""))
        bad += bool(v.get(r))
    sb, path = info["stack"]
    ok = 0 < sb <= STACK_BOUND
    print("  [%s] stack: the static chain from smp_flip_worker_main is %d bytes (bound %d, ADR-0084 D1.4); deepest path %s" % ("PASS" if ok else "FAIL", sb, STACK_BOUND, " -> ".join(path)))
    bad += not ok
    cen = ", ".join("%s %s x%d" % (bf, op, n) for (bf, op), n in sorted(info["census"].items())) or "empty"
    print("  [INFO] the whole-image exclusive/LSE census (image kind %s): %s" % (KIND, cen))
    return bad


dis = open(dis_p).read(); elf = dws.Elf(elf_p); texts = source_texts()
v, info = scan(dis, elf, SYMS, texts)
bad = report(v, info)

if SELFTEST:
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
    GM = next((a for a, sz, n in SYMS if n.startswith("g_machine")), None) or next(a for a, sz, n in SYMS if n == "g_smp_stack")
    GD = next((a for a, sz, n in SYMS if n == "g_den_ctx"), None) or next(a for a, sz, n in SYMS if n == "g_flip_ctx")
    OTHER = "kernel_main"
    def dropcbz(d):
        out, inside = [], False
        for l in d.split("\n"):
            m = dws.SYM.match(l.rstrip())
            if m: inside = m.group(2) == "fw_wait"
            if inside and dws.INS.match(l) and dws.INS.match(l).group(3) == "cbz": continue
            out.append(l)
        return "\n".join(out)
    def srcmut(f, old, new):
        def g(t):
            t = dict(t)
            assert t[f] is not None and old in t[f], (f, old)
            t[f] = t[f].replace(old, new, 1)
            return t
        return g
    M = [("a PMU mrs in the worker", "1", lambda d: inject(d, "smp_flip_worker_main", ["mrs\tx0, pmccntr_el0"])),
         ("an msr in the worker", "1", lambda d: inject(d, "smp_flip_worker_main", ["msr\tdaifclr, #2"])),
         ("a wfe in the worker", "2", lambda d: inject(d, "smp_flip_worker_main", ["wfe"])),
         ("a wfe in the assembly's idle tail", "2", lambda d: inject(d, "fw_idle", ["wfe"])),
         ("a blr", "3", lambda d: inject(d, "smp_flip_worker_main", ["blr\tx3"])),
         ("a call to uart0_puts", "4", lambda d: inject(d, "smp_flip_worker_main", ["bl\t80000 <uart0_puts>"])),
         ("a movz/movk of 0xFE201000 (the PL011) in the worker", "5", lambda d: inject(d, "smp_flip_worker_main", ["mov\tx5, #0x1000", "movk\tx5, #0xfe20, lsl #16"], words=[0xD2820005, 0xF2BFC405])),
         ("the mailbox write address built outside fw_mbox_call", "5", lambda d: inject(d, "smp_flip_worker_main", ["mov\tx5, #0xb8a0", "movk\tx5, #0xfe00, lsl #16"], words=[0xD2971405, 0xF2BFC005])),
         ("a dc zva in the worker", "6", lambda d: inject(d, "smp_flip_worker_main", ["dc\tzva, x0"])),
         ("a tlbi", "6", lambda d: inject(d, "smp_flip_worker_main", ["tlbi\tvmalle1"])),
         ("a ldaxr in the worker", "7", lambda d: inject(d, "smp_flip_worker_main", ["ldaxr\tx1, [x0]"])),
         ("a ldaxr elsewhere in the image (the census)", "7", lambda d: inject(d, OTHER, ["ldaxr\tx1, [x0]"])),
         ("a second bl in the assembly", "8", lambda d: inject(d, "fw_run", ["bl\t80000 <smp_flip_worker_main>"])),
         ("the descriptor is loaded once, before the wait", "8", dropcbz),
         ("an extern read of data outside the allow-list (adrp + ldr; g_machine, or g_smp_stack in an image without a machine)", "10", lambda d: inject(d, "smp_flip_worker_main", ["adrp\tx5, %x <g_machine>" % (GM & ~0xfff), "ldr\tx6, [x5, #8]"])),
         ("an extern store to data outside the allow-list (adrp + add + str; g_den_ctx, or g_flip_ctx in an image without a Denise worker)", "10", lambda d: inject(d, "smp_flip_worker_main", ["adrp\tx5, %x <g_den_ctx>" % (GD & ~0xfff), "add\tx5, x5, #0x%x" % (GD & 0xfff), "str\tx6, [x5]"]))]
    MS = [("fw_mbox 144 bytes, not whole 64-byte lines", "10", [(lo, 0x90 if n == "fw_mbox" else sz, n) for lo, sz, n in SYMS]),
          ("fw_mbox starting 16 bytes into a line", "10", [(lo + 16 if n == "fw_mbox" else lo, sz, n) for lo, sz, n in SYMS])]
    MT = [("#include \"uart0.h\" in the unit", "9", srcmut(UNIT, '#include "smp_flip_cells.h"', '#include "smp_flip_cells.h"\n#include "uart0.h"')),
          ("#include \"aminds/am_machine.h\" in the unit", "9", srcmut(UNIT, '#include "smp_flip_cells.h"', '#include "smp_flip_cells.h"\n#include "aminds/am_machine.h"')),
          ("a helper without always_inline", "9", srcmut(UNIT, "static inline __attribute__((always_inline)) uint64_t fw_freq(void)", "static inline uint64_t fw_freq(void)")),
          ("fw_mbox_call without noinline", "9", srcmut(UNIT, "__attribute__((noinline)) static int fw_mbox_call(void)", "static int fw_mbox_call(void)")),
          ("msr text in the unit", "9", srcmut(UNIT, '__asm__ volatile("mrs %0, cntfrq_el0" : "=r"(t));', '__asm__ volatile("mrs %0, cntfrq_el0" : "=r"(t)); __asm__ volatile("msr daifclr, #2");')),
          ("a call of memset in the unit", "9", srcmut(UNIT, "    fw_win_reset(&w);\n", "    fw_win_reset(&w); memset(r, 0, sizeof r);\n")),
          ("an include of uart0.h in the header", "9", srcmut(HDR, "#include <stdatomic.h>", "#include <stdatomic.h>\n#include \"uart0.h\""))]
    def judge(name, rule, vv):
        # R0582 (A-4 row 17, CC-10): the rule may be a SET - a mutant whose planting necessarily trips a second rule fails exactly that set
        global bad
        want = sorted(rule, key=int) if isinstance(rule, (set, frozenset)) else [rule]
        failed = sorted((r for r in RULES if vv.get(r)), key=int); ok = failed == want
        print("  [%s] selftest: mutant '%s' fails %s%s%s" % ("PASS" if ok else "FAIL", name, "{" + ", ".join("F" + r for r in want) + "}" if len(want) > 1 else "F" + want[0],
              " alone" if len(want) == 1 else " and no other", "" if ok else " (got %s)" % failed)); bad += not ok
    for name, rule, mut in M:
        try: vv, _ = scan(mut(dis), elf, SYMS, texts)
        except AssertionError as e: print("  [FAIL] selftest cannot plant:", name, e); bad += 1; continue
        judge(name, rule, vv)
    for name, rule, sy in MS:
        vv, _ = scan(dis, elf, sy, texts); judge(name, rule, vv)
    for name, rule, g in MT:
        try: vv, _ = scan(dis, elf, SYMS, g(texts))
        except AssertionError as e: print("  [FAIL] selftest cannot plant:", name, e); bad += 1; continue
        judge(name, rule, vv)
    # R0582 (A-4, CC-10, CC-16 B1-B8): the clean's mutants, on the listing (L), the sources (S) or both (LS)
    def fclean_edit(d, fn):
        out, inside = [], False
        lines = d.split("\n"); idx = []
        for i, l in enumerate(lines):
            m = dws.SYM.match(l.rstrip())
            if m: inside = dws.base(m.group(2)) == "fw_clean"
            elif inside and dws.INS.match(l): idx.append(i)
        assert idx, "fw_clean"
        return "\n".join(fn(lines, idx))
    def drop_dsb(which):
        def g(d):
            def fn(lines, idx):
                ds = [i for i in idx if dws.INS.match(lines[i]).group(3) == "dsb"]
                assert ds, "dsb"
                k = ds[0] if which == "first" else ds[-1]
                return [l for i, l in enumerate(lines) if i != k]
            return fclean_edit(d, fn)
        return g
    def dsb_to(new):
        def g(d):
            def fn(lines, idx):
                ds = [i for i in idx if dws.INS.match(lines[i]).group(3) == "dsb"]
                assert ds, "dsb"
                lines = list(lines); m = dws.INS.match(lines[ds[0]])
                lines[ds[0]] = "  %s:\t%s \t%s" % (m.group(1), m.group(2), new)
                return lines
            return fclean_edit(d, fn)
        return g
    def inline_fw_clean(d):
        # B7's listing: fw_clean's body inlined into smp_flip_worker_main (its dsb/dc/dsb in the worker, its own listing gone, the bl gone)
        out, inside, body = [], False, []
        for l in d.split("\n"):
            m = dws.SYM.match(l.rstrip())
            if m: inside = dws.base(m.group(2)) == "fw_clean"
            if inside:
                mi = dws.INS.match(l)
                if mi and mi.group(3) != "ret" and not (mi.group(3) in ("b", "cbz", "cbnz", "tbz", "tbnz") or mi.group(3).startswith("b.")):
                    body.append(mi.group(3) + "\t" + mi.group(4))    # the loop's own branches become the worker's local ones: not planted
                continue
            mi = dws.INS.match(l)
            if mi and mi.group(3) == "bl" and "<fw_clean" in mi.group(4): continue
            out.append(l)
        assert body, "fw_clean"
        return inject("\n".join(out), "smp_flip_worker_main", body)
    B = [("B1: the leading dsb sy removed from fw_clean", {"11"}, drop_dsb("first"), None),
         ("B2: the trailing dsb sy removed from fw_clean", {"11"}, drop_dsb("last"), None),
         ("B3: the leading dsb sy replaced by dmb sy", {"11"}, dsb_to("dmb\tsy"), None),
         ("B3: the leading dsb sy replaced by dmb ish", {"11"}, dsb_to("dmb\tish"), None),
         ("B4: a dc ivac in fw_clean", {"6"}, lambda d: inject(d, "fw_clean", ["dc\tivac, x0"]), None),
         ("B5: a dc civac in fw_clean", {"6"}, lambda d: inject(d, "fw_clean", ["dc\tcivac, x0"]), None),
         ("B6: an inline-asm dc cvac planted in smp_flip_worker_main's loop", {"6"}, lambda d: inject(d, "smp_flip_worker_main", ["dc\tcvac, x0"]),
          srcmut(UNIT, "        nfields++;\n", "        __asm__ volatile(\"dc cvac, %0\" :: \"r\"(next) : \"memory\");\n        nfields++;\n")),
         ("B7: fw_clean not noinline (the attribute removed; inlined)", {"6", "9", "11"}, inline_fw_clean,
          srcmut(UNIT, "__attribute__((noinline)) static void fw_clean(", "static void fw_clean(")),
         ("B8a: a second memory access in fw_clean", {"11"}, lambda d: inject(d, "fw_clean", ["ldr\tx3, [x0]"]), None),
         ("B8b: a branch out of fw_clean other than ret", {"4", "11"}, lambda d: inject(d, "fw_clean", ["b\t80000 <kernel_main>"]), None)]
    for name, rule, lm, sm in B:
        try: vv, _ = scan(lm(dis) if lm else dis, elf, SYMS, sm(texts) if sm else texts)
        except AssertionError as e: print("  [FAIL] selftest cannot plant:", name, e); bad += 1; continue
        judge(name, rule, vv)
    vv, _ = scan(dis, elf, SYMS, texts)
    ok = not any(vv.get(r) for r in RULES)
    print("  [%s] selftest: the identity case passes every rule" % ("PASS" if ok else "FAIL")); bad += not ok
sys.exit(1 if bad else 0)
