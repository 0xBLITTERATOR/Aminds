#!/usr/bin/env python3
# den_worker_scan.py - R0542 (ADR-0081 D4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 3.4; ADR-0079 D3 W9 and ADR-0080 D5.4 as annotated) - THE W1-W9 SCAN OF THE CORES WORKER, ON THE LINKED ELF.
# The scanner of tests/check_den_worker.sh (the front-end runs it with python3 -I; it is not meant to be run alone).
#
# The range is the code reachable from smp_den_worker_main over direct branches (bl, b, b.cc, cbz/cbnz, tbz/tbnz), clone suffixes
# (.lto_priv.N, .constprop.N, .isra.N, .part.N, .cold) resolved to the base name; a target outside the allow-list is a rule-4 failure and is
# NOT entered (so each planted defect fails its own rule and no other). The rules, ADR-0081 D4 1-9, as one fixed list:
#   1 every mrs/msr in the range is cntpct_el0, or (K) a PMU register of SPEC 3.2 inside one of the two pair functions
#   2 no svc hvc smc sev sevl wfi, and no wfe, in the range
#   3 no br, no blr in the range
#   4 every branch target that leaves its function is a function of the fixed allow-list (SPEC 3.3)
#   5 no literal in the peripheral window MMU_DEVICE_BASE (0xFE000000) .. 0xFFFFFFFF: movz/movk/mov sequences, literal-pool words, adrp pages
#   6 no __aarch64_* symbol in the image (nm)
#   7 exclusive-pair and LSE instructions (byte, half-word and pair forms included) only in am_lock_take and am_lock_try in the range, and
#     in the whole image nowhere else but the one ldaxr of dw_loop
#   8 the assembly's form: dw_loop is `ldar xA,[xR]; ldaxr xB,[xP]; cmp xB, xA; b.hi dw_run; wfe; ...; b dw_loop`; xP is loaded from the
#     descriptor at CTX_PUB and xR at CTX_REPL; the assembly holds exactly one bl, to smp_den_worker_main
#   9 the source rules: W4's include set in the wrappers (plus smp_den_k.h in K); no UART, PMU, MMU, framebuffer, audio or storage name;
#     no mrs/msr text; every function a wrapper unit defines other than smp_den_worker_main is static inline __attribute__((always_inline))
# usage: den_worker_scan.py <dis> <nm> <elf> <kind C|H|W|K> <src-root> [--selftest]
import os, re, struct, sys, collections

ALLOW = {"am_cores_worker_run", "am_cores_worker_step", "am_denise_replay", "am_denise_process_reset_only", "am_denise_reset",
         "den_apply_entry", "den_collide_rebuild", "den_replay_range", "den_fold", "am_lock_take", "am_lock_try", "am_lock_drop",
         "memcpy", "memset",
         "am_den_spr_step_neon"}   # R0583 (ADR-0094 row 29, ADR-0081 D4 rule 4 annotated; RATIFIED 2026-12-08): the sprite kernel added - entered and scanned by rules 1-3, 5, 7
ALLOW_K = {"am_pmu_rpi4_worker_begin", "am_pmu_rpi4_worker_read"}
PMU_REGS = {"pmccntr_el0", "pmcr_el0", "pmcntenset_el0", "pmovsclr_el0", "pmccfiltr_el0", "pmceid0_el0"} | \
           {"pmevcntr%d_el0" % i for i in range(6)} | {"pmevtyper%d_el0" % i for i in range(6)}
