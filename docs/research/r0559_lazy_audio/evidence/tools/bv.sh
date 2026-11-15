#!/bin/bash
# usage: bv.sh <src> <build> <cflags> <benchflags>
export TMPDIR=/home/francesco/aminds-build/r0559b-tmp
cd /home/francesco/aminds-build/r0559b
mkdir -p $2; cmake -S $1 -B $2 -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$3" > ../r0559b-logs/cfg_$2.log 2>&1
make -C $2 -j2 aminds_machine > ../r0559b-logs/mk_$2.log 2>&1 || { echo FAIL $2; exit 1; }
gcc -O3 $3 $4 -I$1/include tools/bench_bus.c $2/libaminds_machine.a -lm -lrt -o $2/bench_bus && echo built $2
