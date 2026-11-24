#!/usr/bin/env bash
#
# check_xd_hunks.sh - R0570's RELEASE-LOCAL hunk check (specs/external_drives_machine.txt 12.10; ADR-0091 D3.1, D9, Scope): every change
# of this release under src/machine, include/aminds and tools/refexport is inside #ifdef AM_EXT_DRIVES (with #else keeping the base's text),
# and the only src/hal/ change is the one option and its definition block in src/hal/rpi4/CMakeLists.txt. It guards THE RELEASE'S DIFF, not
# the tree, so it is RETIRED at the freeze (its registration and its verify line removed in the freeze commit).
#
#   H1 for every file the diff against the base touches under src/machine, include/aminds, tools/refexport: the file with its AM_EXT_DRIVES
#      regions resolved OFF (the #ifdef AM_EXT_DRIVES bodies dropped, their #else kept; #ifndef AM_EXT_DRIVES bodies kept, their #else
#      dropped; directives nested inside follow their region), comments stripped (cc -fpreprocessed -dD -E) and blank lines dropped, is the
#      base file's comment-stripped text: comment edits are allowed, code edits only inside the XD regions;
#   H2 each branch of every AM_EXT_DRIVES region is brace-balanced on its own (comment-stripped text): a branch that opens what the other
#      closes is how a text parser loses a function (found twice at Gate 3, recorded in docs/gate3_record.txt);
#   H3 under src/hal only src/hal/rpi4/CMakeLists.txt differs from the base, by ADDED lines only, contiguous, which are the option
#      AMINDS_EXT_DRIVES (OFF) and `if(AMINDS_EXT_DRIVES) add_compile_definitions(AM_EXT_DRIVES=1) endif()` with their comments; and the name
#      AM_EXT_DRIVES occurs nowhere else under src/hal.
# The base is main at R0570's Gate 3, 74e5a65c (R0570_BASE overrides). No ROM, no ADF, no build.
# Usage: bash check_xd_hunks.sh [repo-root]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
BASE="${R0570_BASE:-74e5a65c}"
echo "=== R0570 check_xd_hunks.sh: the release's diff against ${BASE} (${ROOT}) ==="
git -C "${ROOT}" rev-parse --verify -q "${BASE}^{commit}" > /dev/null || { echo "  [FAIL] the base ${BASE} is not in the repository at ${ROOT}"; exit 1; }
python3 -I -B - "${ROOT}" "${BASE}" <<'PY'
import os, re, subprocess, sys
root, base = sys.argv[1], sys.argv[2]
fails = 0
def ok(m): print("  [PASS] " + m)
def bad(m):
    global fails; fails += 1; print("  [FAIL] " + m)
def strip(text):
    r = subprocess.run(["cc", "-x", "c", "-fpreprocessed", "-dD", "-E", "-"], input=text.encode(), capture_output=True)
    if r.returncode != 0 or not r.stdout.strip():
        raise SystemExit("  [FAIL] the comment stripper failed - reported as failed, not skipped")
    return [l.rstrip() for l in r.stdout.decode(errors="replace").split("\n") if not re.match(r"^# \d+ ", l)]
def resolve_off(lines):
    """the AM_EXT_DRIVES regions resolved OFF; returns (kept lines, [(branch-text, where)])."""
    out, st, branches = [], [], []
    for n, l in enumerate(lines, 1):
        s = l.strip()
        m = re.match(r"#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)$", s)
        keep_parent = all(k for _, k, _ in st)
        if m:
            d, arg = m.group(1), m.group(2).strip()
            if d in ("ifdef", "ifndef") and arg == "AM_EXT_DRIVES":
                st.append(("xd", d == "ifndef", [n, []])); continue
            if d in ("if", "ifdef", "ifndef"):
                st.append(("o", True, None))
                if keep_parent: out.append(l)
                continue
            if d == "else" and st and st[-1][0] == "xd":
                k, kept, rec = st.pop()
                branches.append(("".join(rec[1]), "line %d" % rec[0]))
                st.append(("xd", not kept, [n, []])); continue
            if d == "endif" and st:
                k, kept, rec = st.pop()
                if k == "xd":
                    branches.append(("".join(rec[1]), "line %d" % rec[0])); continue
                if keep_parent or all(x for _, x, _ in st): out.append(l)
                continue
        for k, kept, rec in st:
            if k == "xd": rec[1].append(l + "\n")
        if keep_parent: out.append(l)
    return out, branches
