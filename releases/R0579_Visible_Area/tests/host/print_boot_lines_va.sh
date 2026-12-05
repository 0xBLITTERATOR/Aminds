#!/usr/bin/env bash
# print_boot_lines_va.sh - R0579 Gate 3 (specs/visible_area.txt 7.5, 7.6; VA-6.2): prints "<form TAB line>" for every boot-line form the REAL
# am_fb_rpi4_geom_print produces (geom_lines_va.c, built flip: the F image's build), for tests/target/inject_s1.py, whose fixtures take their boot
# lines from the real function (spec 7.5: "the boot line produced by the real geom_print"). Model in force: Opus 5.5. Exit 2 if the build fails.
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
d="${X}/g"; build_driver "${d}"
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/geom_lines" "${HERE}/geom_lines_va.c" "${d}/am_fb_rpi4.c" 1>&2 || { echo "[FAIL] build" >&2; exit 2; }
"${d}/geom_lines" tagged
