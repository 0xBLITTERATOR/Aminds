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
