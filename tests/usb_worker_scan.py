# usb_worker_scan.py - R0568 (ADR-0090 D4 U1-U12, RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec revision 5, 5.3) - THE
# RULE SET OF CORE 3's USB WORKER, read on the linked ELF's disassembly (aarch64-none-elf-objdump -d), its symbol table (nm -S), the four
# worker objects (nm, objdump -h) and the sources. The den and flip scans' form (tests/den_worker_scan.py, tests/flip_worker_scan.py).
#   the RANGE    every function reachable from usbh_worker_step by direct branches (b, bl, b.cond, cbz/cbnz, tbz/tbnz), clone suffixes
#                (.constprop.N, .isra.N, .part.N, .cold) kept as the symbols they are;
#   the ASSEMBLY the functions named smp_usb_worker and uw_* (smp_usb_worker.S's labels).
#   U1  smp_entry.S preprocessed with -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1: smp_idle's first six instructions are cmp x21, #1;
#       b.eq smp_den_worker; cmp x21, #2; b.eq smp_flip_worker; cmp x21, #3; b.eq smp_usb_worker, then the unchanged loop (wfe, ldr, add,
#       str, b smp_idle); without AM_CORES_USB the file equals its pre-R0568 text (the AM_CORES_USB block taken out, the base's text); in
#       the ELF smp_idle branches to smp_usb_worker exactly once.
#   U2  the assembly's control-flow skeleton (5.2): the paint loop, the descriptor wait, the start test, the loop, the idle, uw_go's block
#       not read (U5's); file-wide: exactly one bl, to usbh_worker_step, every branch target a label of the file.
#   U3  every branch target leaving its function, in the range, begins usbh_ and is defined in one of the four objects; no memset, memcpy,
#       __aarch64_* in the range.
#   U4  the four units' #include lines within D4 U4's set; no forbidden prefix; no const object of static storage, no string literal, no
#       automatic aggregate with a non-zero constant initialiser, no zero-initialised automatic aggregate above 16 bytes; every .rodata*
#       section of the four objects of size 0.
#   U5  in the range every mrs reads cntpct_el0 or cntfrq_el0, no msr; the assembly's block from uw_go's b.ne to uw_loop is exactly the
#       seven instructions of 5.2 (literals FIXED here, objdump's trailing comment stripped); no other system register in the assembly.
#   U6  no svc, hvc, smc, sev, sevl, wfi in the range or the assembly; no wfe in the range; wfe in the assembly only at uw_loop and
#       uw_idle; no br, blr in the range.
#   U7  every dc in the range is cvac or civac and lies in usbh_hw_clean or usbh_hw_civac; no ic, tlbi, at.
#   U8  no exclusive or LSE instruction (and their byte, half-word and pair forms) in the range or the assembly.
#   U9  no adrp page and no movz/movk-built literal in [0xFC000000, 0x100000000) in the range or the assembly.
#   U10 every adrp of the range (with its add or load/store offset) lies inside [sym, sym + size] of usbh_dma or usbh_state (nm -S); one in
#       U9's window is U9's; usbh_dma % 65536 == 0, usbh_state % 128 == 0.
#   U11 A SUMMARY RULE: no uart0_ symbol in the range; no msr daif*, no __bss_*, mmu_enable or build_tables reference in the range; the four
#       units name no uart0_.
#   U12 the largest sum of frames (sub sp, sp, #N; stp/str ..., [sp, #-N]!) along any path of the reachable call tree (a DAG: recursion
#       FAILS) <= 4,096.
# --selftest plants one mutant per rule (MU1-MU12, MU4b, MU4c, MU5a-MU5d, MU6a, MU6b, MU10b) in an in-memory copy of the inputs and requires
# its named rule AND NO OTHER to fail (MU11: exactly {U3, U11}); the unmodified input must pass.
# usage: usb_worker_scan.py <dis> <nm-S> <objs-dir> <src-root> <base-smp_entry.S> [--selftest]
#   <objs-dir> holds usb_worker.c.obj ... usb_hub.c.obj with "<name>.nm" (nm) and "<name>.h" (objdump -h) beside them, or the objects;
#   <base-smp_entry.S> the pre-R0568 text of smp_entry.S (git show <base>:src/hal/rpi4/smp_entry.S).
import os, re, subprocess, sys, collections, copy

