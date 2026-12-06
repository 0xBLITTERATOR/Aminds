#!/usr/bin/env bash
# run_copy_fh.sh - R0581 Gate 3 (ADR-0058 A6.D8; specs/full_height.txt revision 3, section 3, T-TCOPY; FH-4.1 .. FH-4.3; R0532's mechanism by -D override,
# R0579's run_copy_va.sh shape, reused, not edited). Model in force: Opus 5.5.
#   usage: run_copy_fh.sh <libaminds_machine.a> [fields-per-title, default 3000]
# (1) the setter: test_copy_fh.c. (2) R0528's pict.c as a scratch copy at the TALL frame's size (W = 784, H = 572, margin 72, tall = 1: three text
# substitutions, each asserted once) built with the REAL driver of SRC (R0581_SRC for a base export), and R0532's pict_window.c on it with the tall frame's
# range -DW_L0=29 -DW_NL=284 -DW_P0=0 -DW_NP=908 (every slot poisoned 0xA5A5 outside it): the chains over the sink's window must EQUAL the unwindowed run's on
# the three titles - the sink reads nothing outside the declared range. (3) The same with 283 lines (-DW_NL=283: line 312's head would come from row 312's
# poisoned periods) must DIFFER from the unwindowed run on every title: the 284th line is needed (MT3's / MT19's killer). (4) R0579's 512-frame ranges are
# run_copy_va.sh's, unchanged and still registered. ROM and diskettes read in place.
set -u
LIB="${1:?usage: run_copy_fh.sh <libaminds_machine.a> [fields]}"; N="${2:-3000}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"; X="$(mktemp -d "${TMPDIR}/r0581_copy.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
SRC="${R0581_SRC:-${ROOT}/src/hal/rpi4}"; INC="${R0581_INC:-${ROOT}/include}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is not at ${ROM}"; exit 2; }
R28="${ROOT}/releases/R0528_Presentation/tests/host"; R32="${ROOT}/releases/R0532_Window_Copy/tests/host"
gcc -O2 -std=gnu11 -Wall -Werror -Wno-unused-function -I"${INC}" -o "${X}/setter" "${HERE}/test_copy_fh.c" "${LIB}" -lm || { echo "[FAIL] build setter"; exit 2; }
"${X}/setter" || exit 1
sed -e 's/^#define W 640u$/#define W 784u/' -e 's/^#define H 512u$/#define H 572u/' -e 's/g_fb.virt_height = 2u \* H;/g_fb.margin_periods = 72u; g_fb.tall = 1u; g_fb.virt_height = 2u * H;/' "${R28}/pict.c" > "${X}/pict.c"
[ "$(grep -c '^#define W 784u$' "${X}/pict.c")" = 1 ] && [ "$(grep -c '^#define H 572u$' "${X}/pict.c")" = 1 ] && [ "$(grep -c 'g_fb.margin_periods = 72u; g_fb.tall = 1u;' "${X}/pict.c")" = 1 ] \
    || { echo "[FAIL] the pict.c substitutions did not apply exactly once"; exit 2; }
sed 's#"../../../R0528_Presentation/tests/host/pict.c"#"pict.c"#' "${R32}/pict_window.c" > "${X}/pict_window.c"
[ "$(grep -c '"pict.c"' "${X}/pict_window.c")" = 1 ] || { echo "[FAIL] the pict_window.c include substitution did not apply exactly once"; exit 2; }
CF="-O2 -std=gnu11 -Wall -Werror -DMODE_FORMH -I${INC} -I${SRC} -I${R28}"
gcc ${CF} -o "${X}/nowin" "${X}/pict.c" "${LIB}" -lm || { echo "[FAIL] build nowin"; exit 2; }
gcc ${CF} -DW_L0=29 -DW_NL=284 -DW_P0=0 -DW_NP=908 -o "${X}/win" "${X}/pict_window.c" "${LIB}" -lm || { echo "[FAIL] build win"; exit 2; }
gcc ${CF} -DW_L0=29 -DW_NL=283 -DW_P0=0 -DW_NP=908 -o "${X}/win283" "${X}/pict_window.c" "${LIB}" -lm || { echo "[FAIL] build win283"; exit 2; }
rc=0
run1() { "${X}/$1" "${ROM}" "${F}/$2" "$N" > "${X}/$3.$1.out" 2> "${X}/$3.$1.err"; echo "rc=$?" >> "${X}/$3.$1.out"; }
for t in "sota:State of the Art (Spaceballs).adf" "capri:Capricorn One (Cydonia).adf" "wb:Wb13_1.adf"; do
    k="${t%%:*}"; adf="${t#*:}"
    run1 nowin "${adf}" "${k}" & run1 win "${adf}" "${k}" & run1 win283 "${adf}" "${k}" &
    wait
done
for k in sota capri wb; do
    a="$(sed -n 1p "${X}/${k}.nowin.out")"; b="$(sed -n 1p "${X}/${k}.win.out")"; c="$(sed -n 1p "${X}/${k}.win283.out")"
    echo "${k} no window     : ${a}"; echo "${k} (29,284,0,908): ${b}"; echo "${k} (29,283,0,908): ${c}"
    for v in nowin win win283; do grep -q '^rc=0$' "${X}/${k}.${v}.out" || { echo "  [FAIL] ${k} ${v} returned non-zero: $(head -3 "${X}/${k}.${v}.err")"; rc=1; }; done
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && echo "  [PASS] ${k}: the chains over the sink's window are equal (the sink reads only inside (29, 284, 0, 908))" || { echo "  [FAIL] ${k}: the chains differ"; rc=1; }
    [ -n "${c}" ] && [ "${a}" != "${c}" ] && echo "  [PASS] ${k}: with 283 lines the chain DIFFERS (line 312's head needs row 312)" || { echo "  [FAIL] ${k}: 283 lines did not change the chain"; rc=1; }
done
[ "${rc}" = 0 ] && echo "run_copy_fh: PASS" || echo "run_copy_fh: FAIL"
exit "${rc}"
