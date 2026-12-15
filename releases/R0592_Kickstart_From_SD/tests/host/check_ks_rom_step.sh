#!/usr/bin/env bash
#
# check_ks_rom_step.sh - R0592 AT-4 (spec KS-13 AT-4): extracts the board's own ks_card_stop / ks_rom_step text from src/hal/rpi4/main.c, compiles
# test_ks_rom_step.c against it, runs it (must PASS), then makes MUTANTS of the extracted text (python exact replacement on the scratch copy, never sed) and
# requires each to FAIL the test:
#   M1 two refusals' token strings swapped (absent <-> unknown);   M2 a refusal falls through to guest_set_kickstart_rom (the UNKNOWN refusal's `goto refuse` removed);
#   M3 the UART flush removed;   M4 the refusal path returns 1;   M5 the stop screen is not drawn;   M6 the headline is not accented;   M7 the ABSENT refusal
#   prints the READ token (a swap of the absent and read headlines is caught by the headline check);
# (the 4th mutant of the spec, the drives.txt read moved before the ROM step, is killed by B7 of check_ks_boot.sh, which checks the real kernel_main.)
# Usage: check_ks_rom_step.sh [ROM]   (default: $AMINDS_R0521_ROM or the repository's usual path). Scratch under TMPDIR, removed by a trap on its exact path.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM="${1:-${AMINDS_R0521_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}}"
[ -f "${ROM}" ] || { echo "  [FAIL] the Kickstart ROM is required and not present: ${ROM} (this check never skips)"; exit 2; }
W="$(mktemp -d "${TMPDIR:-/tmp}/r0592_ksstep.XXXXXX")" || exit 2
trap 'rm -f "${W}"/*.inc "${W}"/t_* && rmdir "${W}"' EXIT
CFLAGS=(-std=gnu11 -O1 -Wall -Wextra -DAMINDS_KICKSTART=1 -I"${ROOT}/src/hal/rpi4" -I"${ROOT}/src/hal" -I"${ROOT}/include")
SRC=("${HERE}/test_ks_rom_step.c" "${ROOT}/src/hal/am_kickstart_rom.c" "${ROOT}/src/hal/rpi4/am_sha256.c")
FAIL=0
build_run() {   # build_run <inc> <exe>; returns the test's exit code (99 if the build failed)
    gcc "${CFLAGS[@]}" -Wno-unused-function -Wno-unused-variable -Wno-unused-parameter -DKS_INC="\"$1\"" "${SRC[@]}" -o "$2" > "$2.build.log" 2>&1 || return 99
    "$2" "${ROM}" > "$2.out" 2>&1
}
bash "${HERE}/extract_ks_rom_driver.sh" "${ROOT}/src/hal/rpi4/main.c" "${W}/real.inc" || { echo "  [FAIL] extract_ks_rom_driver.sh"; exit 1; }
echo "  [PASS] extract_ks_rom_driver.sh: ks_sd_error, ks_card_stop, ks_rom_step taken verbatim from src/hal/rpi4/main.c ($(wc -l < "${W}/real.inc") lines)"
build_run "${W}/real.inc" "${W}/t_real"; rc=$?
if [ "${rc}" -eq 0 ]; then echo "  [PASS] the board's text: $(grep -m1 -o '=== [0-9]* checks, 0 failures ===' "${W}/t_real.out")"
else echo "  [FAIL] the board's text fails the test (rc ${rc}):"; head -20 "${W}/t_real.out" "${W}/t_real.build.log" 2>/dev/null; FAIL=1; fi
mutant() {   # mutant <name> <python expression building the new text from `s`>
    python3 -I - "${W}/real.inc" "${W}/m.inc" "$1" <<'PY'
import sys
src, dst, name = sys.argv[1:4]
s = open(src).read()
def rep(a, b, n=1):
    global s
    assert s.count(a) == n, (name, s.count(a), a)
    s = s.replace(a, b)
if name == "M1":
    rep('uart0_puts("[KSROM] REFUSED absent fr=");', 'uart0_puts("@@A@@");'); rep('uart0_puts("[KSROM] REFUSED unknown size=");', 'uart0_puts("[KSROM] REFUSED absent fr=");'); rep('uart0_puts("@@A@@");', 'uart0_puts("[KSROM] REFUSED unknown size=");')
elif name == "M2":
    rep('        kind = AM_KSROM_MSG_UNKNOWN;\n        goto refuse;', '        kind = AM_KSROM_MSG_UNKNOWN;')
elif name == "M3":
    rep('    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */\n    return 0;', '    return 0;')
elif name == "M4":
    rep('    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */\n    return 0;', '    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */\n    return 1;')
elif name == "M5":
    rep('    am_fb_rpi4_stop_screen(&g_fb, lines, accent, nl);\n', '')
elif name == "M6":
    rep('accent[i] = (uint8_t)(i == 0u);', 'accent[i] = 0u;')
elif name == "M7":
    rep('        kind = AM_KSROM_MSG_ABSENT;\n        goto refuse;', '        kind = AM_KSROM_MSG_READ;\n        goto refuse;')
open(dst, "w").write(s)
PY
}
for m in M1 M2 M3 M4 M5 M6 M7; do
    if ! mutant "${m}"; then echo "  [FAIL] ${m}: the mutation did not apply (an anchor moved)"; FAIL=1; continue; fi
    build_run "${W}/m.inc" "${W}/t_${m}"; rc=$?
    if [ "${rc}" -eq 99 ]; then echo "  [FAIL] ${m}: the mutant did not compile (a mutant must build and FAIL the test)"; FAIL=1
    elif [ "${rc}" -ne 0 ]; then echo "  [PASS] mutant ${m} KILLED ($(grep -c '\[FAIL\]' "${W}/t_${m}.out") failed checks)"
    else echo "  [FAIL] mutant ${m} SURVIVED"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-4: ALL CHECKS PASS" || echo "R0592 AT-4: FAIL"
exit "${FAIL}"
