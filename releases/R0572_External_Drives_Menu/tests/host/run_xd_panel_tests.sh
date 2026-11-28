#!/usr/bin/env bash
# run_xd_panel_tests.sh - R0572 T-XD-FONT, T-XD-PANEL: test_xd_panel.c against the REAL src/hal/rpi4/am_fb_rpi4.c (R0550's common.sh build_driver) built with
# AM_EXT_DRIVES and AMINDS_DISK_MENU (the pinned copies of R0569's driver are kept as .txt: tests/check_display_window_spelling.sh counts every .h under releases as a definition), and the same file against R0569's driver and composer pinned by hash (ref/) without the option (-DR0572_BASE): the pixel
# hashes of the rows both draw must be equal (the name-byte mapping, the unchanged rows); the preview comparison (preview_equal.py); the generator's check.
# Usage: bash run_xd_panel_tests.sh        exit 0 iff everything passes
set -u
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
R0564H="${ROOT}/releases/R0564_Disk_Menu/tests/host"
REALSRC="${SRC}"
rc=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
[ "$(sha "${HERE}/ref/am_fb_rpi4_r0569.c.txt")" = af705afbd0f54b1dd99d6e24dded0bd4455256796705c98bc92725dd0e600051 ] \
 && [ "$(sha "${HERE}/ref/am_fb_rpi4_r0569.h.txt")" = ef11d8b5902984017cc7d565b7daa819a342b6f541f520ac3b44c5015f81c79d ] \
 && [ "$(sha "${HERE}/ref/am_disk_menu_r0569.c")" = 232c471bf368d2761d90c784ff34f1821aee63986034965b8dd13e372483c142 ] \
 || { echo "[FAIL] the pinned base copies ref/*_r0569.* do not have the sha256 of main f53ce3b4's files"; exit 1; }
echo "[PASS] the base driver and composer copies are pinned (sha256 of f53ce3b4's am_fb_rpi4.{c,h} and am_disk_menu.c)"
mkdir -p "${X}/basesrc"; cp "${HERE}/ref/am_fb_rpi4_r0569.c.txt" "${X}/basesrc/am_fb_rpi4.c"; cp "${HERE}/ref/am_fb_rpi4_r0569.h.txt" "${X}/basesrc/am_fb_rpi4.h"
SRC="${X}/basesrc"; build_driver "${X}/base" ""; SRC="${REALSRC}"
build_driver "${X}/new" ""
gcc ${CFLAGS_COMMON} -DR0572_BASE -DAMINDS_DISK_MENU=1 -I"${X}/base" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -o "${X}/base/t" \
    "${HERE}/test_xd_panel.c" "${X}/base/am_fb_rpi4.c" "${HERE}/ref/am_disk_menu_r0569.c" "${REALSRC}/am_menu_font.c" 2> "${X}/base.err" \
    || { echo "[FAIL] build (base)"; head -5 "${X}/base.err"; rc=1; }
gcc ${CFLAGS_COMMON} -DAM_EXT_DRIVES=1 -DAMINDS_DISK_MENU=1 -I"${X}/new" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -I"${R0564H}" -o "${X}/new/t" \
    "${HERE}/test_xd_panel.c" "${X}/new/am_fb_rpi4.c" "${REALSRC}/am_disk_menu.c" "${REALSRC}/am_menu_font.c" 2> "${X}/new.err" \
    || { echo "[FAIL] build (xd)"; head -8 "${X}/new.err"; rc=1; }
if [ "${rc}" = 0 ]; then
    "${X}/base/t" "${X}/base.hash" > "${X}/base.out" || { echo "[FAIL] the base run"; rc=1; }
    "${X}/new/t" "${X}/new.hash" "${X}/preview.dump" || rc=1
    if cmp -s "${X}/base.hash" "${X}/new.hash"; then
        echo "[PASS] the $(wc -l < "${X}/new.hash") pixel hashes (every name byte 0x00-0xFF, the printable rows, the status row, the rules) equal R0569's"
    else echo "[FAIL] the pixel hashes differ from R0569's draw"; diff "${X}/base.hash" "${X}/new.hash" | head -6; rc=1; fi
    python3 -I "${HERE}/preview_equal.py" "${X}/preview.dump" "${ROOT}/releases/R0572_External_Drives_Menu/docs/gate1/render_preview.py.txt" || rc=1
fi
python3 -I "${ROOT}/tools/gen_menu_font.py" --check 2>&1 | head -3 || rc=1
[ "${rc}" = 0 ] && echo "run_xd_panel_tests: PASS" || echo "run_xd_panel_tests: FAIL"
exit "${rc}"
