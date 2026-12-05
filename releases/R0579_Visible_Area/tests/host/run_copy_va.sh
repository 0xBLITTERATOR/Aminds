#!/usr/bin/env bash
# run_copy_va.sh - R0579 Gate 3 (specs/visible_area.txt 3, T-COPY; VA-4.1, VA-4.2; R0532's mechanism by -D override, R0550's run_copy_range.sh shape).
# Model in force: Opus 5.5.
#   usage: run_copy_va.sh <libaminds_machine.a> [fields-per-title, default 3000]
# (1) the setter: test_copy_va.c. (2) R0528's pict.c as a scratch copy at the WIDE rectangle's size (W = 784, margin 72: two text substitutions, each
# asserted once) built with the REAL driver of SRC (R0579_SRC for a base export), and R0532's pict_window.c on it with the board's range at the WIDE rung,
# -DW_L0=44 -DW_NL=257 -DW_P0=0 -DW_NP=908 (every slot poisoned 0xA5A5 outside it): the chains over the sink's window must EQUAL the unwindowed run's on the
# three titles - the sink reads nothing outside the declared range. (3) The same with 256 lines (-DW_NL=256: line 299's tail would come from row 300's
# poisoned periods) must DIFFER from the unwindowed run on every title: the 257th line is needed (MV16's killer). ROM and diskettes read in place.
set -u
LIB="${1:?usage: run_copy_va.sh <libaminds_machine.a> [fields]}"; N="${2:-3000}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"; X="$(mktemp -d "${TMPDIR}/r0579_copy.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
SRC="${R0579_SRC:-${ROOT}/src/hal/rpi4}"; INC="${R0579_INC:-${ROOT}/include}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is not at ${ROM}"; exit 2; }
R28="${ROOT}/releases/R0528_Presentation/tests/host"; R32="${ROOT}/releases/R0532_Window_Copy/tests/host"
gcc -O2 -std=gnu11 -Wall -Werror -Wno-unused-function -I"${INC}" -o "${X}/setter" "${HERE}/test_copy_va.c" "${LIB}" -lm || { echo "[FAIL] build setter"; exit 2; }
"${X}/setter" || exit 1
mkdir -p "${X}/h28"; cp "${R28}/"*.h "${X}/h28/" 2>/dev/null
sed -e 's/^#define W 640u$/#define W 784u/' -e 's/g_fb.virt_height = 2u \* H;/g_fb.margin_periods = 72u; g_fb.virt_height = 2u * H;/' "${R28}/pict.c" > "${X}/pict.c"
[ "$(grep -c '^#define W 784u$' "${X}/pict.c")" = 1 ] && [ "$(grep -c 'g_fb.margin_periods = 72u;' "${X}/pict.c")" = 1 ] || { echo "[FAIL] the pict.c substitutions did not apply exactly once"; exit 2; }
sed 's#"../../../R0528_Presentation/tests/host/pict.c"#"pict.c"#' "${R32}/pict_window.c" > "${X}/pict_window.c"
[ "$(grep -c '"pict.c"' "${X}/pict_window.c")" = 1 ] || { echo "[FAIL] the pict_window.c include substitution did not apply exactly once"; exit 2; }
CF="-O2 -std=gnu11 -Wall -Werror -DMODE_FORMH -I${INC} -I${SRC} -I${R28}"
gcc ${CF} -o "${X}/nowin" "${X}/pict.c" "${LIB}" -lm || { echo "[FAIL] build nowin"; exit 2; }
gcc ${CF} -DW_L0=44 -DW_NL=257 -DW_P0=0 -DW_NP=908 -o "${X}/win" "${X}/pict_window.c" "${LIB}" -lm || { echo "[FAIL] build win"; exit 2; }
gcc ${CF} -DW_L0=44 -DW_NL=256 -DW_P0=0 -DW_NP=908 -o "${X}/win256" "${X}/pict_window.c" "${LIB}" -lm || { echo "[FAIL] build win256"; exit 2; }
rc=0
run1() { "${X}/$1" "${ROM}" "${F}/$2" "$N" > "${X}/$3.$1.out" 2> "${X}/$3.$1.err"; echo "rc=$?" >> "${X}/$3.$1.out"; }
for t in "sota:State of the Art (Spaceballs).adf" "capri:Capricorn One (Cydonia).adf" "wb:Wb13_1.adf"; do
    k="${t%%:*}"; adf="${t#*:}"
    run1 nowin "${adf}" "${k}" & run1 win "${adf}" "${k}" & run1 win256 "${adf}" "${k}" &
    wait
done
for k in sota capri wb; do
    a="$(sed -n 1p "${X}/${k}.nowin.out")"; b="$(sed -n 1p "${X}/${k}.win.out")"; c="$(sed -n 1p "${X}/${k}.win256.out")"
    echo "${k} no window     : ${a}"; echo "${k} (44,257,0,908): ${b}"; echo "${k} (44,256,0,908): ${c}"
    for v in nowin win win256; do grep -q '^rc=0$' "${X}/${k}.${v}.out" || { echo "  [FAIL] ${k} ${v} returned non-zero: $(head -3 "${X}/${k}.${v}.err")"; rc=1; }; done
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && echo "  [PASS] ${k}: the chains over the sink's window are equal (the sink reads only inside (44, 257, 0, 908))" || { echo "  [FAIL] ${k}: the chains differ"; rc=1; }
    [ -n "${c}" ] && [ "${a}" != "${c}" ] && echo "  [PASS] ${k}: with 256 lines the chain DIFFERS (line 299's tail needs row 300)" || { echo "  [FAIL] ${k}: 256 lines did not change the chain"; rc=1; }
done
[ "${rc}" = 0 ] && echo "run_copy_va: PASS" || echo "run_copy_va: FAIL"
exit "${rc}"
