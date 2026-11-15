#!/bin/bash
# builds the unchanged machine and prototype E at function alignments 16 and 64 (R0460's layout probe): libaminds_machine.a and the bench
export TMPDIR=/home/francesco/aminds-build/r0559-tmp
cd /home/francesco/aminds-build/r0559-scratch
for a in 16 64; do
  for v in base lazyE; do
    B=b_${v}_a$a; S=${v}-src; X="-falign-functions=$a"; D=""; [ $v = lazyE ] && D="-DR0559_LAZY"
    mkdir -p $B; cmake -S $S -B $B -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$X" > ../r0559-logs/cfg_$B.log 2>&1
    make -C $B -j2 aminds_machine > ../r0559-logs/mk_$B.log 2>&1 || { echo "FAIL $B"; continue; }
    gcc -O3 $X $D -I$S/include tools/bench_bus.c $B/libaminds_machine.a -lm -lrt -o $B/bench_bus && echo "built $B"
  done
done
