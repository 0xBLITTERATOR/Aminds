#!/usr/bin/env bash
# run_field_cost_r3.sh - R0581 Gate 3 ROUND 3: builds field_cost_r3.c twice - against R0580's driver (the base: am_fb_rpi4.c / .h at BASE_COMMIT, the 512
# frame) and against the tree's (the tall frame, round 2's quads) - with common_fh.sh's substitutions (flip with the cut, -O3 -mgeneral-regs-only for the
# driver as the board builds it), links the host machine library of a host build tree, runs each on a title for N fields and writes one table per side.
# Model in force: Opus 5.5. Relative, host only. The ROM and the ADF are read in place, never copied.
# Usage: bash run_field_cost_r3.sh HOST_BUILD_DIR BASE_COMMIT ROM ADF FIELDS OUTDIR [tree driver dir]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
T="$(cd "${HERE}/../../../tests/host" && pwd)"
REPO="$(cd "${HERE}/../../../../.." && pwd)"
export R0581_SRC="${R0581_SRC:-${REPO}/src/hal/rpi4}" R0581_INC="${R0581_INC:-${REPO}/include}"
source "${T}/common_fh.sh"
R0550H="${REPO}/releases/R0550_Presented_Area/tests/host"
HB="$1"; BASE="$2"; ROM="$3"; ADF="$4"; N="$5"; OUT="$6"; TREE_SRC="${7:-${SRC}}"
mkdir -p "${OUT}" "${X}/basesrc"
git -C "${REPO}" show "${BASE}:src/hal/rpi4/am_fb_rpi4.c" > "${X}/basesrc/am_fb_rpi4.c" || exit 1
git -C "${REPO}" show "${BASE}:src/hal/rpi4/am_fb_rpi4.h" > "${X}/basesrc/am_fb_rpi4.h" || exit 1
TREE="${SRC}"
for side in base tree; do
    if [ "${side}" = base ]; then SRC="${X}/basesrc"; TALL=0; else SRC="${TREE_SRC}"; TALL=1; fi
    build_driver "${X}/${side}"; SRC="${TREE}"
    gcc -std=c17 -O3 -mgeneral-regs-only -Wall -Wextra -Werror -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT -I"${X}/${side}" -I"${INC}" -I"${SRC}" -I"${R0550H}" \
        -c -o "${X}/${side}/drv.o" "${X}/${side}/am_fb_rpi4.c" || { echo "[FAIL] driver ${side}"; exit 1; }
    gcc -std=c17 -O3 -Wall -Wextra -Werror -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT -DR3_TALL=${TALL} -I"${X}/${side}" -I"${INC}" -I"${SRC}" -I"${R0550H}" \
        -o "${X}/${side}/fc" "${HERE}/field_cost_r3.c" "${X}/${side}/drv.o" "${HB}/libaminds_machine.a" || { echo "[FAIL] harness ${side}"; exit 1; }
done
for side in base tree; do
    taskset -c 3 "${X}/${side}/fc" "${ROM}" "${ADF}" "${N}" > "${OUT}/${side}.txt" || { echo "[FAIL] run ${side}"; exit 1; }
done
echo "exit 0"
