#!/usr/bin/env bash
#
# check_publish_clean.sh - R0546 Gate 3 part C (finding B1-HANG; Francesco, 2026-10-31, verbatim: "R0546: correzione D9; poi release per il
# livello 2"; ADR-0056 D7 and ADR-0084 annotated 2026-10-31) - THE PUBLICATION'S CLEAN CALLS NO WAIT HOOK, AND EVERY OTHER CALLER STILL DOES:
# a static check of src/hal/rpi4/am_fb_rpi4.c (no toolchain). The file is read in CONFIGURATION VIEWS: every conditional naming an AM_CORES*
# macro is resolved against the view's macro set by a fail-closed evaluator (check_flip_mbox.sh's: #ifdef/#ifndef/#if/#elif/#else, defined(),
# !, &&, ||, parentheses; anything else dies); every other line is kept. The diagnostic macros (AM_CORES_FLIP_DIAG_*) are undefined in every
# view: the views are the product's.
# [R0546 Gate 5, the freeze: the diagnostic macros and their code are removed from the tree (ADR-0084's note of 2026-10-31); the P3 mutant's
#  anchor, which named D10's crumb after the hook call, is anchored on the loop's own text instead. The rows are unchanged.]
#   F    AM_CORES, AM_CORES_FLIP, AM_CORES_FLIP_CUT   - the flip core with the cut (the F image, the default flip of the freeze)
#   M    AM_CORES, AM_CORES_FLIP                      - the flip core without the cut (G, M)
#   CAL  AM_CORES_FLIP, AM_CORES_FLIP_CAL             - the calibration image
#   C    AM_CORES                                     - the cores image without the flip core (R0543's shipped image)
#   OFF  (none)                                       - every image without the cores
# Rows:
#   P1 in F: am_fb_rpi4_fc_publish_closing calls fb_clean_lines_nohook and never fb_clean_lines
#   P2 in F: fb_clean_lines_nohook exists once; its body names no hook (no identifier containing "hook") and calls nothing (the only "name(" in
#      it are `for` and the `__asm__ volatile` statements)
#   P3 in every view: fb_clean_lines exists once and calls g_wait_hook exactly once
#   P4 in every view: fb_clean_lines is called from am_fb_rpi4_init and am_fb_rpi4_flip, once each, and from nothing else outside
#      am_fb_rpi4_fc_publish_closing; in F fb_clean_lines_nohook has exactly one call site, in am_fb_rpi4_fc_publish_closing
#   P5 in M, CAL, C and OFF (the images without the cut): fb_clean_lines_nohook does not exist, and am_fb_rpi4_fc_publish_closing (where the view
#      has it: M and CAL) calls fb_clean_lines - the hook kept
#   P6 in every view: g_wait_hook is called at exactly three sites, fb_clean_lines (one) and mbox_call (two: its two spins); the guarded form
#      `if (g_wait_hook != NULL)` precedes each
#   --selftest   eight mutants, each in a scratch copy of am_fb_rpi4.c, each must fail its own row (other rows it also fails are named):
#                the publication calls fb_clean_lines again (P1); a hook call planted in the no-hook loop (P2); a call to fb_clean_lines planted in
#                the no-hook loop (P2); fb_clean_lines loses its hook call (P3); am_fb_rpi4_init's clean switched to the no-hook clean (P4);
#                am_fb_rpi4_flip's clean switched to it (P4); the guard widened from AM_CORES_FLIP_CUT to AM_CORES_FLIP (P5); mbox_call's first
#                spin loses its hook (P6)
# Usage: bash check_publish_clean.sh [--selftest]     exit 0 iff every row (and, with --selftest, every mutant) behaves. Scratch under TMPDIR
#        (a copy of one source file per mutant), removed on exit. Not in `verify` (release-local, as part B's checks: open item OB-5). [R0546 Gate 5: registered in `verify` at the freeze.]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
SELF=0; [ "${1:-}" = "--selftest" ] && SELF=1
python3 -I -B - "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" "${SELF}" <<'PY'
import os, re, sys, shutil, tempfile
SRC, SELF = sys.argv[1], sys.argv[2] == "1"
VIEWS = {"F": {"AM_CORES", "AM_CORES_FLIP", "AM_CORES_FLIP_CUT"}, "M": {"AM_CORES", "AM_CORES_FLIP"}, "CAL": {"AM_CORES_FLIP", "AM_CORES_FLIP_CAL"},
         "C": {"AM_CORES"}, "OFF": set()}
