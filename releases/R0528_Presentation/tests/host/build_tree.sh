#!/usr/bin/env bash
# R0528 T-DIFF, step 1: build `refexport_new` and `refexport` (the Reference exporter) of a given commit's tree.
# usage: build_tree.sh <commit> <dest-dir>      (from anywhere inside the repository)
# `git archive <commit>` is extracted into <dest-dir>/tree and built in <dest-dir>/build with the options the project's
# own build directories use (Release, the Kickstart ROM and floppy directory, the m68k toolchain). The tree before the
# change is the Gate 3 base commit, recorded in diff_titles.sh (BASE_COMMIT).
set -eu
C="$1"; D="$2"
ROOT=$(git rev-parse --show-toplevel)
mkdir -p "$D/tree" "$D/build"
git -C "$ROOT" archive "$C" | tar -x -C "$D/tree"
cmake -S "$D/tree" -B "$D/build" -DCMAKE_BUILD_TYPE=Release \
    -DAMINDS_R0521_FLOPPY_DIR=/home/francesco/Amiga_Floppy \
    -DAMINDS_R0521_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
    -DM68K_TOOLCHAIN_ROOT=/home/francesco/m68k-cross/root/usr > "$D/configure.log" 2>&1
make -C "$D/build" -j4 refexport_new refexport > "$D/build.log" 2>&1
echo "built $C -> $D/build/refexport_new, $D/build/refexport"
