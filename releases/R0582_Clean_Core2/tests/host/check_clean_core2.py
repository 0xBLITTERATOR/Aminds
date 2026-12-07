#!/usr/bin/env python3
"""check_clean_core2.py - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule "L1: parte
appena pulito (Recommended)"; specs/clean_core2.md revision 3: CC-3.1, CC-4.1, CC-4.3, CC-4.5, CC-7.1, CC-7.3, CC-8.5, CC-9.5, CC-11, CC-15.3 T-PUBLISH,
CC-15.8 T-GRAMMAR / T-BOOT). Model in force: Opus 5.5. WRITTEN BEFORE THE CODE: run RED against the unchanged tree.

THE SOURCE STRUCTURE OF THE CLEAN ON CORE 2, read in src/hal/rpi4 (functions located by their definitions, comments stripped before every match):
  K1  T-PUBLISH (CC-3.1, CC-15.3, M-PUB): am_fb_rpi4_fc_publish_closing holds NO clean - no call of fb_clean_lines*, no "dc " instruction, no c0p_begin /
      c0p_end bracket (CC-9.5) - and exactly ONE "dsb sy", BEFORE the stamp's "mrs %0, cntpct_el0", and fc0_publish AFTER the stamp.
  K2  fb_clean_lines_nohook exists nowhere under src/hal/rpi4 (removed, A-4.D1); fb_clean_lines keeps its two callers (init's clear, am_fb_rpi4_flip).
  K3  the accessor (CC-7.1 [r2, N-2]): am_fb_rpi4_clean_stride defined in am_fb_rpi4.c returning g_clean_stride, declared in am_fb_rpi4.h; both under
      AM_CORES_FLIP.
  K4  the ctl filling (CC-7.1 [r2, N-3], CC-7.4): fc_start calls fc_ctl_fill_clean with (uint64_t)(uintptr_t)g_fb.base, am_fb_rpi4_clean_rows(&g_fb) x
      g_fb.pitch, am_fb_rpi4_clean_stride(), g_fb.height, g_fb.pitch and g_fb.fc_nbuf, BEFORE the release-store of c->start; a 0 prints "refused (clean
      range)" and returns before the start (the not-started path); fc_start prints the boot line "[R0582] picture clean: core 2, rule L1, base=0x" ...
      ", len=" ... ", stride=" ... (CC-11.2) from ctl's words, after the start.
  K5  the status keys (CC-11.1, CC-15.12 row 9): fc_status prints " fcl=" from FS_CLN_LATE and " fcmax=" from FS_CLN_MAX, after " fph=" and before " fskew=";
      the key order in fc_status equals tests/check_flip_log_grammar.sh's KEYS_R0582 order (T-GRAMMAR: the printer and the grammar agree).
  K6  the span watch (CC-7.3): fc_field prints "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted" once, on
      FS_STATE == FC_STATE_SPAN_FAULT; FS_FMIS is not read there for it.
  K7  the worker's spin (CC-4.1, CC-4.5): in the product loop the spin's pass begins "t = fw_now(); if ((int64_t)(t - next) >= 0) break;" (the target check
      FIRST), and fc2_clean_next / fw_clean / fc2_clean_mark come AFTER the window's publication in the same pass.
  K8  the take (CC-4.3, CC-7.3): fc2_take_read_l1 is the product loop's take (fc2_take_read is not called there); an FC_REFUSED take is committed and posts
      nothing and touches no fmis (M-SPANFMIS); in the taken branch fw_clean precedes fc2_commit, which precedes fw_post.
  K9  fw_publish writes FS_CLN_LATE and FS_CLN_MAX from the clean's accounting and FS_STATE as FC_STATE_SPAN_FAULT when the fault is set; the window's
      maximum is reset beside fw_win_reset (fc2_clean_win_reset) in the product's window publication.
  K10 the rule built is L1 alone (CC-8.5): no fc2_take_read_cleaned, no gmax, no guard; the boot line says "rule L1".
Usage:  python3 -I -B check_clean_core2.py [--src DIR] [--grammar FILE]     exit 0 iff every rule holds
        python3 -I -B check_clean_core2.py --selftest                        each mutant (planted on a copy of the sources in memory) fails its named set of
                                                                             rules and no other (one rule each, except the planted third fb_clean_lines call:
                                                                             K1 and K2's call count)
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
SRC = os.path.join(ROOT, "src", "hal", "rpi4")
GRAMMAR = os.path.join(ROOT, "tests", "check_flip_log_grammar.sh")
FILES = ("am_fb_rpi4.c", "am_fb_rpi4.h", "main.c", "smp_flip_worker_main.c", "smp_flip_cells.h")
SPAN_WARN = "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted"
BOOT = "[R0582] picture clean: core 2, rule L1, base=0x"


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S)
    return re.sub(r"//[^\n]*", "", s)


def body(src, name):
    """the text of the function `name`'s definition (from its name to its matching brace), or None"""
    m = re.search(r"^[A-Za-z_][^;{}\n]*?\b%s\s*\([^;{]*\)\s*\{" % re.escape(name), src, re.M)
    if not m:
        return None
    i, depth = m.end() - 1, 0
    for j in range(i, len(src)):
        if src[j] == "{":
            depth += 1
        elif src[j] == "}":
            depth -= 1
            if depth == 0:
                return src[m.start():j + 1]
    return None


