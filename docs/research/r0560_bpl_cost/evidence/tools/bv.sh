#!/bin/bash
# usage: bv.sh <name> [extra cflags]  : builds <name>-src into b_<name>[suffix] (aminds_machine + refexport_new + oracle if ORACLE=1) and bench_bus
export TMPDIR=/home/francesco/aminds-build/r0560-tmp
cd /home/francesco/aminds-build/r0560-scratch
N=$1; X=$2; B=b_$N${SUF}; S=$N-src
[ "$N" = A ] && S=base-src
mkdir -p $B && cmake -S $S -B $B -DCMAKE_BUILD_TYPE=Release ${X:+-DCMAKE_C_FLAGS="$X"} > logs/cfg_$B.log 2>&1 || { echo CFGFAIL $B; tail -3 logs/cfg_$B.log; exit 1; }
T="aminds_machine"; [ "$ORACLE" = 1 ] && T="aminds_machine refexport_new oracle refexport"
make -C $B -j3 $T > logs/mk_$B.log 2>&1 || { echo "BUILD FAIL $B"; tail -5 logs/mk_$B.log; exit 1; }
gcc -O3 $X -I$S/include tools/bench_bus.c $B/libaminds_machine.a -lm -lrt -o $B/bench_bus 2>&1 | head -5
echo "built $B"