UNITS = ["usb_worker.c", "usb_xhci.c", "usb_enum.c", "usb_hub.c"]
CLONE = re.compile(r"(\.(constprop|isra|part|cold|lto_priv)(\.[0-9]+)?)+$")
BRANCH = re.compile(r"^(b|bl|b\.[a-z]+|cbz|cbnz|tbz|tbnz)$")


def parse_dis(text):
    F, order, cur = collections.OrderedDict(), [], None
    for l in text.split("\n"):
        m = re.match(r"^([0-9a-f]+) <(.+)>:$", l.strip())
        if m:
            cur = m.group(2); F[cur] = {"addr": int(m.group(1), 16), "ins": []}; continue
        m = re.match(r"^\s*([0-9a-f]+):\s+(?:([0-9a-f]{8})\s+)?(\S+)\s*(.*)$", l)
        if m and cur:
            ops = re.sub(r"\s*//.*$", "", m.group(4)).strip()
            op = {"b.cs": "b.hs", "b.cc": "b.lo"}.get(m.group(3), m.group(3))   # objdump's aliases of the conditions 5.2 names
            F[cur]["ins"].append((int(m.group(1), 16), op, ops))
            if m.group(2): F[cur].setdefault("raw", {})[int(m.group(1), 16)] = int(m.group(2), 16)
    return F


def target(ops):
    m = re.search(r"([0-9a-f]+) <([^>+]+)(\+0x([0-9a-f]+))?>", ops)
    return (m.group(2), int(m.group(1), 16)) if m else (None, None)


def reach(F, root):
    seen, todo = set(), [root]
    while todo:
        f = todo.pop()
        if f in seen or f not in F: continue
        seen.add(f)
        for _, op, ops in F[f]["ins"]:
            if BRANCH.match(op):
                t, _ = target(ops)
                if t and t != f and t.startswith(("usbh_", "uw_", "smp_usb_worker")): todo.append(t)   # a branch out of the units is U3's (not followed)
    return seen


