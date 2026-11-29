#!/usr/bin/env bash
#
# check_kbd_drain.sh - R0573 T-DRAIN (spec usb_keyboard.md revision 5, KB-12.5, KB-14.1): ONE INPUT SOURCE PER IMAGE, read on the ELFs. In the candidate (usb-kbd) ELF kbd_input_poll
# references g_usb_cells and not uart0_getc_nb (D1), no function references uart0_getc_nb (D2); in every OFF image kbd_input_poll references uart0_getc_nb and no wire symbol or
# form, and uart0_getc_nb is referenced elsewhere only by kbd_ingest_loop (D3); THE INSTRUCTION FORMS: usbh_kbd_publish holds exactly one stlr, the literal ldar count and no exclusive
# or LSE instruction (D4); kbd_input_poll an ldar of kbw.wr, an stlr of kbr.rd and no exclusive or LSE (D5). Under LTO uart0_getc_nb is inlined into kbd_input_poll: its reference is
# then the load of UART0's data register (0xFE201000), which is how the check reads it. --selftest: the three plain-instruction mutants of KB-12.5 and more, each failing its rows.
# OFF references: tests/target/build_off_refs_r0573.sh builds them (the base tree's default configuration, git archive c9242d33; the candidate tree's default and its USB-host-only image).
# Without an ELF the rows and the self-test run on the cut listings of fixture_kbd_elf/ (verify's case).
# Usage: bash check_kbd_drain.sh [--selftest] [--off <OFF image aminds_rpi4_boot.elf>]... [<usb-kbd aminds_rpi4_boot.elf>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SELF=(); OFFS=()
while [ $# -gt 0 ]; do case "$1" in --selftest) SELF=(--selftest); shift;; --off) OFFS+=(--off "$2"); shift 2;; -*) echo "usage: $0 [--selftest] [--off <elf>]... [<elf>]"; exit 2;; *) break;; esac; done
ELF="${1:-${KBD_ELF:-}}"
if [ -n "${ELF}" ]; then
    [ -f "${ELF}" ] || { echo "usage: $0: ${ELF} is not a file"; exit 2; }
    LC_ALL=C grep -aq ' usb-kbd=on' "${ELF}" || { echo "[FAIL] ${ELF} is not a usb-kbd image (no usb-kbd=on in its banner)"; exit 2; }
    for ((i = 1; i < ${#OFFS[@]}; i += 2)); do
        [ -f "${OFFS[i]}" ] || { echo "[FAIL] the OFF image ${OFFS[i]} is not a file"; exit 2; }
        LC_ALL=C grep -aq ' usb-kbd=on' "${OFFS[i]}" && { echo "[FAIL] ${OFFS[i]} carries usb-kbd=on: it is not an OFF image"; exit 2; }
    done
    [ "${#OFFS[@]}" -gt 0 ] || { echo "[FAIL] no OFF image given (--off <elf>; tests/target/build_off_refs_r0573.sh builds them)"; exit 2; }
    export NM="${TCB}/aarch64-none-elf-nm" OBJDUMP="${TCB}/aarch64-none-elf-objdump"
    exec python3 -I -B "${HERE}/kbd_elf_checks.py" drain "${SELF[@]}" "${OFFS[@]}" "${ELF}"
fi
exec python3 -I -B "${HERE}/kbd_elf_checks.py" drain "${SELF[@]}"
