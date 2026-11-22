#!/usr/bin/env bash
# bimg.sh <src-tree> <build-dir> <image-name> : the F configuration on Spooky Town, build_r0563_a3_images.sh's fimg recipe (this investigation only)
set -u
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
S="$(cd "$1" && pwd)"; B="$2"; rm -rf "$B"
nice -n 19 cmake -B "$B" -S "$S/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$S/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$3" "-DAMINDS_KICKSTART_ROM=$ROM" "-DAMINDS_DISK_IMAGE=spooky_town_fixed.adf" -DCMAKE_C_FLAGS=-g -DCMAKE_EXE_LINKER_FLAGS=-g > "$B.cfg.log" 2>&1 || { echo "configure failed"; exit 1; }
nice -n 19 cmake --build "$B" -j3 > "$B.build.log" 2>&1 || { echo "build failed: $(grep -m3 error "$B.build.log")"; exit 1; }
sha256sum "$B/kernel8.img"
