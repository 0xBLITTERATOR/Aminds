#!/usr/bin/env bash
#
# check_ptr_elf.sh - R0574 (spec usb_mouse_joystick.md MJ-11.5, MJ-13.1 T-K-NAMES and T-DRAIN; a dated note of Gate 3, 2026-11-29): R0573's two ELF checks (check_kbd_names.sh, check_kbd_drain.sh; their rows live in
# releases/R0573_USB_Keyboard/tests/host/kbd_elf_checks.py, amended there by name) read on the USB-POINTING candidate's cut listings, releases/R0574_USB_Mouse_Joystick/tests/host/fixture_ptr_elf/ (made by
# `kbd_elf_checks.py make-fixture` from the usb-ptr candidate, a default F image as the OFF one and the candidate's build directory): T-K-NAMES (usb_ptr.o names nothing of the port, a model, the menu, the bridge, am_hid_descriptor_,
# am_pad_quirk_) and T-DRAIN with the usbh_kbd_free row and the global-symbol rows of the shared publisher, each with its --selftest. On an ELF use R0573's two wrappers directly (they read a usb-ptr image).
# Usage: bash check_ptr_elf.sh names|drain [--selftest]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
K="${HERE}/../../../R0573_USB_Keyboard/tests/host/kbd_elf_checks.py"
cmd="${1:?usage: check_ptr_elf.sh names|drain [--selftest]}"; shift
exec python3 -I -B "${K}" "${cmd}" --fx "${HERE}/fixture_ptr_elf" "$@"
