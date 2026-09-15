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
# 2026-09-12 erratum, found by R0461's Gate 3: R0460 made main.c print
# AMINDS_IMAGE_NAME and AMINDS_IMAGE_CONFIG, which the rpi4 CMakeLists
# bakes in as compile definitions (defaulting to "unnamed-build"). This
# check compiles main.c OUTSIDE that CMake scope, so from R0460 the
# `verify` target failed here with "AMINDS_IMAGE_NAME undeclared" -
# in a release that never ran `verify` after the change. Supplying them
# here is the repair: it keeps the absence of the definition a DEFECT in
# a real image, since the value below is visibly not an image name.
echo "  freestanding syntax check: src/hal/rpi4/main.c (ADR-0016 C10 size assertions)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           "$ROOT/src/hal/rpi4/main.c"
# R0463: the EMMC2 block device and the SHA-256 are in no image link until the
# storage stage lands, so a freestanding-only defect would ship uncaught here
# too. (The host unit tests compile them hosted, which is not the same.)
echo "  freestanding syntax check: src/hal/rpi4/am_sd_rpi4.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/am_sd_rpi4.c"
echo "  freestanding syntax check: src/hal/rpi4/am_sha256.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/am_sha256.c"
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
