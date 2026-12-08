#!/usr/bin/env bash
#
# R0583 MW1 / MW2 - THE CORE-1 CALL LIST (specs/neon_paths.md revision 4, NP-10.6 (h), NP-11; ADR-0094 row 29; ADR-0081 D4 rule 4 annotated).
# Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
#   mutate_den_worker_r0583.sh <cores-image.elf> [<mw2-image.elf>]
#
# M0   tests/check_den_worker.sh on the NEON cores image: its W9 failures are EXACTLY the carried F-1 (am_denise_replay: bl to den_load_words,
#      R0577 check_hu_elf.sh E3/P3's rule) and the kernel is REACHED (listed among the functions reachable from smp_den_worker_main).
# MW1  the kernel's name removed from tests/den_worker_scan.py ALLOW (a copy of tests/ and src/): W9-4 must print
#      "am_denise_replay: bl to am_den_spr_step_neon, outside the allow-list"; check_den_worker.sh --selftest on the same copy is red only by the
#      carried F-1 and that line (TA-11: the selftest has been red on every cores image since F-1; the first text said "stays green").
# MW2  (when the second ELF is given: an image built by build_r0583_images.sh from a copy of the tree whose am_den_neon.S holds a planted
#      `wfe`, `mrs x9, cntvct_el0` and `blr x9` before its ret) - the kernel, once listed, is SCANNED: W9-1, W9-2 and W9-3 must fail naming
#      am_den_spr_step_neon.
# Not in `verify` (the Arm toolchain and linked images); run at Gate 3 and recorded.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ELF="${1:?usage: mutate_den_worker_r0583.sh <cores-image.elf> [<mw2-image.elf>]}"; MW2="${2:-}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0583_mw.XXXXXX")"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
echo "=== R0583 MW1/MW2 on ${ELF} ==="
OUT0=$(bash "${ROOT}/tests/check_den_worker.sh" "${ELF}" 2>&1)
FAILS0=$(printf '%s\n' "${OUT0}" | grep '^  \[FAIL\]')
if [ "$(printf '%s\n' "${FAILS0}" | grep -c .)" -eq 1 ] && printf '%s\n' "${FAILS0}" | grep -q '^  \[FAIL\] W9-4 .*am_denise_replay: bl to den_load_words, outside the allow-list' \
   && ! printf '%s\n' "${FAILS0}" | grep -q 'am_den_spr_step_neon' && printf '%s\n' "${OUT0}" | grep -q 'reachable: .*am_den_spr_step_neon'; then
    ok "M0: the W9 failures are exactly the carried F-1 (bl to den_load_words); am_den_spr_step_neon is reachable from smp_den_worker_main and passes rules 1-9"
else
    bad "M0: $(printf '%s\n' "${FAILS0}" | head -3 | tr '\n' ' ') (reachable line: $(printf '%s\n' "${OUT0}" | grep 'reachable:' | cut -c1-200))"
fi
# MW1: a copy of the tree's tests/ and src/ (check_den_worker.sh reads its ROOT from its own path; rule 9 reads the wrapper sources)
mkdir -p "${W}/t"
cp -a "${ROOT}/tests" "${W}/t/tests"
cp -a "${ROOT}/src" "${W}/t/src"
python3 -I - "${W}/t/tests/den_worker_scan.py" <<'PY' || { echo "  RUNNER ERROR: MW1's pattern"; exit 3; }
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
old = '''         "memcpy", "memset",
         "am_den_spr_step_neon"}'''
if t.count(old) != 1:
    sys.exit(1)
open(p, "w", encoding="utf-8").write(t.replace(old, '''         "memcpy", "memset"}'''))
PY
OUT1=$(bash "${W}/t/tests/check_den_worker.sh" "${ELF}" 2>&1)
if printf '%s\n' "${OUT1}" | grep -q '^  \[FAIL\] W9-4 .*am_denise_replay: bl to am_den_spr_step_neon, outside the allow-list'; then
    ok "MW1: without the kernel in ALLOW, W9-4 fails with 'am_denise_replay: bl to am_den_spr_step_neon, outside the allow-list' (killed)"
else
    bad "MW1 SURVIVED: $(printf '%s\n' "${OUT1}" | grep FAIL | head -2 | tr '\n' ' ')"
