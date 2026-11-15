#!/usr/bin/env bash
# build.sh <commit> <name> [patch]: board F image of <commit> (+ patch), Spooky Town ADF, -g added (debug info only), from a git archive.
# Everything under /home/francesco/aminds-build, nice 19.
set -eu
C=$1; N=$2; P=${3:-none}
B=/home/francesco/aminds-build
export TMPDIR=$B/tmp-r0561cg PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
S=$B/r0561cg-src-$N; O=$B/r0561cg-build-$N
rm -rf "$S" "$O"; mkdir -p "$S"
git -C /home/francesco/projects/Aminds archive "$C" | tar -x -C "$S"
[ "$P" = none ] || patch -d "$S" -p1 < "$P"
nice -n 19 cmake -B "$O" -S "$S/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$S/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME="$N" \
  -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf \
  -DCMAKE_C_FLAGS=-g -DCMAKE_EXE_LINKER_FLAGS=-g > "$O.cfg.log" 2>&1
nice -n 19 cmake --build "$O" -j2 > "$O.build.log" 2>&1
sha256sum "$O/kernel8.img"