LOCKFN = {"am_lock_take", "am_lock_try"}
FORBID2 = {"svc", "hvc", "smc", "sev", "sevl", "wfi", "wfe"}
FORBID3 = {"br", "blr", "braa", "brab", "blraa", "blrab", "braaz", "brabz", "blraaz", "blrabz"}
EXCL = re.compile(r"^(ld|st)(a|l)?x(r|p)(b|h)?$")                       # ldxr ldaxr stxr stlxr ldxp ... ldxrb ldaxrh ...
LSE = re.compile(r"^(casp?|swp|ld(add|clr|eor|set|smax|smin|umax|umin)|st(add|clr|eor|set|smax|smin|umax|umin))(a|al|l)?(b|h)?$")
WIN_LO, WIN_HI = 0xFE000000, 0xFFFFFFFF                                    # mmu.h:69 MMU_DEVICE_BASE (N7), to the top of 32 bits
WRAPPERS = {"C": "smp_den_worker_main.c", "H": "smp_den_worker_main.c", "W": "smp_den_worker_main_fw.c", "K": "smp_den_worker_main_k.c"}
ALL_WRAPPERS = ["smp_den_worker_main.c", "smp_den_worker_main_fw.c", "smp_den_worker_main_k.c"]
# R0542 Part B (ADR-0081 D3.1, C6; SPEC 3.1): the K cell's header holds the K wrapper's helpers (k_accumulate, k_publish, k_ee_inc), so
# rule 9 reads it as part of the K wrapper's sources: the C library's freestanding headers only, no device name, no mrs/msr text, and every
# function it defines static inline __attribute__((always_inline)) (it defines no smp_den_worker_main)
K_HEADER = "smp_den_k.h"
INS = re.compile(r"^\s*([0-9a-f]+):\s+([0-9a-f]{8})\s+(\S+)\s*(.*)$")
SYM = re.compile(r"^([0-9a-f]{16}) <(.+)>:$")
TGT = re.compile(r"\b([0-9a-f]+) <([^>+]+)(\+0x[0-9a-f]+)?>")


def base(n):
    return re.sub(r"(\.(lto_priv|constprop|isra|part|cold)\.[0-9]+|\.(isra|part|constprop|cold))+$", "", n)


def load_dis(text):
    funcs, order, cur = {}, [], None
    for l in text.split("\n"):
        m = SYM.match(l.rstrip())
        if m:
            cur = m.group(2); funcs[cur] = []; order.append(cur); continue
        m = INS.match(l)
        if m and cur is not None:
            ops = m.group(4).split("//")[0].strip()
            funcs[cur].append((int(m.group(1), 16), m.group(3), ops, int(m.group(2), 16)))
    return funcs, order


class Elf:
    """the minimum of ELF64 little-endian to read a literal-pool word at an address"""
    def __init__(self, path):
        self.secs = []
        try:
            b = open(path, "rb").read()
        except OSError:
            b = b""
        if len(b) < 64 or b[:4] != b"\x7fELF":
            return
        shoff, = struct.unpack_from("<Q", b, 0x28)
        shentsize, shnum = struct.unpack_from("<HH", b, 0x3A)
        for i in range(shnum):
            o = shoff + i * shentsize
            stype, = struct.unpack_from("<I", b, o + 4)
            addr, off, size = struct.unpack_from("<QQQ", b, o + 0x10)
            if stype == 1 and addr:                                        # SHT_PROGBITS, allocated
                self.secs.append((addr, size, b[off:off + size]))

    def word(self, addr, n):
        for a, s, d in self.secs:
            if a <= addr and addr + n <= a + s:
                return int.from_bytes(d[addr - a:addr - a + n], "little")
        return None


def in_window(v):
    return WIN_LO <= (v & 0xFFFFFFFF) <= WIN_HI and (v >> 32) in (0, 0xFFFFFFFF)


def parse_imm(s):
    m = re.match(r"#(-?0x[0-9a-f]+|-?\d+)(?:,\s*lsl\s*#(\d+))?", s.strip())
    if not m:
        return None
    v = int(m.group(1), 0)
    return (v << int(m.group(2))) if m.group(2) else v


