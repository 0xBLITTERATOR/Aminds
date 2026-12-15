#!/usr/bin/env bash
#
# check_guest_syntax_r0592.sh - R0592 AT-8 (ADR-0097 KS-5.4(c); closes R-BAR-GUESTSYNTAX): tools/check_rpi4_driver_syntax.sh, which verify runs, compiles src/hal/rpi4/guest.c
# freestanding under -DAMINDS_KICKSTART=1 (no generated header any more: the ROM arrives through guest_set_kickstart_rom) and under -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1
# -DAMINDS_SMP_BARRIER=1, and main.c under -DAMINDS_KICKSTART=1 (the card stop, the ROM step) - and PASSES. Mutants on a scratch copy of tools/, src/, include/ and third_party/fatfs:
# M1 a syntax error in guest.c's Kickstart code, M2 in main.c's ROM step - each makes the script fail. CC defaults to the host's gcc (aarch64 here, -mgeneral-regs-only).
# Usage: bash check_guest_syntax_r0592.sh [tree-root]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
export CC="${CC:-gcc}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0592_gs.XXXXXX")"
trap 'python3 -I -B -c "import shutil,sys; p=sys.argv[1]; assert \"/r0592_gs.\" in p; shutil.rmtree(p)" "${W}"' EXIT
FAIL=0
echo "=== R0592 AT-8: guest.c's syntax pass under -DAMINDS_KICKSTART=1 ==="
sh "${ROOT}/tools/check_rpi4_driver_syntax.sh" > "${W}/out.txt" 2>&1; rc=$?
if [ "${rc}" -eq 0 ] && grep -qF 'src/hal/rpi4/guest.c (AMINDS_KICKSTART: the Kickstart stage, no generated header)' "${W}/out.txt" \
   && grep -qF 'src/hal/rpi4/guest.c (AMINDS_KICKSTART + AMINDS_SMP + AMINDS_SMP_BARRIER)' "${W}/out.txt" \
   && grep -qF 'src/hal/rpi4/main.c (AMINDS_KICKSTART: the stage'"'"'s own code)' "${W}/out.txt" && grep -qF '[PASS] the input driver' "${W}/out.txt"; then
    echo "  [PASS] the script ran guest.c under AMINDS_KICKSTART (twice, the second with the SMP barrier) and main.c under AMINDS_KICKSTART, and passed"
else echo "  [FAIL] the syntax script (rc ${rc}): $(tail -2 "${W}/out.txt" | tr '\n' ' ')"; FAIL=1; fi
mutant() {   # mutant <id> <file> <anchor> <replacement> <why>
    rm -rf "${W}/m"; mkdir -p "${W}/m/third_party"
    cp -r "${ROOT}/tools" "${ROOT}/src" "${ROOT}/include" "${W}/m/"; cp -r "${ROOT}/third_party/fatfs" "${W}/m/third_party/"
    python3 -I -B - "${W}/m/$2" "$3" "$4" <<'PY' || { echo "  [FAIL] $1: the mutant could not be made"; FAIL=1; return; }
import sys
p, a, b = sys.argv[1:4]
s = open(p, encoding="utf-8").read()
assert s.count(a) == 1, s.count(a)
open(p, "w", encoding="utf-8").write(s.replace(a, b))
PY
    if sh "${W}/m/tools/check_rpi4_driver_syntax.sh" > "${W}/m.txt" 2>&1; then echo "  [FAIL] $1 SURVIVED: $5"; FAIL=1; else echo "  [PASS] $1 KILLED: $5"; fi
}
mutant M1 src/hal/rpi4/guest.c '    if (am_memory_load_rom(&m->memory, g_ks_rom, g_ks_rom_size) != AM_OK) {' '    if (am_memory_load_rom_no_such(&m->memory, g_ks_rom, g_ks_rom_size) != AM_OK) {' "a call to an undeclared function in guest.c's Kickstart code"
mutant M2 src/hal/rpi4/main.c '    guest_set_kickstart_rom(g_ks_rom_buf, len, g_ks_rom_hex);
    return 1;' '    guest_set_kickstart_rom(g_ks_rom_buf, len, g_ks_rom_hex, 1);
    return 1;' "a wrong argument count in main.c's ROM step"
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-8: ALL CHECKS PASS" || echo "R0592 AT-8: FAIL"
exit "${FAIL}"
