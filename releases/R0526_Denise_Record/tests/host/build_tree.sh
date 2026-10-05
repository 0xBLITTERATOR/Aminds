#!/bin/bash
# R0526 - build the new machine's library and the exporter from ANY tree (the repository, or a
# `git archive` of an earlier commit, or a mutated scratch copy) with the project's own flags
# (CMakeLists.txt: -O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror), without CMake, so that the same
# text can be compiled twice - baseline and candidate - under identical flags (T-DIFF, the controls
# against HEAD, the code mutants).
#
# Usage: build_tree.sh <tree-root> <out-dir> [exporter]
#   builds <out-dir>/libm.a (the sources of the aminds_machine target) and, with `exporter`,
#   <out-dir>/refexport (tools/refexport over the new machine, RX_NEW_MACHINE=1).
# Never writes into <tree-root>.
set -eu
TREE="$(cd "$1" && pwd)"; OUT="$2"; WANT_EXP="${3:-}"
mkdir -p "$OUT/obj"
OUT="$(cd "$OUT" && pwd)"
CC="${CC:-cc}"
FLAGS="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
SRCS="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
pids=""
for s in $SRCS; do
    $CC $FLAGS -I"$TREE/include" -c "$TREE/src/machine/$s.c" -o "$OUT/obj/$s.o" &
    pids="$pids $!"
done
for p in $pids; do wait "$p"; done
rm -f "$OUT/libm.a"
ar rcs "$OUT/libm.a" $(for s in $SRCS; do echo "$OUT/obj/$s.o"; done)
if [ "$WANT_EXP" = exporter ]; then
    mkdir -p "$OUT/gen"
    printf '#ifndef AM_BUILD_IDENTITY_H\n#define AM_BUILD_IDENTITY_H\n#define AM_BUILD_ID "r0526-build-tree"\n#endif\n' > "$OUT/gen/am_build_identity.h"
    $CC $FLAGS -DRX_NEW_MACHINE=1 -I"$TREE/tools/refexport" -I"$TREE/include" -c "$TREE/tools/refexport/refexport.c" -o "$OUT/obj/refexport.o" &
    p1=$!
    $CC $FLAGS -DRX_NEW_MACHINE=1 -I"$TREE/tools/refexport" -I"$TREE/include" -c "$TREE/src/hal/am_input_record.c" -o "$OUT/obj/am_input_record.o" &
    p2=$!
    $CC $FLAGS -I"$OUT/gen" -I"$TREE/tools/refexport" -I"$TREE/include" -c "$TREE/tools/refexport/refexport_main.c" -o "$OUT/obj/refexport_main.o" &
    p3=$!
    wait $p1; wait $p2; wait $p3
    $CC "$OUT/obj/refexport_main.o" "$OUT/obj/refexport.o" "$OUT/obj/am_input_record.o" "$OUT/libm.a" -o "$OUT/refexport"
fi