def scan(dis_text, nm_text, elf, kind, src_root):
    """-> {rule: [violation, ...]}, info"""
    funcs, order = load_dis(dis_text)
    by_base = collections.defaultdict(list)
    for f in funcs:
        by_base[base(f)].append(f)
    allow = ALLOW | (ALLOW_K if kind == "K" else set())
    v = collections.defaultdict(list)
    root = "smp_den_worker_main"
    if root not in funcs:
        v["4"].append("the entry smp_den_worker_main is not in the image")
    seen, todo, ninsn = set(), [root], 0
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs:
            continue
        seen.add(f)
        regs = {}
        for addr, op, args, word in funcs[f]:
            ninsn += 1
            bf = base(f)
            # rule 1
            if op in ("mrs", "msr"):
                reg = (args.split(",")[1] if op == "mrs" else args.split(",")[0]).strip().lower()
                if reg == "cntpct_el0":
                    pass
                elif kind == "K" and reg in PMU_REGS and bf in ALLOW_K:
                    pass
                else:
                    v["1"].append("%s: %s %s" % (f, op, args))
            # rule 2, rule 3
            if op in FORBID2:
                v["2"].append("%s: %s" % (f, op))
            if op in FORBID3:
                v["3"].append("%s: %s %s" % (f, op, args))
            # rule 7 (the range)
            if EXCL.match(op) or LSE.match(op):
                if bf not in LOCKFN:
                    v["7"].append("%s: %s (an exclusive-pair or LSE instruction outside am_lock_take/am_lock_try)" % (f, op))
            # rule 5: a movz/movk sequence (decoded from the instruction word, so a movn or a bitmask mov is not mistaken for one), a
            # literal-pool word, an adrp page. An x register's value is in the window when 0xFE000000 <= v <= 0xFFFFFFFF; a w register's
            # 32-bit value likewise. Any other write of a tracked register forgets it.
            rd = args.split(",")[0].strip() if args else ""
            top = (word >> 23) & 0xFF
            if top in (0xA5, 0xE5):                                        # movz (opc 10) / movk (opc 11), either width
                rn, sf, hw, imm = word & 31, word >> 31, (word >> 21) & 3, (word >> 5) & 0xFFFF
                key = ("x" if sf else "w") + str(rn)
                if top == 0xA5:
                    regs[key] = imm << (16 * hw)
                elif key in regs:
                    regs[key] = (regs[key] & ~(0xFFFF << (16 * hw))) | (imm << (16 * hw))
                if key in regs and WIN_LO <= regs[key] <= WIN_HI:
                    v["5"].append("%s: %s %s builds 0x%x in %s" % (f, op, args, regs[key], key))
            else:
                if op == "adrp":
                    m = TGT.search(args)
                    if m and WIN_LO <= int(m.group(1), 16) <= WIN_HI:
                        v["5"].append("%s: adrp of page 0x%s" % (f, m.group(1)))
                elif op in ("ldr", "ldrsw") and re.match(r"^[xw]\d+,\s*[0-9a-f]+ <", args):
                    m = TGT.search(args)
                    if m:
                        w = elf.word(int(m.group(1), 16), 8 if args.startswith("x") else 4)
                        if w is not None and WIN_LO <= w <= WIN_HI:
                            v["5"].append("%s: a literal-pool word 0x%x at 0x%s" % (f, w, m.group(1)))
                if re.match(r"^[xw]\d+$", rd):
                    regs.pop("x" + rd[1:], None); regs.pop("w" + rd[1:], None)
            # rule 4: the branches that leave the function
            if op in ("bl", "b") or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
                m = TGT.search(args)
                if m:
                    t, off = m.group(2), m.group(3)
                    if t == f:
                        continue
                    if base(t) == root or base(t) in allow:
                        if not off:
                            todo.append(t)
                        else:
                            v["4"].append("%s: %s into the middle of %s%s" % (f, op, t, off))
                    else:
                        v["4"].append("%s: %s to %s%s, outside the allow-list" % (f, op, t, off or ""))
    # rule 6
    aa = sorted(set(re.findall(r"\b(__aarch64_\w+)", nm_text)))
    if aa:
        v["6"].append("the image holds %s" % ", ".join(aa))
    # rule 7, the whole image
    where = collections.Counter()
    for f, ins in funcs.items():
        for addr, op, args, _w in ins:
            if EXCL.match(op) or LSE.match(op):
                where[(base(f), op)] += 1
    for (bf, op), n in sorted(where.items()):
        if bf in LOCKFN:
            continue
        if bf == "dw_loop" and op == "ldaxr" and n == 1:
            continue
        v["7"].append("the image holds %d %s in %s" % (n, op, bf))
    if where.get(("dw_loop", "ldaxr"), 0) != 1:
        v["7"].append("dw_loop holds %d ldaxr (want exactly 1)" % where.get(("dw_loop", "ldaxr"), 0))
    # rule 8: the assembly's form
    asm = [f for f in ("smp_den_worker", "dw_paint", "dw_ctx", "dw_loop", "dw_run") if f in funcs]
    if "dw_loop" not in funcs or "smp_den_worker" not in funcs or "dw_run" not in funcs:
        v["8"].append("the assembly's labels smp_den_worker / dw_loop / dw_run are not all in the image")
    else:
        L = funcs["dw_loop"]
        ok = len(L) >= 6
        if ok:
            (a0, o0, g0, _), (a1, o1, g1, _), (a2, o2, g2, _), (a3, o3, g3, _), (a4, o4, g4, _) = L[:5]
            m0 = re.match(r"(x\d+),\s*\[(x\d+)\]$", g0); m1 = re.match(r"(x\d+),\s*\[(x\d+)\]$", g1); m2 = re.match(r"(x\d+),\s*(x\d+)$", g2)
            if not (o0 == "ldar" and m0 and o1 == "ldaxr" and m1 and o2 == "cmp" and m2):
                v["8"].append("dw_loop does not begin ldar; ldaxr; cmp (%s; %s; %s)" % (o0, o1, o2))
            else:
                xa, xr, xb, xp = m0.group(1), m0.group(2), m1.group(1), m1.group(2)
                if (m2.group(1), m2.group(2)) != (xb, xa):
                    v["8"].append("dw_loop compares %s, %s; want the ldaxr's register %s against the ldar's %s" % (m2.group(1), m2.group(2), xb, xa))
                if o3 != "b.hi" or "<dw_run>" not in g3:
                    v["8"].append("dw_loop's branch is '%s %s'; want b.hi dw_run (ADR-0081 D2.3)" % (o3, g3))
                if o4 != "wfe":
                    v["8"].append("dw_loop's fifth instruction is %s, not wfe" % o4)
                last = L[-1]
                if last[1] != "b" or "<dw_loop>" not in last[2]:
                    v["8"].append("dw_loop does not end with b dw_loop")
                ld = {}
                for f in ("smp_den_worker", "dw_paint", "dw_ctx"):
                    for addr, op, args, _w in funcs.get(f, []):
                        m = re.match(r"(x\d+),\s*\[(x\d+)(?:,\s*#(0x[0-9a-f]+|\d+))?\]$", args)
                        if op == "ldr" and m:
                            ld[m.group(1)] = int(m.group(3) or "0", 0)
                if ld.get(xp) != 0:
                    v["8"].append("the monitored address %s is not loaded from the descriptor at CTX_PUB (0): %s" % (xp, ld.get(xp)))
                if ld.get(xr) != 8:
                    v["8"].append("replayed_serial's address %s is not loaded from the descriptor at CTX_REPL (8): %s" % (xr, ld.get(xr)))
        else:
            v["8"].append("dw_loop is too short (%d instructions)" % len(L))
        bls = [(f, args) for f in asm for addr, op, args, _w in funcs[f] if op == "bl"]
        if len(bls) != 1 or "<smp_den_worker_main>" not in bls[0][1]:
            v["8"].append("the assembly holds %d bl (want exactly one, to smp_den_worker_main): %s" % (len(bls), bls))
        wfes = [f for f in asm for addr, op, args, _w in funcs[f] if op == "wfe"]
        if wfes != ["dw_loop"]:
            v["8"].append("the assembly's wfe are in %s (want exactly one, in dw_loop)" % wfes)
    # rule 9: the sources
    v["9"].extend(source_rules(src_root, kind))
    return v, {"reachable": sorted(seen), "insns": ninsn, "excl": dict(where), "stack": stack_chain(funcs, seen, root)}


