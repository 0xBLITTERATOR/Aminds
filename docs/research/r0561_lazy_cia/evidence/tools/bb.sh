#!/bin/bash
# relink the bench only: bb.sh name srcdir defs
N=$1; S=$2; D=$3; B=/home/francesco/aminds-build/r0561-b-$N
gcc -O3 $D -I$S/include /home/francesco/aminds-build/r0561-scratch/tools/bench_bus.c $B/libaminds_machine.a -lm -lrt -o $B/bench_bus
