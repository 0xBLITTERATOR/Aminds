#!/usr/bin/env bash
# check_config_r0587.sh - R0587 Gate 3, T-AB1 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: emendamento di ADR-0049 (Recommended)" and "a: ratifico (Recommended)";
# specs/spec.md revision 3, AB-1 and section 4). Model in force: Sonnet 5.5.
#   usage: check_config_r0587.sh [config.txt]      the tree's src/hal/rpi4/config.txt, or (with an argument) a DELIVERED folder's config.txt (A7)
#          check_config_r0587.sh --selftest        M0 (the tree's file passes) and the fourteen mutants of spec section 4 (each must fail, and the checks that fail are printed)
#          check_config_r0587.sh --failfirst       the checks run on the BASE's file (main fed1f654): A1, A4, A5 and A6 must FAIL (recorded before the edit)
#   A1 the full-line anchor ^arm_boost=1$ matches exactly once, and no other line begins with arm_boost (no space, no CR, no other value);   A2 force_turbo=1 exactly once;
#   A3 no arm_boost=0, arm_freq*, over_voltage*, initial_turbo, core_freq, gpu_freq, and no [section] filter line (anchored, uncommented, any spacing);
#   A4 the comment block directly above the line names R0587 and ADR-0049 A1, carries the pin "raspberrypi/documentation, commit 20d5b6f5" and the five paths and lines, and
#      every double-quoted string in it is one of the five vendor sentences (verified byte for byte at that pin, 2026-12-13) or one of his two quoted answers - a fixed list, no fetch;
#   A5 arm_boost=1 is after force_turbo=1 and before hdmi_group=1;   A6 against the base: the only differences are the header sentence and the added block, every option line of the base
#      present unchanged;   A7 the delivered form: the first comment line and kernel= aside, A1-A6; exactly one kernel= line, and a first comment line.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE_COMMIT=fed1f654
export TMPDIR="${TMPDIR:-/tmp}"
check() {   # $1 file, $2 base file, $3 delivered (0/1); prints [PASS]/[FAIL] lines with the check ids, returns 0 iff all pass
    python3 -I -B - "$1" "$2" "$3" <<'PY'
import sys, re, difflib
f, b, delivered = sys.argv[1], sys.argv[2], sys.argv[3] == "1"
F = open(f, encoding="utf-8", newline="").read().split("\n"); B = open(b, encoding="utf-8", newline="").read().split("\n")
ok = True
def chk(i, c, msg):
    global ok
    print("  [%s] %s: %s" % ("PASS" if c else "FAIL", i, msg)); ok = ok and c
if delivered:   # A7: the first comment line and kernel= aside
    has_first = bool(F) and F[0].startswith("#") and F[0] != B[0]
    nk = sum(1 for l in F if l.startswith("kernel="))
    chk("A7", has_first and nk == 1, "the delivered form has a first comment line (%s) and exactly one kernel= line (%d)" % (has_first, nk))
    G = F[1:] if has_first else list(F)
    G = ["kernel=kernel8.img" if l.startswith("kernel=") else l for l in G]
else:
    G = list(F)
F = G
# A1
exact = [i for i, l in enumerate(F) if l == "arm_boost=1"]
anyab = [i for i, l in enumerate(F) if re.match(r"^\s*arm_boost", l)]
chk("A1", len(exact) == 1 and len(anyab) == 1, "the full-line anchor ^arm_boost=1$ exactly once, and no other line beginning with arm_boost (%d, %d)" % (len(exact), len(anyab)))
# A2
chk("A2", sum(1 for l in F if l == "force_turbo=1") == 1, "force_turbo=1 exactly once (the R-PO lock)")
# A3
forbid = [r"^\s*arm_boost\s*=\s*0", r"^\s*arm_freq", r"^\s*over_voltage", r"^\s*initial_turbo", r"^\s*core_freq", r"^\s*gpu_freq", r"^\s*\[.*\]"]
hits = [l for l in F if any(re.match(p, l) for p in forbid)]
chk("A3", not hits, "no arm_boost=0, arm_freq*, over_voltage*, initial_turbo, core_freq, gpu_freq, and no [section] filter line (%s)" % (hits[:3] or "none"))
# A4
VENDOR = [
 "This option applies only to later Raspberry Pi 4B revisions, which include two-phase power delivery, and all revisions of Raspberry Pi 400.",
 "Some Raspberry Pi devices have a second switch-mode power supply for the SoC voltage rail. When enabled, increases the default turbo-mode clock from 1.5 GHz to 1.8 GHz.",
 "To disable, set `arm_boost=0`.",
 "The overclock bit sets when `force_turbo` is set to `1` and any of the `over_voltage_*` options are set to a value of more than `0`.",
 "Forces turbo mode frequencies even when the Arm cores are not busy. Enabling this might set the warranty bit if `over_voltage_*` is also set.",
]
HIS = ["a: Si', release prima di R0586 (Recommended)", "a: Si', normali"]
blk = []
if exact:
    i = exact[0] - 1
    while i >= 0 and F[i].startswith("#"):
        blk.insert(0, F[i]); i -= 1
t = " ".join(l[2:] if l.startswith("# ") else l[1:] for l in blk)
need = ["R0587", "ADR-0049", "Amendment A1", "raspberrypi/documentation, commit 20d5b6f5", "common.adoc:45,49,51", "overclocking.adoc:9", "overclocking.adoc:60"]
miss = [n for n in need if n not in t]
quoted = re.findall(r'"([^"]*)"', t)
odd = t.count('"') % 2 == 1
unknown = [q for q in quoted if q not in VENDOR and q not in HIS]
absent = [v[:30] for v in VENDOR if v not in quoted]
chk("A4", bool(blk) and not miss and not odd and not unknown and not absent,
    "the comment block above the line (%d lines) names R0587, ADR-0049 A1, the pin and the five paths; its quoted strings are the five vendor sentences and his two answers (missing %s; unknown %s; absent vendor %s)"
    % (len(blk), miss or "none", [u[:30] for u in unknown] or "none", absent or "none"))
# A5
ft = [i for i, l in enumerate(F) if l == "force_turbo=1"]; hg = [i for i, l in enumerate(F) if l == "hdmi_group=1"]
chk("A5", len(exact) == 1 and len(ft) == 1 and len(hg) == 1 and ft[0] < exact[0] < hg[0], "arm_boost=1 is after force_turbo=1 and before hdmi_group=1")
# A6
bb = [l for l in B if not (delivered and l.startswith("kernel="))]
GG = [l for l in F if not (delivered and l.startswith("kernel="))]
add, rem = [], []
for l in difflib.unified_diff(bb, GG, lineterm="", n=0):
    if l.startswith(("---", "+++", "@@")):
        continue
    (add if l.startswith("+") else rem).append(l[1:])
want_rem = ["# each under its own comment; the last change is R0581's (the virtual", "# framebuffer's height, at the end of the file)."]
hdr_add = ["# each under its own comment; the last change is R0587's (the ARM boost", "# clock, after force_turbo)."]
extra = [l for l in add if l not in hdr_add]
ne = [l for l in extra if l != ""]
blk_ok = bool(ne) and ne[-1] == "arm_boost=1" and all(l.startswith("#") for l in ne[:-1]) and extra.count("") <= 1
bopts = [l for l in B if l and not l.startswith("#") and not (delivered and l.startswith("kernel="))]
keep = all(l in F for l in bopts)
chk("A6", rem == want_rem and all(l in add for l in hdr_add) and blk_ok and keep,
    "the only differences from the base are the header sentence and the added block (removed %d, added %d), every option line of the base present unchanged (%d)" % (len(rem), len(add), len(bopts)))
sys.exit(0 if ok else 1)
PY
}
mutate() {   # mutate <name> <outfile>  (python on the tree's file)
    python3 -I -B - "$1" "${ROOT}/src/hal/rpi4/config.txt" "$2" <<'PY'
import sys, re
m, src, dst = sys.argv[1:4]
t = open(src, encoding="utf-8", newline="").read()
L = t.split("\n")
def after(line, new):
    i = L.index(line); L.insert(i + 1, new)
def blockstart():
    i = L.index("arm_boost=1")
    while L[i - 1].startswith("#"): i -= 1
    return i
if m == "1": L.remove("arm_boost=1")
elif m == "2": L[L.index("arm_boost=1")] = "arm_boost=0"
elif m == "3": L[L.index("arm_boost=1")] = "#arm_boost=1"
elif m == "4": after("arm_boost=1", "arm_boost=1")
elif m == "5": after("arm_boost=1", "over_voltage=2")
elif m == "6a": after("arm_boost=1", "over_voltage_delta=1")
elif m == "6b": after("arm_boost=1", "over_voltage_min=1")
elif m == "7": after("arm_boost=1", "arm_freq=1800")
elif m == "8": L.remove("force_turbo=1")
elif m == "9":
    s = blockstart(); e = L.index("arm_boost=1"); blk = L[s:e + 1]; del L[s:e + 1]
    i = L.index("force_turbo=1"); L[i:i] = blk
elif m == "10": L[L.index("scaling_kernel=8")] = "scaling_kernel=7"
elif m == "11":
    s = blockstart(); e = L.index("arm_boost=1")
    for k in range(s, e): L[k] = L[k].replace("R0587", "R0586")
elif m == "12": L[L.index("arm_boost=1")] = "arm_boost=2"
elif m == "13a": L[L.index("arm_boost=1")] = "arm_boost=1 "
elif m == "13b": L[L.index("arm_boost=1")] = "arm_boost=1\r"
elif m == "13c": L[L.index("arm_boost=1")] = " arm_boost=1"
elif m == "14a": L.insert(blockstart(), "[pi4]")
elif m == "14b": L.insert(blockstart(), "[all]")
else: sys.exit("unknown mutant " + m)
open(dst, "w", encoding="utf-8", newline="").write("\n".join(L))
PY
}
X="$(mktemp -d "${TMPDIR}/r0587_cfg.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
git -C "${ROOT}" show "${BASE_COMMIT}:src/hal/rpi4/config.txt" > "${X}/base.txt" || { echo "[FAIL] cannot read the base config.txt (${BASE_COMMIT})"; exit 2; }
if [ "${1:-}" = --failfirst ]; then
    echo "=== R0587 check_config_r0587 --failfirst: the BASE's config.txt (main ${BASE_COMMIT}) ==="
    check "${X}/base.txt" "${X}/base.txt" 0 > "${X}/out" 2>&1; cat "${X}/out"
    nf="$(grep -c '^  \[FAIL\] A[1456]:' "${X}/out")"
    if [ "${nf}" = 4 ] && grep -q '^  \[PASS\] A2:' "${X}/out" && grep -q '^  \[PASS\] A3:' "${X}/out"; then echo "check_config_r0587 --failfirst: A1, A4, A5 and A6 FAIL on the base, as the spec says: PASS"; exit 0; fi
    echo "check_config_r0587 --failfirst: FAIL (A1, A4, A5, A6 should all fail on the base; got ${nf})"; exit 1
