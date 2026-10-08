#!/usr/bin/env bash
# usage: host.sh <worktree> <tag>   -> build-r0532a2-r2-host-<tag>; make verify; log logs/r0532a2r2_verify_<tag>.log
set -u
WT="$1"; TAG="$2"; P=/home/francesco/projects/Aminds
B=$P/build-r0532a2-r2-host-$TAG
cmake -S "$WT" -B "$B" -DCMAKE_BUILD_TYPE=Release -DAMINDS_R0521_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_R0521_FLOPPY_DIR=/home/francesco/Amiga_Floppy > $P/logs/r0532a2r2_host_cfg_$TAG.log 2>&1 || { echo CONFIGURE FAIL; exit 1; }
cmake --build "$B" --target verify -j4 > $P/logs/r0532a2r2_verify_$TAG.log 2>&1
echo verify-rc=$?
