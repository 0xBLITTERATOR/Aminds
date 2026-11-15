#!/usr/bin/env bash
# build_g.sh <commit> <name> <outdir> : the F image of <commit> on Spooky Town, with -g added (debug info only), from a git archive
set -eu
C=$1; N=$2; O=$3
export TMPDIR=/home/francesco/aminds-build/tmp PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
S=/home/francesco/aminds-build/research-t10b-src-$N
rm -rf "$S" "$O"; mkdir -p "$S"
git -C /home/francesco/projects/Aminds archive "$C" | tar -x -C "$S"
cmake -B "$O" -S "$S/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$S/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME="$N" \
  -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf \
  -DCMAKE_C_FLAGS=-g -DCMAKE_EXE_LINKER_FLAGS=-g > "$O.cfg.log" 2>&1
cmake --build "$O" -j2 > "$O.build.log" 2>&1
sha256sum "$O/kernel8.img"
