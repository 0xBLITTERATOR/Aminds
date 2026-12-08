#!/bin/bash
# usage: bv.sh <name> <srcdir> <benchdefs> [extra cflags]  -> /home/francesco/aminds-build/r0561-b-<name>/bench_bus
export TMPDIR=/home/francesco/aminds-build/r0561-tmp
N=$1; S=$2; D=$3; X=$4; B=/home/francesco/aminds-build/r0561-b-$N; L=/home/francesco/aminds-build/r0561-logs
cmake -S $S -B $B -DCMAKE_BUILD_TYPE=Release ${X:+-DCMAKE_C_FLAGS="$X"} > $L/cfg_$N.log 2>&1 || { echo CFGFAIL $N; exit 1; }
make -C $B -j2 aminds_machine > $L/mk_$N.log 2>&1 || { echo "BUILD FAIL $N"; tail -8 $L/mk_$N.log; exit 1; }
gcc -O3 $X $D -I$S/include /home/francesco/aminds-build/r0561-scratch/tools/bench_bus.c $B/libaminds_machine.a -lm -lrt -o $B/bench_bus 2>&1 | head -5
echo "built $N"
