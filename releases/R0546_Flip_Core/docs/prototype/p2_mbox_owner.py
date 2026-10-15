#!/usr/bin/env python3
# R0546 Gate 1 PROTOTYPE P2 (non-normative): the mailbox single-owner constraint, READ FROM THE CODE.
# Splits every .c of src/hal/rpi4 into functions (brace matching, comments and strings stripped), finds the functions that reach mbox_call
# (am_fb_rpi4.c's one transport) by direct calls, and lists every caller of those functions outside am_fb_rpi4.c with the function it sits in.
# Usage: p2_mbox_owner.py <repo-root-or-archive>
import re, sys, os, collections
root = sys.argv[1]
d = os.path.join(root, "src/hal/rpi4")
def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    s = re.sub(r'"(\\.|[^"\\])*"', '""', s)
    return s
def funcs(path):
    s = strip(open(path).read()); out = {}; i = 0; n = len(s); depth = 0; start = None; name = None
    # a function: at depth 0, "ident(" ... ")" then "{"
    for m in re.finditer(r"[{}]", s):
        pos = m.start()
        if m.group() == "{":
            if depth == 0:
                head = s[max(0, s.rfind(";", 0, pos), s.rfind("}", 0, pos)) + 1:pos]
                mm = re.findall(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(", head)
                name = mm[-1] if mm and not re.match(r"\s*(typedef|struct|union|enum)\b[^()]*$", head) else None
                if name in ("if", "for", "while", "switch"): name = None
                start = pos
            depth += 1
        else:
            depth -= 1
            if depth == 0 and name:
                out[name] = (s.count("\n", 0, start) + 1, s[start:pos + 1]); name = None
    return out
files = sorted(f for f in os.listdir(d) if f.endswith(".c"))
F = {f: funcs(os.path.join(d, f)) for f in files}
allf = {n: (f, v) for f, fs in F.items() for n, v in fs.items()}
# 1. what reaches mbox_call inside am_fb_rpi4.c (transitively, within the file's statics and its public API)
calls = {n: set(re.findall(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", b)) & set(allf) for n, (f, (l, b)) in allf.items()}
reach = {"mbox_call"}; ch = True
while ch:
    ch = False
    for n, c in calls.items():
        if n not in reach and (c & reach) and allf[n][0] == "am_fb_rpi4.c": reach.add(n); ch = True
pub = sorted(n for n in reach if n.startswith("am_fb_rpi4_"))
print("== functions of am_fb_rpi4.c that reach mbox_call:", ", ".join(sorted(reach)))
print("== the public mailbox API:", ", ".join(pub))
print()
print("== callers outside am_fb_rpi4.c (file:line function -> API)")
rows = collections.defaultdict(list)
for n, (f, (l, b)) in sorted(allf.items()):
    if f == "am_fb_rpi4.c": continue
    for api in pub:
        for m in re.finditer(r"\b" + api + r"\s*\(", b):
            rows[(f, n, l)].append(api)
for (f, n, l), apis in sorted(rows.items()):
    print("  %-18s %-34s (from line %4d)  %s" % (f, n, l, ", ".join(sorted(set(apis)))))
# 2. who calls those caller functions (one more level), so the run-time phase of each can be classified by name
print()
print("== one level up: who calls each of those caller functions")
callers_of = collections.defaultdict(set)
for n, c in calls.items():
    for t in c: callers_of[t].add(n)
for (f, n, l) in sorted(rows):
    print("  %-34s <- %s" % (n, ", ".join(sorted(callers_of.get(n, []))) or "(address taken or entry)"))