ORDERV = ["F", "M", "CAL", "C", "OFF"]
RESOLVED = re.compile(r"(?:^|[^A-Za-z0-9_])(AM_CORES\w*)\b")

class Die(Exception): pass

def evaluate(kw, rest, macros):
    e = re.sub(r"//.*$", "", rest); e = re.sub(r"/\*.*?\*/", "", e).strip()
    if kw in ("ifdef", "ifndef"):
        if not re.fullmatch(r"\w+", e): raise Die("'#%s %s' is not a single macro" % (kw, rest.strip()))
        d = e in macros
        return d if kw == "ifdef" else not d
    e = re.sub(r"\bdefined\s*\(\s*(\w+)\s*\)|\bdefined\s+(\w+)", lambda m: " 1 " if (m.group(1) or m.group(2)) in macros else " 0 ", e)
    if not re.fullmatch(r"[01\s!&|()]*", e): raise Die("cannot evaluate '#%s %s'" % (kw, rest.strip()))
    return bool(eval(e.replace("&&", " and ").replace("||", " or ").replace("!", " not ")))

def view(text, macros):
    out, st, act = [], [], True
    for l in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw, rest = m.group(1), m.group(2)
            if kw in ("if", "ifdef", "ifndef"):
                if RESOLVED.search(rest):
                    c = evaluate(kw, rest, macros); st.append(["r", act, c, act and c]); act = act and c; out.append(""); continue
                st.append(["o", act]); out.append(l if act else ""); continue
            if kw in ("elif", "else"):
                if not st: raise Die("an #%s with no open conditional" % kw)
                f = st[-1]
                if f[0] == "r":
                    if kw == "else": f[3] = f[1] and not f[2]; f[2] = True
                    else:
                        if not RESOLVED.search(rest): raise Die("an #elif that names no resolved macro inside a resolved conditional")
                        c = evaluate("if", rest, macros); f[3] = f[1] and not f[2] and c; f[2] = f[2] or c
                    act = f[3]; out.append(""); continue
                out.append(l if f[1] else ""); continue
            if kw == "endif":
                if not st: raise Die("an #endif with no open conditional")
                f = st.pop(); act = f[1]; out.append("" if f[0] == "r" else (l if f[1] else "")); continue
        out.append(l if act else "")
    if st: raise Die("unbalanced conditionals")
    return "\n".join(out)

def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    s = re.sub(r'"(\\.|[^"\\\n])*"', '""', s)
    return re.sub(r"^[ \t]*#[^\n]*", "", s, flags=re.M)

def funcs(code):
    out, depth, name, start = {}, 0, None, 0
    for m in re.finditer(r"[{}]", code):
        pos = m.start()
        if m.group() == "{":
            if depth == 0:
                head = code[max(code.rfind(";", 0, pos), code.rfind("}", 0, pos)) + 1:pos]
                mm = re.findall(r"([A-Za-z_]\w*)\s*\(", head)
                name = mm[-1] if mm and not re.match(r"\s*(typedef|struct|union|enum)\b[^()]*$", head) and "=" not in head else None
                if name in ("if", "for", "while", "switch"): name = None
                start = pos
            depth += 1
        else:
            depth -= 1
            if depth == 0 and name:
                out.setdefault(name, []).append(code[start:pos + 1]); name = None
    return out

def calls(body, fn):
    return len(re.findall(r"\b%s\s*\(" % re.escape(fn), body))