def stack_chain(funcs, seen, root):
    """ADR-0081 D2.5 (ADR-0079 W5's re-derivation for this worker): the static stack chain from smp_den_worker_main over the reachable
    code, from each function's prologue in the linked image (stp ..., [sp, #-N]!, str ..., [sp, #-N]!, sub sp, sp, #N in its first 12
    instructions); a bl adds the callee's chain to the caller's frame, a tail branch replaces it. Information, not a rule: returns
    (bytes, the deepest path)."""
    frame = {}
    for f in seen:
        n = 0
        for addr, op, args, _w in funcs[f][:12]:
            m = re.search(r"\[sp,\s*#-(0x[0-9a-f]+|\d+)\]!", args)
            if op in ("stp", "str") and m:
                n += int(m.group(1), 0)
            m = re.match(r"sp,\s*sp,\s*#(0x[0-9a-f]+|\d+)$", args)
            if op == "sub" and m:
                n += int(m.group(1), 0)
        frame[f] = n
    memo = {}
    def depth(f, stack=()):
        if f in memo:
            return memo[f]
        if f in stack:
            return (0, [f + " (recursion)"])
        best_bl, best_tail = (0, []), (0, [])
        for addr, op, args, _w in funcs.get(f, []):
            m = TGT.search(args) if (op == "bl" or op == "b") else None
            if m and not m.group(3) and m.group(2) != f and m.group(2) in seen:
                d = depth(m.group(2), stack + (f,))
                if op == "bl" and d[0] > best_bl[0]:
                    best_bl = d
                if op == "b" and d[0] > best_tail[0]:
                    best_tail = d
        mine = (frame.get(f, 0) + best_bl[0], [f] + best_bl[1])
        memo[f] = mine if mine[0] >= best_tail[0] else best_tail
        return memo[f]
    return depth(root) if root in funcs else (0, [])


