#!/usr/bin/env bash
# R0546 Gate 0 - the Family A sweep for the display pipeline's names (GATE0_RESEARCH_PROTOCOL A-i, A-ii, A-iv-bis), reproducible:
#   display_sweep.sh <bcm2711-peripherals.pdf> <Mailbox-property-interface.md>
# The datasheet is not stored (sha256 d6e16ea0...dc78, https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf); the firmware wiki page is the
# copy committed at R0440 (releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md, sha256 1197d7f5...dd8b; a fresh
# download on 2026-10-15 had the same hash). Output: the hash of each input and, per term, the number of matching lines (LC_ALL=C grep -a -i -c) and the lines.
set -u
PDF="${1:?pdf}"; WIKI="${2:?wiki}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
python3 -I "$HERE/pdf_text.py" "$PDF" "$TMP/b.txt" > /dev/null 2>&1
echo "datasheet sha256: $(sha256sum "$PDF" | cut -d' ' -f1)"
echo "wiki      sha256: $(sha256sum "$WIKI" | cut -d' ' -f1)"
echo "datasheet pages extracted: $(grep -c '^\[\[PAGE' "$TMP/b.txt")"
for t in "HVS" "Pixel Valve" "PixelValve" "vsync" "vertical" "blanking" "scan-out" "scanout" "framebuffer" "frame buffer" "HDMI" "display" "PV_" "line counter"; do
    printf 'datasheet  %-14s %s line(s)\n' "$t" "$(LC_ALL=C grep -a -i -c -- "$t" "$TMP/b.txt")"
done
echo "--- datasheet lines for HVS, Pixel Valve, vsync, vertical:"
LC_ALL=C grep -a -n -i -e "HVS" -e "Pixel Valve" -e "vsync" -e "vertical" "$TMP/b.txt" | cut -c1-200
for t in "vsync" "vblank" "vertical sync" "0x0004800e" "4800e" "Set virtual offset" "Wait" "pan"; do
    printf 'wiki       %-18s %s line(s)\n' "$t" "$(LC_ALL=C grep -a -i -c -- "$t" "$WIKI")"
done
echo "--- wiki 'Set virtual offset' section (the whole of what it says):"
awk '/^#### Set virtual offset/{p=1} p&&/^#### /&&!/Set virtual offset/{exit} p' "$WIKI"
