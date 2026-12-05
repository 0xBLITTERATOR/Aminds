#!/usr/bin/env bash
# run_copy_range.sh - R0550 Gate 3 (specs/presented_area.md 2, T-COPY; R0532's mechanism reused by -D override, not edited). Model in force: Sonnet 5.5.
#   usage: run_copy_range.sh <libaminds_machine.a> [fields-per-title, default 3000]
# (1) the clip: test_copy_range_refusal.c. (2) R0532's pict_window.c built with -DW_P0=242 -DW_NP=670 (the board's range at margin 16, every slot
# poisoned outside it) and R0528's pict.c with no window, BOTH as scratch copies at the rectangle's size (W = 672, margin 16: two text substitutions of the
# scratch pict.c, each asserted once), run on the three titles: the hash chains of the delivered rows over the sink's window must be equal - the sink at
# margin 16 reads nothing outside the declared range. ROM and diskettes are read in place, never copied.
# R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D8; R0579 specs/visible_area.txt 4):
# margin 16 is A5's MID rung, whose tail reads row v+1's periods 0..5: the board's range is (44, 257, 0, 908), so pict_window is built with
# -DW_L0=44 -DW_NL=257 -DW_P0=0 -DW_NP=908 instead of -DW_P0=242 -DW_NP=670. Amended in place.
set -u
LIB="${1:?usage: run_copy_range.sh <libaminds_machine.a> [fields]}"; N="${2:-3000}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"; X="$(mktemp -d "${TMPDIR}/r0550_copy.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is not at ${ROM}"; exit 2; }
R28="${ROOT}/releases/R0528_Presentation/tests/host"; R32="${ROOT}/releases/R0532_Window_Copy/tests/host"
gcc -O2 -std=gnu11 -Wall -Werror -Wno-unused-function -I"${ROOT}/include" -o "${X}/refusal" "${HERE}/test_copy_range_refusal.c" "${LIB}" -lm || { echo "[FAIL] build refusal"; exit 2; }
"${X}/refusal" || exit 1
# scratch copies at the rectangle's size
mkdir -p "${X}/h28" ; cp "${R28}/"*.h "${X}/h28/" 2>/dev/null
sed -e 's/^#define W 640u$/#define W 672u/' -e 's/g_fb.virt_height = 2u \* H;/g_fb.margin_periods = 16u; g_fb.virt_height = 2u * H;/' "${R28}/pict.c" > "${X}/pict.c"
[ "$(grep -c '^#define W 672u$' "${X}/pict.c")" = 1 ] && [ "$(grep -c 'g_fb.margin_periods = 16u;' "${X}/pict.c")" = 1 ] || { echo "[FAIL] the pict.c substitutions did not apply exactly once"; exit 2; }
sed 's#"../../../R0528_Presentation/tests/host/pict.c"#"pict.c"#' "${R32}/pict_window.c" > "${X}/pict_window.c"
[ "$(grep -c '"pict.c"' "${X}/pict_window.c")" = 1 ] || { echo "[FAIL] the pict_window.c include substitution did not apply exactly once"; exit 2; }
CF="-O2 -std=gnu11 -Wall -Werror -DMODE_FORMH -I${ROOT}/include -I${ROOT}/src/hal/rpi4 -I${R28}"
gcc ${CF} -o "${X}/nowin" "${X}/pict.c" "${LIB}" -lm || { echo "[FAIL] build nowin"; exit 2; }
gcc ${CF} -DW_L0=44 -DW_NL=257 -DW_P0=0 -DW_NP=908 -o "${X}/win" "${X}/pict_window.c" "${LIB}" -lm || { echo "[FAIL] build win"; exit 2; }   # R0579: A5 replaced this rule
rc=0
run1() { "${X}/$1" "${ROM}" "${F}/$2" "$N" > "${X}/$3.$1.out" 2> "${X}/$3.$1.err"; echo "rc=$?" >> "${X}/$3.$1.out"; }
run1 nowin "State of the Art (Spaceballs).adf" sota & run1 win "State of the Art (Spaceballs).adf" sota &
run1 nowin "Capricorn One (Cydonia).adf" capri & run1 win "Capricorn One (Cydonia).adf" capri &
wait
run1 nowin "Wb13_1.adf" wb & run1 win "Wb13_1.adf" wb &
wait
for t in sota capri wb; do
    a="$(sed -n 1p "${X}/${t}.nowin.out")"; b="$(sed -n 1p "${X}/${t}.win.out")"
    echo "${t} no window: ${a}"; echo "${t} (44,257,0,908): ${b}"
    grep -q '^rc=0$' "${X}/${t}.nowin.out" && grep -q '^rc=0$' "${X}/${t}.win.out" || { echo "  [FAIL] a run returned non-zero: $(head -3 "${X}/${t}.win.err")"; rc=1; }
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && echo "  [PASS] ${t}: the chains over the sink's window are equal" || { echo "  [FAIL] ${t}: the chains differ"; rc=1; }
done
[ "${rc}" = 0 ] && echo "run_copy_range: PASS" || echo "run_copy_range: FAIL"
exit "${rc}"