def grammar_keys(text):
    """the grammar's r0582 field order: KEYS' names with KEYS_R0582's inserted ones after the named anchor (tests/check_flip_log_grammar.sh)"""
    k = re.search(r"^KEYS = \[(.*?)\]\n", text, re.S | re.M)
    a = re.search(r'^_i = \[k for k, _ in KEYS\]\.index\("(\w+)"\) \+ 1$', text, re.M)
    m = re.search(r"^KEYS_R0582 = KEYS\[:_i\] \+ \[(.*?)\] \+ KEYS\[_i:\]", text, re.M)
    if not (k and a and m):
        return None
    base = re.findall(r'\("([A-Za-z_]+)"', k.group(1))
    if a.group(1) not in base:
        return None
    i = base.index(a.group(1)) + 1
    return base[:i] + re.findall(r'\("([A-Za-z_]+)"', m.group(1)) + base[i:]


def check(srcs, gtext):
    v = {k: [] for k in ("K1", "K2", "K3", "K4", "K5", "K6", "K7", "K8", "K9", "K10")}
    fb, fbh, mn, wk, ce = (strip_comments(srcs[f]) for f in FILES)
    # K1
    p = body(fb, "am_fb_rpi4_fc_publish_closing")
    if p is None:
        v["K1"].append("am_fb_rpi4_fc_publish_closing not found")
    else:
        if re.search(r"\bfb_clean_lines\w*\s*\(", p):
            v["K1"].append("the publication calls a fb_clean_lines* clean")
        if re.search(r'"\s*dc\s', p) or re.search(r"\\tdc\s", p):
            v["K1"].append("the publication holds a dc instruction")
        if re.search(r"\bc0p_(begin|end)\s*\(", p):
            v["K1"].append("the publication holds a c0p bracket (CC-9.5)")
        ds = [m.start() for m in re.finditer(r"dsb sy", p)]
        st = p.find("mrs %0, cntpct_el0")
        pu = p.find("fc0_publish(")
        if len(ds) != 1:
            v["K1"].append("%d 'dsb sy' in the publication, want exactly 1" % len(ds))
        elif st < 0 or ds[0] > st:
            v["K1"].append("the dsb sy does not precede the stamp")
        if pu < 0 or (st >= 0 and pu < st):
            v["K1"].append("fc0_publish does not follow the stamp")
    # K2
    for f in FILES:
        if re.search(r"\bfb_clean_lines_nohook\b", strip_comments(srcs[f])):
            v["K2"].append("fb_clean_lines_nohook named in %s" % f)
    calls = [m.start() for m in re.finditer(r"\bfb_clean_lines\s*\(", fb)]
    defs = 1 if re.search(r"static void fb_clean_lines\s*\(", fb) else 0
    if len(calls) - defs != 2:
        v["K2"].append("fb_clean_lines has %d call(s), want 2 (init's clear, am_fb_rpi4_flip)" % (len(calls) - defs))
    # K3
    a = body(fb, "am_fb_rpi4_clean_stride")
    if a is None or not re.search(r"return\s+g_clean_stride\s*;", a):
        v["K3"].append("am_fb_rpi4_clean_stride does not return g_clean_stride")
    if not re.search(r"uint32_t\s+am_fb_rpi4_clean_stride\s*\(\s*void\s*\)\s*;", fbh):
        v["K3"].append("am_fb_rpi4_clean_stride not declared in am_fb_rpi4.h")
    # K4
    s = body(mn, "fc_start")
    if s is None:
        v["K4"].append("fc_start not found")
    else:
        fl = re.search(r"fc_ctl_fill_clean\s*\(\s*c\s*,\s*\(uint64_t\)\(uintptr_t\)g_fb\.base\s*,\s*\(uint64_t\)am_fb_rpi4_clean_rows\(&g_fb\)\s*\*\s*g_fb\.pitch\s*,"
                       r"\s*am_fb_rpi4_clean_stride\(\)\s*,\s*g_fb\.height\s*,\s*g_fb\.pitch\s*,\s*g_fb\.fc_nbuf\s*\)", s)
        stt = s.find("atomic_store_explicit(&c->start")
        if not fl:
            v["K4"].append("fc_start does not fill the clean's words through fc_ctl_fill_clean with the driver's base, clean_rows x pitch and stride")
        elif stt < 0 or fl.start() > stt:
            v["K4"].append("the filling does not precede the start")
        rf = s.find('"refused (clean range)')
        if rf < 0 or (fl and rf < fl.start()) or (stt >= 0 and rf > stt):
            v["K4"].append("no 'refused (clean range)' path between the filling and the start")
        bl = s.find('"' + BOOT + '"')
        if bl < 0 or (stt >= 0 and bl < stt):
            v["K4"].append("the boot line %r is not printed after the start" % BOOT)
        else:
            tail = s[bl:]
            for frag, word in (('", len="', "c->clean_len"), ('", stride="', "c->clean_stride")):
                q = tail.find(frag)
                if q < 0 or word not in tail[q:q + 120]:
                    v["K4"].append("the boot line's %s is not printed from %s" % (frag.strip('",= '), word))
            if "put_hex64(c->fb_base)" not in tail[:200]:
                v["K4"].append("the boot line's base is not printed from c->fb_base")
    # K5
    st = body(mn, "fc_status")
    if st is None:
        v["K5"].append("fc_status not found")
    else:
        keys = re.findall(r'"[^"]*?\b([A-Za-z_]+)="', st)
        want = grammar_keys(gtext) if gtext is not None else None
        fcl = re.search(r'" fcl="\);\s*put_dec\(v\[FS_CLN_LATE\]\)', st)
        fcm = re.search(r'" fcmax="\);\s*put_dec\(v\[FS_CLN_MAX\]\)', st)
        if not fcl or not fcm:
            v["K5"].append("fcl= / fcmax= not printed from FS_CLN_LATE / FS_CLN_MAX")
        else:
            i_ph, i_sk = st.find('" fph="'), st.find('" fskew="')
            if not (0 <= i_ph < fcl.start() < fcm.start() < i_sk):
                v["K5"].append("fcl= and fcmax= are not between fph= and fskew=")
        if want is None:
            v["K5"].append("the grammar's KEYS_R0582 list not found in %s" % os.path.basename(GRAMMAR))
        else:
            got = [k for k in keys if k in want]
            want = [k for k in want if k in keys]   # the keys printed through a macro (cut=) are not in fc_status's text
            if got != want or "fcl" not in got or "fcmax" not in got:
                v["K5"].append("fc_status's key order %s differs from the grammar's KEYS_R0582 %s" % (got, want))
    # K6
    fd = body(mn, "fc_field")
    if fd is None or ('"' + SPAN_WARN) not in fd or not re.search(r"g_fc_watch\[FS_STATE\]\s*==\s*FC_STATE_SPAN_FAULT", fd):
        v["K6"].append("fc_field does not print %r on FS_STATE == FC_STATE_SPAN_FAULT" % SPAN_WARN)
    # K7 / K8
    mw = body(wk, "smp_flip_worker_main")
    pk = "next = fw_first_after(base, period, phi, fw_now());"      # the product loop's first statement (comments are stripped before the match)
    prod = mw[mw.find(pk):] if mw and pk in mw else ""
    if not prod:
        v["K7"].append("the product loop not found")
    else:
        sp = re.search(r"for \(;;\) \{\s*t = fw_now\(\);\s*if \(\(int64_t\)\(t - next\) >= 0\) break;", prod)
        if not sp:
            v["K7"].append("the spin's pass does not begin with the target check")
        else:
            spin = prod[sp.start():]
            end = spin.find("\n        (void)fc2_release_due(&s2, &S->back, t);")   # the take's release, at the loop body's indentation (the spin has its own)
            spin = spin[:end] if end > 0 else spin
            iw = spin.find("fw_publish(")
            ic, iclean, im = spin.find("fc2_clean_next("), spin.find("fw_clean("), spin.find("fc2_clean_mark(")
            if min(ic, iclean, im) < 0:
                v["K7"].append("the spin lacks the head check, the clean or the mark")
            elif not (0 <= iw < ic < iclean < im):
                v["K7"].append("in the spin the head check, the clean and the mark are not after the window's publication, in that order")
        tk = prod.find("fc2_take_read_l1(")
        if tk < 0 or re.search(r"\bfc2_take_read\s*\(", prod):
            v["K8"].append("the product loop's take is not fc2_take_read_l1 alone")
        else:
            tb = prod[tk:]
            rf = re.search(r"if \(idx == FC_REFUSED\) \{(.*?)\}", tb, re.S)
            if not rf or "fc2_commit(" not in rf.group(1) or "fw_post(" in rf.group(1) or "fmis" in rf.group(1):
                v["K8"].append("the FC_REFUSED take is not a commit alone (no post, no fmis)")
            ic2, ip = tb.find("fc2_commit(&s2, &S->back);", rf.end() if rf else 0), tb.find("fw_post(")
            icl = tb.find("fw_clean(")
            if not (0 <= icl < ic2 < ip):
                v["K8"].append("in the taken branch the order is not fw_clean, fc2_commit, fw_post")
    pb = body(wk, "fw_publish")
    if pb is None or "st->v[FS_CLN_LATE] = k->late" not in pb or "st->v[FS_CLN_MAX] = k->max_us" not in pb \
            or not re.search(r"st->v\[FS_STATE\]\s*=\s*k->span_fault\s*\?\s*FC_STATE_SPAN_FAULT\s*:\s*state", pb):
        v["K9"].append("fw_publish does not write FS_CLN_LATE, FS_CLN_MAX and the span fault's state from the clean's accounting")
    if prod and not re.search(r"fw_win_reset\(&w\);\s*fc2_clean_win_reset\(&k\);", prod):
        v["K9"].append("the product's window reset does not reset the clean's window maximum beside fw_win_reset")
    # K10
    for f in FILES:
        t = strip_comments(srcs[f])
        if re.search(r"\bfc2_take_read_cleaned\b|\bgmax\b", t):
            v["K10"].append("an L2 element (fc2_take_read_cleaned or gmax) in %s" % f)
    if s is not None and BOOT not in s:
        v["K10"].append("the boot line does not say rule L1")
    return v


