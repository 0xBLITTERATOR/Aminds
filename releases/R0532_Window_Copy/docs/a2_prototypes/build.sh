#!/usr/bin/env bash
# usage: build.sh <worktree> <tag> [image-name] [hash:0|1] [disk]   -> /home/francesco/projects/Aminds/build-r0532a2-<tag>
# Revision 2 of A2: logs are logs/r0532a2r2_*; the hash image (AMINDS_BOARD_HASH=ON) is configured as the R0532 hash image
# is (disk joy.adf, name r0532-hash); a bench image with the State of the Art disk, as r0532-bench is.
set -u
WT="$1"; TAG="$2"; NAME="${3:-r0532-bench}"; HASH="${4:-0}"; DISK="${5:-State of the Art (Spaceballs).adf}"
P=/home/francesco/projects/Aminds
export PATH=/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
B=$P/build-r0532a2-$TAG
rm -rf "$B"
H=OFF; [ "$HASH" = 1 ] && H=ON
cmake -B "$B" -S "$WT/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE=$P/tools/rpi4-baremetal.toolchain.cmake \
  -DAMINDS_IMAGE_NAME=$NAME -DAMINDS_DISK_IMAGE="$DISK" \
  -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_BOARD_HASH=$H > $P/logs/r0532a2r2_configure_$TAG.log 2>&1 || { echo CONFIGURE FAIL; exit 1; }
cmake --build "$B" > $P/logs/r0532a2r2_build_$TAG.log 2>&1 || { echo BUILD FAIL; exit 1; }
ls -l "$B"/kernel8.img; sha256sum "$B"/kernel8.img
