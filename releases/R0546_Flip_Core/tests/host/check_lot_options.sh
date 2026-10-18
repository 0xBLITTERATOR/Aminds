#!/usr/bin/env bash
#
# check_lot_options.sh - R0546 Gate 4 finding B1-HANG, THE LAYOUT LOTTERY (Francesco, 2026-10-18, verbatim: "ok test con più disposizioni";
# docs/gate4_lottery.md): THE INPUT AMINDS_FLIP_LOT, configured (never built) in scratch directories outside every work tree. Each row: its expected
# outcome (accepted with the `R0542 cores:` line and the `R0546 flip lottery:` line's value and pads, or refused with the message).
#   the recipes of build_lot_images.sh accepted (U00 named r0546-bench-f, U07, U15, X00, X09, X15 with their pads from the table); OFF typed on the
#   shipped recipe and on the F recipe = what they were (no lottery line); the computed default refuses a lottery kernel (the F recipe + U01 without
#   -DAMINDS_SMP_CORES=ON: the seventeenth deny term turns the cores default OFF, and refusal (15) fires); refusals (22): a value outside U00-U15 /
#   X00-X15 (U16, X1, L03, lowercase u01), no cut, no flip core, with a diagnostic value, with the vsync probe, another diskette, another image
#   name (U00 not r0546-bench-f, U01 named r0546-lot-u02, X03 named r0546-lot-u03).
# Usage: bash check_lot_options.sh      (DIAG_TMP: the scratch parent; AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN)     exit 0 iff every row holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"; export PATH="${TCB}:${PATH}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
X="$(mktemp -d "${DIAG_TMP:-${TMPDIR:-/tmp}}/r0546_lotopt.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the work tree"; exit 2;; esac
FAIL=0; N=0
echo "=== R0546 check_lot_options.sh: AMINDS_FLIP_LOT (finding B1-HANG, the layout lottery; diagnostic and candidate kernels, never a product) ==="
SOTA="State of the Art (Spaceballs).adf"
F="-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF"
while IFS='|' read -r lab exp name disk args; do
    [ -n "${lab}" ] || continue
    N=$((N + 1)); rm -rf "${X}/b"
    # shellcheck disable=SC2086
    cmake -B "${X}/b" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${name}" "-DAMINDS_DISK_IMAGE=${disk}" ${args//@F@/${F}} > "${X}/out" 2>&1
    rc=$?; out="$(tr -s ' \n\t' '   ' < "${X}/out")"
    cores="$(grep -o 'R0542 cores: [A-Z]*' "${X}/out" | head -1)"; lot="$(grep -o 'R0546 flip lottery: [A-Z0-9]* (pads A=[0-9]* B=[0-9]* C=[0-9]* E=[0-9]*' "${X}/out" | head -1 | sed 's/(pads //')"
    case "${exp}" in
        REFUSED:*) m="${exp#REFUSED:}"; if [ "${rc}" -ne 0 ] && printf '%s' "${out}" | grep -qF -- "${m}"; then echo "  [PASS] ${lab}: refused - '${m}'"; else echo "  [FAIL] ${lab}: rc ${rc}, want the refusal '${m}'"; FAIL=1; fi;;
        *) want_c="R0542 cores: ${exp%%,*}"; want_l="${exp#*,}"; [ "${want_l}" = none ] && want_l=""
           [ -n "${want_l}" ] && want_l="R0546 flip lottery: ${want_l}"
           if [ "${rc}" -eq 0 ] && [ "${cores}" = "${want_c}" ] && [ "${lot}" = "${want_l}" ]; then echo "  [PASS] ${lab}: accepted, '${cores}'$([ -n "${lot}" ] && echo ", '${lot}'" || echo ', no lottery line')"
           else echo "  [FAIL] ${lab}: rc ${rc}, '${cores}', '${lot}'; want '${want_c}', '${want_l}'"; FAIL=1; fi;;
    esac
done <<TABLE
U00-recipe|ON,U00 A=0 B=0 C=0 E=0|r0546-bench-f|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U00
U07-recipe|ON,U07 A=688 B=16 C=12 E=0|r0546-lot-u07|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U07
U15-recipe|ON,U15 A=112 B=240 C=44 E=8192|r0546-lot-u15|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U15
X00-recipe|ON,X00 A=0 B=0 C=0 E=0|r0546-lot-x00|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X00
X09-recipe|ON,X09 A=720 B=416 C=52 E=12288|r0546-lot-x09|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X09
X15-recipe|ON,X15 A=112 B=240 C=44 E=8192|r0546-lot-x15|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X15
shipped-lot-OFF-typed|ON,none|r0546-lotopt|Wb13_1.adf|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_LOT=OFF
F-recipe-unchanged|ON,none|r0546-bench-f|${SOTA}|@F@ -DAMINDS_FLIP_CUT=ON
F-recipe-lot-OFF-typed|ON,none|r0546-bench-f|${SOTA}|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=OFF
computed-default-refuses|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|r0546-lot-u01|${SOTA}|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U01
computed-default-refuses-x|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|r0546-lot-x01|${SOTA}|@F@ -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X01
r22-value-u16|REFUSED:R0546: AMINDS_FLIP_LOT=U16 is refused|r0546-lot-u16|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U16
r22-value-x1|REFUSED:R0546: AMINDS_FLIP_LOT=X1 is refused|r0546-lot-x1|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X1
r22-value-l03|REFUSED:R0546: AMINDS_FLIP_LOT=L03 is refused|r0546-lot-l03|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=L03
r22-value-lowercase|REFUSED:R0546: AMINDS_FLIP_LOT=u01 is refused|r0546-lot-u01|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=u01
r22-nocut|REFUSED:R0546: AMINDS_FLIP_LOT=U01 needs AMINDS_FLIP_CORE=ON and AMINDS_FLIP_CUT=ON|r0546-lot-u01|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_FLIP_LOT=U01
r22-nocore|REFUSED:R0546: AMINDS_FLIP_LOT=X02 needs AMINDS_FLIP_CORE=ON and AMINDS_FLIP_CUT=ON|r0546-lot-x02|${SOTA}|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_LOT=X02
r22-with-diag|REFUSED:R0546: AMINDS_FLIP_LOT=X04 with AMINDS_FLIP_DIAG=D9 is refused|r0546-lot-x04|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_DIAG=D9 -DAMINDS_FLIP_LOT=X04
r22-vsync-probe|REFUSED:R0546: AMINDS_FLIP_LOT=U05 with AMINDS_VSYNC_PROBE=ON is refused|r0546-lot-u05|${SOTA}|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=ON -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_VSYNC_PROBE=ON -DAMINDS_FLIP_LOT=U05
r22-other-disk|REFUSED:R0546: AMINDS_FLIP_LOT=U06 with the configuration|r0546-lot-u06|Wb13_1.adf|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U06
r22-name-u00|REFUSED:R0546: AMINDS_FLIP_LOT=U00 with the image name r0546-lot-u00 is refused|r0546-lot-u00|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U00
r22-name-u01|REFUSED:R0546: AMINDS_FLIP_LOT=U01 with the image name r0546-lot-u02 is refused|r0546-lot-u02|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=U01
r22-name-x03|REFUSED:R0546: AMINDS_FLIP_LOT=X03 with the image name r0546-lot-u03 is refused|r0546-lot-u03|${SOTA}|@F@ -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_FLIP_LOT=X03
TABLE
echo "=== $([ "${FAIL}" -eq 0 ] && echo "LOT OPTIONS OK: ${N} rows" || echo 'LOT OPTIONS FAILED') ==="
exit "${FAIL}"
