#!/bin/bash
# usage: build_variants.sh <srcdir> <builddir> [extra cflags]   -> libaminds_machine.a (+ refexport_new, oracle if ORACLE=1) and bench_bus
export TMPDIR=/home/francesco/aminds-build/r0559-tmp
cd /home/francesco/aminds-build/r0559-scratch
S=$1; B=$2; X=$3
mkdir -p $B && cmake -S $S -B $B -DCMAKE_BUILD_TYPE=Release ${X:+-DCMAKE_C_FLAGS="$X"} > ../r0559-logs/cfg_$B.log 2>&1
T="aminds_machine"; [ "$ORACLE" = 1 ] && T="aminds_machine refexport_new oracle"
make -C $B -j3 $T > ../r0559-logs/mk_$B.log 2>&1 || { echo "BUILD FAIL $B"; tail -5 ../r0559-logs/mk_$B.log; exit 1; }
gcc -O3 $X -I$S/include tools/bench_bus.c $B/libaminds_machine.a -lm -lrt -o $B/bench_bus 2>&1 | head -5
echo "built $B"
