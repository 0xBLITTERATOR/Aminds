#!/usr/bin/env bash
#
# check_den_worker.sh - R0542 (ADR-0081 D4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 3.4; ADR-0079 D3 W9 and ADR-0080 D5.4 as annotated) - THE W1-W9 SCAN OF THE CORES WORKER on the LINKED ELF of
# a cores image (C, H, W, K): the code reachable from smp_den_worker_main over direct branches, the whole image for rules 6 and 7, the
# assembly's form (rule 8) and the wrapper units' sources (rule 9). The rules are tests/den_worker_scan.py's header; one line per rule,
# [PASS]/[FAIL]; exit 1 on any failure, 2 on a usage error.
#
#   --selftest   plants each mutant of SPEC 3.4 (a PMU mrs, a wfi, a wfe, a blr, a call outside the list, a callee inlined, a PL011 literal,
#                an __aarch64_* reference, a stray ldaxr, a byte ldxrb, a seq++ on an _Atomic, b.ne, the address from CTX_REPL, a second bl,
#                a HAL include, mrs text in the K wrapper, a helper without always_inline) in a copy of the listing, the symbol list or the
#                sources, and requires its named rule AND NO OTHER to fail; the identity case must pass.
#
# Not in `verify`: it needs the Arm toolchain and an image linked with the Kickstart ROM (read in place by the build, never copied). It is
# run by name, on every cores image built - by releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh and by hand.
# Usage:  bash tests/check_den_worker.sh [--selftest] <aminds_rpi4_boot.elf> [C|H|W|K]
#         (the kind defaults to the ELF's banner: smp-cores=on with cores-k=on -> K, cores-fw=on -> W, board-hash=on -> H, else C)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ELF="${1:-}"; KIND="${2:-}"
[ -n "${ELF}" ] && [ -f "${ELF}" ] || { echo "usage: $0 [--selftest] <aminds_rpi4_boot.elf> [C|H|W|K]"; exit 2; }
OBJDUMP="${TCB}/aarch64-none-elf-objdump"; NM="${TCB}/aarch64-none-elf-nm"
[ -x "${OBJDUMP}" ] && [ -x "${NM}" ] || { echo "[FAIL] the Arm toolchain is not at ${TCB}"; exit 2; }
if [ -z "${KIND}" ]; then
    CFG=$(LC_ALL=C grep -a -o -m1 'smp-cores=on[^]]*' "${ELF}" | tr -d '\000' | head -1)
    case "${CFG}" in
        "") echo "[FAIL] ${ELF} is not a cores image (no smp-cores=on in its banner)"; exit 2;;
        *cores-k=on*) KIND=K;; *cores-fw=on*) KIND=W;; *) KIND=C;;
    esac
    if [ "${KIND}" = C ] && LC_ALL=C grep -a -q 'board-hash=on id=' "${ELF}"; then KIND=H; fi
fi
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_w9.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
"${OBJDUMP}" -d --no-show-raw-insn "${ELF}" > /dev/null 2>&1 || { echo "[FAIL] objdump cannot read ${ELF}"; exit 2; }
"${OBJDUMP}" -d "${ELF}" > "${X}/dis" && "${NM}" "${ELF}" > "${X}/nm" || { echo "[FAIL] objdump/nm failed"; exit 2; }
echo "=== R0542 check_den_worker.sh: W1-W9 on ${ELF} (kind ${KIND})$([ "${SELF}" -eq 1 ] && echo ', selftest') ==="
if [ "${SELF}" -eq 1 ]; then
    python3 -I -B "${ROOT}/tests/den_worker_scan.py" "${X}/dis" "${X}/nm" "${ELF}" "${KIND}" "${ROOT}" --selftest
else
    python3 -I -B "${ROOT}/tests/den_worker_scan.py" "${X}/dis" "${X}/nm" "${ELF}" "${KIND}" "${ROOT}"
fi
