#!/usr/bin/env bash
# run_dump.sh - R0575 Gate 0: builds dump_panel.c against the REAL driver, font and composer (scratch copies, R0550's common.sh method) and writes the
# dumps tools preview_frame.py lays out. The narrower composers are SCRATCH copies of src/hal/rpi4/am_disk_menu.{c,h} with two substitutions, each
# asserted to apply the stated number of times (variant 1's width: AM_DM_COLS 79, 78 or 77; the count's right edge 78u -> cols-2; one copy per width); src/ is never edited.
# (2026-11-29, Gate 3: this is the GATE 0 record tool. Since ADR-0086 A5 the live header already says AM_DM_COLS 78, so its substitution of the old 80u no longer applies to the tree; it still reproduces Gate 0's previews from
#  main 77355793. The PNG of the built code is run_real_png.sh. Fixed, not worked around.)
# Usage: bash run_dump.sh <outdir>
set -eu
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
OUT="$1"; mkdir -p "${OUT}"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
build_driver "${X}/drv" ""
F="-DAM_EXT_DRIVES=1 -DAMINDS_DISK_MENU=1"
gcc ${CFLAGS_COMMON} ${F} -I"${X}/drv" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${X}/d80" "${HERE}/dump_panel.c" "${X}/drv/am_fb_rpi4.c" "${SRC}/am_disk_menu.c" "${SRC}/am_menu_font.c"
"${X}/d80" "${OUT}" 80
"${X}/d80" "${OUT}" 80 thr | tee "${OUT}/thresholds.txt"
for n in 79 78 77; do
    mkdir -p "${X}/c${n}"
    cp "${SRC}/am_disk_menu.h" "${X}/c${n}/am_disk_menu.h"; cp "${SRC}/am_disk_menu.c" "${X}/c${n}/am_disk_menu.c"
    once '#define AM_DM_COLS               80u' "${X}/c${n}/am_disk_menu.h"
    sed -i "s/^#define AM_DM_COLS               80u/#define AM_DM_COLS               ${n}u/" "${X}/c${n}/am_disk_menu.h"
    [ "$(grep -c 'dm_put_dec_right(out, 78u' "${X}/c${n}/am_disk_menu.c")" = 2 ] || { echo "[FAIL] the 78u substitution does not apply twice"; exit 2; }
    sed -i "s/dm_put_dec_right(out, 78u/dm_put_dec_right(out, $((n - 2))u/" "${X}/c${n}/am_disk_menu.c"
    gcc ${CFLAGS_COMMON} ${F} -I"${X}/c${n}" -I"${X}/drv" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${X}/d${n}" "${HERE}/dump_panel.c" "${X}/drv/am_fb_rpi4.c" "${X}/c${n}/am_disk_menu.c" "${SRC}/am_menu_font.c"
    "${X}/d${n}" "${OUT}" ${n}
    "${X}/d${n}" "${OUT}" ${n} thr | tee -a "${OUT}/thresholds.txt"
done
echo "run_dump: wrote $(ls "${OUT}" | wc -l) files to ${OUT}"
