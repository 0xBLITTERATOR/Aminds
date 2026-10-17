#!/usr/bin/env bash
#
# check_diag_options.sh - R0546 Gate 4 finding B1-HANG, option A (Francesco, 2026-10-16, "1", read as option A, the first option of
# docs/gate4_finding_b1_hang.md section 8): THE DIAGNOSTIC KERNELS' INPUT AMINDS_FLIP_DIAG, configured (never built) in scratch directories outside
# every work tree. Each row: its expected outcome (accepted with the `R0542 cores:` and `R0546 flip diag:` lines, or refused with the message).
#   the three recipes of build_diag_images.sh accepted; OFF typed on the shipped recipe = the shipped configuration (cores ON, no diag line); the
#   computed default refuses a diagnostic kernel (the F recipe + D1 without -DAMINDS_SMP_CORES=ON: the sixteenth deny term turns the cores default
#   OFF, and refusal (15) fires); refusals (21): a value other than OFF/D1/D2, D1 without the flip core, D1 with the calibration image.
#   [The bisection's second round, 2026-10-17 (docs/gate4_diag2_kernels.md): the recipes of D4 (D2 and the cut path's trace) and D5 (D2 with ks_cut
#   called directly) accepted; refusal (21)'s new row, D4 or D5 without AMINDS_FLIP_CUT, fires for each; D3 is still not a value.]
#   [The last round, 2026-10-17 (Francesco: "a"; docs/gate4_diag3_kernels.md): the recipes of D6 (D2 and D4's print cost as a busy-wait) and D7 (D2
#   and core 3's breadcrumb watchdog) accepted; refusal (21)'s new row, D6 or D7 without AMINDS_FLIP_CUT, fires for each; the computed default
#   refuses D7 as it refuses D1; D8 is not a value.]
#   [The fourth round, 2026-10-17 (Francesco: "R0546: D9 e D8"; docs/gate4_diag4_kernels.md): the recipe of D9 (D2 without the wait hook in the
#   publication's clean) accepted; refusal (21)'s new row, D9 without AMINDS_FLIP_CUT, fires; the computed default refuses D9; D8 is still not a value
#   (as specified it cannot keep D2's layout: the record's section 5).]
#   [The fifth round, 2026-10-17 (Francesco: "R0546: D10."; docs/gate4_diag5_kernels.md): the recipes of DA (kernel D10: D7 and the wait hook's
#   breadcrumbs, core 3's dump and probes) and DR (kernel D10r: the register reads' breadcrumbs only) accepted; refusal (21)'s new row, DA or DR
#   without AMINDS_FLIP_CUT, fires for each; the computed default refuses DA and DR; the spellings D10 and D10R are not values (the banner token
#   keeps D2's two characters: the record's section 5).]
# Usage: bash check_diag_options.sh      (DIAG_TMP: the scratch parent; AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN)     exit 0 iff every row holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"; export PATH="${TCB}:${PATH}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
X="$(mktemp -d "${DIAG_TMP:-${TMPDIR:-/tmp}}/r0546_diagopt.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the work tree"; exit 2;; esac
FAIL=0; N=0
echo "=== R0546 check_diag_options.sh: AMINDS_FLIP_DIAG (finding B1-HANG, option A; diagnostic kernels, never a product) ==="
F="-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF"
while IFS='|' read -r lab exp args; do
    [ -n "${lab}" ] || continue
    N=$((N + 1)); rm -rf "${X}/b"
    # shellcheck disable=SC2086
    cmake -B "${X}/b" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0546-diagopt ${args//@F@/${F}} > "${X}/out" 2>&1
    rc=$?; out="$(tr -s ' \n\t' '   ' < "${X}/out")"
    cores="$(grep -o 'R0542 cores: [A-Z]*' "${X}/out" | head -1)"; diag="$(grep -o 'R0546 flip diag: [A-Z0-9]*' "${X}/out" | head -1)"
    case "${exp}" in
        REFUSED:*) m="${exp#REFUSED:}"; if [ "${rc}" -ne 0 ] && printf '%s' "${out}" | grep -qF -- "${m}"; then echo "  [PASS] ${lab}: refused - '${m}'"; else echo "  [FAIL] ${lab}: rc ${rc}, want the refusal '${m}'"; FAIL=1; fi;;
        *) want_c="R0542 cores: ${exp%%,*}"; want_d="${exp#*,}"; [ "${want_d}" = none ] && want_d=""
           [ -n "${want_d}" ] && want_d="R0546 flip diag: ${want_d}"
           if [ "${rc}" -eq 0 ] && [ "${cores}" = "${want_c}" ] && [ "${diag}" = "${want_d}" ]; then echo "  [PASS] ${lab}: accepted, '${cores}'$([ -n "${diag}" ] && echo ", '${diag}'" || echo ', no diag line')"
           else echo "  [FAIL] ${lab}: rc ${rc}, '${cores}', '${diag}'; want '${want_c}', '${want_d}'"; FAIL=1; fi;;
    esac
done <<TABLE
D1-recipe|ON,D1|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D1
D2-recipe|ON,D2|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D2
D3-recipe|ON,D2|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_DIAG=D2
D4-recipe|ON,D4|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D4
D5-recipe|ON,D5|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D5
D6-recipe|ON,D6|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D6
D7-recipe|ON,D7|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D7
D9-recipe|ON,D9|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D9
DA-recipe|ON,DA|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=DA
DR-recipe|ON,DR|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=DR
shipped-diag-OFF-typed|ON,none|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_DIAG=OFF
F-recipe-unchanged|ON,none|@F@ -DAMINDS_FLIP_CUT=ON
computed-default-refuses|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D1
r21-value|REFUSED:R0546: AMINDS_FLIP_DIAG=D3 is refused|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D3
r21-nocore|REFUSED:R0546: AMINDS_FLIP_DIAG=D1 needs AMINDS_FLIP_CORE=ON|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D1
r21-cal|REFUSED:R0546: AMINDS_FLIP_DIAG=D1 with AMINDS_FLIP_CAL=ON is refused|-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON -DAMINDS_FLIP_DIAG=D1
r21-d4-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=D4 needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_DIAG=D4
r21-d5-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=D5 needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D5
r21-d6-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=D6 needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_DIAG=D6
r21-d7-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=D7 needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D7
computed-default-refuses-d7|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D7
r21-value-d8|REFUSED:R0546: AMINDS_FLIP_DIAG=D8 is refused|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D8
r21-d9-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=D9 needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_DIAG=D9
computed-default-refuses-d9|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D9
r21-value-d10|REFUSED:R0546: AMINDS_FLIP_DIAG=D10 is refused|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D10
r21-value-d10r|REFUSED:R0546: AMINDS_FLIP_DIAG=D10R is refused|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=D10R
r21-da-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=DA needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_DIAG=DA
r21-dr-nocut|REFUSED:R0546: AMINDS_FLIP_DIAG=DR needs AMINDS_FLIP_CUT=ON|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_DIAG=DR
computed-default-refuses-da|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=DA
computed-default-refuses-dr|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=DR
TABLE
echo "=== $([ "${FAIL}" -eq 0 ] && echo "DIAG OPTIONS OK: ${N} rows" || echo 'DIAG OPTIONS FAILED') ==="
exit "${FAIL}"
