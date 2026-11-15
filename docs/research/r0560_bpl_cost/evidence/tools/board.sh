#!/bin/bash
# usage: board.sh <variant> [extra cmake args]  -> bb_<variant>/ (the shipped configuration for Spooky Town; AMINDS_IMAGE_NAME r0560-scratch-<variant>)
export TMPDIR=/home/francesco/aminds-build/r0560-tmp
export PATH=/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
cd /home/francesco/aminds-build/r0560-scratch
V=$1; shift; S=$V-src; [ $V = A ] && S=base-src
B=bb_$V
cmake -B $B -S $S/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=/home/francesco/aminds-build/r0560-scratch/$S/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0560-scratch-$V -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf "$@" > logs/bcfg_$V.log 2>&1 || { echo CFGFAIL; tail -5 logs/bcfg_$V.log; exit 1; }
cmake --build $B -j1 > logs/bbuild_$V.log 2>&1 || { echo BUILDFAIL; tail -5 logs/bbuild_$V.log; exit 1; }
echo built $B