def strip_c(t):
    return re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', lambda m: m.group(0) if m.group(0).startswith('"') else " ", t, flags=re.S)


def source_rules(src_root, kind, texts=None):
    bad = []
    d = os.path.join(src_root, "src/hal/rpi4")
    names = ALL_WRAPPERS + [K_HEADER] if texts is None else list(texts)
    for w in names:
        if texts is not None:
            raw = texts[w]
        else:
            p = os.path.join(d, w)
            if not os.path.exists(p):
                if w == WRAPPERS.get(kind) or (w == K_HEADER and kind == "K"):
                    bad.append("%s (this image's wrapper%s) does not exist" % (w, "'s header" if w == K_HEADER else ""))
                continue
            raw = open(p, encoding="utf-8", errors="replace").read()
        code = strip_c(raw)
        allowed = {"<stdint.h>", "<stddef.h>"} | ({'"smp_den_k.h"', '"am_pmu_rpi4.h"'} if w.endswith("_k.c") else set()) | \
                  ({"<stdatomic.h>"} if w == K_HEADER else set())
        for inc in re.findall(r'^\s*#\s*include\s*([<"][^>"]+[>"])', code, flags=re.M):
            if inc not in allowed and (w == K_HEADER or not re.match(r'^"aminds/[\w]+\.h"$', inc)):
                bad.append("%s includes %s (W4's set: <stdint.h>, <stddef.h>, the machine's headers%s)" % (w, inc, "; smp_den_k.h and the pair's am_pmu_rpi4.h in K" if w.endswith("_k.c") else ""))
        noquote = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', code)
        # names, outside string literals (R0542 Part B: the K wrapper's #include "am_pmu_rpi4.h" is the include rule's to judge, not a name)
        names_bad = re.findall(r"\b(uart0_\w+|am_fb_\w+|am_audio_\w+|am_storage_\w+|am_sd_\w+|mmu_\w+|MMU_\w+|am_pmu_\w+|pm\w+_el[0-3])\b", noquote)
        if w.endswith("_k.c"):
            names_bad = [n for n in names_bad if n not in ALLOW_K and n != "am_pmu_worker_delta_t"]
        if names_bad:
            bad.append("%s names %s (no UART, PMU, MMU, framebuffer, audio or storage symbol in a wrapper unit)" % (w, sorted(set(names_bad))))
        n_any = len(re.findall(r"\b(?:mrs|msr)\b", code))
        mrs_regs = re.findall(r"\bmrs\s+%?\w+\s*,\s*(\w+)", code)
        msr_regs = re.findall(r"\bmsr\s+(\w+)", code)
        if w.endswith("_k.c") or w == K_HEADER:
            if n_any:
                bad.append("%s (the K wrapper) holds mrs/msr text: it calls the pair, it names no register" % w)
        elif n_any != len(mrs_regs) + len(msr_regs) or msr_regs or any(r != "cntpct_el0" for r in mrs_regs):
            bad.append("%s holds mrs/msr text other than reads of cntpct_el0 (%s)" % (w, mrs_regs + msr_regs))
        for sig in definitions(noquote):
            m = re.search(r"\b([A-Za-z_]\w*)\s*\([^()]*\)\s*$", sig)
            fn = m.group(1) if m else "?"
            pre = sig[:m.start()] if m else sig
            if fn == "smp_den_worker_main":
                continue
            if not (re.search(r"\bstatic\b", pre) and re.search(r"\binline\b", pre) and re.search(r"__attribute__\s*\(\(\s*always_inline\s*\)\)", pre)):
                bad.append("%s defines %s without static inline __attribute__((always_inline))" % (w, fn))
    return bad


