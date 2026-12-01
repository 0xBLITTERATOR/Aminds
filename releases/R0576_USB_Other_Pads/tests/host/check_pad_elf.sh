#!/usr/bin/env bash
#
# check_pad_elf.sh - R0576 (a copy of R0574's check_ptr_elf.sh, which it does not edit; spec usb_other_pads.md OP-15.1 T-K-NAMES, T-DRAIN; Gate 3, 2026-12-01): R0573's two ELF checks (check_kbd_names.sh, check_kbd_drain.sh; their rows live in
# releases/R0573_USB_Keyboard/tests/host/kbd_elf_checks.py, amended there by name) read on the USB-PAD candidate's cut listings, releases/R0576_USB_Other_Pads/tests/host/fixture_pad_elf/ (made by
# `kbd_elf_checks.py make-fixture` from the usb-pad candidate kernel8-r0576-f, a default F image as the OFF one and the candidate's build directory): T-K-NAMES (usb_ptr.o, am_hid_select.o and am_hid_descriptor.o name nothing of the port, a model, the menu, the bridge,
# am_pad_quirk_) and T-DRAIN with the usbh_kbd_free row and the global-symbol rows of the shared publisher, each with its --selftest. On an ELF use R0573's two wrappers directly (they read a usb-ptr image).
# Usage: bash check_pad_elf.sh names|drain [--selftest]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
K="${HERE}/../../../R0573_USB_Keyboard/tests/host/kbd_elf_checks.py"
cmd="${1:?usage: check_pad_elf.sh names|drain [--selftest]}"; shift
exec python3 -I -B "${K}" "${cmd}" --fx "${HERE}/fixture_pad_elf" "$@"
