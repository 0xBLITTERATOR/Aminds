#!/usr/bin/env bash
# cfg.sh <tree> <builddir> <build:0|1> [cmake args...]
T=$1; B=$2; DO=$3; shift 3
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
rm -rf $B
cmake -B $B -S $T/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$T/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0543-g0-x "$@" > $B.cfg.log 2>&1; rc=$?
echo "configure rc=$rc"; grep -E "CMake Error|FATAL_ERROR|R0542 cores|R0535 secondary" $B.cfg.log | head -3 | cut -c1-260
if [ $rc -eq 0 ] && [ "$DO" = 1 ]; then cmake --build $B -j4 > $B.build.log 2>&1; echo "build rc=$?"; ls -l $B/kernel8.img | awk '{print $5}'; sha256sum $B/kernel8.img | cut -c1-16; fi