fi
if [ "${1:-}" = --selftest ]; then
    T="${ROOT}/src/hal/rpi4/config.txt"; rc=0
    check "$T" "${X}/base.txt" 0 > "${X}/out" 2>&1 && echo "  [PASS] selftest M0: the tree's file passes" || { echo "  [FAIL] selftest M0"; cat "${X}/out"; rc=1; }
    for m in 1 2 3 4 5 6a 6b 7 8 9 10 11 12 13a 13b 13c 14a 14b; do
        mutate "$m" "${X}/m.txt" || { echo "  [FAIL] cannot build mutant ${m}"; rc=1; continue; }
        if check "${X}/m.txt" "${X}/base.txt" 0 > "${X}/out" 2>&1; then echo "  [FAIL] selftest mutant ${m} PASSED the check"; rc=1
        else echo "  [PASS] selftest mutant ${m} fails the check ($(grep '^  \[FAIL\]' "${X}/out" | sed 's/^  \[FAIL\] \(A[0-9]\):.*/\1/' | tr '\n' ' '))"; fi
    done
    [ "$rc" = 0 ] && echo "check_config_r0587 --selftest: PASS (M0 and mutants 1-14, 18 variants)" || echo "check_config_r0587 --selftest: FAIL"; exit "$rc"
fi
F="${1:-${ROOT}/src/hal/rpi4/config.txt}"; DEL=0; [ -n "${1:-}" ] && DEL=1
echo "=== R0587 check_config_r0587: ${F}$([ "${DEL}" = 1 ] && echo ' (delivered form)') ==="
if check "$F" "${X}/base.txt" "$DEL"; then echo "check_config_r0587: PASS"; exit 0; else echo "check_config_r0587: FAIL"; exit 1; fi
