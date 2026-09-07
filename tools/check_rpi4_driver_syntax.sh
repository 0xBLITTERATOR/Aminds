#!/bin/sh
# R0422: the RPi4 keyboard-input driver (kbd_input.c) and the
# platform-neutral bridge are NOT in the host `verify` link and the
# cross toolchain is not present host-side - so a freestanding-only
# defect (a missing <stddef.h>, a libc symbol the freestanding env
# lacks) would ship uncaught, as Gate 2 found (NULL undeclared). This
# runs the HOST compiler in -fsyntax-only -ffreestanding mode over both
# files, which catches that whole class without producing an image.
# POSIX sh (no arrays): CMake may run this under /bin/sh, not bash.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
CC=${CC:-cc}
FLAGS="-std=c17 -ffreestanding -fno-builtin -mgeneral-regs-only -Wall -Wextra -Werror -fsyntax-only -I $ROOT/include -I $ROOT/src/hal/rpi4"
echo "  freestanding syntax check: src/hal/am_input_bridge.c"
$CC $FLAGS "$ROOT/src/hal/am_input_bridge.c"
echo "  freestanding syntax check: src/hal/rpi4/kbd_input.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/kbd_input.c"
# 2026-09-02 erratum: main.c carries the two _Static_asserts that guard
# ADR-0016 C10 (am_machine_t's size, and that it cannot fit link.ld's
# 16 KiB stack). They live in the CROSS build alone, so between R0398
# and R0422's hardware attempt nothing ever evaluated them, and the
# size figure drifted by 488 bytes across eleven chipset releases
# without one failing build. Syntax-checking main.c here puts those
# assertions inside `verify`. It is a syntax check, not a link: no
# image is produced and none is implied.
echo "  freestanding syntax check: src/hal/rpi4/main.c (ADR-0016 C10 size assertions)"
$CC $FLAGS "$ROOT/src/hal/rpi4/main.c"
# R0440 (ADR-0048 D6): the DMA channel driver. It is in no host link either
# - the same reason kbd_input.c is checked here - and it carries the release's
# whole register map, so a freestanding-only defect in it would reach the
# board and nowhere else.
echo "  freestanding syntax check: src/hal/rpi4/am_dma_rpi4.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/am_dma_rpi4.c"
# R0440: and the arithmetic ACCEPTANCE TEST, compiled and RUN. The DMA line
# copy's only runtime is Francesco's board (§34.5), so the control block's
# construction, the channel choice, the below-1 GB bound and the per-line
# addresses are proven here instead, against a fake peripheral window - the
# one thing about this release that CAN be checked without hardware. See the
# test's own header for what it deliberately does not claim to prove.
R0440_TEST="$ROOT/releases/R0440_Display_DMA_Line_Copy/tests/host/test_dma_arith.c"
R0440_BIN="${TMPDIR:-/tmp}/aminds_r0440_dma_arith.$$"
echo "  freestanding compile + RUN: R0440 DMA line-copy arithmetic check"
$CC -std=c17 -ffreestanding -fno-builtin -mgeneral-regs-only \
    -Wall -Wextra -Werror -I "$ROOT/include" -I "$ROOT/src/hal/rpi4" \
    "$R0440_TEST" -o "$R0440_BIN"
"$R0440_BIN" || { rm -f "$R0440_BIN"; exit 1; }
rm -f "$R0440_BIN"
FW="-std=c17 -ffreestanding -fno-builtin -mgeneral-regs-only -Wall -Wextra -Werror -fsyntax-only -I $ROOT/include -I $ROOT/firmware/rp2040/include"
echo "  freestanding syntax check: firmware/rp2040/src/am_kbd_state.c"
$CC $FW "$ROOT/firmware/rp2040/src/am_kbd_state.c"
echo "  freestanding syntax check: firmware/rp2040/src/am_packetizer.c"
$CC $FW "$ROOT/firmware/rp2040/src/am_packetizer.c"
echo "  freestanding syntax check: firmware/rp2040/src/am_keymap.c"
$CC $FW "$ROOT/firmware/rp2040/src/am_keymap.c"
echo "  freestanding syntax check: firmware/rp2040/src/am_hid_report.c"
$CC $FW "$ROOT/firmware/rp2040/src/am_hid_report.c"
echo "  freestanding syntax check: firmware/rp2040/src/am_hid_mount.c"
$CC $FW "$ROOT/firmware/rp2040/src/am_hid_mount.c"
echo "  [PASS] the input driver and RP2040 firmware logic compile freestanding"
