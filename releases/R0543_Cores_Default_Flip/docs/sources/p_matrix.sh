#!/usr/bin/env bash
# matrix.sh <tree> : configure-only matrix of the eight identity configs + others
T=$1; ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
run() { lab=$1; shift; rm -rf m; cmake -B m -S $T/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$T/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0543-g0-x "$@" > m.log 2>&1; rc=$?
  msg=$(grep -A3 "CMake Error" m.log | tr -s ' \n' '  ' | cut -c1-200); cores=$(grep -o "R0542 cores: [A-Z]*" m.log); echo "$lab | rc=$rc | $cores | $msg"; }
R=-DAMINDS_KICKSTART_ROM=$ROM
run plain
run ks $R
run hash-SMPOFF -DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON $R
run hash-default -DAMINDS_BOARD_HASH=ON $R
run probe-SMPOFF -DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON
run probe-default -DAMINDS_SUBSTRATE_PROBE=ON
run off-plain -DAMINDS_SMP=OFF
run off-ks -DAMINDS_SMP=OFF $R
run k-bar -DAMINDS_SMP_BARRIER=ON $R
run k-fault -DAMINDS_SMP_FAULT_TEST=ON $R
run engprof -DAMINDS_ENGINE_PROFILE=ON
run engprof-ks -DAMINDS_ENGINE_PROFILE=ON $R
run layout-pin $R -DAMINDS_LAYOUT=pin
run vsync-align $R -DAMINDS_VSYNC_ALIGN=ON
run nomusic $R -DAMINDS_NO_MUSIC=ON
run bringup $R -DAMINDS_BRINGUP_STAGES=ON
run lineprofile $R -DAMINDS_LINE_PROFILE=ON
run H $R -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
run K $R -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
run K-nocores-flag $R -DAMINDS_CORES_K=ON
run W $R -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON
run vsyncprobe-on $R -DAMINDS_VSYNC_PROBE=ON
