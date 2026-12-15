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
FLAGS="-std=c17 -ffreestanding -fno-builtin -mgeneral-regs-only -Wall -Wextra -Werror -fsyntax-only -I $ROOT/include -I $ROOT/src/hal -I $ROOT/src/hal/rpi4"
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
# R0463 Gate 3 part 4 - A GAP FOUND WHILE WIRING THE STAGE, and closed here.
#
# main.c's Kickstart half - ks_on_start, ks_on_status, and from this part the
# whole storage stage - lives behind #ifdef AMINDS_KICKSTART. That macro is
# defined ONLY by a cross build configured with AMINDS_KICKSTART_ROM, i.e.
# only on a machine holding the Kickstart ROM. The line above compiles main.c
# WITHOUT it, so every Kickstart-only statement in this file - R0449's
# callbacks, R0454's D8 block, R0463's two stop points - has until now been
# compiled by nobody in `verify`: a typo in them would surface for the first
# time in Francesco's own image build, on the day of a board sitting.
#
# The second pass below defines the macro and syntax-checks the same file
# again. It compiles NO ROM and needs none: the ROM's bytes reach the image
# through guest.c's generated header, not through main.c. It is a syntax
# check, not a link, exactly as the pass above. [R0592: there is no generated header any more; the ROM is read from the card.]
echo "  freestanding syntax check: src/hal/rpi4/main.c (AMINDS_KICKSTART: the stage's own code)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_KICKSTART=1 \
           "$ROOT/src/hal/rpi4/main.c"
# R0534 (specs/substrate_probe.md 6.4): the substrate probe lives behind a
# build option that is OFF in every shipped image, so nothing else in `verify`
# compiles it; two passes keep it honest - once with no skip token and once with
# all eight, because -Wunused-function must stay clean under every combination
# (the unit's markers are unused when every read they serve is skipped).
# AMINDS_IMAGE_NAME/_CONFIG are supplied as main.c's pass supplies them.
echo "  freestanding syntax check: src/hal/rpi4/substrate_probe.c (no skip token)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           "$ROOT/src/hal/rpi4/substrate_probe.c"
echo "  freestanding syntax check: src/hal/rpi4/substrate_probe.c (all eight skip tokens)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAM_SP_SKIP_CPUECTLR=1 -DAM_SP_SKIP_CPUACTLR=1 -DAM_SP_SKIP_L2CTLR=1 \
           -DAM_SP_SKIP_CBAR=1 -DAM_SP_SKIP_GICD=1 -DAM_SP_SKIP_GICC=1 \
           -DAM_SP_SKIP_CPTR=1 -DAM_SP_SKIP_CPACR=1 \
           "$ROOT/src/hal/rpi4/substrate_probe.c"
# R0535 (ADR-0074; specs/secondary_release.md 2.8): the secondary release lives
# behind AMINDS_SMP, which is OFF in every shipped image, so nothing else in
# `verify` compiles main.c's four AMINDS_SMP sites or core 0's side of the
# release. Three passes: main.c with the option (the plain sites), main.c with
# the option and AMINDS_KICKSTART (the status-line field lives in the Kickstart
# stage), and smp_rpi4.c itself. smp_entry.S is assembly and is checked by
# tests/check_smp_release.sh.
echo "  freestanding syntax check: src/hal/rpi4/main.c (AMINDS_SMP: the secondary release's call sites)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_SMP=1 \
           "$ROOT/src/hal/rpi4/main.c"
echo "  freestanding syntax check: src/hal/rpi4/main.c (AMINDS_KICKSTART + AMINDS_SMP: the status-line field)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 \
           "$ROOT/src/hal/rpi4/main.c"
echo "  freestanding syntax check: src/hal/rpi4/smp_rpi4.c (AMINDS_SMP)"
$CC $FLAGS -DAMINDS_SMP=1 "$ROOT/src/hal/rpi4/smp_rpi4.c"
# R0536 (ADR-0075; specs/barrier_instrument.md 2.7): the barrier instrument lives
# behind AMINDS_SMP_BARRIER, OFF in every shipped image. main.c's three gated
# blocks (the include, the ring registration with its _Static_asserts, the
# status field) need AMINDS_KICKSTART as well as the two options; smp_bar.c is
# core 0's side. The specification's third pass, guest.c with the same three
# macros, is NOT here: under AMINDS_KICKSTART guest.c includes kickstart_image.h,
# which configure generates from the ROM into a build directory, so it cannot
# run where verify runs (R0536 Gate 3 notes, finding 1). guest.c's two gated
# calls are compiled by every K-BAR image build.
echo "  freestanding syntax check: src/hal/rpi4/main.c (AMINDS_KICKSTART + AMINDS_SMP + AMINDS_SMP_BARRIER: the barrier's three blocks)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 \
           "$ROOT/src/hal/rpi4/main.c"
