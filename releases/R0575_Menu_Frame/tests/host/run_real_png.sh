#!/usr/bin/env bash
# run_real_png.sh - R0575 Gate 3: the PNG of the REAL panel (dump_real_panel.c on the live driver, composer and font; render_real_png.py). Usage: bash run_real_png.sh <outdir>
set -u
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
mkdir -p "${1:?usage: run_real_png.sh <outdir>}"; OUT="$(cd "$1" && pwd)"
build_driver "${X}/new" ""
gcc ${CFLAGS_COMMON} -DAM_EXT_DRIVES=1 -DAMINDS_DISK_MENU=1 -I"${X}/new" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${X}/dump" "${HERE}/dump_real_panel.c" "${X}/new/am_fb_rpi4.c" "${SRC}/am_disk_menu.c" "${SRC}/am_menu_font.c" || exit 1
"${X}/dump" "${X}" && python3 -I "${HERE}/render_real_png.py" "${X}" "${OUT}"
