#!/usr/bin/env bash
set -u
S=/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad; P=/home/francesco/projects/Aminds
cmake -S $S/wt -B $P/build-r0532a2-host-base -DCMAKE_BUILD_TYPE=Release -DAMINDS_R0521_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_R0521_FLOPPY_DIR=/home/francesco/Amiga_Floppy > $P/logs/r0532a2_host_base_cfg.log 2>&1
cmake --build $P/build-r0532a2-host-base --target aminds_machine -j2 > $P/logs/r0532a2_host_base_build.log 2>&1
echo base-done
cmake -S $S/wt-cand -B $P/build-r0532a2-host-cand -DCMAKE_BUILD_TYPE=Release -DAMINDS_R0521_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_R0521_FLOPPY_DIR=/home/francesco/Amiga_Floppy > $P/logs/r0532a2_host_cand_cfg.log 2>&1
cmake --build $P/build-r0532a2-host-cand --target verify -j4 > $P/logs/r0532a2_verify.log 2>&1
echo verify-rc=$?
