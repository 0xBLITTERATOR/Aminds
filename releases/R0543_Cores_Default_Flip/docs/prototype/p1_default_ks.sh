#!/usr/bin/env bash
# p1_default_ks.sh - R0543 Gate 1 prototype: the shipped image C and the pre-flip image, four builds from two trees (scratch only).
#   A  flip tree, default (no cores option)       == C
#   B  head tree, -DAMINDS_SMP_CORES=ON           == C (the explicit image R0542 sat as C)
#   C0 head tree, default                         == today's ks
#   D  flip tree, -DAMINDS_SMP_CORES=OFF          == today's ks
HERE=$(cd "$(dirname "$0")" && pwd); ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
b() { n=$1; t=$2; shift 2; rm -rf $HERE/b-$n; cmake -B $HERE/b-$n -S $t/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$t/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0543-bench-x -DAMINDS_KICKSTART_ROM=$ROM -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "$@" > $HERE/b-$n.cfg.log 2>&1 && cmake --build $HERE/b-$n -j4 > $HERE/b-$n.build.log 2>&1; echo "$n rc=$? $(grep -o 'R0542 cores: [A-Z]*' $HERE/b-$n.cfg.log) $(stat -c %s $HERE/b-$n/kernel8.img) $(sha256sum $HERE/b-$n/kernel8.img | cut -c1-16) elf $(sha256sum $HERE/b-$n/aminds_rpi4_boot.elf | cut -c1-16)"; }
b A $HERE/tree-flip
b B $HERE/tree-head -DAMINDS_SMP_CORES=ON
b C0 $HERE/tree-head
b D $HERE/tree-flip -DAMINDS_SMP_CORES=OFF
for p in "A B" "C0 D"; do set -- $p; for f in kernel8.img aminds_rpi4_boot.elf; do cmp -s $HERE/b-$1/$f $HERE/b-$2/$f && echo "cmp $1 $2 $f identical" || echo "cmp $1 $2 $f DIFFER"; done; done
for p in "A C0"; do set -- $p; cmp -s $HERE/b-$1/kernel8.img $HERE/b-$2/kernel8.img && echo "A == C0 (UNEXPECTED)" || echo "A differs from C0 (as expected)"; done
