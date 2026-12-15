#!/usr/bin/env bash
#
# check_fatfs_r0592.sh - R0592 AT-6 (ADR-0097 KS-2.5, KS-7): THE READER ADDS NO FatFs CALL SITE AND NO NEW ROUTE INTO THE MACHINE.
#   (1) tests/check_fatfs_call_sites.sh passes on the tree: f_read stays at TWO sites in every view (the load's loop; read_whole(), the one whole-file read of
#       /aminds/drives.txt and the Kickstart ROM), the other nine counts as before, no f_* call outside src/hal/rpi4/am_storage_rpi4.c.
#   (2) tests/check_storage_confinement.sh passes on the tree (no storage header and no third_party under src/machine or include/).
#   (3) MUTANTS, each on a scratch copy of src/, include/ and third_party/fatfs/ff.h (AMINDS_CHECK_ROOT), each required to FAIL its check:
#       M1 a third f_read site in the storage file (the count line names f_read);
#       M2 an f_read in src/hal/am_kickstart_rom.c (an f_* call outside the one allowed file);
#       M3 an f_lseek added to read_whole (a count that moved: f_lseek 3);
#       M4 src/machine's first .c file including am_storage_rpi4.h (the confinement row).
# Usage: bash check_fatfs_r0592.sh [tree-root] [scratch-dir]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
W="${2:-/home/francesco/aminds-build/r0592-g3/at6}"
FAIL=0
pass() { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; FAIL=1; }
echo "=== R0592 AT-6: the reader adds no FatFs call site and no route into the machine ==="
bash "${ROOT}/tests/check_fatfs_call_sites.sh" > "${W}.1.log" 2>&1; rc=$?
[ "${rc}" -eq 0 ] && grep -q 'f_read twice in both views' "${W}.1.log" && pass "check_fatfs_call_sites.sh on the tree: f_read 2 in both views, every count as declared" || bad "check_fatfs_call_sites.sh on the tree (rc ${rc})"
bash "${ROOT}/tests/check_storage_confinement.sh" > "${W}.2.log" 2>&1 && pass "check_storage_confinement.sh on the tree" || bad "check_storage_confinement.sh on the tree"
mutant() {   # mutant <id> <check script> <file> <anchor> <replacement> <text the failing output must hold> <why>
    local id="$1" chk="$2" f="$3" a="$4" b="$5" want="$6" why="$7"
    python3 -I -B - "${ROOT}" "${W}" "${f}" "${a}" "${b}" <<'PY' || { bad "${id}: the mutant could not be made (${why})"; return; }
import os, shutil, sys
root, w, f, a, b = sys.argv[1:6]
shutil.rmtree(w, ignore_errors=True)
for d in ("src", "include"):
    shutil.copytree(os.path.join(root, d), os.path.join(w, d))
os.makedirs(os.path.join(w, "third_party/fatfs"))
shutil.copy(os.path.join(root, "third_party/fatfs/ff.h"), os.path.join(w, "third_party/fatfs/ff.h"))
p = os.path.join(w, f)
s = open(p, encoding="utf-8").read()
if f.startswith("src/machine/") and a == "":
    s = b + s
else:
    assert s.count(a) == 1, "anchor count %d" % s.count(a)
    s = s.replace(a, b)
open(p, "w", encoding="utf-8").write(s)
PY
    AMINDS_CHECK_ROOT="${W}" bash "${ROOT}/${chk}" > "${W}.m.log" 2>&1; local r=$?
    if [ "${r}" -ne 0 ] && grep -qF -- "${want}" "${W}.m.log"; then pass "${id} KILLED: ${why}"; else bad "${id} SURVIVED or failed for another reason (rc ${r}, want '${want}'): ${why}"; fi
}
mutant M1 tests/check_fatfs_call_sites.sh src/hal/rpi4/am_storage_rpi4.c '    fr = f_read(&g.fil, buf, (UINT)size, &br);
' '    fr = f_read(&g.fil, buf, (UINT)size, &br);
    if (fr == FR_OK) { fr = f_read(&g.fil, buf, 0u, &br); }
' 'f_read appears 3' "a third f_read site in read_whole()"
mutant M2 tests/check_fatfs_call_sites.sh src/hal/am_kickstart_rom.c 'int am_ksrom_check(' 'int am_ksrom_zz(void *fp) { UINT br; return (int)f_read(fp, 0, 0u, &br); }
int am_ksrom_check(' 'am_kickstart_rom.c' "an f_read in the known-list unit"
mutant M3 tests/check_fatfs_call_sites.sh src/hal/rpi4/am_storage_rpi4.c '    fr = f_read(&g.fil, buf, (UINT)size, &br);
' '    fr = f_lseek(&g.fil, 0);
    fr = f_read(&g.fil, buf, (UINT)size, &br);
' 'f_lseek appears 3' "an f_lseek added to read_whole()"
FIRST="$(cd "${ROOT}" && find src/machine -name '*.c' | LC_ALL=C sort | head -1)"
mutant M4 tests/check_storage_confinement.sh "${FIRST}" '' '#include "am_storage_rpi4.h"
' 'includes a storage header' "a machine file including the storage header"
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-6: ALL CHECKS PASS" || echo "R0592 AT-6: FAIL"
exit "${FAIL}"
