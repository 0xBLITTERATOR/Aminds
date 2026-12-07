#!/usr/bin/env bash
#
# check_flip_worker.sh - R0546 (ADR-0084 D2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
# specs/flip_core.md 8) - THE F1-F10 SCAN OF THE FLIP WORKER on the LINKED ELF of every image that contains it (F, F-cut-off, M, calibration):
# the code reachable from smp_flip_worker_main over direct branches, the worker's assembly, the unit's and the cells header's sources (F9), the
# static stack chain (bound 2,048 bytes) and the whole-image exclusive/LSE census by image kind (a cores image: exactly ADR-0081 D4 rule 7's
# list; the calibration image: empty). The rules are tests/flip_worker_scan.py's header; one line per rule, [PASS]/[FAIL]; exit 1 on any failure,
# 2 on a usage error. The front-end is check_den_worker.sh's: objdump, nm -S, then the scanner under python3 -I -B, which imports
# tests/den_worker_scan.py's loaders by path without editing it.
#
#   --selftest   plants each mutant of SPEC 8 in a copy of the listing, the symbol list or the sources (a PMU mrs; an msr; a wfe in the worker; a
#                wfe in the assembly's idle tail; a blr; a call to uart0_puts; a movz/movk of 0xFE201000; the mailbox write address built outside
#                fw_mbox_call; a dc zva; a tlbi; a ldaxr in the worker; a ldaxr elsewhere in the image; a second bl in the assembly; the
#                descriptor loaded once before the wait; an adrp + ldr and an adrp + add + str of data outside the allow-list; fw_mbox of 144
#                bytes; fw_mbox 16 bytes into a line; #include "uart0.h"; #include "aminds/am_machine.h"; a helper without always_inline;
#                fw_mbox_call without noinline; msr text; a call of memset; an include in the header) and requires its rule AND NO OTHER to
#                fail; the identity case must pass.
#                R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-10): AMENDED BY
#                NAME - the rules are F1-F11 (F4, F6, F9 widened to fw_clean, F11 its barrier: tests/flip_worker_scan.py's header), and the selftest
#                adds the clean's mutants B1-B8b, each required to fail the SET of rules named for it and no other (A-4 row 17 amends D2's sentence).
#
# Not in `verify`: it needs the Arm toolchain and a linked flip image (the Kickstart ones read the ROM in place, never copied). Run by name and
# by releases/R0546_Flip_Core/tests/target/build_flip_images.sh on every image that holds the worker.
# Usage:  bash tests/check_flip_worker.sh [--selftest] <aminds_rpi4_boot.elf> [cores|cal]
#         (the kind defaults to the ELF's banner: flip-cal=on -> cal, else smp-cores=on -> cores; an image without flip-core=on is refused)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ELF="${1:-}"; KIND="${2:-}"
[ -n "${ELF}" ] && [ -f "${ELF}" ] || { echo "usage: $0 [--selftest] <aminds_rpi4_boot.elf> [cores|cal]"; exit 2; }
OBJDUMP="${TCB}/aarch64-none-elf-objdump"; NM="${TCB}/aarch64-none-elf-nm"
[ -x "${OBJDUMP}" ] && [ -x "${NM}" ] || { echo "[FAIL] the Arm toolchain is not at ${TCB}"; exit 2; }
CFG=$(LC_ALL=C grep -a -o -m1 'layout=[^]]*' "${ELF}" | tr -d '\000' | head -1)
case "${CFG}" in *flip-core=on*) ;; *) echo "[FAIL] ${ELF} is not a flip-core image (no flip-core=on in its banner)"; exit 2;; esac
if [ -z "${KIND}" ]; then
    case "${CFG}" in *flip-cal=on*) KIND=cal;; *smp-cores=on*) KIND=cores;; *) echo "[FAIL] ${ELF}: neither flip-cal=on nor smp-cores=on in its banner"; exit 2;; esac
fi
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_fscan.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
"${OBJDUMP}" -d "${ELF}" > "${X}/dis" && "${NM}" -S -n "${ELF}" > "${X}/nm" || { echo "[FAIL] objdump/nm failed"; exit 2; }
echo "=== R0546 check_flip_worker.sh: F1-F10 on ${ELF} (kind ${KIND})$([ "${SELF}" -eq 1 ] && echo ', selftest') ==="
if [ "${SELF}" -eq 1 ]; then
    python3 -I -B "${ROOT}/tests/flip_worker_scan.py" "${ROOT}/tests/den_worker_scan.py" "${X}/dis" "${X}/nm" "${ELF}" "${ROOT}" "${KIND}" --selftest
else
    python3 -I -B "${ROOT}/tests/flip_worker_scan.py" "${ROOT}/tests/den_worker_scan.py" "${X}/dis" "${X}/nm" "${ELF}" "${ROOT}" "${KIND}"
fi