def rows(path):
    raw = open(path, encoding="utf-8", errors="replace").read()
    V = {v: funcs(strip(view(raw, VIEWS[v]))) for v in ORDERV}
    R = {k: [] for k in ("P1", "P2", "P3", "P4", "P5", "P6")}
    one = lambda fs, n: fs.get(n, [None])[0] if len(fs.get(n, [])) == 1 else None
    # P1, P2 (view F)
    F = V["F"]; pub = one(F, "am_fb_rpi4_fc_publish_closing"); nh = one(F, "fb_clean_lines_nohook")
    if pub is None: R["P1"].append("F: am_fb_rpi4_fc_publish_closing not found exactly once")
    else:
        if calls(pub, "fb_clean_lines_nohook") < 1: R["P1"].append("F: the publication does not call fb_clean_lines_nohook")
        if calls(pub, "fb_clean_lines") != 0: R["P1"].append("F: the publication calls fb_clean_lines (%d)" % calls(pub, "fb_clean_lines"))
    if nh is None: R["P2"].append("F: fb_clean_lines_nohook not found exactly once")
    else:
        if re.search(r"hook", nh): R["P2"].append("F: fb_clean_lines_nohook names a hook")
        other = [c for c in re.findall(r"\b([A-Za-z_]\w*)\s*\(", nh) if c not in ("for", "__asm__", "volatile")]
        if other: R["P2"].append("F: fb_clean_lines_nohook calls %s" % sorted(set(other)))
    for v in ORDERV:
        fs = V[v]; cl = one(fs, "fb_clean_lines")
        # P3
        if cl is None: R["P3"].append("%s: fb_clean_lines not found exactly once" % v)
        elif calls(cl, "g_wait_hook") != 1: R["P3"].append("%s: fb_clean_lines calls g_wait_hook %d time(s), not 1" % (v, calls(cl, "g_wait_hook")))
        # P4
        sites = {n: sum(calls(b, "fb_clean_lines") for b in bs) for n, bs in fs.items()}
        sites = {n: c for n, c in sites.items() if c and n != "am_fb_rpi4_fc_publish_closing"}
        if sites != {"am_fb_rpi4_init": 1, "am_fb_rpi4_flip": 1}: R["P4"].append("%s: fb_clean_lines is called from %s, not am_fb_rpi4_init and am_fb_rpi4_flip once each" % (v, sites))
        nsites = {n: sum(calls(b, "fb_clean_lines_nohook") for b in bs) for n, bs in fs.items()}
        nsites = {n: c for n, c in nsites.items() if c}
        if v == "F" and nsites != {"am_fb_rpi4_fc_publish_closing": 1}: R["P4"].append("F: fb_clean_lines_nohook is called from %s, not the publication alone, once" % nsites)
        # P5
        if v != "F":
            if "fb_clean_lines_nohook" in fs or nsites: R["P5"].append("%s: fb_clean_lines_nohook exists or is called in an image without the cut" % v)
            p = fs.get("am_fb_rpi4_fc_publish_closing")
            if p is not None and (len(p) != 1 or calls(p[0], "fb_clean_lines") != 1): R["P5"].append("%s: the publication does not call fb_clean_lines (the hook kept)" % v)
            if v in ("M", "CAL") and p is None: R["P5"].append("%s: am_fb_rpi4_fc_publish_closing missing from a flip view" % v)
        # P6
        hs = {n: sum(calls(b, "g_wait_hook") for b in bs) for n, bs in fs.items()}
        hs = {n: c for n, c in hs.items() if c}
        if hs != {"fb_clean_lines": 1, "mbox_call": 2}: R["P6"].append("%s: g_wait_hook is called at %s, not fb_clean_lines (1) and mbox_call (2)" % (v, hs))
        guarded = sum(len(re.findall(r"if\s*\(\s*g_wait_hook\s*!=\s*NULL\s*\)\s*\{\s*g_wait_hook\s*\(", b)) for bs in fs.values() for b in bs)
        if guarded != 3: R["P6"].append("%s: %d guarded hook call(s), not 3" % (v, guarded))
    return R

TITLE = {"P1": "F: the publication's clean is fb_clean_lines_nohook, never fb_clean_lines",
         "P2": "F: fb_clean_lines_nohook names no hook and calls nothing",
         "P3": "every view: fb_clean_lines calls g_wait_hook once (the hook kept for its callers)",
         "P4": "every view: fb_clean_lines' callers are am_fb_rpi4_init and am_fb_rpi4_flip; F: the no-hook clean's one caller is the publication",
         "P5": "M, CAL, C, OFF: no no-hook clean, the publication (M, CAL) calls fb_clean_lines",
         "P6": "every view: g_wait_hook called at fb_clean_lines (1) and mbox_call (2), each guarded"}
