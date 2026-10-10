#!/usr/bin/env python3
"""R0537 Gate 2 revision 2 (non-normative; C2): the LP13 rule as the specification now words it, run on a K-LP build.
   Usage: python3 -I -B lp13_probe.py <objdump -d of the K-LP ELF> <nm of smp_lprof.c.obj>        rc 0 = the rule holds.
 The rule: among the functions NOT defined by smp_lprof.c.obj, the functions that branch (bl, or a tail call b) to an am_lprof_* entry are exactly
   den_begin, den_end <- bus_den_process*;  span_begin, span_end <- bus_pa_through*, kernel_main;
 and every am_lprof_span_* branch is preceded, within its function, by the nearest instruction that writes w0/x0 being 'mov w0, #0|#1|#2'
 (instructions that do not write w0/x0 - the epilogue's ldp/add sp of a tail call - are skipped)."""
import re, sys
dis, nm = sys.argv[1], sys.argv[2]
own = {l.split()[-1] for l in open(nm) if re.match(r'^[0-9a-f]+ [TtWw] ', l)}
cur = None; body = {}; order = []
for l in open(dis, errors='replace'):
    m = re.match(r'^[0-9a-f]+ <(.+)>:', l)
    if m: cur = m.group(1); body[cur] = []; continue
    if cur and re.match(r'^\s+[0-9a-f]+:\t', l): body[cur].append(l.rstrip('\n'))
base = lambda f: re.sub(r'(\.(lto_priv|part|isra|constprop|cold)\.[0-9]+)+$', '', f)
callers = {}; bad = 0
def writes_w0(ins):
    m = re.match(r'\s+[0-9a-f]+:\t[0-9a-f]+ \t(\w+)\s+([wx]\d+|sp)\b', ins)
    return bool(m) and m.group(2) in ('w0', 'x0') and m.group(1) not in ('cmp', 'cmn', 'tst', 'str', 'stp', 'strb', 'strh', 'stur')
for f, ins in body.items():
    if base(f) in own: continue
    for i, l in enumerate(ins):
        m = re.search(r'\t(bl|b)\s+[0-9a-f]+ <(am_lprof_\w+)>', l)
        if not m: continue
        callers.setdefault(m.group(2), {}).setdefault(base(f), []).append(m.group(1))
        if m.group(2).startswith('am_lprof_span_'):
            k = None
            for j in range(i - 1, -1, -1):
                if writes_w0(ins[j]):
                    mm = re.search(r'\tmov\s+w0, #(0x[0-9a-f]+|\d+)\b', ins[j]); k = int(mm.group(1), 0) if mm else None; break
            if k not in (0, 1, 2): print('KIND not a constant 0..2 before', f, l.strip()[:90]); bad += 1
want = {'am_lprof_den_begin': {'bus_den_process'}, 'am_lprof_den_end': {'bus_den_process'},
        'am_lprof_span_begin': {'bus_pa_through', 'kernel_main'}, 'am_lprof_span_end': {'bus_pa_through', 'kernel_main'}}
for e in sorted(set(want) | set(callers)):
    got = set(callers.get(e, {}))
    ok = got == want.get(e, set()); bad += 0 if ok else 1
    print('%-22s %-6s %s' % (e, 'ok' if ok else 'WRONG', {k: v for k, v in sorted(callers.get(e, {}).items())}))
print('LP13 probe:', 'holds' if not bad else 'FAILS (%d)' % bad)
sys.exit(1 if bad else 0)
