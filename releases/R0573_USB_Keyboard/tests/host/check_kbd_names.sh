#!/usr/bin/env bash
#
# check_kbd_names.sh - R0573 T-K-NAMES (spec usb_keyboard.md revision 5, KB-5.5, KB-14.1): core 3 calls no function of the port, a model, the menu or the bridge: usb_kbd.o's
# undefined symbols name nothing of am_input_, am_disk_, am_machine, kbd_input_ (N1); core 3's text names no uart0_ (N2: the nine objects' undefined symbols, and the functions of
# the worker's and the K range in the linked ELF). One line per row, [PASS]/[FAIL]; exit 1 on a failure, 2 on a usage error.
#   --selftest   plants a mutant per prefix and per N2 form and requires its row and no other to fail (on the ELF if given, else on the fixture_kbd_elf/ cut).
# Usage: bash check_kbd_names.sh [--selftest] [--bdir <the build's CMakeFiles/aminds_rpi4_boot.dir>] [<usb-kbd aminds_rpi4_boot.elf>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SELF=(); BDIR=""
while [ $# -gt 0 ]; do case "$1" in --selftest) SELF=(--selftest); shift;; --bdir) BDIR="$2"; shift 2;; -*) echo "usage: $0 [--selftest] [--bdir <dir>] [<elf>]"; exit 2;; *) break;; esac; done
ELF="${1:-${KBD_ELF:-}}"
if [ -n "${ELF}" ]; then
    [ -f "${ELF}" ] || { echo "usage: $0: ${ELF} is not a file"; exit 2; }
    LC_ALL=C grep -aq ' usb-kbd=on' "${ELF}" || { echo "[FAIL] ${ELF} is not a usb-kbd image (no usb-kbd=on in its banner)"; exit 2; }
    [ -n "${BDIR}" ] || BDIR="$(dirname "${ELF}")/CMakeFiles/aminds_rpi4_boot.dir"
    [ -f "${BDIR}/usb_kbd.c.obj" ] || { echo "[FAIL] ${BDIR}/usb_kbd.c.obj is missing (give --bdir)"; exit 2; }
    export NM="${TCB}/aarch64-none-elf-nm" OBJDUMP="${TCB}/aarch64-none-elf-objdump"
    exec python3 -I -B "${HERE}/kbd_elf_checks.py" names "${SELF[@]}" --bdir "${BDIR}" "${ELF}"
fi
exec python3 -I -B "${HERE}/kbd_elf_checks.py" names "${SELF[@]}"