names = subprocess.run(["git", "-C", root, "diff", "--name-only", base, "--", "src/machine", "include/aminds", "tools/refexport"],
                       capture_output=True, text=True).stdout.split()
names += subprocess.run(["git", "-C", root, "ls-files", "--others", "--exclude-standard", "--", "src/machine", "include/aminds", "tools/refexport"],
                        capture_output=True, text=True).stdout.split()
if not names:
    bad("H1: no file under src/machine, include/aminds or tools/refexport differs from %s - the release's code is not in this tree" % base)
nbr = 0
for p in sorted(set(names)):
    cur = open(os.path.join(root, p), encoding="utf-8", errors="replace").read()
    b = subprocess.run(["git", "-C", root, "show", "%s:%s" % (base, p)], capture_output=True)
    if b.returncode != 0:
        bad("H1 %s: a NEW file (the release adds none under these trees)" % p); continue
    off, branches = resolve_off(strip(cur))
    want = [l for l in strip(b.stdout.decode(errors="replace")) if l.strip()]
    got = [l for l in off if l.strip()]
    if got == want:
        ok("H1 %s: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (%d code lines)" % (p, len(want)))
    else:
        i = next((k for k in range(min(len(got), len(want))) if got[k] != want[k]), min(len(got), len(want)))
        bad("H1 %s: differs from the base outside the XD regions at code line %d: %r vs base %r" % (p, i + 1, got[i] if i < len(got) else None, want[i] if i < len(want) else None))
    for txt, where in branches:
        nbr += 1
        if txt.count("{") != txt.count("}"):
            bad("H2 %s: the AM_EXT_DRIVES branch at %s opens %d and closes %d braces" % (p, where, txt.count("{"), txt.count("}")))
if nbr:
    ok("H2 every AM_EXT_DRIVES branch checked (%d) is brace-balanced on its own, or a failure is listed above" % nbr) if fails == 0 else None
hal = subprocess.run(["git", "-C", root, "diff", "--name-only", base, "--", "src/hal"], capture_output=True, text=True).stdout.split()
hal += subprocess.run(["git", "-C", root, "ls-files", "--others", "--exclude-standard", "--", "src/hal"], capture_output=True, text=True).stdout.split()
if hal != ["src/hal/rpi4/CMakeLists.txt"]:
    bad("H3: src/hal files differing from the base: %s (want src/hal/rpi4/CMakeLists.txt alone)" % hal)
else:
    d = subprocess.run(["git", "-C", root, "diff", "-U0", base, "--", "src/hal/rpi4/CMakeLists.txt"], capture_output=True, text=True).stdout
    rem = [l for l in d.split("\n") if l.startswith("-") and not l.startswith("---")]
    hunks = [l for l in d.split("\n") if l.startswith("@@")]
    add = [l[1:] for l in d.split("\n") if l.startswith("+") and not l.startswith("+++")]
    code = [l.strip() for l in add if l.strip() and not l.strip().startswith("#")]
    want = ['option(AMINDS_EXT_DRIVES "R0570 (ADR-0091 D3.4): DF1-DF3 as machine profiles in the machine (AM_EXT_DRIVES on every unit); OFF = byte-identical images" OFF)',
            "if(AMINDS_EXT_DRIVES)", "add_compile_definitions(AM_EXT_DRIVES=1)", "endif()"]
    if not rem and len(hunks) == 1 and code == want:
        ok("H3 src/hal/rpi4/CMakeLists.txt differs from the base by ONE hunk of %d added lines: the option AMINDS_EXT_DRIVES (OFF) and its definition block, nothing removed" % len(add))
    else:
        bad("H3 src/hal/rpi4/CMakeLists.txt's diff: %d removed line(s), %d hunk(s), code lines %r" % (len(rem), len(hunks), code))
    hits = []
    for dp, dn, fn in os.walk(os.path.join(root, "src/hal")):
        for f in fn:
            q = os.path.join(dp, f)
            try:
                if "AM_EXT_DRIVES" in open(q, encoding="utf-8", errors="replace").read() and os.path.relpath(q, root) != "src/hal/rpi4/CMakeLists.txt":
                    hits.append(os.path.relpath(q, root))
            except OSError:
                pass
    if hits: bad("H3: AM_EXT_DRIVES named under src/hal outside the board CMakeLists: %s" % hits)
    else: ok("H3 AM_EXT_DRIVES is named under src/hal only in src/hal/rpi4/CMakeLists.txt")
print("R0570 HUNKS: %s" % ("PASS" if fails == 0 else "FAIL (%d)" % fails))
sys.exit(1 if fails else 0)
PY