fi
# [TA-11, R0583 Gate 3, 2026-12-08: the two clauses below first required check_den_worker.sh --selftest to be GREEN. It is not, on ANY cores image
#  since the carried F-1 (am_denise_replay: bl to den_load_words): its identity case fails W9-4 and every planted mutant fails its own rule PLUS W9-4.
#  Measured on R0582's shipped image with the base tree's scripts (runs/den_worker_selftest.txt): the same red. The clauses now require the selftest
#  to be red ONLY by the carried F-1 (and, on MW1's copy, by the kernel's own W9-4 line, which is MW1's point): every identity-case violation is a
#  W9-4 'bl to' line naming den_load_words (or, on the copy, am_den_spr_step_neon), and every mutant either passes alone or fails exactly
#  {its rule, 4}. A selftest failure of any other shape still fails here. Finding F-10.]
selftest_only_f1() {   # <selftest output> <allowed bl targets, |-separated>: exit 0 iff every FAIL line is the carried F-1's shape
    printf '%s\n' "$1" | python3 -I -c '
import ast, re, sys
allowed = set(sys.argv[1].split("|")); bad = []; n = 0
for l in sys.stdin:
    if not l.startswith("  [FAIL] selftest"):
        continue
    n += 1
    m = re.match(r"  \[FAIL\] selftest: the identity case does not pass: (\{.*\})$", l.rstrip())
    if m:
        d = ast.literal_eval(m.group(1))
        ok = set(d) == {"4"} and all(re.fullmatch(r"am_denise_replay: bl to (\S+), outside the allow-list", v) and re.fullmatch(r"am_denise_replay: bl to (\S+), outside the allow-list", v).group(1) in allowed for v in d["4"])
        bad += [] if ok else [l.strip()]
        continue
    m = re.match(r"  \[FAIL\] selftest: mutant .* fails (\[.*\]) \(want W9-(\d) alone\)$", l.rstrip())
    if m and sorted(ast.literal_eval(m.group(1))) == sorted({m.group(2), "4"}) and m.group(2) != "4":
        continue
    bad.append(l.strip())
print("%d FAIL line(s), %d not of the carried F-1 shape%s" % (n, len(bad), (": " + bad[0][:200]) if bad else ""))
sys.exit(1 if bad else 0)
' "$2"
}
SELF1=$(bash "${W}/t/tests/check_den_worker.sh" --selftest "${ELF}" 2>&1)
if r=$(selftest_only_f1 "${SELF1}" "den_load_words|am_den_spr_step_neon"); then
    ok "MW1: check_den_worker.sh --selftest on the mutated copy is red only by the carried F-1 and the kernel's W9-4 line ($r)"
else
    bad "MW1: the selftest on the mutated copy fails otherwise than by the carried F-1: $r"
fi
SELF0=$(bash "${ROOT}/tests/check_den_worker.sh" --selftest "${ELF}" 2>&1)
if r=$(selftest_only_f1 "${SELF0}" "den_load_words"); then
    ok "the tree's own check_den_worker.sh --selftest is red only by the carried F-1, as on R0582's shipped image ($r)"
else
    bad "the tree's own selftest fails otherwise than by the carried F-1: $r"
fi
if [ -n "${MW2}" ]; then
    OUT2=$(bash "${ROOT}/tests/check_den_worker.sh" "${MW2}" 2>&1)
    n=0
    for r in 1 2 3; do
        if printf '%s\n' "${OUT2}" | grep -q "^  \[FAIL\] W9-${r} .*am_den_spr_step_neon"; then n=$((n + 1)); else bad "MW2: W9-${r} does not fail naming am_den_spr_step_neon"; fi
    done
    [ "${n}" -eq 3 ] && ok "MW2: the planted wfe, mrs and blr fail W9-1, W9-2 and W9-3, each naming am_den_spr_step_neon: the kernel is scanned, not merely allowed (killed)"
else
    echo "  (MW2 not run: no planted image given)"
fi
python3 -I -c 'import shutil,sys; p=sys.argv[1]; assert "/r0583_mw." in p; shutil.rmtree(p)' "${W}"
echo "=== R0583 MW1/MW2: $([ ${rc} -eq 0 ] && echo PASS || echo FAIL) ==="
exit "${rc}"
