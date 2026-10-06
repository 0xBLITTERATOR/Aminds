#!/usr/bin/env bash
# R0528 T-DIFF case (b): the same change built with a 64-row log (-DAM_PRES_ROWS=64u, the test-only override in am_present.h),
# so that State of the Art, whose steps close up to 229 lines, drains INLINE (E-PRES-FULL) thousands of times. Output must stay
# byte-identical to the tree before the change: the consumer is a pure function of the ordered stream, so when it runs cannot
# change a hash (ADR-0072 D5).
#   usage: inline64.sh <base-exporter> <base-build-dir> <base-tree-dir> <outdir>
# 1. builds refexport_new of the working tree with the 64-row log (outdir/build64);
# 2. T-DIFF over the three titles, base against that exporter (outdir/diff);
# 3. T-PICT's Form H harness against the same 64-row library (outdir/pict): prints inline_drains per title - EXPECTED 11,856 on
#    State of the Art and 0 on the others (Gate 0's X9 count, of the prototype); the requirement is the byte identity, and a
#    different count is a finding to explain, not by itself a failure.
set -u
BX="$1"; BB="$2"; BT="$3"; O="$4"
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(git rev-parse --show-toplevel)
mkdir -p "$O"
cmake -S "$ROOT" -B "$O/build64" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-DAM_PRES_ROWS=64u \
    -DAMINDS_R0521_FLOPPY_DIR=/home/francesco/Amiga_Floppy -DAMINDS_R0521_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
    -DM68K_TOOLCHAIN_ROOT=/home/francesco/m68k-cross/root/usr > "$O/configure.log" 2>&1 || exit 2
make -C "$O/build64" -j4 refexport_new > "$O/build.log" 2>&1 || exit 2
"$HERE/diff_titles.sh" "$BX" "$O/build64/refexport_new" "$O/diff"; rcd=$?
"$HERE/pict_run.sh" "$BB" "$BT" "$O/build64" "$O/pict" -DAM_PRES_ROWS=64u; rcp=$?
for n in state_of_the_art capricorn_one workbench_13; do echo "$n 64-row log: $(sed -n 2p "$O/pict/$n.pict_formh.out")"; done
exit $((rcd | rcp))
