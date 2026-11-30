#!/usr/bin/env bash
# run_fr_tests.sh - R0575's host tests (specs/menu_frame.txt 14): T-FR-GEOM (the host twin of main.c's asserts, the grants), T-FR-PIX and T-FR-OWN (test_fr_panel.c on the REAL driver: a scratch copy of
# src/hal/rpi4/am_fb_rpi4.c, R0550's common.sh build_driver), the pixel identity 12.2 (the same scenarios through the PINNED driver ref/base/am_fb_rpi4.{c,h}.txt, text region hashes compared),
# T-FR-ROWS (test_fr_rows.c against the pinned composer, both shapes), the pins (sha256 of the four base files). Usage: bash run_fr_tests.sh     exit 0 iff everything passes
set -u
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
REALSRC="${SRC}"
rc=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
echo "=== the pins (spec 12.0)"
[ "$(sha "${HERE}/ref/base/am_disk_menu.c")" = 2639a629a738edc72309ea1fdcffdd27d379011f69532c0eb413ede6335b8747 ] \
 && [ "$(sha "${HERE}/ref/base/am_disk_menu.h")" = 5b8363e86d4e54d75087aa4257a0595955b1b94ca5cdc19f2e0535e0d9459a75 ] \
 && [ "$(sha "${HERE}/ref/base/am_fb_rpi4.c.txt")" = 7ba9092efaa30c9fbf0d160eb67bf037bcaba9864e153d2e0ad7cd2b3bbd0893 ] \
 && [ "$(sha "${HERE}/ref/base/am_fb_rpi4.h.txt")" = 45de4e48feb15f2b75ff7e6f1461da2b04e99c3c26d8aeada55817bac23e8f60 ] \
 && echo "[PASS] the four base copies ref/base/* have the sha256 of main 77355793's am_disk_menu.{c,h} and am_fb_rpi4.{c,h}" || { echo "[FAIL] a pinned base copy differs"; exit 1; }
echo "=== T-FR-GEOM: the host twin of main.c's static asserts"
tw="$(grep -c 'AM_DM_COLS == AM_FB_PANEL_COLS && AM_DM_ROWS == AM_FB_PANEL_ROWS && AM_DM_PAGE == AM_FB_PANEL_ROWS - 6u' "${REALSRC}/main.c")"
[ "${tw}" = 1 ] && grep -qF 'AM_DM_COLS == AM_FB_PANEL_COLS && AM_DM_ROWS == AM_FB_PANEL_ROWS && AM_DM_PAGE == AM_FB_PANEL_ROWS - 6u' "${HERE}/test_fr_geom_twin.c" \
  && echo "[PASS] main.c carries the assert text once and the twin carries the same" || { echo "[FAIL] main.c's assert text and the twin's differ"; rc=1; }
gcc ${CFLAGS_COMMON} -I"${INC}" -I"${REALSRC}" -o "${X}/twin" "${HERE}/test_fr_geom_twin.c" 2> "${X}/twin.err" && "${X}/twin" && echo "[PASS] the twin compiles: the two headers tie (AM_DM_COLS == AM_FB_PANEL_COLS, ROWS, PAGE)" || { echo "[FAIL] the twin"; head -5 "${X}/twin.err"; rc=1; }
echo "=== T-FR-PIX, T-FR-OWN, T-FR-GEOM (runtime): the real driver"
build_driver "${X}/new" ""
mkdir -p "${X}/basesrc"; cp "${HERE}/ref/base/am_fb_rpi4.c.txt" "${X}/basesrc/am_fb_rpi4.c"; cp "${HERE}/ref/base/am_fb_rpi4.h.txt" "${X}/basesrc/am_fb_rpi4.h"
SRC="${X}/basesrc"; build_driver "${X}/base" ""; SRC="${REALSRC}"
gcc ${CFLAGS_COMMON} -DAM_EXT_DRIVES=1 -DAMINDS_DISK_MENU=1 -I"${X}/new" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -I"${HERE}" -o "${X}/new/t" "${HERE}/test_fr_panel.c" "${X}/new/am_fb_rpi4.c" "${REALSRC}/am_menu_font.c" 2> "${X}/new.err" \
    || { echo "[FAIL] build (new)"; head -8 "${X}/new.err"; rc=1; }
gcc ${CFLAGS_COMMON} -DR0575_BASE_DRIVER=1 -DAM_EXT_DRIVES=1 -DAMINDS_DISK_MENU=1 -I"${X}/base" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -I"${HERE}" -o "${X}/base/t" "${HERE}/test_fr_panel.c" "${X}/base/am_fb_rpi4.c" "${REALSRC}/am_menu_font.c" 2> "${X}/base.err" \
    || { echo "[FAIL] build (base)"; head -8 "${X}/base.err"; rc=1; }
if [ -x "${X}/new/t" ] && [ -x "${X}/base/t" ]; then
    "${X}/new/t" "${X}/new.hash" || rc=1
    "${X}/base/t" "${X}/base.hash" > /dev/null || rc=1
    if cmp -s "${X}/base.hash" "${X}/new.hash"; then echo "[PASS] T-FR-PIX (c): the $(wc -l < "${X}/new.hash") text-region hashes of the pinned driver's render equal the new driver's (spec 12.2)"
    else echo "[FAIL] T-FR-PIX (c): the text pixels differ from the pinned driver's"; diff "${X}/base.hash" "${X}/new.hash" | head -6; rc=1; fi
fi
echo "=== T-FR-ROWS: the composer against the pinned composer, both shapes"
for shape in ext noext; do
    if [ "${shape}" = ext ]; then F="-DAM_EXT_DRIVES=1 -DT_EXT=1 -DWRAP_EXT=1"; else F=""; fi
    gcc ${CFLAGS_COMMON} ${F} -I"${INC}" -I"${REALSRC}" -I"${HERE}" -o "${X}/rows_${shape}" "${HERE}/test_fr_rows.c" "${HERE}/ref_base_wrap.c" "${REALSRC}/am_disk_menu.c" 2> "${X}/rows_${shape}.err" \
        || { echo "[FAIL] build rows ${shape}"; head -8 "${X}/rows_${shape}.err"; rc=1; continue; }
    "${X}/rows_${shape}" || rc=1
done
python3 -I "${ROOT}/tools/gen_menu_font.py" --check 2>&1 | head -3 || rc=1
[ "${rc}" = 0 ] && echo "run_fr_tests: PASS" || echo "run_fr_tests: FAIL"
exit "${rc}"