ORDER = ["P1", "P2", "P3", "P4", "P5", "P6"]
bad = 0
try: R = rows(SRC)
except Die as e: print("[FAIL] the view evaluator died: %s" % e); sys.exit(1)
print("=== R0546 check_publish_clean.sh: the publication's clean calls no wait hook; every other caller still does (part C, B1-HANG) ===")
for k in ORDER:
    print("  [%s] %s %s%s" % ("FAIL" if R[k] else "PASS", k, TITLE[k], (": " + "; ".join(R[k][:3])) if R[k] else ""))
    bad += bool(R[k])
if SELF:
    def edit(p, old, new):
        s = open(p, encoding="utf-8").read(); assert old in s, old[:70]; open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
    NOHOOK_LOOP = "    for (; p < end; p += g_clean_stride) {\n        __asm__ volatile(\"dc cvac, %0\" :: \"r\"(p) : \"memory\");\n    }\n    __asm__ volatile(\"dsb sy\" ::: \"memory\");\n}\n#endif"
    MUT = [
        ("the publication calls fb_clean_lines again", "P1", lambda p: edit(p, "        fb_clean_lines_nohook((uintptr_t)fb->base   /* R0546 part C", "        fb_clean_lines((uintptr_t)fb->base   /* R0546 part C")),
        ("a hook call planted in the no-hook loop", "P2", lambda p: edit(p, NOHOOK_LOOP, NOHOOK_LOOP.replace("\"memory\");\n    }\n", "\"memory\");\n        if (g_wait_hook != NULL) {\n            g_wait_hook(g_wait_hook_ctx);\n        }\n    }\n", 1))),
        ("a call to fb_clean_lines planted in the no-hook loop", "P2", lambda p: edit(p, NOHOOK_LOOP, NOHOOK_LOOP.replace("\"memory\");\n    }\n", "\"memory\");\n        fb_clean_lines(p, 0u);\n    }\n", 1))),
        ("fb_clean_lines loses its hook call", "P3", lambda p: edit(p, "            since_wait = 0u;\n            if (g_wait_hook != NULL) {\n                g_wait_hook(g_wait_hook_ctx);\n            }\n        }",
                                                                 "            since_wait = 0u;\n            (void)0;\n        }")),   # [R0546 Gate 5: anchored without D10's crumbs, removed at the freeze]
        ("am_fb_rpi4_init's clean switched to the no-hook clean", "P4", lambda p: edit(p, "        fb_clean_lines((uintptr_t)fb->base, zero_len);", "        fb_clean_lines_nohook((uintptr_t)fb->base, zero_len);")),
        ("am_fb_rpi4_flip's clean switched to the no-hook clean", "P4", lambda p: edit(p, "    fb_clean_lines((uintptr_t)fb->base + back_off,", "    fb_clean_lines_nohook((uintptr_t)fb->base + back_off,")),
        ("the guard widened from AM_CORES_FLIP_CUT to AM_CORES_FLIP", "P5", lambda p: (edit(p, "#ifdef AM_CORES_FLIP_CUT\n/*\n * R0546 Gate 3 part C", "#ifdef AM_CORES_FLIP\n/*\n * R0546 Gate 3 part C"),
                                                                                       edit(p, "#ifdef AM_CORES_FLIP_CUT\n        fb_clean_lines_nohook(", "#ifdef AM_CORES_FLIP\n        fb_clean_lines_nohook("))),
        ("mbox_call's first spin loses its hook", "P6", lambda p: edit(p, "            g_wait_hook(g_wait_hook_ctx);   /* R0447 boot 10: feed the audio FIFO while spinning */", "            (void)0;")),
    ]
    for name, row, mut in MUT:
        t = tempfile.mkdtemp(prefix="r0546_pubclean.")
        try:
            p = os.path.join(t, "am_fb_rpi4.c"); shutil.copyfile(SRC, p)
            try: mut(p)
            except AssertionError as e: print("  [FAIL] selftest cannot plant '%s': %s" % (name, e)); bad += 1; continue
            try: RR = rows(p)
            except Die as e: print("  [FAIL] selftest '%s': the evaluator died: %s" % (name, e)); bad += 1; continue
            failed = [k for k in ORDER if RR[k]]
            ok = row in failed
            print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, row, ("" if failed == [row] else " (rows failing: %s)" % failed)))
            bad += not ok
        finally:
            shutil.rmtree(t, ignore_errors=True)
print("check_publish_clean: %s" % ("every row as declared" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