def definitions(code):
    """the signatures of the file-scope function definitions: the text before each depth-0 '{' back to the previous ';', '}' or
    preprocessor line, when it ends with a parenthesised parameter list (an initialiser's '= {' is not a definition)"""
    out, depth, start, i, n = [], 0, 0, 0, len(code)
    while i < n:
        c = code[i]
        if c == "#" and depth == 0 and (i == 0 or code[i - 1] == "\n"):
            j = code.find("\n", i); i = n if j < 0 else j; start = i; continue
        if c == "{":
            if depth == 0:
                sig = code[start:i].strip()
                if sig.endswith(")") and "=" not in sig:
                    out.append(" ".join(sig.split()))
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                start = i + 1
        elif c == ";" and depth == 0:
            start = i + 1
        i += 1
    return out


RULES = ["1", "2", "3", "4", "5", "6", "7", "8", "9"]
TITLE = {"1": "system registers: cntpct_el0 only (K: the PMU registers inside the pair)", "2": "no svc hvc smc sev sevl wfi wfe",
         "3": "no br, no blr", "4": "every branch target in the fixed allow-list", "5": "no literal in the peripheral window 0xFE000000-0xFFFFFFFF",
         "6": "no __aarch64_* symbol in the image", "7": "the exclusive pair and LSE only in am_lock_take/am_lock_try (image: and dw_loop's one ldaxr)",
         "8": "the assembly's form: ldar; ldaxr; cmp; b.hi; wfe; ...; b dw_loop, the address from CTX_PUB, one bl",
         "9": "the wrappers' sources: W4's includes, no HAL device names, helpers always_inline"}


def report(v, info, kind, tag):
    print("== %s (kind %s): %d functions reachable from smp_den_worker_main, %d instructions" % (tag, kind, len(info["reachable"]), info["insns"]))
    print("   reachable: %s" % ", ".join(info["reachable"]))
    print("   exclusive/LSE instructions by function (whole image): %s" % ", ".join("%s %s x%d" % (f, o, n) for (f, o), n in sorted(info["excl"].items())))
    print("   static stack chain (ADR-0081 D2.5, information): %d bytes, %s (SMP_STACK_SIZE 16,384)" % (info["stack"][0], " -> ".join(info["stack"][1])))
    nf = 0
    for r in RULES:
        if v.get(r):
            nf += 1
            print("  [FAIL] W9-%s %s: %s" % (r, TITLE[r], "; ".join(v[r][:6])))
        else:
            print("  [PASS] W9-%s %s" % (r, TITLE[r]))
    return nf


