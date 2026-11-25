#!/usr/bin/env python3
# xd_off_view.py - R0571 (ADR-0092 D10.1; specs/external_drives_board.txt 1.1): THE OFF VIEW of a C, header or CMake-free text: every
# conditional whose directive is exactly `#ifdef AM_EXT_DRIVES` or `#ifndef AM_EXT_DRIVES` resolved with the option UNDEFINED, its taken
# branch kept without the directive lines, every other line byte for byte. Spec 1.1 ("every src/hal/ line added or changed is inside
# #ifdef AM_EXT_DRIVES, with #else keeping today's text") is then the statement that the OFF view of each edited file IS its base text.
#   xd_off_view.py FILE            prints the OFF view
#   xd_off_view.py --check BASE PATH...   for each PATH, its OFF view equals the OFF view of `git show BASE:PATH` (which is the base's text
#                                         where the base has no AM_EXT_DRIVES arm); a new file is reported with its code line count
import os, re, subprocess, sys
def off(text):
    out, st, act = [], [], True
    for l in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw, rest = m.group(1), re.sub(r"/\*.*?\*/|//.*$", "", m.group(2)).strip()
            if kw in ("ifdef", "ifndef") and rest == "AM_EXT_DRIVES":
                c = (kw == "ifndef"); st.append(["x", act, c]); act = act and c; continue
            if kw in ("if", "ifdef", "ifndef"):
                st.append(["o", act]); 
                if act: out.append(l)
                continue
            if kw in ("else", "elif") and st and st[-1][0] == "x":
                if kw == "elif": raise SystemExit("an #elif inside an AM_EXT_DRIVES conditional")
                st[-1][2] = not st[-1][2]; act = st[-1][1] and st[-1][2]; continue
            if kw == "endif" and st:
                f = st.pop()
                if f[0] == "x": act = f[1]; continue
                if f[1]: out.append(l)
                continue
            if act: out.append(l)
            continue
        if act: out.append(l)
    if st: raise SystemExit("unbalanced conditionals")
    return "\n".join(out)
if len(sys.argv) >= 2 and sys.argv[1] == "--check":
    base, bad = sys.argv[2], 0
    for p in sys.argv[3:]:
        # XDOFF_GIT names the repository holding BASE when PATH's tree has none (the mutation runner's scratch copy)
        g = os.environ.get("XDOFF_GIT")
        r = subprocess.run((["git", "-C", g] if g else ["git"]) + ["show", "%s:%s" % (base, p)], capture_output=True)
        now = off(open(p, encoding="utf-8").read())
        if r.returncode != 0:
            code = [l for l in now.split("\n") if l.strip() and not l.strip().startswith(("/*", "*", "//"))]
            print("  [%s] %s is new; its OFF view holds %d code line(s)" % ("PASS" if not code else "INFO", p, len(code)))
            continue
        same = now == off(r.stdout.decode("utf-8"))   # the base's own OFF view (R0570's arms are AM_EXT_DRIVES too)
        print("  [%s] %s: the OFF view %s the base's OFF view" % ("PASS" if same else "FAIL", p, "is" if same else "is NOT"))
        bad += 0 if same else 1
    sys.exit(1 if bad else 0)
print(off(open(sys.argv[1], encoding="utf-8").read()), end="")