def strip_c(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    return re.sub(r"//[^\n]*", "", s)


def rules(I):
    F, nm, objs, src, base_entry = I["F"], I["nm"], I["objs"], I["src"], I["base_entry"]
    R = {k: [] for k in ["U%d" % i for i in range(1, 13)]}
    rng = reach(F, "usbh_worker_step") if "usbh_worker_step" in F else set()
    if not rng: R["U3"].append("usbh_worker_step is not in the listing")
    asm = [f for f in F if f == "smp_usb_worker" or f.startswith("uw_")]
    asm.sort(key=lambda f: F[f]["addr"])
    A = [(f, a, op, ops) for f in asm for a, op, ops in F[f]["ins"]]
    RI = [(f, a, op, ops) for f in sorted(rng) for a, op, ops in F[f]["ins"]]
    # U1
    pp = I["entry_pp"]
    k = pp.index("smp_idle:") if "smp_idle:" in pp else -1
    seq = [l.strip() for l in pp[k + 1:].split("\n") if l.strip() and not l.strip().endswith(":")][:11] if k >= 0 else []
    seq = [re.sub(r"\s+", " ", re.sub(r"\s*,\s*", ", ", x)) for x in seq]
    want = ["cmp x21, #1", "b.eq smp_den_worker", "cmp x21, #2", "b.eq smp_flip_worker", "cmp x21, #3", "b.eq smp_usb_worker"]
    if seq[:6] != want: R["U1"].append("smp_idle begins %s" % seq[:6])
    loop = seq[6:11]
    if len(loop) < 5 or loop[0] != "wfe" or not loop[1].startswith("ldr ") or not loop[2].startswith("add ") or not loop[3].startswith("str ") or loop[4] != "b smp_idle":
        R["U1"].append("the idle loop after the branches is %s" % loop)
    if I["entry_off"] != base_entry: R["U1"].append("smp_entry.S without its AM_CORES_USB block is not the pre-R0568 text")
    n = sum(1 for _, op, ops in F.get("smp_idle", {"ins": []})["ins"] if BRANCH.match(op) and target(ops)[0] == "smp_usb_worker")
    if n != 1: R["U1"].append("smp_idle branches to smp_usb_worker %d time(s) in the ELF" % n)
    # U2
    lab = set(asm)
    bls = [(f, ops) for f, _, op, ops in A if op == "bl"]
    if [target(o)[0] for _, o in bls] != ["usbh_worker_step"]: R["U2"].append("the assembly's bl's are %s" % [target(o)[0] for _, o in bls])
    for f, _, op, ops in A:
        if BRANCH.match(op) and op != "bl":
            t, _ = target(ops)
            if t not in lab: R["U2"].append("%s: %s %s leaves the file" % (f, op, ops)); break
    def norm(f, op, ops):
        t, _ = target(ops)
        return (f, op, t) if BRANCH.match(op) else (f, op)
    SK = []
    in_blk = False
    for f, _, op, ops in A:
        if f == "uw_loop": in_blk = False
        if in_blk: continue
        SK.append(norm(f, op, ops))
        if f == "uw_go" and op == "b.ne": in_blk = True
    want2 = [("uw_paint", "cmp"), ("uw_paint", "b.hs", "uw_ctx"), ("uw_paint", "str"), ("uw_paint", "b", "uw_paint"),
             ("uw_ctx", "adrp"), ("uw_ctx", "add"),
             ("uw_wait", "ldr"), ("uw_wait", "cbz", "uw_pause"), ("uw_wait", "ldar"), ("uw_wait", "cbnz", "uw_go"),
             ("uw_pause", "yield"), ("uw_pause", "b", "uw_wait"), ("uw_go", "cmp"), ("uw_go", "b.ne", "uw_idle"),
             ("uw_loop", "mov"), ("uw_loop", "bl", "usbh_worker_step"), ("uw_loop", "cbnz", "uw_idle"), ("uw_loop", "wfe"), ("uw_loop", "b", "uw_loop"),
             ("uw_idle", "wfe"), ("uw_idle", "b", "uw_idle")]
    head = [x for x in SK if x[0] == "smp_usb_worker"]
    rest = [x for x in SK if x[0] != "smp_usb_worker"]
    if [x[1] for x in head][:3] != ["adrp", "add", "add"] or len(head) < 6: R["U2"].append("the paint's set-up is %s" % [x[1] for x in head])
    if rest != want2:
        d = next((i for i, (x, y) in enumerate(zip(rest, want2)) if x != y), min(len(rest), len(want2)))
        R["U2"].append("the skeleton differs at %d: %s, want %s" % (d, rest[d] if d < len(rest) else None, want2[d] if d < len(want2) else None))
    # U3
    defined = set()
    for u in UNITS: defined |= objs[u]["def"]
    for f, _, op, ops in RI:
        if BRANCH.match(op):
            t, _ = target(ops)
            if t and t != f and (not t.startswith("usbh_") or t not in defined): R["U3"].append("%s branches to %s" % (f, t))
        if re.search(r"<(memset|memcpy|memmove|__aarch64_[a-z0-9_]*)>", ops): R["U3"].append("%s names %s" % (f, ops))
    # U4
    OK_INC = {"<stdint.h>", "<stddef.h>", "<stdbool.h>", "<stdatomic.h>", '"usb_host.h"', '"usb_host_hw.h"', '"usb_cells.h"'}
    FORBID = re.compile(r"\b(uart0_|am_fb_|am_audio_|am_storage_|am_sd_|mmu_|am_pmu_|am_machine|pcie_rpi4|usb0_|smp_rpi4|aminds/|mbox|g_mbox)")
    for u in UNITS:
        raw = src[u]; t = strip_c(raw)
        for m in re.finditer(r"^\s*#\s*include\s+(\S+)", t, re.M):
            if m.group(1) not in OK_INC: R["U4"].append("%s includes %s" % (u, m.group(1)))
        if FORBID.search(re.sub(r'"(\\.|[^"\\\n])*"', '""', re.sub(r"^\s*#\s*include[^\n]*", "", t, flags=re.M))): R["U4"].append("%s names %s" % (u, FORBID.search(t).group(1)))
        # a string literal outside _Static_assert's message and the seam's __asm__ templates (neither is an object: no .rodata)
        t_s = re.sub(r"_Static_assert\s*\((?:[^()]|\([^()]*\))*\)", "", re.sub(r"__asm__\s+volatile\s*\((?:[^()]|\([^()]*\))*\)", "", t))
        if re.search(r'"(\\.|[^"\\\n])*"', re.sub(r"^\s*#[^\n]*", "", t_s, flags=re.M)): R["U4"].append("%s holds a string literal" % u)
        if re.search(r"\bstatic\s+(volatile\s+)?const\b|\bconst\s+[A-Za-z_][\w\s\*]*\s+[A-Za-z_]\w*\s*(\[[^\]]*\])*\s*=[^=]", re.sub(r"\([^()]*\)", "()", t)) and \
           re.search(r"^(static\s+)?(volatile\s+)?const\b", t, re.M):
            R["U4"].append("%s defines a const object of static storage" % u)
        for m in re.finditer(r"\b(?:uint8_t|uint16_t|uint32_t|uint64_t|int|unsigned|struct\s+\w+|\w+_t)\s+\w+\s*\[([^\]]*)\]\s*=\s*\{([^}]*)\}", t):
            body = m.group(2).strip()
            if body and re.sub(r"[\s0u,]", "", body) != "": R["U4"].append("%s: an aggregate with a non-zero constant initialiser" % u)
        for m in re.finditer(r"\(\s*struct\s+\w+\s*\)\s*\{|=\s*\{\s*0?\s*\}", t):
            R["U4"].append("%s: a zero-initialised or compound-literal aggregate (%s)" % (u, m.group(0).strip()))
        for sec, size in objs[u]["sec"]:
            if sec.startswith(".rodata") and size != 0: R["U4"].append("%s.obj: %s of size 0x%x" % (u, sec, size))
    # U5
    for f, _, op, ops in RI:
        if op == "mrs" and not re.search(r",\s*(cntpct_el0|cntfrq_el0)$", ops): R["U5"].append("%s: mrs %s" % (f, ops))
        if op == "msr": R["U5"].append("%s: msr %s" % (f, ops))
    blk, on = [], False
    for f, _, op, ops in A:
        if f == "uw_loop": on = False
        if on: blk.append(re.sub(r"\s+", " ", "%s %s" % (op, ops)).strip())
        if f == "uw_go" and op == "b.ne": on = True
    W5 = [r"mrs (x\d+), cntkctl_el1", r"and (x\d+), \1, #0xffffffffffffff03", r"and (x\d+), \1, #0xfffffffffffdffff", r"mov (x\d+), #0xb4",
          r"orr (x\d+), \1, (x\d+)", r"msr cntkctl_el1, (x\d+)", r"isb"]
    ok5 = len(blk) == 7
    if ok5:
        r0 = re.match(W5[0], blk[0]); ok5 = bool(r0)
        if ok5:
            x = r0.group(1)
            m4 = re.match(r"mov (x\d+), #0xb4$", blk[3])
            exp = ["mrs %s, cntkctl_el1" % x, "and %s, %s, #0xffffffffffffff03" % (x, x), "and %s, %s, #0xfffffffffffdffff" % (x, x),
                   None, None, "msr cntkctl_el1, %s" % x, "isb"]
            ok5 = m4 is not None and all(e is None or e == b for e, b in zip(exp, blk)) and blk[4] == "orr %s, %s, %s" % (x, x, m4.group(1))
    if not ok5: R["U5"].append("uw_go's block is %s" % blk)
    for f, _, op, ops in A:
        if op in ("mrs", "msr") and "cntkctl_el1" not in ops: R["U5"].append("the assembly: %s %s" % (op, ops))
    if sum(1 for f, _, op, ops in A if op == "msr") != 1: R["U5"].append("the assembly holds %d msr" % sum(1 for f, _, op, ops in A if op == "msr"))
    # U6
    for f, _, op, ops in RI + A:
        if op in ("svc", "hvc", "smc", "sev", "sevl", "wfi"): R["U6"].append("%s: %s" % (f, op))
    for f, _, op, ops in RI:
        if op == "wfe": R["U6"].append("%s: wfe in the range" % f)
        if op in ("br", "blr"): R["U6"].append("%s: %s %s" % (f, op, ops))
    for f, _, op, ops in A:
        if op == "wfe" and f not in ("uw_loop", "uw_idle"): R["U6"].append("%s: wfe" % f)
    # U7
    for f, _, op, ops in RI:
        if op == "dc" and (not re.match(r"(cvac|civac),", ops) or CLONE.sub("", f) not in ("usbh_hw_clean", "usbh_hw_civac")): R["U7"].append("%s: dc %s" % (f, ops))
        if op in ("ic", "tlbi", "at"): R["U7"].append("%s: %s" % (f, op))
    # U8
    X8 = re.compile(r"^(ld[a]?xr[bh]?|st[l]?xr[bh]?|ld[a]?xp|st[l]?xp|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*)$")
    for f, _, op, ops in RI + A:
        if X8.match(op): R["U8"].append("%s: %s" % (f, op))
    # U9, U10
    sym = {n: (a, s) for n, a, s in nm}
    def inside(addr, name):
        if name not in sym: return False
        a, s = sym[name]; return a <= addr <= a + s
    WIN = (0xFC000000, 0x100000000)
    for f, _, op, ops in RI + A:
        if op == "adrp":
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if m and WIN[0] <= int(m.group(2), 16) < WIN[1]: R["U9"].append("%s: adrp of page 0x%s" % (f, m.group(2)))
    lits = {}
    def is_movz(f, a, op):   # "mov" is objdump's alias of movz, movn and orr: the encoding decides (sf|op=10|100101: 0x52800000)
        if op == "movz": return True
        raw = F.get(f, {}).get("raw", {}).get(a)
        return op == "mov" and raw is not None and (raw & 0x7F800000) == 0x52800000
    for f, a_, op, ops in RI + A:
        m = re.match(r"(x\d+|w\d+), #(0x[0-9a-f]+|\d+)(, lsl #(\d+))?$", ops)
        if is_movz(f, a_, op) and m:
            lits[(f, m.group(1)[1:])] = int(m.group(2), 0) << int(m.group(4) or 0)
        elif op == "movk" and m and (f, m.group(1)[1:]) in lits:
            lits[(f, m.group(1)[1:])] |= int(m.group(2), 0) << int(m.group(4) or 0)
        else: continue
        v = lits[(f, m.group(1)[1:])]
        if WIN[0] <= v < WIN[1]: R["U9"].append("%s: a literal 0x%x" % (f, v))
    for f in sorted(rng):
        ins = F[f]["ins"]
        for i, (_, op, ops) in enumerate(ins):
            if op != "adrp": continue
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if not m: continue
            reg, page = m.group(1), int(m.group(2), 16)
            if WIN[0] <= page < WIN[1]: continue
            lo = None
            for _, op2, ops2 in ins[i + 1:i + 8]:
                m2 = re.match(r"(x\d+), %s, #(0x[0-9a-f]+|\d+)" % reg, ops2)
                if op2 == "add" and m2: lo = int(m2.group(2), 0); break
                m3 = re.search(r"\[%s(, #(-?0x[0-9a-f]+|-?\d+))?\]" % reg, ops2)
                if m3: lo = int(m3.group(2), 0) if m3.group(2) else 0; break
            addr = page + (lo or 0)
            if not (inside(addr, "usbh_dma") or inside(addr, "usbh_state")):
                R["U10"].append("%s: adrp 0x%x (+0x%x) outside usbh_dma and usbh_state" % (f, page, lo or 0))
    if "usbh_dma" not in sym or sym["usbh_dma"][0] % 65536: R["U10"].append("usbh_dma is not 64 KiB-aligned (%s)" % (sym.get("usbh_dma"),))
    if "usbh_state" not in sym or sym["usbh_state"][0] % 128: R["U10"].append("usbh_state is not 128-aligned (%s)" % (sym.get("usbh_state"),))
    # U11
    for f, _, op, ops in RI:
        if re.search(r"<uart0_", ops) or f.startswith("uart0_"): R["U11"].append("%s names uart0_" % f)
        if op == "msr" and ops.startswith("daif"): R["U11"].append("%s writes daif" % f)
        if re.search(r"<(__bss_\w+|mmu_enable|build_tables)", ops): R["U11"].append("%s references %s" % (f, ops))
    for u in UNITS:
        if re.search(r"\buart0_", strip_c(src[u])): R["U11"].append("%s names uart0_" % u)
    # U12
    def frame(f):
        s = 0
        for _, op, ops in F[f]["ins"]:
            m = re.match(r"sp, sp, #(0x[0-9a-f]+|\d+)$", ops)
            if op == "sub" and m: s += int(m.group(1), 0)
            m = re.search(r"\[sp, #-(0x[0-9a-f]+|\d+)\]!$", ops)
            if op in ("stp", "str") and m: s += int(m.group(1), 0)
        return s
    memo, onstack = {}, set()
    def depth(f):
        if f in memo: return memo[f]
        if f in onstack: raise RecursionError(f)
        onstack.add(f)
        best = 0
        for _, op, ops in F[f]["ins"]:
            if op in ("bl", "b"):
                t, _ = target(ops)
                if t and t != f and t in F and t in rng: best = max(best, depth(t))
        onstack.discard(f)
        memo[f] = frame(f) + best
        return memo[f]
    try:
        d = depth("usbh_worker_step") if "usbh_worker_step" in F else 0
        if d > 4096: R["U12"].append("the deepest chain's frames sum to %d bytes" % d)
        I["u12"] = d
    except RecursionError as e:
        R["U12"].append("recursion through %s" % e)
    I["nrange"] = len(rng)
    return R


TITLE = {"U1": "smp_idle's core-3 branch after core 2's; the file without it is pre-R0568's; one branch to smp_usb_worker in the ELF",
         "U2": "the assembly's skeleton (5.2); one bl, to usbh_worker_step; every branch target a label of the file",
         "U3": "the range's call graph closed over usbh_ functions of the four objects; no memset, memcpy, __aarch64_*",
         "U4": "the four units' includes and names; no const table, string, initialised aggregate; .rodata* of size 0 in the four objects",
         "U5": "the range reads only cntpct_el0/cntfrq_el0, writes no system register; uw_go's block is the seven instructions of 5.2",
         "U6": "no svc/hvc/smc/sev/sevl/wfi; wfe only at uw_loop and uw_idle; no br/blr in the range",
         "U7": "dc only cvac/civac, only in usbh_hw_clean/usbh_hw_civac; no ic, tlbi, at",
         "U8": "no exclusive or LSE instruction in the range or the assembly",
         "U9": "no adrp page or movz/movk literal in [0xFC000000, 0x100000000)",
         "U10": "every adrp of the range inside usbh_dma or usbh_state; usbh_dma 64 KiB-, usbh_state 128-aligned",
         "U11": "never prints, never configures (summary: no uart0_, daif, __bss_*, mmu_enable, build_tables)",
         "U12": "the stack: the deepest chain of frames from usbh_worker_step <= 4,096 bytes, no recursion"}


def load(dis, nmS, objs_dir, src_root, base_entry_path):
    F = parse_dis(open(dis, errors="replace").read())
    nm = []
    for l in open(nmS, errors="replace"):
        p = l.split()
        if len(p) == 4: nm.append((p[3], int(p[0], 16), int(p[1], 16)))
    objs = {}
    for u in UNITS:
        base = os.path.join(objs_dir, u + ".obj")
        nmt = open(base + ".nm").read() if os.path.exists(base + ".nm") else subprocess.run([os.environ.get("NM", "nm"), base], capture_output=True, text=True).stdout
        sht = open(base + ".h").read() if os.path.exists(base + ".h") else subprocess.run([os.environ.get("OBJDUMP", "objdump"), "-h", base], capture_output=True, text=True).stdout
        d = set(m.group(1) for m in re.finditer(r"^[0-9a-f]+\s+[Tt]\s+(\S+)$", nmt, re.M))
        sec = [(m.group(1), int(m.group(2), 16)) for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s", sht, re.M)]
        objs[u] = {"def": d, "sec": sec}
    srcd = os.path.join(src_root, "src/hal/rpi4")
    src = {u: open(os.path.join(srcd, u), encoding="utf-8").read() for u in UNITS}
    entry = open(os.path.join(srcd, "smp_entry.S"), encoding="utf-8").read()
    pp = subprocess.run(["cc", "-E", "-P", "-x", "assembler-with-cpp", "-DAM_CORES=1", "-DAM_CORES_FLIP=1", "-DAM_CORES_USB=1", "-I", srcd, "-"],
                        input=entry, capture_output=True, text=True).stdout
    lines, out, skip = entry.split("\n"), [], 0
    for l in lines:
        if re.match(r"^\s*#\s*ifdef\s+AM_CORES_USB\b", l): skip = 1; continue
        if skip:
            if re.match(r"^\s*#\s*if", l): skip += 1
            elif re.match(r"^\s*#\s*endif", l): skip -= 1
            continue
        out.append(l)
    return {"F": F, "nm": nm, "objs": objs, "src": src, "entry_pp": pp, "entry_off": "\n".join(out),
            "base_entry": open(base_entry_path, encoding="utf-8").read()}


def show(R, I, quiet=False):
    bad = 0
    for k in ["U%d" % i for i in range(1, 13)]:
        extra = (" (%d functions in the range)" % I.get("nrange", 0)) if k == "U3" else ((" (the deepest chain: %d bytes)" % I.get("u12", 0)) if k == "U12" else "")
        if not quiet: print("  [%s] %s %s%s%s" % ("FAIL" if R[k] else "PASS", k, TITLE[k], extra, (": " + "; ".join(R[k][:3])) if R[k] else ""))
        bad += bool(R[k])
    return bad


def selftest(I):
    fails = 0
    J0 = copy.deepcopy(I)
    base = rules(J0)
    I["nrange"] = J0.get("nrange", 0)
    if any(base.values()):
        print("  [FAIL] selftest: the identity case does not pass: %s" % {k: v[:1] for k, v in base.items() if v}); return 1
    print("  [PASS] selftest: the identity case passes (%d functions in the range)" % I["nrange"])
    rng = sorted(reach(I["F"], "usbh_worker_step"))
    victim = next(f for f in rng if f.startswith("usbh_enum_"))
    def plant(J, f, op, ops, at=0):
        a = J["F"][f]["ins"][at][0]
        J["F"][f]["ins"].insert(at, (a, op, ops)); return J
    def mu1(J):
        J["entry_pp"], k = re.subn(r"(\n[ \t]*cmp[ \t]+x21, #2\n[ \t]*b\.eq[ \t]+smp_flip_worker)(\n[ \t]*cmp[ \t]+x21, #3\n[ \t]*b\.eq[ \t]+smp_usb_worker)", r"\2\1", J["entry_pp"])
        if k != 1: raise SystemExit("selftest: MU1's anchor is missing")
        return J
    def mu2(J):
        i = next(n for n, x in enumerate(J["F"]["uw_loop"]["ins"]) if x[1] == "bl")
        J["F"]["uw_loop"]["ins"].insert(i + 1, J["F"]["uw_loop"]["ins"][i]); return J
    def mu4(J): J["src"]["usb_hub.c"] = J["src"]["usb_hub.c"].replace('#include "usb_cells.h"', '#include "usb_cells.h"\n#include "uart0.h"', 1); return J
    def mu4b(J): J["src"]["usb_enum.c"] += "\nstatic const uint8_t t[4] = { 1, 2, 3, 4 };\n"; return J
    def mu4c(J): J["objs"]["usb_enum.c"]["sec"].append((".rodata.cst16", 0x30)); return J
    def mu5b(J):
        i = next(n for n, x in enumerate(J["F"]["uw_go"]["ins"]) if x[1] == "msr")
        J["F"]["uw_go"]["ins"].insert(i + 1, J["F"]["uw_go"]["ins"][i]); return J
    def drop(J, f, pred):
        i = next(n for n, x in enumerate(J["F"][f]["ins"]) if pred(x)); del J["F"][f]["ins"][i]; return J
    st = I["nm"]
    ro = next((n for n, a, s in st if n.startswith("am_menu_font") or n == "usb0_cfg_names" or n.startswith("g_")), "g_mbox")
    MU = [
        ("MU1 the core-3 branch before the core-2 branch", {"U1"}, mu1),
        ("MU2 a second bl usbh_worker_step in uw_loop", {"U2"}, mu2),
        ("MU3 a bl memset in a range function", {"U3"}, lambda J: plant(J, victim, "bl", "0 <memset>")),
        ("MU4 #include \"uart0.h\" in usb_hub.c", {"U4"}, mu4),
        ("MU4b a static const uint8_t t[4] in usb_enum.c", {"U4"}, mu4b),
        ("MU4c .rodata.cst16 of size 0x30 in usb_enum.c.obj", {"U4"}, mu4c),
        ("MU5a an msr tpidr_el1 in the range", {"U5"}, lambda J: plant(J, victim, "msr", "tpidr_el1, x0")),
        ("MU5b a second msr cntkctl_el1 in the assembly", {"U5"}, mu5b),
        ("MU5c the and #0xfffffffffffdffff removed", {"U5"}, lambda J: drop(J, "uw_go", lambda x: x[1] == "and" and "0xfffffffffffdffff" in x[2])),
        ("MU5d the isb after the msr removed", {"U5"}, lambda J: drop(J, "uw_go", lambda x: x[1] == "isb")),
        ("MU6a a wfe in the range", {"U6"}, lambda J: plant(J, victim, "wfe", "")),
        ("MU6b a blr in the range", {"U6"}, lambda J: plant(J, victim, "blr", "x3")),
        ("MU7 a dc cvac in usbh_enum_*", {"U7"}, lambda J: plant(J, victim, "dc", "cvac, x0")),
        ("MU8 an ldaxr in the range", {"U8"}, lambda J: plant(J, victim, "ldaxr", "w0, [x1]")),
        ("MU9 an adrp of page 0xfe201000", {"U9"}, lambda J: plant(J, victim, "adrp", "x0, fe201000 <__end+0xfd000000>")),
        ("MU10 an adrp of g_mbox", {"U10"}, lambda J: plant(J, victim, "adrp", "x0, %x <g_mbox>" % next((a for n, a, s in st if n == "g_mbox"), 0x1000))),
        ("MU10b an adrp of a .rodata symbol", {"U10"}, lambda J: plant(J, victim, "adrp", "x0, %x <%s>" % (next((a for n, a, s in st if n == ro), 0x2000), ro))),
        ("MU11 a bl uart0_putc", {"U3", "U11"}, lambda J: plant(J, victim, "bl", "0 <uart0_putc>")),
        ("MU12 a frame of 5,000 bytes", {"U12"}, lambda J: plant(J, victim, "sub", "sp, sp, #0x1388")),
    ]
    for name, want, mut in MU:
        J = mut(copy.deepcopy(I))
        R = rules(J); got = {k for k, v in R.items() if v}
        ok = got == want
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, sorted(want), "" if ok else " (got %s)" % sorted(got)))
        fails += not ok
    print("selftest: %s" % ("every mutant fails its rule alone" if not fails else "%d mutant(s) not as declared" % fails))
    return fails


if __name__ == "__main__":
    a = sys.argv[1:]
    st = "--selftest" in a
    a = [x for x in a if x != "--selftest"]
    if len(a) != 5:
        print("usage: usb_worker_scan.py <dis> <nm-S> <objs-dir> <src-root> <base-smp_entry.S> [--selftest]"); sys.exit(2)
    I = load(*a)
    if st:
        sys.exit(1 if selftest(I) else 0)
    R = rules(I)
    sys.exit(1 if show(R, I) else 0)