# R0592 (ADR-0097, RATIFIED by Francesco 2026-12-15; spec KS-5.4c): the pass the comment above says "is NOT here" IS here now. guest.c no longer includes a
# generated header (the ROM is the card's: kickstart_image.h is gone, KS-4.1), so it can be syntax-checked under -DAMINDS_KICKSTART=1 where verify runs.
# This CLOSES R-BAR-GUESTSYNTAX (STANDING_REGISTER_STATE.md): the Kickstart half of guest.c has a verify-time compile pass.
echo "  freestanding syntax check: src/hal/rpi4/guest.c (AMINDS_KICKSTART: the Kickstart stage, no generated header)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_KICKSTART=1 \
           "$ROOT/src/hal/rpi4/guest.c"
echo "  freestanding syntax check: src/hal/rpi4/guest.c (AMINDS_KICKSTART + AMINDS_SMP + AMINDS_SMP_BARRIER)"
$CC $FLAGS -DAMINDS_IMAGE_NAME='"syntax-check-only"' \
           -DAMINDS_IMAGE_CONFIG='"syntax-check-only"' \
           -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 \
           "$ROOT/src/hal/rpi4/guest.c"
echo "  freestanding syntax check: src/hal/rpi4/smp_bar.c (AMINDS_SMP + AMINDS_SMP_BARRIER)"
$CC $FLAGS -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 "$ROOT/src/hal/rpi4/smp_bar.c"
# R0463: the EMMC2 block device and the SHA-256. Both are in the Pi 4 image
# since Gate 3 parts 3 and 4, so a freestanding defect would now fail the
# cross build as well - but this check runs in the HOST `verify`, where no
# cross toolchain is required, and it is what catches such a defect for a
# developer who never configures the cross build. (The host unit tests compile
# them hosted, which is not the same environment.)
echo "  freestanding syntax check: src/hal/rpi4/am_sd_rpi4.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/am_sd_rpi4.c"
echo "  freestanding syntax check: src/hal/rpi4/am_sha256.c"
$CC $FLAGS "$ROOT/src/hal/rpi4/am_sha256.c"
# R0568 (ADR-0090 D1, D2; spec revision 5, 1, 2; RATIFIED by Francesco 2026-11-23): the USB host lives behind AMINDS_USB_HOST, OFF in every
# shipped image, so nothing else compiles its units in verify. Its eight C files (core 0's usb_boot.c and the cells, the four worker units)
# and am_fb_rpi4.c under the widened directive, each with AM_CORES_USB, as the image's CMake gives it.
echo "  freestanding syntax check: src/hal/rpi4/usb_boot.c, smp_usb_ctx.c (AM_CORES_USB)"
$CC $FLAGS -DAMINDS_SMP=1 -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1 "$ROOT/src/hal/rpi4/usb_boot.c"
$CC $FLAGS -DAM_CORES_USB=1 "$ROOT/src/hal/rpi4/smp_usb_ctx.c"
echo "  freestanding syntax check: src/hal/rpi4/usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c (AM_CORES_USB: core 3's worker)"
for u in usb_worker usb_xhci usb_enum usb_hub; do $CC $FLAGS -DAM_CORES_USB=1 "$ROOT/src/hal/rpi4/$u.c"; done
echo "  freestanding syntax check: src/hal/rpi4/am_fb_rpi4.c (AM_CORES_USB: am_fb_rpi4_probe_property under the widened directive)"
$CC $FLAGS -DAM_CORES_USB=1 "$ROOT/src/hal/rpi4/am_fb_rpi4.c"
# R0573 (ADR-0093; spec usb_keyboard.md KB-3.10, KB-12): the keyboard behind AMINDS_USB_KBD (AM_CORES_USB_KBD, which needs AM_CORES_USB), OFF in every shipped image: usb_kbd.c (the K range's glue),
# the worker, usb_boot.c and smp_usb_ctx.c and kbd_input.c's wire body, each compiled with both macros as the image's CMake gives them.
echo "  freestanding syntax check: src/hal/rpi4/usb_kbd.c (AM_CORES_USB + AM_CORES_USB_KBD: the virtual keyboard MCU on core 3)"
$CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 "$ROOT/src/hal/rpi4/usb_kbd.c"
echo "  freestanding syntax check: src/hal/rpi4/usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c (AM_CORES_USB + AM_CORES_USB_KBD: the keyboard's hooks)"
for u in usb_worker usb_xhci usb_enum usb_hub; do $CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 "$ROOT/src/hal/rpi4/$u.c"; done
echo "  freestanding syntax check: src/hal/rpi4/usb_boot.c, smp_usb_ctx.c, kbd_input.c (AM_CORES_USB + AM_CORES_USB_KBD: core 0's tables and the wire's drain)"
$CC $FLAGS -DAMINDS_SMP=1 -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 "$ROOT/src/hal/rpi4/usb_boot.c"
$CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 "$ROOT/src/hal/rpi4/smp_usb_ctx.c"
$CC $FLAGS -DAM_CORES=1 -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 "$ROOT/src/hal/rpi4/kbd_input.c"
# R0574 (ADR-0090 A4, ADR-0093 A1; spec usb_mouse_joystick.md MJ-2, MJ-3; a dated note of Gate 3, 2026-11-29): the pointing glue behind AMINDS_USB_PTR (AM_CORES_USB_PTR, which needs AM_CORES_USB_KBD), OFF in every shipped
# image: usb_ptr.c, the worker's four files and core 0's usb_boot.c with the three macros as the image's CMake gives them (kbd_input.c is not edited by R0574).
echo "  freestanding syntax check: src/hal/rpi4/usb_ptr.c (AM_CORES_USB + AM_CORES_USB_KBD + AM_CORES_USB_PTR: the mouse and the pad on core 3)"
$CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 "$ROOT/src/hal/rpi4/usb_ptr.c"
echo "  freestanding syntax check: usb_kbd.c, usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c, usb_boot.c (AM_CORES_USB_PTR: the pointing hooks and the pad table)"
for u in usb_kbd usb_worker usb_xhci usb_enum usb_hub; do $CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 "$ROOT/src/hal/rpi4/$u.c"; done
$CC $FLAGS -DAMINDS_SMP=1 -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 "$ROOT/src/hal/rpi4/usb_boot.c"
# R0576 (ADR-0090 A5; spec usb_other_pads.md section 2, OP-3.6; Gate 3, 2026-12-01): the Pi-only selection behind AMINDS_USB_PAD (AM_CORES_USB_PAD), OFF in every shipped image: ONE compile line (M7 of
# check_usbhid_move.sh asserts the ten units' lines, not the absence of others: unchanged).
echo "  freestanding syntax check: src/hal/rpi4/am_hid_select.c (AM_CORES_USB + AM_CORES_USB_KBD + AM_CORES_USB_PTR + AM_CORES_USB_PAD: the selection on core 3)"
$CC $FLAGS -DAM_CORES_USB=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1 "$ROOT/src/hal/rpi4/am_hid_select.c"
FW="-std=c17 -ffreestanding -fno-builtin -mgeneral-regs-only -Wall -Wextra -Werror -fsyntax-only -I $ROOT/include -I $ROOT/src/hal/usbhid"
echo "  freestanding syntax check: src/hal/usbhid/am_kbd_state.c"
$CC $FW "$ROOT/src/hal/usbhid/am_kbd_state.c"
echo "  freestanding syntax check: src/hal/usbhid/am_packetizer.c"
$CC $FW "$ROOT/src/hal/usbhid/am_packetizer.c"
echo "  freestanding syntax check: src/hal/usbhid/am_keymap.c"
$CC $FW "$ROOT/src/hal/usbhid/am_keymap.c"
echo "  freestanding syntax check: src/hal/usbhid/am_hid_report.c"
$CC $FW "$ROOT/src/hal/usbhid/am_hid_report.c"
echo "  freestanding syntax check: src/hal/usbhid/am_hid_mount.c"
$CC $FW "$ROOT/src/hal/usbhid/am_hid_mount.c"
# R0473: the boot-mouse converter. Note what this list does NOT contain
# and cannot: firmware/rp2040/src/main.c needs TinyUSB and the Pico SDK,
# so the mount branch, ptr_service and the timebase have NO compiler in
# this repository at all - see R-FW1. Everything else was pushed out of
# that file precisely so that it could be checked here.
echo "  freestanding syntax check: src/hal/usbhid/am_mouse_report.c"
$CC $FW "$ROOT/src/hal/usbhid/am_mouse_report.c"
echo "  freestanding syntax check: src/hal/usbhid/am_hid_descriptor.c"
$CC $FW "$ROOT/src/hal/usbhid/am_hid_descriptor.c"
echo "  freestanding syntax check: src/hal/usbhid/am_pad_report.c"
$CC $FW "$ROOT/src/hal/usbhid/am_pad_report.c"
echo "  freestanding syntax check: src/hal/usbhid/am_hostmap.c"
$CC $FW "$ROOT/src/hal/usbhid/am_hostmap.c"
echo "  freestanding syntax check: src/hal/usbhid/am_pad_quirk.c"
$CC $FW "$ROOT/src/hal/usbhid/am_pad_quirk.c"
# R0567 (ADR-0089 D1, D2; specs/usb_probe.md 10.4): the USB board probe lives behind AMINDS_USB_PROBE, OFF in every shipped image, so nothing
# else in `verify` compiles it; the R0534 form - its two units with the option's definition, and am_fb_rpi4.c with it (its new function,
# am_fb_rpi4_probe_property, is otherwise compiled only in the probe image).
echo "  freestanding syntax check: src/hal/rpi4/pcie_rpi4.c (AM_USB_PROBE)"
$CC $FLAGS -DAM_USB_PROBE=1 "$ROOT/src/hal/rpi4/pcie_rpi4.c"
echo "  freestanding syntax check: src/hal/rpi4/usb_probe.c (AM_USB_PROBE)"
$CC $FLAGS -DAM_USB_PROBE=1 "$ROOT/src/hal/rpi4/usb_probe.c"
echo "  freestanding syntax check: src/hal/rpi4/am_fb_rpi4.c (AM_USB_PROBE: am_fb_rpi4_probe_property)"
$CC $FLAGS -DAM_USB_PROBE=1 "$ROOT/src/hal/rpi4/am_fb_rpi4.c"
echo "  [PASS] the input driver and RP2040 firmware logic compile freestanding"