def load(src):
    return {f: open(os.path.join(src, f), encoding="utf-8").read() for f in FILES}


def report(v):
    bad = [k for k in v if v[k]]
    for k in v:
        print("  [%s] %s%s" % ("FAIL" if v[k] else "PASS", k, (": " + "; ".join(v[k][:3])) if v[k] else ""))
    return bad


def selftest():
    srcs = load(SRC)
    gtext = open(GRAMMAR, encoding="utf-8").read()
    base = check(srcs, gtext)
    bad = 0
    ok = not any(base.values())
    print("  [%s] selftest: the tree passes every rule%s" % ("PASS" if ok else "FAIL", "" if ok else " (%s)" % [k for k in base if base[k]]))
    bad += not ok

    def sub(f, a, b, n=1):
        def m(s):
            t = dict(s)
            if a not in t[f]:
                return None
            t[f] = t[f].replace(a, b, n)
            return t
        return m
    M = [
        ("M-PUB: a fb_clean_lines call planted in the publication (a third call: K2's count too)", sub("am_fb_rpi4.c", "    fc0_publish(&fb->fc, P, stamp);", "    fb_clean_lines((uintptr_t)fb->base, 64u);\n    fc0_publish(&fb->fc, P, stamp);"), {"K1", "K2"}),
        ("M-PUB: a dc cvac planted in the publication", sub("am_fb_rpi4.c", "    fc0_publish(&fb->fc, P, stamp);", "    __asm__ volatile(\"dc cvac, %0\" :: \"r\"(fb->base) : \"memory\");\n    fc0_publish(&fb->fc, P, stamp);"), {"K1"}),
        ("the publication's dsb sy removed", sub("am_fb_rpi4.c", '__asm__ volatile("dsb sy" ::: "memory");   /* R0582', '/* R0582'), {"K1"}),
        ("a c0p bracket planted in the publication", sub("am_fb_rpi4.c", "    fc0_publish(&fb->fc, P, stamp);", "    c0p_end(C0P_CLEAN, 0u);\n    fc0_publish(&fb->fc, P, stamp);"), {"K1"}),
        ("fb_clean_lines_nohook restored (named)", sub("am_fb_rpi4.c", "static void fb_clean_lines(uintptr_t addr, uintptr_t len)", "static void fb_clean_lines_nohook(uintptr_t a, uintptr_t l);\nstatic void fb_clean_lines(uintptr_t addr, uintptr_t len)"), {"K2"}),
        ("the accessor returns a constant", sub("am_fb_rpi4.c", "return g_clean_stride;", "return 64u;"), {"K3"}),
        ("M-FILL: the filling's length height x pitch", sub("main.c", "(uint64_t)am_fb_rpi4_clean_rows(&g_fb) * g_fb.pitch,", "(uint64_t)g_fb.height * g_fb.pitch,"), {"K4"}),
        ("the refusal path removed", sub("main.c", '"refused (clean range)', '"accepted (clean range)'), {"K4"}),
        ("the boot line's len printed from the height", sub("main.c", "put_dec(c->clean_len)", "put_dec((uint64_t)c->height)"), {"K4"}),
        ("M-GRAM: fcmax= dropped", sub("main.c", 'uart0_puts(" fcmax="); put_dec(v[FS_CLN_MAX]);', ""), {"K5"}),
        ("M-GRAM: fcl= and fcmax= reordered", sub("main.c", 'uart0_puts(" fcl="); put_dec(v[FS_CLN_LATE]);\n    uart0_puts(" fcmax="); put_dec(v[FS_CLN_MAX]);',
                                                     'uart0_puts(" fcmax="); put_dec(v[FS_CLN_MAX]);\n    uart0_puts(" fcl="); put_dec(v[FS_CLN_LATE]);'), {"K5"}),
        ("the span watch removed", sub("main.c", "g_fc_watch[FS_STATE] == FC_STATE_SPAN_FAULT", "g_fc_watch[FS_STATE] == 99u"), {"K6"}),
        ("the head check before the target check", sub("smp_flip_worker_main.c", "            t = fw_now();\n            if ((int64_t)(t - next) >= 0) break;",
                                                       "            t = fw_now();\n            fc2_clean_win_reset(&k);\n            if ((int64_t)(t - next) >= 0) break;"), {"K7"}),
        ("M-SPANFMIS: a refused take counted in fmis", sub("smp_flip_worker_main.c", "if (idx == FC_REFUSED) {", "if (idx == FC_REFUSED) {\n            w.fmis++;"), {"K8"}),
        ("M-POST: the post before the clean in the taken branch", sub("smp_flip_worker_main.c", "fw_clean(ca, cl, cstride);\n                fc2_clean_mark(&k, h);",
                                                                       "fc2_clean_mark(&k, h);"), {"K8"}),
        ("the fault not published", sub("smp_flip_worker_main.c", "k->span_fault ? FC_STATE_SPAN_FAULT : state", "state"), {"K9"}),
        ("M-FCMAX0 (structural): fcmax not reset with the window", sub("smp_flip_worker_main.c", "fw_win_reset(&w); fc2_clean_win_reset(&k);", "fw_win_reset(&w);"), {"K9"}),
        ("an L2 guard planted", sub("smp_flip_worker_main.c", "    uint32_t cur, mode, i, refused;", "    uint32_t cur, mode, i, refused; uint64_t gmax = 0u; (void)gmax;"), {"K10"}),
    ]
    for name, f, want in M:
        t = f(srcs)
        if t is None:
            print("  [FAIL] selftest: mutant '%s': its anchor text is not in the tree (the mutant cannot be planted)" % name); bad += 1; continue
        v = check(t, gtext)
        got = {k for k in v if v[k]}
        ok = got == want
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, sorted(want), "" if ok else " (got %s)" % sorted(got)))
        bad += not ok
    gm = gtext.replace('("fcl", D), ("fcmax", D), ', '("fcmax", D), ("fcl", D), ', 1)
    got = {k for k, x in check(srcs, gm).items() if x}
    ok = got == {"K5"} and gm != gtext
    print("  [%s] selftest: the grammar's KEYS_R0582 reordered (fcmax before fcl): the printer disagrees, fails ['K5']%s" % ("PASS" if ok else "FAIL", "" if ok else " (got %s)" % sorted(got)))
    bad += not ok
    print("check_clean_core2 selftest: %s" % ("every case as declared" if not bad else "FAILURES"))
    return 1 if bad else 0


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    src, gram = SRC, GRAMMAR
    if "--src" in argv:
        src = argv[argv.index("--src") + 1]
    if "--grammar" in argv:
        gram = argv[argv.index("--grammar") + 1]
    print("=== R0582 check_clean_core2: the clean on core 2's source structure (%s) ===" % src)
    v = check(load(src), open(gram, encoding="utf-8").read() if os.path.exists(gram) else None)
    bad = report(v)
    print("check_clean_core2: %s" % ("PASS" if not bad else "FAIL (%s)" % ", ".join(bad)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
