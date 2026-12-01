#!/usr/bin/env bash
#
# check_usb_worker.sh - R0568 (ADR-0090 D4 U1-U12, RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec revision 5, 5.3) - THE
# U1-U12 SCAN OF CORE 3's USB WORKER on the LINKED ELF of a USB-host image (the code reachable from usbh_worker_step over direct branches,
# smp_usb_worker.S's labels, the four worker objects and their sources). The rules are tests/usb_worker_scan.py's header; one line per rule,
# [PASS]/[FAIL]; exit 1 on any failure, 2 on a usage error. The den and flip scans' form (tests/check_den_worker.sh).
#
#   --selftest   plants each mutant of spec 5.3 (MU1-MU12, MU4b, MU4c, MU5a-MU5d, MU6a, MU6b, MU10b) in an in-memory copy of the inputs and
#                requires its named rule AND NO OTHER to fail (MU11: exactly {U3, U11}); the unmodified input must pass.
# The inputs: with an ELF (the argument, or USBH_ELF), its objdump -d and nm -S, the four objects beside it in its build directory
# (CMakeFiles/aminds_rpi4_boot.dir/usb_*.c.obj, or --objs <dir>), and the pre-R0568 smp_entry.S (git show BASE). Without one (verify's
# case): the ELF rules are SKIPPED, stated; --selftest runs on the FIXTURE, releases/R0568_USB_Enumeration/tests/host/fixture_usb_worker/
# (the disassembly of the range, the assembly and smp_idle cut from U's ELF at R0568's Gate 3, its nm rows of usbh_dma, usbh_state and
# usb0_cfg_names, the four objects' nm and objdump -h, the base's smp_entry.S), with the tree's own sources for U1 and U4.
# R0573 (ADR-0090 AMENDMENT A3, RATIFIED 2026-11-26; spec KB-5.2, KB-5.3, KB-5.7): on an image whose banner has " usb-kbd=on" the same ELF is read by K1-K8 and the three
# clauses of the exception (X1, X2, X3) over THE K RANGE, and --selftest plants one mutant per rule and per clause (MK*) beside the retained U mutants; the worker range
# ends at any call to an extern usbh_kbd_* function. Without usb-kbd=on the K rows print [SKIP]. K5 reads the build's own command lines (build.make, flags.make of
# the --objs directory). The K rows need an ELF: on the fixture (verify's case) they are skipped.
# Usage:  bash tests/check_usb_worker.sh [--selftest] [--objs <dir>] [<aminds_rpi4_boot.elf>]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
BASE=734a621826d64aa29470599ef24e6a57c74fc157   # R0568's Gate 3 base: smp_entry.S's pre-R0568 text
FX="${ROOT}/releases/R0568_USB_Enumeration/tests/host/fixture_usb_worker"
FX3="${ROOT}/releases/R0573_USB_Keyboard/tests/host/fixture_usb_kbd"   # R0573: the cut of the usb-kbd candidate (mk_fixture_usb_kbd.py)
FX4="${ROOT}/releases/R0574_USB_Mouse_Joystick/tests/host/fixture_usb_ptr"   # R0574: the cut of the usb-ptr candidate (mk_fixture_usb_ptr.py; the K lists of ADR-0090 A4.2)
FX5="${ROOT}/releases/R0576_USB_Other_Pads/tests/host/fixture_usb_pad"   # R0576 (amended by name, 2026-12-01): the cut of the usb-pad candidate kernel8-r0576-f (mk_fixture_usb_pad.py; the K lists of ADR-0090 A5.3)
SELF=0; OBJS=""
while [ $# -gt 0 ]; do case "$1" in --selftest) SELF=1; shift;; --objs) OBJS="$2"; shift 2;; -*) echo "usage: $0 [--selftest] [--objs <dir>] [<elf>]"; exit 2;; *) break;; esac; done
ELF="${1:-${USBH_ELF:-}}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0568_uw.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
if [ -n "${ELF}" ]; then
    [ -f "${ELF}" ] || { echo "usage: $0 [--selftest] [--objs <dir>] [<elf>]: ${ELF} is not a file"; exit 2; }
    OD="${TCB}/aarch64-none-elf-objdump"; NM="${TCB}/aarch64-none-elf-nm"
    [ -x "${OD}" ] && [ -x "${NM}" ] || { echo "[FAIL] the Arm toolchain is not at ${TCB}"; exit 2; }
    LC_ALL=C grep -aq ' usb-host=on' "${ELF}" || { echo "[FAIL] ${ELF} is not a USB-host image (no usb-host=on in its banner)"; exit 2; }
    [ -n "${OBJS}" ] || OBJS="$(dirname "${ELF}")/CMakeFiles/aminds_rpi4_boot.dir"
    mkdir -p "${X}/objs"
    for u in usb_worker usb_xhci usb_enum usb_hub; do
        o="${OBJS}/${u}.c.obj"; [ -f "${o}" ] || { echo "[FAIL] the object ${o} is missing (give --objs <the build's CMakeFiles/aminds_rpi4_boot.dir>)"; exit 2; }
        "${NM}" "${o}" > "${X}/objs/${u}.c.obj.nm" && "${OD}" -h "${o}" > "${X}/objs/${u}.c.obj.h" || exit 2
    done
    "${OD}" -d "${ELF}" > "${X}/dis" && "${NM}" -S "${ELF}" > "${X}/nm" || { echo "[FAIL] objdump/nm failed on ${ELF}"; exit 2; }
    git -C "${ROOT}" show "${BASE}:src/hal/rpi4/smp_entry.S" > "${X}/base_entry.S" 2>/dev/null || cp "${FX}/base_smp_entry.S" "${X}/base_entry.S"
    IN=("${X}/dis" "${X}/nm" "${X}/objs" "${ROOT}" "${X}/base_entry.S"); WHAT="${ELF}"
    if LC_ALL=C grep -aq ' usb-kbd=on' "${ELF}"; then   # R0573: the K range and the exception (the six objects and the build's command lines are read from the build directory)
        [ -f "${OBJS}/usb_kbd.c.obj" ] && [ -f "${OBJS}/build.make" ] && [ -f "${OBJS}/flags.make" ] || { echo "[FAIL] ${OBJS} lacks usb_kbd.c.obj, build.make or flags.make (a usb-kbd image's build directory)"; exit 2; }
        export NM="${NM}" OBJDUMP="${OD}"; IN+=(--bdir "${OBJS}"); WHAT="${ELF} (usb-kbd=on: K1-K8, X1-X3)"
    fi
else
    IN=("${FX}/dis.txt" "${FX}/nm.txt" "${FX}/objs" "${ROOT}" "${FX}/base_smp_entry.S"); WHAT="the fixture (fixture_usb_worker/)"
fi
echo "=== R0568/R0573 check_usb_worker.sh: U1-U12 (and K1-K9 on a usb-kbd image) on ${WHAT}$([ "${SELF}" -eq 1 ] && echo ', selftest') ==="
if [ "${SELF}" -eq 1 ]; then
    python3 -I -B "${ROOT}/tests/usb_worker_scan.py" "${IN[@]}" --selftest
    rc=$?   # [not exec: exec replaced the shell and skipped the EXIT trap, leaving its scratch directory behind (R0567's lesson)]
    if [ -z "${ELF}" ] && [ -f "${FX3}/dis.txt" ]; then   # R0573: verify's case also reads the K rows and mutants on the cut of the usb-kbd candidate's ELF
        echo "=== R0573 check_usb_worker.sh: U1-U12 and K1-K8, X1-X3 on the fixture (fixture_usb_kbd/), selftest ==="
        python3 -I -B "${ROOT}/tests/usb_worker_scan.py" "${FX3}/dis.txt" "${FX3}/nm.txt" "${FX3}/objs" "${ROOT}" "${FX}/base_smp_entry.S" --bdir "${FX3}/kb" --selftest || rc=1
    fi
    if [ -z "${ELF}" ] && [ -f "${FX4}/dis.txt" ]; then   # R0574 (ADR-0090 A4.2; 2026-11-29): the same on the cut of the usb-ptr candidate: the K lists with the second tenant and the fourteen deltas' mutants (MK1e-MK8e)
        echo "=== R0574 check_usb_worker.sh: U1-U12 and K1-K8, X1-X3 with the pointing tenant on the fixture (fixture_usb_ptr/), selftest ==="
        python3 -I -B "${ROOT}/tests/usb_worker_scan.py" "${FX4}/dis.txt" "${FX4}/nm.txt" "${FX4}/objs" "${ROOT}" "${FX}/base_smp_entry.S" --bdir "${FX4}/kb" --selftest || rc=1
    fi
    if [ -z "${ELF}" ] && [ -f "${FX5}/dis.txt" ]; then   # R0576 (ADR-0090 A5.3; 2026-12-01): the same on the cut of the usb-pad candidate: A5's lists (the walk and the selection in the K range), MK1e inverted, the K9 mutants
        echo "=== R0576 check_usb_worker.sh: U1-U12 and K1-K8, X1-X3 with the pad selection on the fixture (fixture_usb_pad/), selftest ==="
        python3 -I -B "${ROOT}/tests/usb_worker_scan.py" "${FX5}/dis.txt" "${FX5}/nm.txt" "${FX5}/objs" "${ROOT}" "${FX}/base_smp_entry.S" --bdir "${FX5}/kb" --selftest || rc=1
    fi
    exit ${rc}
fi
if [ -z "${ELF}" ]; then
    echo "  [SKIP] U1-U12 on an ELF: no USB-host image given (USBH_ELF unset; the build scripts set it, spec 5.3)"
    exit 0
fi
python3 -I -B "${ROOT}/tests/usb_worker_scan.py" "${IN[@]}"
exit $?
