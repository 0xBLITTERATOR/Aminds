#!/usr/bin/env bash
#
# hotloop_r0573.sh - R0572's hotloop_r0572.sh method (releases/R0572_External_Drives_Menu/tests/host/hotloop_r0572.sh; docs/gate3/hotloop_12_9.txt) applied to R0573's pair: the symbols holding enter_one_cck's code
# (nm -S; with -flto it is inlined: the callers are read too) are disassembled in two ELFs, addresses and immediates of 6+ hex digits stripped as R0572 strips them, and their sizes and differing
# lines listed. The pair: OFF = the USB-host-only image (-DAMINDS_USB_HOST=ON), ON = the same + -DAMINDS_USB_KBD=ON (the images are drive-less, so the drives' per-clock loop is out of both). It adds
# kbd_input_poll (the drain, core 0's one changed body) and its callers' sizes. A record, not a verdict: the reading is in Gate 3's record.
# Usage: bash hotloop_r0573.sh <OFF aminds_rpi4_boot.elf> <ON aminds_rpi4_boot.elf> <out-dir>
set -u
export LC_ALL=C
OFFE="${1:?usage: hotloop_r0573.sh <off.elf> <on.elf> <out-dir>}"; ONE="${2:?usage}"; mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
for n in off:"${OFFE}" on:"${ONE}"; do
    k="${n%%:*}"; e="${n#*:}"
    "${TCBIN}/aarch64-none-elf-nm" -S --size-sort "${e}" | grep -E ' (enter_one_cck|am_bus_elapse|am_bus_cpu_cycle|am_bus_instruction_boundary|am_machine_step|kbd_input_poll|guest_run_kickstart|ks_field)(\.|$)' > "${OUT}/${k}.syms.txt"
    echo "  ${k}: $(while read -r _ sz _ nm; do printf '%s %d; ' "${nm}" "$((16#${sz}))"; done < "${OUT}/${k}.syms.txt")"
    for s in $(awk '{print $4}' "${OUT}/${k}.syms.txt"); do
        "${TCBIN}/aarch64-none-elf-objdump" -d --no-show-raw-insn --disassemble="${s}" "${e}" | sed -E 's/^ *[0-9a-f]+:\t//; s/[0-9a-f]{6,} <[^>]*>//g' > "${OUT}/${k}.${s}.dis"
    done
done
for f in "${OUT}"/off.*.dis; do
    s="${f#${OUT}/off.}"; s="${s%.dis}"
    [ -f "${OUT}/on.${s}.dis" ] || { echo "  ${s}: absent in the ON image"; continue; }
    mk() { sed -E 's/[0-9a-f]+ <[^>]*>/T/g; s/#-?(0x)?[0-9a-f]+/#/g; s/0x[0-9a-f]+/X/g' "$1"; }   # the structure check's mask: every immediate, offset and symbolic address
    echo "  ${s}: OFF $(grep -c . "${f}") lines, ON $(grep -c . "${OUT}/on.${s}.dis") lines, $(diff "${f}" "${OUT}/on.${s}.dis" | grep -c '^[<>]') differing; with every immediate masked: $(diff <(mk "${f}") <(mk "${OUT}/on.${s}.dis") | grep -c '^[<>]') differing"
done
