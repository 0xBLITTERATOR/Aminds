#!/usr/bin/env bash
# print_boot_lines_fh.sh - R0581 Gate 3 (specs/full_height.txt revision 3, 7.5, 7.6; FH-6.2). Model in force: Opus 5.5. R0579's print_boot_lines_va.sh shape:
# prints "<form TAB line>" for every boot-line form the REAL am_fb_rpi4_geom_print produces (geom_lines_fh.c, built flip with the cut: the F image's build),
# for tests/target/inject_s1_r0581.py, whose fixtures take their boot lines from the real function. Exit 2 if the build fails.
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
d="${X}/g"; build_driver "${d}"
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/geom_lines" "${HERE}/geom_lines_fh.c" "${d}/am_fb_rpi4.c" 1>&2 || { echo "[FAIL] build" >&2; exit 2; }
"${d}/geom_lines" tagged
