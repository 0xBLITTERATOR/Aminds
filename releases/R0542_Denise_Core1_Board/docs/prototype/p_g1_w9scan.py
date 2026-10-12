#!/usr/bin/env python3
# R0542 Gate 1 PROTOTYPE (non-normative; scratch only; the Gate 3 check is tests/check_den_worker.sh): W9 rules (1)-(4), (6), (7) of
# ADR-0079 D3 / ADR-0080 D5.4 / ADR-0081 D7 over an `objdump -d` listing and the `nm` symbol list of a linked image.
# usage: p_g1_w9scan.py <dis> <nm> <root-symbol> [--selftest]
import re, sys, collections
ALLOW = {"am_cores_worker_run","am_cores_worker_step","am_denise_replay","am_denise_process_reset_only","am_denise_reset","den_apply_entry",
         "den_collide_rebuild","den_replay_range","den_fold","am_lock_take","am_lock_try","am_lock_drop","memcpy","memset"}
LOCKFN = {"am_lock_take","am_lock_try"}
FORBID = {"svc","hvc","smc","sev","sevl","wfi","wfe","br","blr"}
EXCL = {"ldxr","ldaxr","stxr","stlxr","ldxp","ldaxp","stxp","stlxp","ldxrb","ldaxrb","stxrb","stlxrb","ldxrh","ldaxrh","stxrh","stlxrh"}
LSE = ("cas","swp","ldadd","ldclr","ldset","ldeor","ldsmax","ldsmin","ldumax","ldumin")
ins_re = re.compile(r'^\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$'); sym_re = re.compile(r'^([0-9a-f]{16}) <(.+)>:$')
def base(n): return re.sub(r'(\.(lto_priv|constprop|isra|part|cold)\.[0-9]+|\.(isra|part|constprop|cold))+$', '', n)
def load(dis):
    funcs = {}; cur = None
    for l in open(dis):
        m = sym_re.match(l.rstrip())
        if m: cur = m.group(2); funcs[cur] = []; continue
        m = ins_re.match(l)
        if m and cur: funcs[cur].append((m.group(2), m.group(3).strip()))
    return funcs
def scan(funcs, nm, root, text_override=None):
    seen = set(); todo = [root]; viol = []; calls = collections.Counter(); excl_in = collections.Counter(); n = 0
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs: continue
        seen.add(f)
        if base(f) != root and base(f) not in ALLOW: viol.append(("rule4", f, "function outside the allow-list reached"))
        for op, args in funcs[f]:
            n += 1
            if op in FORBID: viol.append(("rule2/3", f, op))
            if op in ("msr", "mrs") and "cntpct_el0" not in args: viol.append(("rule1", f, op + " " + args))
            if op in EXCL:
                excl_in[base(f)] += 1
                if base(f) not in LOCKFN: viol.append(("rule7", f, op))
            if op.startswith(LSE) and not op.startswith(("cbz","cbnz")): viol.append(("rule7", f, "LSE " + op))
            if op == "bl" or op == "b" or op.startswith("b.") or op in ("cbz","cbnz","tbz","tbnz"):
                m = re.search(r'<([^>+]+)(\+0x[0-9a-f]+)?>', args)
                if m and not m.group(2):
                    t = m.group(1)
                    if op == "bl": calls[base(t)] += 1
                    if t != f: todo.append(t)
    if any("__aarch64_" in l for l in open(nm)): viol.append(("rule6", "image", "an __aarch64_* symbol is in the image"))
    return seen, viol, calls, excl_in, n
def report(tag, dis, nm, root):
    seen, viol, calls, excl_in, n = scan(load(dis), nm, root)
    print("== %s: root %s" % (tag, root)); print("reachable functions (%d): %s" % (len(seen), sorted(seen)))
    print("instructions in range: %d" % n); print("bl targets:", dict(calls)); print("exclusive-pair instructions by function (rule 7):", dict(excl_in))
    print("violations: %s" % (viol if viol else "none")); return viol
if __name__ == "__main__":
    dis, nm, root = sys.argv[1:4]
    v = report("scan", dis, nm, root)
    if "--selftest" in sys.argv:   # text mutants of the listing: each must raise the named rule
        txt = open(dis).read(); funcs_probe = load(dis)
        victim = next(f for f in funcs_probe if base(f) == "am_denise_replay" or base(f).startswith("am_denise_replay"))
        def mutate(name, fn):
            t = fn(txt); open("/tmp/_g1_mut.dis", "w").write(t)
            seen, viol, *_ = scan(load("/tmp/_g1_mut.dis"), nm, root)
            print("mutant %-28s killed by %s" % (name, sorted({x[0] for x in viol}) if viol else "NOTHING (survives)"))
        def inject(op):
            def f(t):
                out = []; done = False; incur = False
                for l in t.split("\n"):
                    m = sym_re.match(l.rstrip())
                    if m: incur = (m.group(2) == victim)
                    out.append(l)
                    if incur and not done and ins_re.match(l):
                        out.append("  ffffffff:\t00000000 \t" + op); done = True
                return "\n".join(out)
            return f
        mutate("blr in the range", inject("blr\tx0")); mutate("wfi in the range", inject("wfi")); mutate("mrs pmccntr in the range", inject("mrs\tx0, pmccntr_el0"))
        mutate("ldaxr outside the lock", inject("ldaxr\tx1, [x0]")); 
        mutate("callee outside the allow-list", inject("bl\t0 <uart0_puts>"))
