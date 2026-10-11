#!/usr/bin/env bash
#
# R0541 (specs/denise_core1_host.md 7.1; ADR-0079 D6.3 and ADR-0080 D1.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti
# i gruppi.") - E-LPROF'S DELETION, GATE 3 COMMIT 1, CHANGES NO DEFAULT IMAGE AND NO HOST OBJECT. Three parts, each against the release base
# (base_commit.txt, d24ccda7):
#   (1) the board images (offbuild_identity.sh check-commit <commit>): plain, Kickstart, hash, probe, the two SMP=OFF images and the two
#       research images whose units the deletion edits (K-BAR: smp_bar.c; K-fault: smp_rpi4.c), kernel8.img and the ELF, equal by sha256 and
#       size to baseline_hashes.txt and, for plain/ks/hash/probe, by a literal cmp against the base rebuilt in the same run;
#   (2) the host objects of src/machine (every *.c, gcc -std=c17 -O2 -g0 -ffile-prefix-map, -I include, no definition), compiled from the
#       base's extract and from the commit's: sha256 equal, unit by unit;
#   (3) the sweep: `grep -rn "LINE_PROFILE\|am_lprof\|AM_LPROF" src include tests tools CMakeLists.txt` at the commit is empty.
# The ROM is read in place and REQUIRED (a missing ROM fails (1)). Trees are extracted outside any repository (mktemp in ${TMPDIR:-/tmp}).
# Usage: bash elprof_deletion_identity.sh check [<commit>, default HEAD] [repo-root]
set -u
MODE="${1:-check}"; C="${2:-HEAD}"
ROOT="$(cd "${3:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASEC="$(cat "${HERE}/base_commit.txt")"
[ "${MODE}" = check ] || { echo "usage: $0 check [<commit>] [repo-root]"; exit 2; }
C="$(git -C "${ROOT}" rev-parse "${C}")"
FAIL=0
echo "=== R0541 7.1: E-LPROF's deletion at ${C:0:8} against the base ${BASEC:0:8} ==="
bash "${HERE}/offbuild_identity.sh" check-commit "${C}" "${ROOT}" || FAIL=1
X="$(mktemp -d "${TMPDIR:-/tmp}/r0541_elprof.XXXXXX")"
trap 'rm -rf "${X}"' EXIT
for t in base new; do
    mkdir -p "${X}/${t}"
    git -C "${ROOT}" archive "$([ ${t} = base ] && echo "${BASEC}" || echo "${C}")" -- src/machine include | tar -x -C "${X}/${t}"
    for f in "${X}/${t}"/src/machine/*.c; do
        gcc -std=c17 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. -I "${X}/${t}/include" -c "${f}" -o "${f%.c}.o" || { echo "[FAIL] compile ${t} ${f##*/}"; FAIL=1; }
    done
done
N=0
for f in "${X}"/base/src/machine/*.o; do
    b="${f##*/}"; N=$((N + 1))
    if [ "$(sha256sum < "${f}")" = "$(sha256sum < "${X}/new/src/machine/${b}")" ]; then :; else echo "  [FAIL] host object ${b} differs"; FAIL=1; fi
done
[ "$(ls "${X}"/new/src/machine/*.o | wc -l)" -eq "${N}" ] || { echo "  [FAIL] the number of src/machine units changed"; FAIL=1; }
[ "${FAIL}" -eq 0 ] && echo "  [PASS] (2) the ${N} host objects of src/machine (gcc -O2 -g0) are identical, base and commit ($(gcc --version | head -1))"
H="$(git -C "${ROOT}" grep -n -e "LINE_PROFILE" -e "am_lprof" -e "AM_LPROF" "${C}" -- src include tests tools CMakeLists.txt)"
if [ -z "${H}" ]; then echo "  [PASS] (3) the sweep is empty at ${C:0:8}"; else echo "  [FAIL] (3) the sweep finds:"; echo "${H}" | head; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "E-LPROF DELETION IDENTITY OK" || echo "E-LPROF DELETION IDENTITY FAILED"
exit "${FAIL}"