def inject(dis, func, line_or_lines, after_n=1, words=None):
    """a text mutant of the listing: the given instruction lines inserted after the after_n-th instruction of func"""
    out, incur, k, done = [], False, 0, False
    lines = line_or_lines if isinstance(line_or_lines, list) else [line_or_lines]
    for l in dis.split("\n"):
        m = SYM.match(l.rstrip())
        if m:
            incur = (m.group(2) == func)
        out.append(l)
        if incur and not done and INS.match(l):
            k += 1
            if k == after_n:
                out.extend("  ffffff%02x:\t%08x \t%s" % (i, (words[i] if words else 0xFFFFFFFF), x) for i, x in enumerate(lines)); done = True
    if not done:
        raise SystemExit("selftest: cannot plant into %s" % func)
    return "\n".join(out)


def selftest(dis, nm, elf, kind, src_root):
    funcs, _ = load_dis(dis)
    victim = next((f for f in funcs if base(f) == "am_denise_replay"), None)
    if victim is None:
        raise SystemExit("selftest: am_denise_replay is not in the image")
    W = "smp_den_worker_main"
    srcd = os.path.join(src_root, "src/hal/rpi4")
    wsrc = {w: open(os.path.join(srcd, w), encoding="utf-8").read() for w in ALL_WRAPPERS + [K_HEADER] if os.path.exists(os.path.join(srcd, w))}
    mine = WRAPPERS[kind] if WRAPPERS[kind] in wsrc else "smp_den_worker_main.c"
    def swap_loop(d, a, b):
        return d.replace(a, b, 1) if a in d else (_ for _ in ()).throw(SystemExit("selftest: anchor %r missing" % a))
    dwl = "\n".join(l for l in dis.split("\n"))
    # the assembly's two loads, as linked
    m = re.search(r"ldr\t(x\d+), \[x9\]\n.*?ldr\t(x\d+), \[x9, #8\]", dis, flags=re.S)
    if not m:
        raise SystemExit("selftest: the descriptor loads are not in the listing")
    xp, xr = m.group(1), m.group(2)
    M = [  # name, rule, kinds, listing mutator, nm mutator, source texts mutator
        ("a PMU mrs in the neutral wrapper", "1", "CHW", lambda d: inject(d, W, "mrs\tx0, pmccntr_el0"), None, None),
        ("a PMU mrs in the K wrapper (outside the pair)", "1", "CHWK", lambda d: inject(d, W, "mrs\tx1, pmevcntr0_el0"), None, None),
        ("a wfi in the range", "2", "CHWK", lambda d: inject(d, victim, "wfi"), None, None),
        ("a wfe in the range", "2", "CHWK", lambda d: inject(d, victim, "wfe"), None, None),
        ("a blr (a function pointer)", "3", "CHWK", lambda d: inject(d, victim, "blr\tx3"), None, None),
        ("a call to uart0_puts", "4", "CHWK", lambda d: inject(d, W, "bl\t80000 <uart0_puts>"), None, None),
        ("a callee inlined: a tail branch into a function outside the list", "4", "CHWK", lambda d: inject(d, victim, "b\t80000 <ks_put_hex>"), None, None),
        ("a movz/movk of 0xFE201000 (the PL011)", "5", "CHWK", lambda d: inject(d, victim, ["mov\tx5, #0x1000", "movk\tx5, #0xfe20, lsl #16"], words=[0xD2820005, 0xF2BFC405]), None, None),
        ("a reference to __aarch64_swp4_acq", "6", "CHWK", None, lambda n: n + "\n0000000000080000 T __aarch64_swp4_acq\n", None),
        ("a ldaxr in am_denise_replay", "7", "CHWK", lambda d: inject(d, victim, "ldaxr\tx1, [x0]"), None, None),
        ("a byte ldxrb in the range", "7", "CHWK", lambda d: inject(d, victim, "ldxrb\tw1, [x0]"), None, None),
        ("a K-cell seq++ on an _Atomic (ldxr/stlxr in the wrapper)", "7", "CHWK", lambda d: inject(d, W, ["ldxr\tx1, [x0]", "stlxr\tw2, x1, [x0]"]), None, None),
        ("b.ne in place of b.hi", "8", "CHWK", lambda d: d[:d.index("<dw_loop>:")] + swap_loop(d[d.index("<dw_loop>:"):], "b.hi\t", "b.ne\t"), None, None),
        ("the monitored address loaded from CTX_REPL", "8", "CHWK", lambda d: swap_loop(swap_loop(swap_loop(d, "ldr\t%s, [x9]\n" % xp, "@P@"), "ldr\t%s, [x9, #8]" % xr, "ldr\t%s, [x9]" % xr), "@P@", "ldr\t%s, [x9, #8]\n" % xp), None, None),
        ("a second bl in the assembly", "8", "CHWK", lambda d: inject(d, "dw_run", "bl\t80000 <smp_den_worker_main>"), None, None),
        ('an #include "uart0.h" in a wrapper', "9", "CHWK", None, None, lambda t: dict(t, **{mine: t[mine].replace('#include "aminds/am_cores.h"', '#include "aminds/am_cores.h"\n#include "uart0.h"', 1)})),
        ("mrs text in the K wrapper", "9", "CHWK", None, None, lambda t: dict(t, **{"smp_den_worker_main_k.c": t.get("smp_den_worker_main_k.c", "#include <stdint.h>\nvoid smp_den_worker_main(void *c) { (void)c; }\n") + "\nstatic inline __attribute__((always_inline)) unsigned long rd(void) { unsigned long v; __asm__ volatile(\"mrs %0, pmccntr_el0\" : \"=r\"(v)); return v; }\n"})),
        ("a helper without the attribute", "9", "CHWK", None, None, lambda t: dict(t, **{mine: t[mine] + "\nstatic unsigned helper_r0542(unsigned x)\n{\n    return x + 1u;\n}\n"})),
        # R0542 Part B: the K wrapper's helpers live in smp_den_k.h, which rule 9 reads with the K wrapper
        ("a K-cell helper in smp_den_k.h without the attribute", "9", "K", None, None, lambda t: dict(t, **{K_HEADER: t[K_HEADER].replace("static inline __attribute__((always_inline)) void k_ee_inc(void)", "static inline void k_ee_inc(void)", 1)})),
        ('an #include "uart0.h" in smp_den_k.h', "9", "K", None, None, lambda t: dict(t, **{K_HEADER: t[K_HEADER].replace("#include <stdatomic.h>", "#include <stdatomic.h>\n#include \"uart0.h\"", 1)})),
    ]
    fails = 0
    base_v, _ = scan(dis, nm, elf, kind, src_root)
    if any(base_v.values()):
        print("  [FAIL] selftest: the identity case does not pass: %s" % {r: x[:2] for r, x in base_v.items() if x})
        fails += 1
    else:
        print("  [PASS] selftest: the identity case (no mutant) passes, kind %s" % kind)
    for name, rule, kinds, md, mn, ms in M:
        if kind not in kinds:
            continue
        d2 = md(dis) if md else dis
        n2 = mn(nm) if mn else nm
        if ms:
            vv, _ = scan(d2, n2, elf, kind, src_root)
            vv["9"] = source_rules(src_root, kind, texts=ms(dict(wsrc)))
        else:
            vv, _ = scan(d2, n2, elf, kind, src_root)
        failed = sorted(r for r in RULES if vv.get(r))
        if failed == [rule]:
            print("  [PASS] selftest: mutant '%s' fails W9-%s alone" % (name, rule))
        else:
            print("  [FAIL] selftest: mutant '%s' fails %s (want W9-%s alone)" % (name, failed or "nothing", rule))
            fails += 1
    return fails


if __name__ == "__main__":
    a = sys.argv[1:]
    st = "--selftest" in a
    a = [x for x in a if x != "--selftest"]
    if len(a) != 5:
        print("usage: den_worker_scan.py <dis> <nm> <elf> <kind C|H|W|K> <src-root> [--selftest]"); sys.exit(2)
    dis_p, nm_p, elf_p, kind, src = a
    if kind not in WRAPPERS:
        print("kind must be C, H, W or K"); sys.exit(2)
    dis, nm, elf = open(dis_p).read(), open(nm_p).read(), Elf(elf_p)
    if st:
        sys.exit(1 if selftest(dis, nm, elf, kind, src) else 0)
    v, info = scan(dis, nm, elf, kind, src)
    sys.exit(1 if report(v, info, kind, os.path.basename(elf_p)) else 0)
