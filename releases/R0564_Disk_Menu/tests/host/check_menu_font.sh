#!/usr/bin/env bash
# check_menu_font.sh - R0564 T-FONT (ADR-0086 Acceptance 12, D5.3; spec 7, 10.2):
#   (1) tools/gen_menu_font.py --check: the committed table equals the drawing's regeneration and the drawing's rules hold;
#   (2) the provenance comparison's committed output exists, lists the shift-tolerant distances, ends in RESULT: PASS (Francesco's
#       "A" of 2026-11-17: no glyph identical to, or at distance 1 from, an installed 8x8 font, shifts included; the space exempt), and
#       carries no glyph bits (no line that is a row of a bitmap);
#   (3) where the build machine has the fonts (/usr/share/consolefonts), the comparison is re-run on the committed table and must PASS
#       again at distance 2 (skipped, and said so, elsewhere).
# The output file is releases/R0564_Disk_Menu/docs/gate3/font_compare_out.txt, where the font branch committed it (spec 7 named docs/).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
OUT="${ROOT}/releases/R0564_Disk_Menu/docs/gate3/font_compare_out.txt"
rc=0
if (cd "${ROOT}" && python3 -I tools/gen_menu_font.py --check > /dev/null); then echo "[PASS] (1) gen_menu_font.py --check: the table is the drawing's, the rules hold"
else echo "[FAIL] (1) gen_menu_font.py --check"; rc=1; fi
if [ -f "${OUT}" ] && grep -q "least Hamming distance" "${OUT}" && grep -q "shift" "${OUT}" && grep -q "RESULT: PASS" "${OUT}" \
   && ! grep -qE '^[[:space:]]*[#.]{8}[[:space:]]*$|^[[:space:]]*[01]{8}[[:space:]]*$' "${OUT}"; then
    echo "[PASS] (2) the comparison's output: distances, shifts, RESULT: PASS, no glyph bits"
else echo "[FAIL] (2) the comparison's output (${OUT}) is missing, has no distances or no PASS, or carries bitmap rows"; rc=1; fi
if ls /usr/share/consolefonts/*8.psf.gz > /dev/null 2>&1; then
    if (cd "${ROOT}" && python3 -I releases/R0564_Disk_Menu/tests/host/font_compare.py --require-min-distance 2 > /dev/null); then
        echo "[PASS] (3) re-run on this machine's fonts: every coded glyph at distance 2 or more (the space exempt)"
    else echo "[FAIL] (3) re-run: a glyph is identical or at distance 1 to an installed font"; rc=1; fi
else
    echo "[SKIP] (3) no 8x8 console fonts on this machine: the committed output stands"
fi
[ "${rc}" = 0 ] && echo "T-FONT: PASS" || echo "T-FONT: FAIL"
exit "${rc}"
