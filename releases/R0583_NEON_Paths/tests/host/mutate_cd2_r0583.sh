#!/usr/bin/env bash
#
# R0583 THE CD2 MUTANT (specs/neon_paths.md revision 4, NP-5.6, the Gate 3 obligation of Gate 2 round 3; ADR-0094 D4.2).
# Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
# The board-side option AMINDS_SIMD_NEON FOLLOWS AMINDS_SMP (default AUTO); the refusal fires only on an explicit ON with AMINDS_SMP=OFF.
#   M0   tests/check_cores_default.sh CD2 and CD7, UNEDITED, on the tree itself: every row (the four -DAMINDS_SMP=OFF rows among them) passes.
#   MCD2 a copy of the tree whose board default is "ON" instead of "AUTO": CD2 must FAIL, naming at least one -DAMINDS_SMP=OFF row
#        (hash-SMPOFF, probe-SMPOFF, off-plain, off-ks) - a default of ON would refuse every SMP=OFF recipe, which is the defect it guards.
# Configure only (CD2 never builds); the ROM is read in place (AMINDS_KICKSTART_ROM, as CD2 reads it). Not in `verify` (the Arm toolchain,
# 33 configures per run, twice); run at Gate 3 and recorded.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0583_cd2.XXXXXX")"
case "${W}" in "${ROOT}"/*) echo "the scratch directory must be outside the work tree"; exit 2;; esac
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
echo "=== R0583 CD2 mutant (the board default follows AMINDS_SMP) ==="
OUT0=$(CD_RULES="CD2 CD7" CD_TMP="${W}" bash "${ROOT}/tests/check_cores_default.sh" 2>&1)
if printf '%s\n' "${OUT0}" | grep -q '^  \[PASS\] CD2:' && printf '%s\n' "${OUT0}" | grep -q '^  \[PASS\] CD7:' && ! printf '%s\n' "${OUT0}" | grep -q '\[FAIL\]'; then
    ok "M0: CD2 and CD7 pass unedited on the tree: $(printf '%s\n' "${OUT0}" | grep '\[PASS\] CD2:' | cut -c1-200)"
else
    bad "M0: $(printf '%s\n' "${OUT0}" | grep -E 'FAIL|PASS' | cut -c1-300 | tr '\n' ' ')"
fi
# the copy: the four top-level directories the board CMakeLists reads (src, include, tools, third_party) and tests/ (the check itself)
C="${W}/tree"
mkdir -p "${C}"
for d in src include tools third_party tests; do cp -a "${ROOT}/${d}" "${C}/${d}"; done
python3 -I - "${C}/src/hal/rpi4/CMakeLists.txt" <<'PY' || { echo "  RUNNER ERROR: the board default's text is not found exactly once"; exit 3; }
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
old = 'set(AMINDS_SIMD_NEON "AUTO" CACHE STRING'
if t.count(old) != 1:
    sys.exit(1)
open(p, "w", encoding="utf-8").write(t.replace(old, 'set(AMINDS_SIMD_NEON "ON" CACHE STRING'))
PY
OUT1=$(CD_ROOT="${C}" CD_RULES="CD2" CD_TMP="${W}" bash "${C}/tests/check_cores_default.sh" 2>&1)
L1=$(printf '%s\n' "${OUT1}" | grep '^  \[FAIL\] CD2:')
if [ -n "${L1}" ] && printf '%s\n' "${L1}" | grep -qE '(hash-SMPOFF|probe-SMPOFF|off-plain|off-ks)\(rc [1-9]'; then
    ok "MCD2: a board default of ON fails CD2 on the -DAMINDS_SMP=OFF rows (killed): $(printf '%s\n' "${L1}" | cut -c1-260)"
else
    bad "MCD2 SURVIVED: $(printf '%s\n' "${OUT1}" | grep -E 'CD2' | cut -c1-300 | tr '\n' ' ')"
fi
python3 -I -c 'import shutil,sys; p=sys.argv[1]; assert "/r0583_cd2." in p; shutil.rmtree(p)' "${W}"
echo "=== R0583 CD2 mutant: $([ ${rc} -eq 0 ] && echo PASS || echo FAIL) ==="
exit "${rc}"
